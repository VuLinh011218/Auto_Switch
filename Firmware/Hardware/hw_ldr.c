/**
  ******************************************************************************
  * @file    hw_ldr.c
  * @brief   Đọc cảm biến ánh sáng LDR bằng bộ ADC1.
  ******************************************************************************
  */

#include "hw_ldr.h"
#include "main.h"
#include "adc.h"

/* Chờ ADC đo xong lâu nhất là 10 ms */
#define LDR_ADC_TIMEOUT_MS      10U

void LDR_Init(void)
{
    HAL_StatusTypeDef status;       /* Kết quả do hàm HAL trả về */

    /* Cho ADC tự hiệu chuẩn để kết quả đo chính xác hơn */
    status = HAL_ADCEx_Calibration_Start(&hadc1);

    /* Hiệu chuẩn thất bại nghĩa là phần cứng ADC có vấn đề */
    if (status != HAL_OK)
    {
        Error_Handler();            /* Dừng tại đây */
    }
}

bool LDR_Read(uint16_t *value)
{
    HAL_StatusTypeDef status;       /* Kết quả do hàm HAL trả về */
    bool is_ok;                     /* true = làm thành công */

    /* Ra lệnh cho ADC bắt đầu đo */
    HAL_ADC_Start(&hadc1);

    /* Chờ ADC đo xong */
    status = HAL_ADC_PollForConversion(&hadc1, LDR_ADC_TIMEOUT_MS);

    if (status == HAL_OK)           /* Đo thành công */
    {
        /* Đo xong: lấy kết quả ra */
        *value = (uint16_t)HAL_ADC_GetValue(&hadc1);
        is_ok = true;
    }
    else
    {
        /* Chờ quá lâu: báo lỗi */
        is_ok = false;
    }

    /* Dừng ADC */
    HAL_ADC_Stop(&hadc1);

    /* Trả kết quả đo có thành công hay không */
    return is_ok;
}
