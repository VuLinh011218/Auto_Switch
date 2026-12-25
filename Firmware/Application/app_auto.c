/**
  ******************************************************************************
  * @file    app_auto.c
  * @brief   Luật điều khiển tự động.
  *
  *          Quạt       : theo nhiệt độ.
  *          Máy hút ẩm : theo độ ẩm.
  *          Hai đèn    : bật khi có người và trời tối, tắt khi vắng người 5 phút.
  *
  *          Các ngưỡng nằm trong file app_config.h.
  ******************************************************************************
  */

#include "app_auto.h"
#include "app_config.h"
#include "hw_relay.h"
#include "main.h"

/* true = đang đếm 5 phút để tắt đèn */
static bool s_is_timer_running;

/* Thời điểm gần nhất còn thấy người */
static uint32_t s_last_motion_time;

/**
  * @brief  Điều khiển quạt theo nhiệt độ.
  * @param  temperature: nhiệt độ, đơn vị °C.
  * @retval None
  */
static void Auto_ControlFan(float temperature)
{
    /* Trời nóng thì bật quạt */
    if (temperature > FAN_ON_TEMPERATURE)
    {
        Relay_Set(RELAY_FAN, RELAY_ON); /* Bật quạt */
    }

    /* Trời mát thì tắt quạt */
    if (temperature < FAN_OFF_TEMPERATURE)
    {
        Relay_Set(RELAY_FAN, RELAY_OFF);    /* Tắt quạt */
    }

    /* Nằm giữa hai ngưỡng thì giữ nguyên trạng thái cũ */
}

/**
  * @brief  Điều khiển máy hút ẩm theo độ ẩm.
  * @param  humidity: độ ẩm, đơn vị %.
  * @retval None
  */
static void Auto_ControlDehumidifier(float humidity)
{
    /* Không khí ẩm thì bật máy */
    if (humidity > DEHUM_ON_HUMIDITY)
    {
        Relay_Set(RELAY_DEHUM, RELAY_ON);   /* Bật máy hút ẩm */
    }

    /* Không khí khô thì tắt máy */
    if (humidity < DEHUM_OFF_HUMIDITY)
    {
        Relay_Set(RELAY_DEHUM, RELAY_OFF);  /* Tắt máy hút ẩm */
    }

    /* Nằm giữa hai ngưỡng thì giữ nguyên trạng thái cũ */
}

/**
  * @brief  Bật đèn nếu trời tối. Chỉ gọi khi đang có người.
  * @note   Hàm này không bao giờ tắt đèn. Lý do: khi đèn sáng, ánh sáng của
  *         chính nó chiếu vào cảm biến. Nếu tắt đèn theo cảm biến thì đèn sẽ
  *         chớp tắt liên tục.
  * @param  ldr_value: số đo ánh sáng.
  * @retval None
  */
static void Auto_TurnOnLightsIfDark(uint16_t ldr_value)
{
    /* Hơi tối thì bật đèn 1 */
    if (ldr_value >= LIGHT1_ON_LDR_VALUE)
    {
        Relay_Set(RELAY_LIGHT1, RELAY_ON);  /* Bật đèn 1 */
    }

    /* Rất tối thì bật thêm đèn 2 */
    if (ldr_value >= LIGHT2_ON_LDR_VALUE)
    {
        Relay_Set(RELAY_LIGHT2, RELAY_ON);  /* Bật đèn 2 */
    }
}

/**
  * @brief  Tắt đèn nếu đã vắng người đủ 5 phút.
  * @retval None
  */
static void Auto_TurnOffLightsIfEmpty(void)
{
    uint32_t empty_time;            /* Thời gian đã vắng người (ms) */

    /* Chưa từng thấy ai thì không có gì để đếm */
    if (s_is_timer_running == false)
    {
        return;
    }

    /* Tính thời gian đã vắng người */
    empty_time = HAL_GetTick() - s_last_motion_time;

    /* Đủ 5 phút thì tắt cả hai đèn và ngừng đếm */
    if (empty_time >= LIGHT_OFF_DELAY_MS)
    {
        Relay_Set(RELAY_LIGHT1, RELAY_OFF); /* Tắt đèn 1 */
        Relay_Set(RELAY_LIGHT2, RELAY_OFF); /* Tắt đèn 2 */
        s_is_timer_running = false;         /* Ngừng đếm giờ */
    }
}

/**
  * @brief  Điều khiển hai đèn theo chuyển động và ánh sáng.
  * @param  is_motion: true = đang có người.
  * @param  ldr_value: số đo ánh sáng.
  * @retval None
  */
static void Auto_ControlLights(bool is_motion, uint16_t ldr_value)
{
    if (is_motion == true)          /* Có người trong phòng */
    {
        /* Có người: bắt đầu đếm lại 5 phút từ đầu */
        s_last_motion_time = HAL_GetTick();
        s_is_timer_running = true;  /* Bắt đầu đếm giờ */

        /* Bật đèn nếu trời tối */
        Auto_TurnOnLightsIfDark(ldr_value);
    }
    else
    {
        /* Không có người: tắt đèn nếu đã vắng đủ lâu */
        Auto_TurnOffLightsIfEmpty();
    }
}

void Auto_Reset(void)
{
    /* Ngừng đếm và xoá mốc thời gian */
    s_is_timer_running = false;
    s_last_motion_time = 0U;        /* Xoá mốc thời gian */
}

void Auto_Run(const Sensor_Data_t *sensors)
{
    if (sensors->dht_valid == true) /* Số đo nhiệt độ, độ ẩm dùng được */
    {
        /* Cảm biến DHT22 tốt: điều khiển theo số đo */
        Auto_ControlFan(sensors->temperature);
        Auto_ControlDehumidifier(sensors->humidity);    /* Máy hút ẩm theo độ ẩm */
    }
    else
    {
        /* Cảm biến DHT22 hỏng: tắt quạt và máy hút ẩm cho an toàn, vì không
         * còn biết khi nào phải tắt chúng */
        Relay_Set(RELAY_FAN, RELAY_OFF);
        Relay_Set(RELAY_DEHUM, RELAY_OFF);  /* Tắt máy hút ẩm */
    }

    /* Hai đèn không dùng DHT22 nên luôn hoạt động bình thường */
    Auto_ControlLights(sensors->pir_motion, sensors->ldr_raw);
}
