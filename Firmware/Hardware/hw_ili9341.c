/**
  ******************************************************************************
  * @file    hw_ili9341.c
  * @brief   Điều khiển màn hình ILI9341 qua SPI1.
  *
  *          Hai chân điều khiển quan trọng:
  *            CS: 0 = đang nói chuyện với màn hình, 1 = kết thúc
  *            DC: 0 = byte gửi đi là LỆNH,          1 = byte gửi đi là DỮ LIỆU
  ******************************************************************************
  */

#include "hw_ili9341.h"
#include "hw_font5x7.h"
#include "main.h"
#include "spi.h"

/* Chờ SPI gửi xong lâu nhất là 100 ms */
#define ILI9341_SPI_TIMEOUT_MS      100U

/* Mỗi điểm ảnh gồm 2 byte màu */
#define ILI9341_BYTES_PER_PIXEL     2U

/* Khi tô màu, mỗi lần gửi một gói 64 điểm ảnh cho nhanh */
#define ILI9341_FILL_PIXELS         64U
#define ILI9341_FILL_BUFFER_SIZE    (ILI9341_FILL_PIXELS * ILI9341_BYTES_PER_PIXEL)

/* Bộ nhớ đệm đủ chứa một hàng điểm ảnh của ký tự cỡ lớn nhất */
#define ILI9341_CHAR_BUFFER_SIZE    (FONT_CELL_WIDTH * ILI9341_MAX_FONT_SIZE * ILI9341_BYTES_PER_PIXEL)

/* Các lệnh thường dùng (tra trong datasheet ILI9341) */
#define ILI9341_CMD_SOFTWARE_RESET  0x01U
#define ILI9341_CMD_SLEEP_OUT       0x11U
#define ILI9341_CMD_DISPLAY_ON      0x29U
#define ILI9341_CMD_SET_COLUMN      0x2AU
#define ILI9341_CMD_SET_ROW         0x2BU
#define ILI9341_CMD_WRITE_MEMORY    0x2CU
#define ILI9341_CMD_ORIENTATION     0x36U
#define ILI9341_CMD_PIXEL_FORMAT    0x3AU

/* Giá trị gửi kèm lệnh ORIENTATION để đặt màn hình nằm ngang:
 *   bit 7 (MY)  = 1: đảo chiều hàng
 *   bit 6 (MX)  = 1: đảo chiều cột
 *   bit 5 (MV)  = 1: đổi chỗ hàng và cột, tức là xoay ngang
 *   bit 3 (BGR) = 1: thứ tự màu của tấm nền
 * Nếu lắp màn hình ngược đầu thì đổi 0xE8 thành 0x28, đồng thời sửa cách tính
 * toạ độ chạm trong hàm XPT2046_GetTouch(). */
#define ILI9341_LANDSCAPE           0xE8U

/**
  * @brief  Bắt đầu gửi dữ liệu cho màn hình.
  * @retval None
  */
static void ILI9341_BeginData(void)
{
    /* DC = 1: các byte sắp gửi là dữ liệu */
    HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_SET);

    /* CS = 0: chọn màn hình */
    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_RESET);
}

/**
  * @brief  Kết thúc việc gửi cho màn hình.
  * @retval None
  */
static void ILI9341_End(void)
{
    /* CS = 1: thôi nói chuyện với màn hình */
    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_SET);
}

/**
  * @brief  Gửi một byte lệnh.
  * @param  command: mã lệnh.
  * @retval None
  */
static void ILI9341_WriteCommand(uint8_t command)
{
    /* DC = 0: byte sắp gửi là lệnh */
    HAL_GPIO_WritePin(TFT_DC_GPIO_Port, TFT_DC_Pin, GPIO_PIN_RESET);

    /* CS = 0: chọn màn hình */
    HAL_GPIO_WritePin(TFT_CS_GPIO_Port, TFT_CS_Pin, GPIO_PIN_RESET);

    /* Gửi 1 byte lệnh qua SPI1 */
    HAL_SPI_Transmit(&hspi1, &command, 1U, ILI9341_SPI_TIMEOUT_MS);

    /* Kết thúc */
    ILI9341_End();
}

/**
  * @brief  Gửi một byte dữ liệu.
  * @param  data: byte cần gửi.
  * @retval None
  */
static void ILI9341_WriteData(uint8_t data)
{
    /* Báo cho màn hình biết sắp gửi dữ liệu */
    ILI9341_BeginData();

    /* Gửi 1 byte dữ liệu qua SPI1 */
    HAL_SPI_Transmit(&hspi1, &data, 1U, ILI9341_SPI_TIMEOUT_MS);

    /* Kết thúc */
    ILI9341_End();
}

/**
  * @brief  Gửi một số 16 bit, byte cao đi trước.
  * @param  value: số cần gửi.
  * @retval None
  */
static void ILI9341_WriteData16(uint16_t value)
{
    uint8_t high_byte;              /* Byte cao */
    uint8_t low_byte;               /* Byte thấp */

    /* Tách số 16 bit thành 2 byte */
    high_byte = (uint8_t)(value >> 8);
    low_byte = (uint8_t)(value & 0xFFU);    /* 8 bit thấp */

    /* Gửi byte cao trước, byte thấp sau */
    ILI9341_WriteData(high_byte);
    ILI9341_WriteData(low_byte);    /* Byte thấp */
}

/**
  * @brief  Chọn vùng chữ nhật sắp vẽ. Các điểm ảnh gửi sau đó sẽ tự lấp đầy
  *         vùng này từ trái sang phải, từ trên xuống dưới.
  * @param  x_start, y_start: góc trên bên trái.
  * @param  x_end, y_end: góc dưới bên phải.
  * @retval None
  */
static void ILI9341_SetWindow(uint16_t x_start, uint16_t y_start, uint16_t x_end, uint16_t y_end)
{
    /* Đặt cột đầu và cột cuối */
    ILI9341_WriteCommand(ILI9341_CMD_SET_COLUMN);
    ILI9341_WriteData16(x_start);   /* Cột đầu */
    ILI9341_WriteData16(x_end);     /* Cột cuối */

    /* Đặt hàng đầu và hàng cuối */
    ILI9341_WriteCommand(ILI9341_CMD_SET_ROW);
    ILI9341_WriteData16(y_start);   /* Hàng đầu */
    ILI9341_WriteData16(y_end);     /* Hàng cuối */

    /* Báo cho màn hình biết sắp gửi màu của các điểm ảnh */
    ILI9341_WriteCommand(ILI9341_CMD_WRITE_MEMORY);
}

/**
  * @brief  Khởi động lại màn hình bằng chân RST và bằng lệnh.
  * @retval None
  */
static void ILI9341_Reset(void)
{
    /* Kéo chân RST xuống thấp 10 ms để khởi động lại phần cứng */
    HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(10U);                 /* Chờ 10 ms */

    /* Thả chân RST và chờ màn hình sẵn sàng */
    HAL_GPIO_WritePin(TFT_RST_GPIO_Port, TFT_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(50U);                 /* Chờ 50 ms */

    /* Gửi thêm lệnh khởi động lại bằng phần mềm */
    ILI9341_WriteCommand(ILI9341_CMD_SOFTWARE_RESET);
    HAL_Delay(100U);                /* Chờ 100 ms */
}

/**
  * @brief  Cài đặt nguồn và thời gian quét.
  * @note   Các giá trị lấy theo khuyến nghị của nhà sản xuất màn hình.
  * @retval None
  */
static void ILI9341_ConfigPower(void)
{
    /* Điều khiển nguồn A */
    ILI9341_WriteCommand(0xCBU);
    ILI9341_WriteData(0x39U);       /* Giá trị cố định */
    ILI9341_WriteData(0x2CU);       /* Giá trị cố định */
    ILI9341_WriteData(0x00U);       /* Giá trị cố định */
    ILI9341_WriteData(0x34U);       /* Điện áp lõi 1,6 V */
    ILI9341_WriteData(0x02U);       /* Điện áp DDVDH 5,6 V */

    /* Điều khiển nguồn B */
    ILI9341_WriteCommand(0xCFU);
    ILI9341_WriteData(0x00U);       /* Giá trị cố định */
    ILI9341_WriteData(0xC1U);       /* Điều khiển nguồn VGH, VGL */
    ILI9341_WriteData(0x30U);       /* Bật mạch bảo vệ tĩnh điện */

    /* Thời gian điều khiển driver A */
    ILI9341_WriteCommand(0xE8U);
    ILI9341_WriteData(0x85U);       /* Thời gian không chồng lấn */
    ILI9341_WriteData(0x00U);       /* Thời gian EQ và CR */
    ILI9341_WriteData(0x78U);       /* Thời gian nạp trước */

    /* Thời gian điều khiển driver B */
    ILI9341_WriteCommand(0xEAU);
    ILI9341_WriteData(0x00U);       /* Thời gian mở cổng */
    ILI9341_WriteData(0x00U);       /* Giá trị cố định */

    /* Trình tự bật nguồn */
    ILI9341_WriteCommand(0xEDU);
    ILI9341_WriteData(0x64U);       /* Khởi động mềm */
    ILI9341_WriteData(0x03U);       /* Thứ tự bật nguồn */
    ILI9341_WriteData(0x12U);       /* Thứ tự bật nguồn */
    ILI9341_WriteData(0x81U);       /* Bật chế độ tăng áp DDVDH */

    /* Tỉ số mạch bơm điện áp */
    ILI9341_WriteCommand(0xF7U);
    ILI9341_WriteData(0x20U);       /* DDVDH = 2 x VCI */

    /* Điều khiển nguồn 1: mức điện áp GVDD */
    ILI9341_WriteCommand(0xC0U);
    ILI9341_WriteData(0x23U);       /* GVDD = 4,6 V */

    /* Điều khiển nguồn 2: hệ số tăng áp */
    ILI9341_WriteCommand(0xC1U);
    ILI9341_WriteData(0x10U);       /* Hệ số tăng áp mặc định */

    /* Điện áp VCOM: ảnh hưởng tới độ tương phản */
    ILI9341_WriteCommand(0xC5U);
    ILI9341_WriteData(0x3EU);       /* Mức cao của VCOM */
    ILI9341_WriteData(0x28U);       /* Mức thấp của VCOM */
}

/**
  * @brief  Cài đặt cách hiển thị: chiều màn hình, định dạng màu, tốc độ quét.
  * @retval None
  */
static void ILI9341_ConfigDisplay(void)
{
    /* Đặt màn hình theo chiều ngang */
    ILI9341_WriteCommand(ILI9341_CMD_ORIENTATION);
    ILI9341_WriteData(ILI9341_LANDSCAPE);   /* Xoay ngang */

    /* Mỗi điểm ảnh dùng 16 bit màu (RGB565) */
    ILI9341_WriteCommand(ILI9341_CMD_PIXEL_FORMAT);
    ILI9341_WriteData(0x55U);       /* 16 bit cho mỗi điểm ảnh */

    /* Tốc độ làm tươi màn hình */
    ILI9341_WriteCommand(0xB1U);
    ILI9341_WriteData(0x00U);       /* Không chia tần số quét */
    ILI9341_WriteData(0x18U);       /* Khoảng 79 khung hình mỗi giây */

    /* Cách quét các hàng */
    ILI9341_WriteCommand(0xB6U);
    ILI9341_WriteData(0x08U);       /* Cách quét vùng không hiển thị */
    ILI9341_WriteData(0x82U);       /* Chiều quét và loại tấm nền */
    ILI9341_WriteData(0x27U);       /* Quét đủ 320 hàng */
}

void ILI9341_Init(void)
{
    /* Bước 1: khởi động lại màn hình */
    ILI9341_Reset();

    /* Bước 2: gửi các thông số cài đặt */
    ILI9341_ConfigPower();
    ILI9341_ConfigDisplay();        /* Cách hiển thị */

    /* Bước 3: thoát chế độ ngủ và chờ mạch nguồn ổn định */
    ILI9341_WriteCommand(ILI9341_CMD_SLEEP_OUT);
    HAL_Delay(120U);                /* Chờ 120 ms */

    /* Bước 4: bật hiển thị */
    ILI9341_WriteCommand(ILI9341_CMD_DISPLAY_ON);
    HAL_Delay(20U);                 /* Chờ 20 ms */

    /* Bước 5: xoá màn hình thành màu đen */
    ILI9341_Clear(COLOR_BLACK);
}

void ILI9341_FillRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
    uint8_t buffer[ILI9341_FILL_BUFFER_SIZE];   /* Gói dữ liệu màu */
    uint8_t color_high;                         /* Byte cao của mã màu */
    uint8_t color_low;                          /* Byte thấp của mã màu */
    uint16_t max_width;                         /* Bề ngang lớn nhất cho phép */
    uint16_t max_height;                        /* Chiều cao lớn nhất cho phép */
    uint16_t x_end;                             /* Cột cuối */
    uint16_t y_end;                             /* Hàng cuối */
    uint32_t i;                                 /* Biến đếm của vòng lặp */
    uint32_t byte_index;                        /* Vị trí ghi trong gói */
    uint32_t remaining_pixels;                  /* Số điểm ảnh còn phải gửi */
    uint32_t pixels_to_send;                    /* Số điểm ảnh của gói sắp gửi */
    uint16_t bytes_to_send;                     /* Số byte của gói sắp gửi */

    /* Bỏ qua nếu điểm bắt đầu nằm ngoài màn hình */
    if (x >= ILI9341_WIDTH)
    {
        return;
    }
    if (y >= ILI9341_HEIGHT)        /* Vượt mép dưới */
    {
        return;
    }

    /* Bỏ qua nếu hình không có kích thước */
    if (width == 0U)
    {
        return;
    }
    if (height == 0U)               /* Chiều cao bằng 0 */
    {
        return;
    }

    /* Cắt bớt phần thừa ra ngoài mép phải */
    max_width = ILI9341_WIDTH - x;
    if (width > max_width)          /* Rộng hơn phần còn lại */
    {
        width = max_width;          /* Chỉ giữ phần nằm trong màn hình */
    }

    /* Cắt bớt phần thừa ra ngoài mép dưới */
    max_height = ILI9341_HEIGHT - y;
    if (height > max_height)        /* Cao hơn phần còn lại */
    {
        height = max_height;        /* Chỉ giữ phần nằm trong màn hình */
    }

    /* Tách mã màu 16 bit thành 2 byte */
    color_high = (uint8_t)(color >> 8);
    color_low = (uint8_t)(color & 0xFFU);   /* 8 bit thấp của màu */

    /* Chuẩn bị sẵn một gói gồm 64 điểm ảnh cùng màu */
    byte_index = 0U;
    for (i = 0U; i < ILI9341_FILL_PIXELS; i++)  /* Đi qua 64 điểm ảnh */
    {
        /* Ghi byte màu cao */
        buffer[byte_index] = color_high;
        byte_index = byte_index + 1U;   /* Sang ô kế tiếp */

        /* Ghi byte màu thấp */
        buffer[byte_index] = color_low;
        byte_index = byte_index + 1U;   /* Sang ô kế tiếp */
    }

    /* Tính cột cuối cùng. Phải bớt 1 vì cột đầu tiên đã được tính. */
    x_end = x + width;
    x_end = x_end - 1U;             /* Bớt 1 cột */

    /* Tính hàng cuối cùng, cũng bớt 1 như trên */
    y_end = y + height;
    y_end = y_end - 1U;             /* Bớt 1 hàng */

    /* Chọn vùng cần tô */
    ILI9341_SetWindow(x, y, x_end, y_end);

    /* Tính tổng số điểm ảnh phải tô */
    remaining_pixels = (uint32_t)width * height;

    /* Bắt đầu gửi màu */
    ILI9341_BeginData();

    /* Gửi từng gói cho tới khi hết điểm ảnh */
    while (remaining_pixels > 0U)
    {
        /* Mỗi gói nhiều nhất 64 điểm ảnh, gói cuối có thể ít hơn */
        pixels_to_send = remaining_pixels;
        if (pixels_to_send > ILI9341_FILL_PIXELS)   /* Còn nhiều hơn một gói */
        {
            pixels_to_send = ILI9341_FILL_PIXELS;   /* Chỉ gửi đúng một gói */
        }

        /* Đổi số điểm ảnh ra số byte */
        bytes_to_send = (uint16_t)(pixels_to_send * ILI9341_BYTES_PER_PIXEL);

        /* Gửi gói này qua SPI1 */
        HAL_SPI_Transmit(&hspi1, buffer, bytes_to_send, ILI9341_SPI_TIMEOUT_MS);

        /* Trừ đi số điểm ảnh đã gửi */
        remaining_pixels = remaining_pixels - pixels_to_send;
    }

    /* Kết thúc */
    ILI9341_End();
}

void ILI9341_Clear(uint16_t color)
{
    /* Tô kín toàn bộ màn hình */
    ILI9341_FillRect(0U, 0U, ILI9341_WIDTH, ILI9341_HEIGHT, color);
}

/**
  * @brief  Tính màu các điểm ảnh trên một hàng của ký tự.
  * @param  glyph: 5 byte hình dạng của ký tự.
  * @param  row: hàng cần tính, từ 0 tới 6.
  * @param  text_color: màu chữ.
  * @param  back_color: màu nền.
  * @param  size: cỡ chữ.
  * @param  buffer: nơi chứa kết quả.
  * @retval Số byte đã ghi vào buffer.
  */
static uint16_t ILI9341_BuildCharRow(const uint8_t *glyph, uint8_t row,
                                     uint16_t text_color, uint16_t back_color,
                                     uint8_t size, uint8_t *buffer)
{
    uint8_t column;                 /* Cột đang tính */
    uint8_t repeat;                 /* Biến đếm số lần lặp lại */
    uint8_t column_bits;            /* 7 điểm của một cột */
    uint8_t pixel_bit;              /* 1 = điểm thuộc nét chữ */
    uint16_t pixel_color;           /* Màu của điểm ảnh */
    uint16_t byte_count;            /* Số byte của một hàng */

    /* Chưa ghi byte nào */
    byte_count = 0U;

    /* Đi qua 6 cột: 5 cột của chữ và 1 cột trống ngăn cách */
    for (column = 0U; column < FONT_CELL_WIDTH; column++)
    {
        /* Cột trống không có điểm nào sáng */
        column_bits = 0U;

        /* 5 cột đầu thì lấy hình dạng trong bộ chữ */
        if (column < FONT_CHAR_WIDTH)
        {
            column_bits = glyph[column];    /* Hình dạng của cột này */
        }

        /* Lấy riêng bit ứng với hàng đang tính */
        pixel_bit = column_bits >> row;
        pixel_bit = pixel_bit & 0x01U;  /* Chỉ giữ lại 1 bit cuối */

        /* Bit 1 thì dùng màu chữ, bit 0 thì dùng màu nền */
        if (pixel_bit == 1U)
        {
            pixel_color = text_color;   /* Điểm thuộc nét chữ */
        }
        else
        {
            pixel_color = back_color;   /* Điểm thuộc nền */
        }

        /* Cỡ chữ bao nhiêu thì lặp lại điểm ảnh bấy nhiêu lần */
        for (repeat = 0U; repeat < size; repeat++)
        {
            /* Ghi byte màu cao */
            buffer[byte_count] = (uint8_t)(pixel_color >> 8);
            byte_count = byte_count + 1U;   /* Sang ô kế tiếp */

            /* Ghi byte màu thấp */
            buffer[byte_count] = (uint8_t)(pixel_color & 0xFFU);
            byte_count = byte_count + 1U;   /* Sang ô kế tiếp */
        }
    }

    /* Trả về số byte đã ghi */
    return byte_count;
}

void ILI9341_DrawChar(uint16_t x, uint16_t y, char character,
                      uint16_t text_color, uint16_t back_color, uint8_t size)
{
    uint8_t buffer[ILI9341_CHAR_BUFFER_SIZE];   /* Gói dữ liệu màu */
    const uint8_t *glyph;                       /* Hình dạng của ký tự */
    uint16_t char_width;                        /* Bề ngang ký tự */
    uint16_t char_height;                       /* Chiều cao ký tự */
    uint16_t x_end;                             /* Cột cuối */
    uint16_t y_end;                             /* Hàng cuối */
    uint16_t byte_count;                        /* Số byte của một hàng */
    uint8_t glyph_index;                        /* Vị trí trong bộ chữ */
    uint8_t row;                                /* Hàng đang vẽ */
    uint8_t repeat;                             /* Biến đếm số lần lặp lại */

    /* Bỏ qua nếu cỡ chữ không hợp lệ */
    if (size == 0U)
    {
        return;
    }
    if (size > ILI9341_MAX_FONT_SIZE)   /* Lớn hơn cỡ được hỗ trợ */
    {
        return;
    }

    /* Tính kích thước thật của ký tự trên màn hình */
    char_width = FONT_CELL_WIDTH * size;
    char_height = FONT_CHAR_HEIGHT * size;  /* Chiều cao */

    /* Tính vị trí mép phải và mép dưới của ký tự */
    x_end = x + char_width;
    y_end = y + char_height;        /* Mép dưới */

    /* Bỏ qua nếu ký tự bị tràn ra ngoài màn hình */
    if (x_end > ILI9341_WIDTH)
    {
        return;
    }
    if (y_end > ILI9341_HEIGHT)     /* Tràn mép dưới */
    {
        return;
    }

    /* Đổi mép phải và mép dưới thành cột cuối và hàng cuối của ký tự */
    x_end = x_end - 1U;
    y_end = y_end - 1U;             /* Hàng cuối */

    /* Ký tự không có trong bộ chữ thì vẽ dấu hỏi thay thế */
    if (character < FONT_FIRST_CHAR)
    {
        character = '?';            /* Thay bằng dấu hỏi */
    }
    if (character > FONT_LAST_CHAR) /* Đứng sau ký tự cuối của bộ chữ */
    {
        character = '?';            /* Thay bằng dấu hỏi */
    }

    /* Tìm vị trí của ký tự trong bộ chữ */
    glyph_index = (uint8_t)(character - FONT_FIRST_CHAR);

    /* Lấy 5 byte hình dạng của ký tự đó */
    glyph = g_font5x7[glyph_index];

    /* Chọn vùng sẽ vẽ ký tự */
    ILI9341_SetWindow(x, y, x_end, y_end);

    /* Bắt đầu gửi màu các điểm ảnh */
    ILI9341_BeginData();

    /* Vẽ lần lượt 7 hàng của ký tự */
    for (row = 0U; row < FONT_CHAR_HEIGHT; row++)
    {
        /* Tính màu của cả hàng */
        byte_count = ILI9341_BuildCharRow(glyph, row, text_color, back_color, size, buffer);

        /* Cỡ chữ bao nhiêu thì gửi lại hàng này bấy nhiêu lần */
        for (repeat = 0U; repeat < size; repeat++)
        {
            HAL_SPI_Transmit(&hspi1, buffer, byte_count, ILI9341_SPI_TIMEOUT_MS);   /* Gửi một hàng */
        }
    }

    /* Kết thúc */
    ILI9341_End();
}

void ILI9341_DrawString(uint16_t x, uint16_t y, const char *text,
                        uint16_t text_color, uint16_t back_color, uint8_t size)
{
    uint16_t cursor_x;              /* Vị trí vẽ ký tự tiếp theo */
    uint16_t char_width;            /* Bề ngang ký tự */
    uint32_t i;                     /* Biến đếm của vòng lặp */

    /* Bắt đầu vẽ từ vị trí x */
    cursor_x = x;

    /* Tính bề ngang của mỗi ký tự */
    char_width = FONT_CELL_WIDTH * size;

    /* Bắt đầu từ ký tự đầu tiên của chuỗi */
    i = 0U;

    /* Chuỗi trong C luôn kết thúc bằng ký tự '\0' */
    while (text[i] != '\0')
    {
        /* Vẽ ký tự thứ i. Nếu tràn mép phải thì DrawChar tự bỏ qua. */
        ILI9341_DrawChar(cursor_x, y, text[i], text_color, back_color, size);

        /* Dời vị trí vẽ sang phải một ký tự */
        cursor_x = cursor_x + char_width;

        /* Chuyển sang ký tự kế tiếp */
        i = i + 1U;
    }
}
