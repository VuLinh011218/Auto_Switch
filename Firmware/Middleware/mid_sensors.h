/**
  ******************************************************************************
  * @file    mid_sensors.h
  * @brief   Gom số đo của tất cả cảm biến vào một chỗ cho tầng ứng dụng dùng.
  ******************************************************************************
  */

#ifndef MID_SENSORS_H
#define MID_SENSORS_H

#include <stdint.h>
#include <stdbool.h>

/* Số đo mới nhất của các cảm biến */
typedef struct
{
    float temperature;      /* Nhiệt độ, đơn vị °C */
    float humidity;         /* Độ ẩm, đơn vị % */
    bool dht_valid;         /* true = nhiệt độ và độ ẩm ở trên dùng được */
    uint16_t ldr_raw;       /* Ánh sáng, từ 0 (rất sáng) tới 4095 (rất tối) */
    bool pir_motion;        /* true = có chuyển động trong 5 giây gần nhất */
} Sensor_Data_t;

/**
  * @brief  Khởi tạo các cảm biến.
  * @retval None
  */
void Sensors_Init(void);

/**
  * @brief  Cập nhật số đo. Phải gọi liên tục trong vòng lặp chính.
  * @note   Hàm tự tính giờ: DHT22 đọc mỗi 2 giây, LDR và PIR đọc mỗi 50 ms.
  * @param  output: nơi nhận số đo mới nhất.
  * @retval None
  */
void Sensors_Update(Sensor_Data_t *output);

#endif /* MID_SENSORS_H */
