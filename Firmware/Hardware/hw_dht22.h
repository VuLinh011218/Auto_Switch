/**
  ******************************************************************************
  * @file    hw_dht22.h
  * @brief   Đọc cảm biến nhiệt độ và độ ẩm DHT22 (AM2302), chân PB8.
  ******************************************************************************
  */

#ifndef HW_DHT22_H
#define HW_DHT22_H

#include <stdbool.h>

/**
  * @brief  Đọc một lần nhiệt độ và độ ẩm.
  * @note   Hàm này mất khoảng 25 ms và phải gọi cách nhau ít nhất 2 giây.
  * @param  temperature: nơi nhận nhiệt độ, đơn vị °C.
  * @param  humidity: nơi nhận độ ẩm, đơn vị %.
  * @retval true nếu đọc thành công. Nếu trả về false thì hai biến giữ nguyên.
  */
bool DHT22_Read(float *temperature, float *humidity);

#endif /* HW_DHT22_H */
