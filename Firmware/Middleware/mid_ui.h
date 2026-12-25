/**
  ******************************************************************************
  * @file    mid_ui.h
  * @brief   Giao diện trên màn hình TFT: vẽ số đo, vẽ nút và nhận biết nút chạm.
  ******************************************************************************
  */

#ifndef MID_UI_H
#define MID_UI_H

#include <stdint.h>
#include <stdbool.h>
#include "mid_sensors.h"
#include "hw_relay.h"

/* Các nút có thể chạm trên màn hình */
typedef enum
{
    TOUCH_TARGET_NONE = 0,      /* Không chạm trúng nút nào */
    TOUCH_TARGET_MODE = 1,      /* Nút đổi chế độ AUTO / MANUAL */
    TOUCH_TARGET_FAN = 2,       /* Nút quạt */
    TOUCH_TARGET_LIGHT1 = 3,    /* Nút đèn 1 */
    TOUCH_TARGET_LIGHT2 = 4,    /* Nút đèn 2 */
    TOUCH_TARGET_DEHUM = 5      /* Nút máy hút ẩm */
} Touch_Target_t;

/**
  * @brief  Vẽ khung giao diện ban đầu.
  * @note   Phải gọi sau ILI9341_Init().
  * @retval None
  */
void UI_Init(void);

/**
  * @brief  Tìm nút nằm tại một toạ độ.
  * @param  x: toạ độ ngang của điểm chạm.
  * @param  y: toạ độ dọc của điểm chạm.
  * @retval Tên nút, hoặc TOUCH_TARGET_NONE.
  */
Touch_Target_t UI_GetTouchTarget(uint16_t x, uint16_t y);

/**
  * @brief  Cập nhật màn hình theo số đo và trạng thái relay mới nhất.
  * @note   Chỉ vẽ lại những phần có thay đổi nên màn hình không bị nháy.
  * @param  sensors: số đo của các cảm biến.
  * @param  is_auto_mode: true = đang ở chế độ AUTO.
  * @retval None
  */
void UI_Update(const Sensor_Data_t *sensors, bool is_auto_mode);

#endif /* MID_UI_H */
