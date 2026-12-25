/**
  ******************************************************************************
  * @file    hw_ldr.h
  * @brief   Đọc cảm biến ánh sáng (quang trở LDR) bằng ADC1, chân PA6.
  *
  *          Giá trị đọc được từ 0 tới 4095. Trời càng TỐI thì số càng LỚN.
  ******************************************************************************
  */

#ifndef HW_LDR_H
#define HW_LDR_H

#include <stdint.h>
#include <stdbool.h>

/**
  * @brief  Hiệu chuẩn bộ ADC. Gọi một lần sau khi MX_ADC1_Init() chạy xong.
  * @retval None
  */
void LDR_Init(void);

/**
  * @brief  Đo ánh sáng một lần.
  * @param  value: nơi nhận kết quả, từ 0 tới 4095.
  * @retval true nếu đo thành công. Nếu trả về false thì biến giữ nguyên.
  */
bool LDR_Read(uint16_t *value);

#endif /* HW_LDR_H */
