/**
  ******************************************************************************
  * @file    app_control.h
  * @brief   Chương trình chính của hệ thống điều khiển phòng.
  ******************************************************************************
  */

#ifndef APP_CONTROL_H
#define APP_CONTROL_H

#include "mid_sensors.h"

/* Hai chế độ hoạt động */
typedef enum
{
    MODE_MANUAL = 0,    /* Người dùng tự bật tắt bằng nút */
    MODE_AUTO = 1       /* Hệ thống tự bật tắt theo cảm biến */
} System_Mode_t;

/* Hai biến này để toàn cục cho dễ xem bằng Live Expressions khi gỡ lỗi */
extern Sensor_Data_t g_sensors;
extern System_Mode_t g_current_mode;

/**
  * @brief  Khởi tạo toàn bộ hệ thống. Gọi một lần sau các hàm MX_..._Init().
  * @retval None
  */
void App_Init(void);

/**
  * @brief  Một vòng xử lý của hệ thống. Gọi lặp đi lặp lại trong while(1).
  * @retval None
  */
void App_Loop(void);

#endif /* APP_CONTROL_H */
