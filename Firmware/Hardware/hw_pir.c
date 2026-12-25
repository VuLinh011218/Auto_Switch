/**
  ******************************************************************************
  * @file    hw_pir.c
  * @brief   Đọc cảm biến chuyển động PIR.
  ******************************************************************************
  */

#include "hw_pir.h"
#include "main.h"

bool PIR_IsMotionDetected(void)
{
    GPIO_PinState pin_level;        /* Mức điện áp trên chân */

    /* Đọc mức điện áp ở chân ra của cảm biến */
    pin_level = HAL_GPIO_ReadPin(PIR_GPIO_Port, PIR_Pin);

    /* Cảm biến đưa ra mức cao khi thấy chuyển động */
    if (pin_level == GPIO_PIN_SET)
    {
        return true;
    }

    /* Mức thấp: không có chuyển động */
    return false;
}
