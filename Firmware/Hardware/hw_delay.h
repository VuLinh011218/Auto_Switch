/**
  ******************************************************************************
  * @file    hw_delay.h
  * @brief   Tạo trễ và đo thời gian ở mức micro giây (us).
  * @note    HAL_Delay() chỉ trễ được từng mili giây, quá chậm để đọc DHT22.
  *          Vì vậy dùng bộ đếm chu kỳ DWT có sẵn trong lõi Cortex-M3.
  ******************************************************************************
  */

#ifndef HW_DELAY_H
#define HW_DELAY_H

#include <stdint.h>

/**
  * @brief  Bật bộ đếm chu kỳ. Phải gọi một lần trước khi dùng các hàm bên dưới.
  * @retval None
  */
void HW_Delay_Init(void);

/**
  * @brief  Chờ một khoảng thời gian tính bằng micro giây.
  * @param  time_us: số micro giây cần chờ.
  * @retval None
  */
void HW_Delay_Us(uint32_t time_us);

/**
  * @brief  Đọc giá trị hiện tại của bộ đếm chu kỳ.
  * @retval Số chu kỳ CPU đã đếm được.
  */
uint32_t HW_Delay_GetCycles(void);

/**
  * @brief  Đổi micro giây ra số chu kỳ CPU.
  * @param  time_us: số micro giây.
  * @retval Số chu kỳ CPU tương ứng.
  */
uint32_t HW_Delay_UsToCycles(uint32_t time_us);

#endif /* HW_DELAY_H */
