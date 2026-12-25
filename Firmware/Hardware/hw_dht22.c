/**
  ******************************************************************************
  * @file    hw_dht22.c
  * @brief   Đọc cảm biến DHT22 qua một dây dữ liệu.
  *
  *          Trình tự giao tiếp:
  *            1. Vi điều khiển kéo dây xuống THẤP 18 ms để gọi cảm biến.
  *            2. Cảm biến trả lời: THẤP 80 us rồi CAO 80 us.
  *            3. Cảm biến gửi 40 bit. Mỗi bit gồm THẤP 50 us rồi tới mức CAO:
  *                   mức CAO dài khoảng 28 us --> bit 0
  *                   mức CAO dài khoảng 70 us --> bit 1
  *
  *          Ý nghĩa 5 byte (40 bit) nhận được:
  *            byte 0, 1: độ ẩm x 10
  *            byte 2, 3: nhiệt độ x 10 (bit cao nhất của byte 2 là dấu âm)
  *            byte 4   : tổng kiểm tra
  ******************************************************************************
  */

#include "hw_dht22.h"
#include "hw_delay.h"
#include "main.h"

/* Thời gian kéo dây xuống thấp để gọi cảm biến */
#define DHT22_START_LOW_TIME_US     18000U

/* Thời gian chờ sau khi thả dây ra */
#define DHT22_START_RELEASE_TIME_US 30U

/* Chờ cảm biến trả lời lâu nhất là 100 us */
#define DHT22_RESPONSE_TIMEOUT_US   100U

/* Chờ mỗi xung dữ liệu lâu nhất là 120 us */
#define DHT22_BIT_TIMEOUT_US        120U

/* Mức CAO dài hơn 45 us là bit 1, ngắn hơn là bit 0 */
#define DHT22_BIT_THRESHOLD_US      45U

/* Mỗi lần đọc nhận được 5 byte */
#define DHT22_BYTE_COUNT            5

/* Mỗi byte có 8 bit */
#define DHT22_BITS_PER_BYTE         8

/* Bit cao nhất của byte nhiệt độ cho biết nhiệt độ âm */
#define DHT22_SIGN_BIT              0x80U

/* 7 bit còn lại là phần giá trị nhiệt độ */
#define DHT22_VALUE_MASK            0x7FU

/* Cảm biến gửi giá trị đã nhân 10, nhân với 0,1 để ra giá trị thật */
#define DHT22_SCALE                 0.1f

/**
  * @brief  Chờ dây dữ liệu rời khỏi một mức, đồng thời đo thời gian đã chờ.
  * @param  level: mức điện áp hiện tại của dây.
  * @param  timeout_us: thời gian chờ lâu nhất, đơn vị us.
  * @param  duration: nơi nhận thời gian đã chờ, đơn vị chu kỳ CPU.
  * @retval true nếu dây đã đổi mức, false nếu chờ quá lâu.
  */
static bool DHT22_WaitWhileLevel(GPIO_PinState level, uint32_t timeout_us, uint32_t *duration)
{
    uint32_t start_cycles;          /* Thời điểm bắt đầu */
    uint32_t timeout_cycles;        /* Thời gian chờ lâu nhất */
    uint32_t elapsed_cycles;        /* Số chu kỳ đã trôi qua */
    GPIO_PinState pin_level;        /* Mức điện áp trên chân */

    /* Đổi thời gian chờ lâu nhất ra số chu kỳ CPU */
    timeout_cycles = HW_Delay_UsToCycles(timeout_us);

    /* Ghi lại thời điểm bắt đầu đo */
    start_cycles = HW_Delay_GetCycles();

    /* Đọc mức hiện tại của dây */
    pin_level = HAL_GPIO_ReadPin(DHT22_GPIO_Port, DHT22_Pin);

    /* Còn ở mức cũ thì còn chờ */
    while (pin_level == level)
    {
        /* Tính thời gian đã chờ */
        elapsed_cycles = HW_Delay_GetCycles() - start_cycles;

        /* Chờ quá lâu: cảm biến bị hỏng hoặc tuột dây */
        if (elapsed_cycles > timeout_cycles)
        {
            return false;
        }

        /* Đọc lại mức của dây */
        pin_level = HAL_GPIO_ReadPin(DHT22_GPIO_Port, DHT22_Pin);
    }

    /* Dây đã đổi mức, ghi lại thời gian đã chờ */
    *duration = HW_Delay_GetCycles() - start_cycles;

    /* Báo thành công */
    return true;
}

/**
  * @brief  Gửi tín hiệu gọi cảm biến.
  * @retval None
  */
static void DHT22_SendStartSignal(void)
{
    /* Kéo dây xuống mức thấp */
    HAL_GPIO_WritePin(DHT22_GPIO_Port, DHT22_Pin, GPIO_PIN_RESET);

    /* Giữ mức thấp 18 ms để cảm biến thức dậy */
    HW_Delay_Us(DHT22_START_LOW_TIME_US);

    /* Thả dây ra. Chân kiểu open-drain nên điện trở sẽ kéo dây lên cao. */
    HAL_GPIO_WritePin(DHT22_GPIO_Port, DHT22_Pin, GPIO_PIN_SET);

    /* Chờ một chút cho cảm biến chuẩn bị trả lời */
    HW_Delay_Us(DHT22_START_RELEASE_TIME_US);
}

/**
  * @brief  Chờ cảm biến trả lời.
  * @retval true nếu cảm biến có trả lời, false nếu không.
  */
static bool DHT22_WaitForResponse(void)
{
    bool is_ok;                     /* true = làm thành công */
    uint32_t duration;              /* Thời gian đã chờ (chu kỳ) */

    /* Chờ cảm biến kéo dây xuống thấp */
    is_ok = DHT22_WaitWhileLevel(GPIO_PIN_SET, DHT22_RESPONSE_TIMEOUT_US, &duration);
    if (is_ok == false)             /* Dây không xuống thấp: cảm biến không trả lời */
    {
        return false;
    }

    /* Chờ hết xung thấp 80 us */
    is_ok = DHT22_WaitWhileLevel(GPIO_PIN_RESET, DHT22_RESPONSE_TIMEOUT_US, &duration);
    if (is_ok == false)             /* Xung thấp kéo dài bất thường */
    {
        return false;
    }

    /* Chờ hết xung cao 80 us. Sau đó cảm biến bắt đầu gửi dữ liệu. */
    is_ok = DHT22_WaitWhileLevel(GPIO_PIN_SET, DHT22_RESPONSE_TIMEOUT_US, &duration);

    /* Trả kết quả của lần chờ cuối */
    return is_ok;
}

/**
  * @brief  Nhận 1 byte (8 bit) từ cảm biến, bit cao tới trước.
  * @param  received_byte: nơi nhận byte.
  * @retval true nếu nhận đủ 8 bit, false nếu bị lỗi giữa chừng.
  */
static bool DHT22_ReadByte(uint8_t *received_byte)
{
    int bit_index;                  /* Số thứ tự của bit */
    bool is_ok;                     /* true = làm thành công */
    uint32_t duration;              /* Thời gian đã chờ (chu kỳ) */
    uint32_t threshold_cycles;      /* Mốc phân biệt bit 0 và bit 1 */
    uint8_t value;                  /* Byte đang ghép */

    /* Đổi mốc phân biệt bit 0 và bit 1 ra số chu kỳ CPU */
    threshold_cycles = HW_Delay_UsToCycles(DHT22_BIT_THRESHOLD_US);

    /* Bắt đầu với byte rỗng */
    value = 0U;

    /* Nhận lần lượt 8 bit */
    for (bit_index = 0; bit_index < DHT22_BITS_PER_BYTE; bit_index++)
    {
        /* Chờ hết xung thấp 50 us ở đầu mỗi bit */
        is_ok = DHT22_WaitWhileLevel(GPIO_PIN_RESET, DHT22_BIT_TIMEOUT_US, &duration);
        if (is_ok == false)         /* Hết giờ: mất tín hiệu */
        {
            return false;
        }

        /* Đo độ dài của xung cao */
        is_ok = DHT22_WaitWhileLevel(GPIO_PIN_SET, DHT22_BIT_TIMEOUT_US, &duration);
        if (is_ok == false)         /* Hết giờ: mất tín hiệu */
        {
            return false;
        }

        /* Dịch các bit đã nhận sang trái để chừa chỗ cho bit mới */
        value = value << 1;

        /* Xung cao dài nghĩa là bit 1. Nếu ngắn thì để nguyên bit 0. */
        if (duration > threshold_cycles)
        {
            value = value | 1U;     /* Đặt bit cuối cùng thành 1 */
        }
    }

    /* Trả byte đã nhận đủ */
    *received_byte = value;
    return true;
}

/**
  * @brief  Nhận đủ 5 byte từ cảm biến.
  * @param  data: mảng 5 phần tử để chứa dữ liệu.
  * @retval true nếu nhận đủ, false nếu bị lỗi giữa chừng.
  */
static bool DHT22_ReadAllBytes(uint8_t *data)
{
    int i;                          /* Biến đếm của vòng lặp */
    bool is_ok;                     /* true = làm thành công */

    /* Nhận lần lượt từng byte */
    for (i = 0; i < DHT22_BYTE_COUNT; i++)
    {
        is_ok = DHT22_ReadByte(&data[i]);   /* Nhận byte thứ i */

        /* Lỗi ở byte nào thì dừng ngay ở byte đó */
        if (is_ok == false)
        {
            return false;
        }
    }

    /* Đã nhận đủ 5 byte */
    return true;
}

/**
  * @brief  Kiểm tra dữ liệu nhận được có đúng hay không.
  * @param  data: 5 byte đã nhận.
  * @retval true nếu dữ liệu đúng.
  */
static bool DHT22_IsDataValid(const uint8_t *data)
{
    uint16_t sum;                   /* Tổng cộng dồn */
    uint8_t checksum;               /* Tổng kiểm tra tự tính */

    /* Cộng 4 byte đầu tiên */
    sum = data[0];
    sum = sum + data[1];            /* Cộng byte độ ẩm thấp */
    sum = sum + data[2];            /* Cộng byte nhiệt độ cao */
    sum = sum + data[3];            /* Cộng byte nhiệt độ thấp */

    /* Cả 4 byte đều bằng 0 nghĩa là dây bị chập, không phải số đo thật */
    if (sum == 0U)
    {
        return false;
    }

    /* Tổng kiểm tra chỉ lấy 8 bit thấp của phép cộng */
    checksum = (uint8_t)sum;

    /* Tổng tính được khác với byte thứ 5: dữ liệu bị nhiễu */
    if (checksum != data[4])
    {
        return false;
    }

    /* Dữ liệu đúng */
    return true;
}

/**
  * @brief  Tính độ ẩm từ 2 byte dữ liệu.
  * @param  high_byte: byte cao.
  * @param  low_byte: byte thấp.
  * @retval Độ ẩm, đơn vị %.
  */
static float DHT22_ConvertHumidity(uint8_t high_byte, uint8_t low_byte)
{
    uint16_t raw_value;             /* Số đo thô */
    float humidity;                 /* Độ ẩm */

    /* Ghép 2 byte thành một số 16 bit */
    raw_value = high_byte;
    raw_value = raw_value << 8;         /* Đẩy byte cao lên 8 bit trên */
    raw_value = raw_value | low_byte;   /* Ghép byte thấp vào 8 bit dưới */

    /* Đổi ra độ ẩm thật, ví dụ 652 thành 65,2 % */
    humidity = (float)raw_value * DHT22_SCALE;

    return humidity;
}

/**
  * @brief  Tính nhiệt độ từ 2 byte dữ liệu.
  * @param  high_byte: byte cao, có chứa bit dấu.
  * @param  low_byte: byte thấp.
  * @retval Nhiệt độ, đơn vị °C.
  */
static float DHT22_ConvertTemperature(uint8_t high_byte, uint8_t low_byte)
{
    uint16_t raw_value;             /* Số đo thô */
    uint8_t sign_bit;               /* Khác 0 = nhiệt độ âm */
    float temperature;              /* Nhiệt độ */

    /* Ghép 2 byte thành một số 16 bit, bỏ bit dấu ra ngoài */
    raw_value = high_byte & DHT22_VALUE_MASK;
    raw_value = raw_value << 8;         /* Đẩy byte cao lên 8 bit trên */
    raw_value = raw_value | low_byte;   /* Ghép byte thấp vào 8 bit dưới */

    /* Đổi ra nhiệt độ thật, ví dụ 294 thành 29,4 °C */
    temperature = (float)raw_value * DHT22_SCALE;

    /* Tách riêng bit dấu */
    sign_bit = high_byte & DHT22_SIGN_BIT;

    /* Bit dấu khác 0 nghĩa là nhiệt độ âm */
    if (sign_bit != 0U)
    {
        temperature = -temperature; /* Đổi thành số âm */
    }

    return temperature;
}

bool DHT22_Read(float *temperature, float *humidity)
{
    uint8_t data[DHT22_BYTE_COUNT] = {0};   /* 5 byte nhận từ cảm biến */
    bool is_ok;                             /* true = làm thành công */

    /* Bước 1: gọi cảm biến */
    DHT22_SendStartSignal();

    /* Bước 2: chờ cảm biến trả lời */
    is_ok = DHT22_WaitForResponse();
    if (is_ok == false)             /* Cảm biến không trả lời */
    {
        return false;
    }

    /* Bước 3: nhận 40 bit. Phải tắt ngắt vì chỉ cần bị ngắt vài micro giây
     * là đo sai độ dài xung. Đọc xong thì bật ngắt lại ngay. */
    __disable_irq();
    is_ok = DHT22_ReadAllBytes(data);   /* Nhận đủ 5 byte */
    __enable_irq();                     /* Bật ngắt trở lại */

    /* Không nhận đủ dữ liệu */
    if (is_ok == false)
    {
        return false;
    }

    /* Bước 4: kiểm tra dữ liệu có bị nhiễu không */
    is_ok = DHT22_IsDataValid(data);
    if (is_ok == false)             /* Dữ liệu sai */
    {
        return false;
    }

    /* Bước 5: đổi dữ liệu thô ra độ ẩm và nhiệt độ */
    *humidity = DHT22_ConvertHumidity(data[0], data[1]);
    *temperature = DHT22_ConvertTemperature(data[2], data[3]);

    /* Đọc thành công */
    return true;
}
