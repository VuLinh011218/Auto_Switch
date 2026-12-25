/**
  ******************************************************************************
  * @file    mid_sensors.c
  * @brief   Đọc các cảm biến theo chu kỳ, lọc nhiễu và phát hiện cảm biến hỏng.
  ******************************************************************************
  */

#include "mid_sensors.h"
#include "hw_dht22.h"
#include "hw_ldr.h"
#include "hw_pir.h"
#include "main.h"

/* DHT22 cần nghỉ ít nhất 2 giây giữa hai lần đọc */
#define SENSORS_DHT_PERIOD_MS       2000U

/* LDR và PIR đọc mỗi 50 ms */
#define SENSORS_FAST_PERIOD_MS      50U

/* DHT22 thỉnh thoảng đọc hỏng một lần do nhiễu, đó là bình thường.
 * Hỏng 3 lần liên tiếp (khoảng 6 giây) mới coi là cảm biến bị lỗi. */
#define SENSORS_DHT_MAX_FAILS       3U

/* Cảm biến PIR chỉ báo một xung ngắn (khoảng 2 giây) rồi nghỉ một lúc, dù người
 * vẫn còn ở đó. Vì vậy sau xung cuối cùng, chương trình vẫn coi là còn người
 * thêm 5 giây nữa để kết quả không bị nhấp nháy. */
#define SENSORS_PIR_HOLD_MS         5000U

/* Hệ số lọc ánh sáng: lấy 3 phần giá trị cũ và 1 phần giá trị mới */
#define SENSORS_LDR_OLD_WEIGHT      3U
#define SENSORS_LDR_TOTAL_WEIGHT    4U

/* Số đo mới nhất */
static Sensor_Data_t s_data;

/* Thời điểm đọc DHT22 lần gần nhất */
static uint32_t s_last_dht_time;

/* Thời điểm đọc LDR và PIR lần gần nhất */
static uint32_t s_last_fast_time;

/* Thời điểm gần nhất cảm biến PIR còn báo có chuyển động */
static uint32_t s_last_motion_time;

/* Số lần đọc DHT22 bị hỏng liên tiếp */
static uint32_t s_dht_fail_count;

/**
  * @brief  Đọc nhiệt độ và độ ẩm, đồng thời đếm số lần đọc hỏng.
  * @retval None
  */
static void Sensors_ReadDht(void)
{
    bool is_ok;                     /* true = làm thành công */

    /* Đọc cảm biến. Nếu hỏng thì nhiệt độ và độ ẩm cũ được giữ nguyên. */
    is_ok = DHT22_Read(&s_data.temperature, &s_data.humidity);

    if (is_ok == true)              /* Đọc thành công */
    {
        /* Đọc tốt: xoá bộ đếm lỗi và báo số đo dùng được */
        s_dht_fail_count = 0U;
        s_data.dht_valid = true;    /* Số đo dùng được */
    }
    else
    {
        /* Đọc hỏng: đếm thêm một lần. Dừng đếm khi đã đủ để không bị tràn. */
        if (s_dht_fail_count < SENSORS_DHT_MAX_FAILS)
        {
            s_dht_fail_count = s_dht_fail_count + 1U;   /* Thêm một lần hỏng */
        }

        /* Hỏng quá nhiều lần liên tiếp: báo số đo không còn dùng được */
        if (s_dht_fail_count >= SENSORS_DHT_MAX_FAILS)
        {
            s_data.dht_valid = false;   /* Số đo không dùng được */
        }
    }
}

/**
  * @brief  Đọc ánh sáng rồi lọc cho số đo bớt nhảy.
  * @retval None
  */
static void Sensors_ReadLight(void)
{
    uint16_t new_value;             /* Số vừa đo được */
    uint32_t sum;                   /* Tổng cộng dồn */
    bool is_ok;                     /* true = làm thành công */

    /* Đo ánh sáng */
    is_ok = LDR_Read(&new_value);

    /* Đo hỏng thì giữ nguyên giá trị cũ */
    if (is_ok == false)
    {
        return;
    }

    /* Trung bình có trọng số: (3 x giá trị cũ + 1 x giá trị mới) / 4 */
    sum = (uint32_t)s_data.ldr_raw * SENSORS_LDR_OLD_WEIGHT;
    sum = sum + new_value;                                          /* Cộng 1 phần giá trị mới */
    s_data.ldr_raw = (uint16_t)(sum / SENSORS_LDR_TOTAL_WEIGHT);    /* Chia cho 4 phần */
}

/**
  * @brief  Đọc cảm biến chuyển động và giữ kết quả thêm 5 giây.
  * @retval None
  */
static void Sensors_ReadMotion(void)
{
    uint32_t current_time;          /* Thời gian hiện tại (ms) */
    uint32_t quiet_time;            /* Thời gian đã không có chuyển động (ms) */
    bool is_motion;                 /* true = cảm biến đang báo có chuyển động */

    /* Lấy thời gian hiện tại */
    current_time = HAL_GetTick();

    /* Đọc cảm biến */
    is_motion = PIR_IsMotionDetected();

    /* Có chuyển động thì báo ngay và ghi lại thời điểm này */
    if (is_motion == true)
    {
        s_data.pir_motion = true;           /* Đang có người */
        s_last_motion_time = current_time;  /* Bắt đầu tính lại 5 giây */
        return;
    }

    /* Tính xem đã bao lâu không có chuyển động */
    quiet_time = current_time - s_last_motion_time;

    /* Yên lặng đủ 5 giây mới kết luận là không còn ai */
    if (quiet_time >= SENSORS_PIR_HOLD_MS)
    {
        s_data.pir_motion = false;          /* Không còn ai */
    }
}

void Sensors_Init(void)
{
    uint32_t current_time;          /* Thời gian hiện tại (ms) */

    /* Lấy thời gian hiện tại */
    current_time = HAL_GetTick();

    /* Bắt đầu tính giờ từ bây giờ, nhờ vậy DHT22 có đủ 2 giây để ổn định */
    s_last_dht_time = current_time;
    s_last_fast_time = current_time;    /* Mốc của LDR và PIR */

    /* Chưa đọc được nhiệt độ và độ ẩm lần nào nên đánh dấu là chưa dùng được */
    s_data.temperature = 0.0f;
    s_data.humidity = 0.0f;         /* Độ ẩm */
    s_data.dht_valid = false;       /* Chưa có số đo */
    s_dht_fail_count = 0U;          /* Chưa hỏng lần nào */

    /* Chuẩn bị bộ ADC rồi đo ánh sáng lần đầu */
    s_data.ldr_raw = 0U;
    LDR_Init();                     /* Hiệu chuẩn ADC */
    LDR_Read(&s_data.ldr_raw);      /* Đo ánh sáng */

    /* Đọc cảm biến chuyển động lần đầu */
    s_data.pir_motion = false;
    s_last_motion_time = current_time;  /* Mốc của PIR */
    Sensors_ReadMotion();           /* Đọc PIR */
}

void Sensors_Update(Sensor_Data_t *output)
{
    uint32_t current_time;          /* Thời gian hiện tại (ms) */
    uint32_t elapsed_time;          /* Thời gian đã trôi qua (ms) */

    /* Lấy thời gian hiện tại */
    current_time = HAL_GetTick();

    /* Đủ 2 giây thì đọc DHT22 một lần */
    elapsed_time = current_time - s_last_dht_time;
    if (elapsed_time >= SENSORS_DHT_PERIOD_MS)  /* Đã đủ 2 giây */
    {
        s_last_dht_time = current_time; /* Ghi lại thời điểm đọc */
        Sensors_ReadDht();              /* Đọc DHT22 */
    }

    /* Đủ 50 ms thì đọc PIR và LDR một lần */
    elapsed_time = current_time - s_last_fast_time;
    if (elapsed_time >= SENSORS_FAST_PERIOD_MS) /* Đã đủ 50 ms */
    {
        s_last_fast_time = current_time;            /* Ghi lại thời điểm đọc */
        Sensors_ReadMotion();           /* Đọc PIR */
        Sensors_ReadLight();                        /* Đọc LDR */
    }

    /* Chép toàn bộ số đo mới nhất ra ngoài */
    *output = s_data;
}
