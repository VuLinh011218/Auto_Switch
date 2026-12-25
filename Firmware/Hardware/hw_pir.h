/**
  ******************************************************************************
  * @file    hw_pir.h
  * @brief   Đọc cảm biến chuyển động PIR loại AM312, chân PA9.
  *
  *          Khi thấy chuyển động, AM312 đưa chân ra lên mức cao khoảng 2 giây.
  ******************************************************************************
  */

#ifndef HW_PIR_H
#define HW_PIR_H

#include <stdbool.h>

/**
  * @brief  Kiểm tra có người đang chuyển động hay không.
  * @retval true nếu có chuyển động, false nếu không.
  */
bool PIR_IsMotionDetected(void);

#endif /* HW_PIR_H */
