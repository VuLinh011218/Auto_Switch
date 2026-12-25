# Smart Room Control

Chương trình điều khiển phòng thông minh dùng STM32F103C8T6, viết bằng thư viện HAL trên STM32CubeIDE.

- Bật tắt 4 tải 220 V: quạt, đèn 1, đèn 2, máy hút ẩm.
- Chế độ **MANUAL**: bật tắt bằng 4 nút trên mạch hoặc 4 nút trên màn hình.
- Chế độ **AUTO**: tự bật tắt theo nhiệt độ, độ ẩm, ánh sáng và chuyển động.

Màn hình đặt nằm ngang 320 x 240. Bốn nút tải trên màn hình xếp giống hệt bốn nút nhấn trên mạch:

```
+---------------------------------------------+
|  SMART ROOM              [ MODE: MANUAL ]   |
+----------------------+----------------------+
|     TEMPERATURE      |       HUMIDITY       |
|       26.5 C         |        51.7 %        |
+----------------------+----------------------+
|      LDR: 2216       |     PIR: NO ONE      |
+----------------------+----------------------+
|  LIGHT 1        OFF  |  LIGHT 2        OFF  |
+----------------------+----------------------+
|  FAN            OFF  |  DEHUM          OFF  |
+----------------------+----------------------+
```

## 1. Cấu trúc thư mục

```
Application/    Hệ thống phải làm gì?       (luật điều khiển, các ngưỡng)
Middleware/     Ghép các linh kiện lại      (gom cảm biến, xử lý chạm, vẽ giao diện)
Hardware/       Nói chuyện với linh kiện    (mỗi linh kiện một cặp file .c/.h)
Core/           Code do CubeMX sinh ra      (main.c, chân, SPI, ADC)
Drivers/        Thư viện HAL và CMSIS của ST (không sửa)
```

Quy tắc: tầng trên gọi tầng dưới, tầng dưới không gọi ngược lên tầng trên.

```
Application  -->  Middleware  -->  Hardware  -->  Core + Drivers (HAL)
```

| File | Việc của file đó |
|---|---|
| `Application/app_config.h` | Các ngưỡng nhiệt độ, độ ẩm, ánh sáng, thời gian tắt đèn |
| `Application/app_control.c` | Vòng lặp chính: đọc vào, quyết định, xuất ra |
| `Application/app_auto.c` | Luật của chế độ AUTO |
| `Middleware/mid_sensors.c` | Đọc cảm biến theo chu kỳ, lọc nhiễu, phát hiện DHT22 hỏng |
| `Middleware/mid_touch.c` | Mỗi lần chạm màn hình chỉ tạo một sự kiện |
| `Middleware/mid_ui.c` | Vẽ giao diện và tìm nút tại toạ độ chạm |
| `Hardware/hw_clock.c` | Xung nhịp 72 MHz, có dự phòng khi thạch anh hỏng |
| `Hardware/hw_delay.c` | Tạo trễ micro giây |
| `Hardware/hw_relay.c` | 4 relay |
| `Hardware/hw_button.c` | 4 nút nhấn, chống dội 20 ms |
| `Hardware/hw_dht22.c` | Cảm biến nhiệt độ, độ ẩm |
| `Hardware/hw_ldr.c` | Cảm biến ánh sáng (ADC) |
| `Hardware/hw_pir.c` | Cảm biến chuyển động |
| `Hardware/hw_ili9341.c` | Màn hình TFT |
| `Hardware/hw_font5x7.c` | Hình dạng các chữ |
| `Hardware/hw_xpt2046.c` | Cảm ứng của màn hình |

Người mới nên đọc theo thứ tự: `Core/Src/main.c` → `app_control.c` → `app_auto.c` → `hw_relay.c` → `hw_button.c`.

## 2. Bảng chân

Tên chân nằm trong `Core/Inc/main.h`, do CubeMX sinh ra từ file `.ioc`.

| Chức năng | Chân | Ghi chú |
|---|---|---|
| Relay quạt | PB4 | Mức 0 = bật |
| Relay đèn 1 | PA15 | Mức 0 = bật |
| Relay đèn 2 | PB6 | Mức 0 = bật |
| Relay máy hút ẩm | PA12 | Mức 0 = bật |
| Nút FAN | PB2 | Mức 0 = đang nhấn |
| Nút LIGHT 1 | PA3 | Mức 0 = đang nhấn |
| Nút LIGHT 2 | PA10 | Mức 0 = đang nhấn |
| Nút DEHUMIDIFER | PA11 | Mức 0 = đang nhấn |
| DHT22 | PB8 | Một dây dữ liệu |
| LDR | PA6 | ADC1 kênh 6, càng tối số càng lớn |
| PIR (AM312) | PA9 | Mức 1 = có người, đầu cắm J3 cấp nguồn 3,3 V |
| Màn hình CS, SCK, MOSI, DC, RST | PA4, PA5, PA7, PB0, PB1 | SPI1 |
| Cảm ứng CS, SCK, MISO, MOSI, IRQ | PB12, PB13, PB14, PB15, PB11 | SPI2 |
| LED trạng thái | PC13 | Mức 1 = sáng |
| Thạch anh 8 MHz | PD0, PD1 | |

## 3. Luật của chế độ AUTO

| Tải | Bật khi | Tắt khi |
|---|---|---|
| Quạt | nhiệt độ > 28,0 °C | nhiệt độ < 27,5 °C |
| Máy hút ẩm | độ ẩm > 75 % | độ ẩm < 72 % |
| Đèn 1 | có người và LDR ≥ 2200 | vắng người 5 phút |
| Đèn 2 | có người và LDR ≥ 3000 | vắng người 5 phút |

- Nhấn nút trên mạch khi đang ở AUTO: hệ thống chuyển về MANUAL.
- Chạm nút MODE: đổi chế độ và tắt cả 4 tải.
- PIR chỉ báo một xung ngắn, nên chương trình coi là còn người thêm 5 giây sau xung cuối cùng, rồi mới đếm 5 phút tắt đèn.
- DHT22 đọc hỏng 3 lần liên tiếp: màn hình hiện `--.-`, quạt và máy hút ẩm tắt.

Muốn đổi các ngưỡng thì chỉ sửa `Application/app_config.h`.

## 4. Build và nạp

1. Mở project bằng STM32CubeIDE.
2. Chọn **Project → Clean**, rồi **Project → Build Project**.
3. Nạp file `Debug/Smart_Room_Control2.elf` bằng ST-Link.

## 5. Khi muốn đổi chân bằng CubeMX

1. Mở `Smart_Room_Control2.ioc`, đổi chân và **giữ nguyên User Label** (ví dụ `RELAY_FAN`).
2. Bấm **Generate Code**. Phần `Hardware/` không phải sửa gì vì chỉ dùng tên chân.
3. Trong thư mục `Core/`, chỉ viết code giữa hai dòng `USER CODE BEGIN` và `USER CODE END`.

## 6. Khi cảm biến chuyển động (PIR) kém nhạy

1. Vòm nhựa trắng của cảm biến phải lộ ra ngoài vỏ hộp. Tia hồng ngoại của cơ thể không đi qua được nhựa in 3D.
2. AM312 chỉ thấy người trong khoảng 3 m, và nên hướng về phía có người đi lại.
3. PIR nhạy nhất khi người đi **ngang** qua, kém nhất khi người đi thẳng tới hoặc đứng yên.
4. Sau khi cấp điện, chờ khoảng 1 phút cho cảm biến ổn định rồi mới thử.
5. Nếu thay loại khác: đầu cắm J3 chỉ cấp **3,3 V**. AM312 cần 2,7 - 12 V nên dùng được, còn HC-SR501 và HC-SR505 cần 4,5 - 20 V nên phải cấp nguồn riêng.

## 7. Quy ước viết code

- Mỗi hàm làm một việc và có mô tả `@brief`, `@param`, `@retval`.
- Mỗi dòng lệnh làm một phép tính. Không dùng `? :`, `+=`, `&&`, `||`.
- `s_` là biến chỉ dùng trong một file, `g_` là biến toàn cục, chữ HOA là hằng số.
