/**
  ******************************************************************************
  * @file    hw_xpt2046.c
  * @brief   Đọc chip cảm ứng điện trở XPT2046 qua SPI2.
  *
  *          Chip trả về số đo thô từ 0 tới 4095. Chương trình đổi số thô này
  *          ra toạ độ điểm ảnh của màn hình nằm ngang 320 x 240.
  *
  *          Tấm cảm ứng được làm cho màn hình đứng. Khi đặt nằm ngang thì
  *          hai trục đổi chỗ cho nhau:
  *              số đo Y của chip --> toạ độ ngang của màn hình
  *              số đo X của chip --> toạ độ dọc của màn hình
  ******************************************************************************
  */

#include "hw_xpt2046.h"
#include "main.h"
#include "spi.h"

/* Giới hạn số đo thô khi chạm sát mép màn hình (hằng số hiệu chỉnh) */
#define XPT2046_RAW_MIN         200
#define XPT2046_RAW_MAX         3800
#define XPT2046_RAW_RANGE       (XPT2046_RAW_MAX - XPT2046_RAW_MIN)

/* Kích thước màn hình, đơn vị điểm ảnh */
#define XPT2046_SCREEN_WIDTH    320
#define XPT2046_SCREEN_HEIGHT   240

/* Lệnh yêu cầu chip đo toạ độ X và Y (tra trong datasheet) */
#define XPT2046_CMD_READ_X      0xD0U
#define XPT2046_CMD_READ_Y      0x90U

/* Mỗi lần đo cần trao đổi 3 byte */
#define XPT2046_FRAME_SIZE      3U

/* Đo 3 lần rồi lấy trung bình để giảm nhiễu */
#define XPT2046_SAMPLE_COUNT    3U

/* Chờ SPI lâu nhất là 10 ms */
#define XPT2046_SPI_TIMEOUT_MS  10U

/**
  * @brief  Gửi một lệnh đo và nhận kết quả thô.
  * @param  command: XPT2046_CMD_READ_X hoặc XPT2046_CMD_READ_Y.
  * @retval Số đo thô từ 0 tới 4095.
  */
static uint16_t XPT2046_ReadRaw(uint8_t command)
{
    uint8_t send_data[XPT2046_FRAME_SIZE] = {0};    /* 3 byte gửi đi */
    uint8_t receive_data[XPT2046_FRAME_SIZE] = {0}; /* 3 byte nhận về */
    uint16_t raw_value;                             /* Số đo thô */

    /* Byte đầu tiên là lệnh, hai byte sau là 0 để chờ nhận kết quả */
    send_data[0] = command;

    /* Kéo chân CS xuống thấp để chọn chip cảm ứng */
    HAL_GPIO_WritePin(TOUCH_CS_GPIO_Port, TOUCH_CS_Pin, GPIO_PIN_RESET);

    /* Vừa gửi 3 byte vừa nhận 3 byte */
    HAL_SPI_TransmitReceive(&hspi2, send_data, receive_data, XPT2046_FRAME_SIZE, XPT2046_SPI_TIMEOUT_MS);

    /* Kéo chân CS lên cao để kết thúc */
    HAL_GPIO_WritePin(TOUCH_CS_GPIO_Port, TOUCH_CS_Pin, GPIO_PIN_SET);

    /* Ghép byte thứ 2 và byte thứ 3 thành một số 16 bit */
    raw_value = receive_data[1];
    raw_value = raw_value << 8;                 /* Đẩy byte cao lên 8 bit trên */
    raw_value = raw_value | receive_data[2];    /* Ghép byte thấp vào 8 bit dưới */

    /* Kết quả 12 bit nằm lệch trái 3 bit nên dịch phải lại cho đúng */
    raw_value = raw_value >> 3;

    return raw_value;
}

/**
  * @brief  Kiểm tra số đo thô có nằm trong vùng màn hình hay không.
  * @param  raw_value: số đo thô.
  * @retval true nếu hợp lệ.
  */
static bool XPT2046_IsRawValid(uint16_t raw_value)
{
    /* Nhỏ hơn giới hạn dưới: nằm ngoài màn hình hoặc bị nhiễu */
    if (raw_value < XPT2046_RAW_MIN)
    {
        return false;
    }

    /* Lớn hơn giới hạn trên: nằm ngoài màn hình hoặc bị nhiễu */
    if (raw_value > XPT2046_RAW_MAX)
    {
        return false;
    }

    /* Nằm trong giới hạn */
    return true;
}

/**
  * @brief  Đổi khoảng cách thô ra toạ độ điểm ảnh.
  * @param  raw_distance: khoảng cách thô tính từ mép màn hình.
  * @param  screen_size: số điểm ảnh của chiều đang tính.
  * @retval Toạ độ từ 0 tới (screen_size - 1).
  */
static uint16_t XPT2046_RawToPixel(int32_t raw_distance, int32_t screen_size)
{
    int32_t pixel;                  /* Toạ độ điểm ảnh */

    /* Quy tắc tam suất: điểm ảnh = khoảng cách x kích thước / dải đo.
     * Nhân trước rồi mới chia để không mất phần lẻ. */
    pixel = raw_distance * screen_size;
    pixel = pixel / XPT2046_RAW_RANGE;  /* Chia cho dải đo */

    /* Chạm đúng mép cuối thì kéo về điểm ảnh cuối cùng */
    if (pixel >= screen_size)
    {
        pixel = screen_size - 1;    /* Điểm ảnh cuối cùng */
    }

    return (uint16_t)pixel;
}

void XPT2046_Init(void)
{
    /* Chưa giao tiếp thì để chân CS ở mức cao */
    HAL_GPIO_WritePin(TOUCH_CS_GPIO_Port, TOUCH_CS_Pin, GPIO_PIN_SET);
}

bool XPT2046_IsTouched(void)
{
    GPIO_PinState irq_level;        /* Mức điện áp trên chân IRQ */

    /* Đọc chân báo chạm của chip */
    irq_level = HAL_GPIO_ReadPin(TOUCH_IRQ_GPIO_Port, TOUCH_IRQ_Pin);

    /* Chip kéo chân này xuống thấp khi có ngón tay chạm */
    if (irq_level == GPIO_PIN_RESET)
    {
        return true;
    }

    /* Mức cao: không có ai chạm */
    return false;
}

bool XPT2046_GetTouch(uint16_t *screen_x, uint16_t *screen_y)
{
    uint32_t i;                     /* Biến đếm của vòng lặp */
    uint32_t sum_x;                 /* Tổng các số đo X */
    uint32_t sum_y;                 /* Tổng các số đo Y */
    uint16_t raw_x;                 /* Số đo thô trung bình của trục X */
    uint16_t raw_y;                 /* Số đo thô trung bình của trục Y */
    int32_t distance_x;             /* Khoảng cách tới mép trái */
    int32_t distance_y;             /* Khoảng cách tới mép trên */
    bool is_touched;                /* true = đang có ngón tay */
    bool is_valid;                  /* true = số đo hợp lệ */

    /* Không có ai chạm thì không cần đo */
    is_touched = XPT2046_IsTouched();
    if (is_touched == false)        /* Không chạm */
    {
        return false;
    }

    /* Xoá tổng trước khi cộng dồn */
    sum_x = 0U;
    sum_y = 0U;                     /* Tổng của trục Y */

    /* Đo nhiều lần và cộng dồn */
    for (i = 0U; i < XPT2046_SAMPLE_COUNT; i++)
    {
        sum_x = sum_x + XPT2046_ReadRaw(XPT2046_CMD_READ_X);    /* Cộng thêm số đo X */
        sum_y = sum_y + XPT2046_ReadRaw(XPT2046_CMD_READ_Y);    /* Cộng thêm số đo Y */
    }

    /* Nếu ngón tay đã nhấc lên trong lúc đo thì số đo không đáng tin */
    is_touched = XPT2046_IsTouched();
    if (is_touched == false)        /* Đã nhấc tay */
    {
        return false;
    }

    /* Tính trung bình */
    raw_x = (uint16_t)(sum_x / XPT2046_SAMPLE_COUNT);
    raw_y = (uint16_t)(sum_y / XPT2046_SAMPLE_COUNT);   /* Trung bình của Y */

    /* Bỏ qua nếu số đo X nằm ngoài màn hình */
    is_valid = XPT2046_IsRawValid(raw_x);
    if (is_valid == false)          /* Số đo X sai */
    {
        return false;
    }

    /* Bỏ qua nếu số đo Y nằm ngoài màn hình */
    is_valid = XPT2046_IsRawValid(raw_y);
    if (is_valid == false)          /* Số đo Y sai */
    {
        return false;
    }

    /* Nếu lắp màn hình ngược đầu thì đổi hai phép trừ dưới đây thành
     * XPT2046_RAW_MAX - raw_y và XPT2046_RAW_MAX - raw_x. */

    /* Màn hình nằm ngang nên số đo Y cho biết khoảng cách tới mép trái */
    distance_x = (int32_t)raw_y - XPT2046_RAW_MIN;

    /* Còn số đo X cho biết khoảng cách tới mép trên */
    distance_y = (int32_t)raw_x - XPT2046_RAW_MIN;

    /* Đổi ra điểm ảnh và trả kết quả */
    *screen_x = XPT2046_RawToPixel(distance_x, XPT2046_SCREEN_WIDTH);
    *screen_y = XPT2046_RawToPixel(distance_y, XPT2046_SCREEN_HEIGHT);

    return true;
}
