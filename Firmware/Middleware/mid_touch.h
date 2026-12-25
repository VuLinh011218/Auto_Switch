/**
  ******************************************************************************
  * @file    mid_touch.h
  * @brief   Cho biết người dùng vừa chạm vào nút nào trên màn hình.
  ******************************************************************************
  */

#ifndef MID_TOUCH_H
#define MID_TOUCH_H

#include "mid_ui.h"

/**
  * @brief  Khởi tạo phần cảm ứng.
  * @retval None
  */
void Touch_Init(void);

/**
  * @brief  Kiểm tra cảm ứng. Phải gọi liên tục trong vòng lặp chính.
  * @note   Mỗi lần chạm chỉ báo một lần, dù người dùng giữ tay bao lâu.
  * @retval Nút vừa được chạm, hoặc TOUCH_TARGET_NONE.
  */
Touch_Target_t Touch_GetEvent(void);

#endif /* MID_TOUCH_H */
