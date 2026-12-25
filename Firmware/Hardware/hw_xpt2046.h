/**
  ******************************************************************************
  * @file    hw_xpt2046.h
  * @brief   Đọc toạ độ chạm trên màn hình qua chip cảm ứng XPT2046 (SPI2).
  ******************************************************************************
  */

#ifndef HW_XPT2046_H
#define HW_XPT2046_H

#include <stdint.h>
#include <stdbool.h>

/**
  * @brief  Khởi tạo chip cảm ứng.
  * @retval None
  */
void XPT2046_Init(void);

/**
  * @brief  Kiểm tra có ngón tay đang chạm màn hình hay không.
  * @retval true nếu đang chạm.
  */
bool XPT2046_IsTouched(void);

/**
  * @brief  Đọc toạ độ điểm chạm theo điểm ảnh.
  * @param  screen_x: nơi nhận toạ độ ngang, từ 0 tới 319.
  * @param  screen_y: nơi nhận toạ độ dọc, từ 0 tới 239.
  * @retval true nếu toạ độ hợp lệ. Nếu trả về false thì hai biến giữ nguyên.
  */
bool XPT2046_GetTouch(uint16_t *screen_x, uint16_t *screen_y);

#endif /* HW_XPT2046_H */
