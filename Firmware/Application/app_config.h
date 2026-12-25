/**
  ******************************************************************************
  * @file    app_config.h
  * @brief   Các thông số người dùng có thể chỉnh cho phù hợp với căn phòng.
  *
  *          Muốn thay đổi cách hoạt động của chế độ AUTO thì chỉ sửa file này.
  ******************************************************************************
  */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ---------------- QUẠT ----------------
 * Dùng hai ngưỡng khác nhau để relay không nhảy liên tục khi nhiệt độ
 * dao động quanh một mức. */
#define FAN_ON_TEMPERATURE          30.0f   /* Nóng hơn 30,0 °C thì bật quạt */
#define FAN_OFF_TEMPERATURE         29.5f   /* Mát hơn 29,5 °C thì tắt quạt */

/* ---------------- MÁY HÚT ẨM ---------------- */
#define DEHUM_ON_HUMIDITY           60.0f   /* Ẩm hơn 60 % thì bật máy */
#define DEHUM_OFF_HUMIDITY          59.0f   /* Khô hơn 59 % thì tắt máy */

/* ---------------- ĐÈN ----------------
 * Số đo ánh sáng từ 0 tới 4095. Trời càng TỐI thì số càng LỚN. */
#define LIGHT1_ON_LDR_VALUE         2200U   /* Hơi tối: bật đèn 1 */
#define LIGHT2_ON_LDR_VALUE         3000U   /* Rất tối: bật thêm đèn 2 */

/* Không thấy ai trong 5 phút thì tắt đèn: 5 x 60 x 1000 = 300 000 ms */
#define LIGHT_OFF_DELAY_MS          300000U

#endif /* APP_CONFIG_H */
