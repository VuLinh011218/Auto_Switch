/**
  ******************************************************************************
  * @file    app_auto.h
  * @brief   Luật điều khiển tự động (chế độ AUTO).
  ******************************************************************************
  */

#ifndef APP_AUTO_H
#define APP_AUTO_H

#include "mid_sensors.h"

/**
  * @brief  Xoá bộ đếm 5 phút. Gọi mỗi khi hệ thống đổi chế độ.
  * @retval None
  */
void Auto_Reset(void);

/**
  * @brief  Chạy luật tự động một lần: quạt, máy hút ẩm và đèn.
  * @param  sensors: số đo mới nhất của các cảm biến.
  * @retval None
  */
void Auto_Run(const Sensor_Data_t *sensors);

#endif /* APP_AUTO_H */
