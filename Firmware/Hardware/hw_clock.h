/**
  ******************************************************************************
  * @file    hw_clock.h
  * @brief   Cấu hình xung nhịp cho vi điều khiển STM32F103C8T6.
  ******************************************************************************
  */

#ifndef HW_CLOCK_H
#define HW_CLOCK_H

/**
  * @brief  Khởi động xung nhịp hệ thống và xung nhịp của bộ ADC.
  * @note   Bình thường: thạch anh ngoài 8 MHz, hệ thống chạy 72 MHz.
  *         Dự phòng   : nếu thạch anh hỏng thì dùng dao động nội, chạy 64 MHz.
  * @retval None
  */
void HW_Clock_Init(void);

#endif /* HW_CLOCK_H */
