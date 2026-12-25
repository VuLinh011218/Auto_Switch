/**
  ******************************************************************************
  * @file    hw_button.h
  * @brief   Đọc 4 nút nhấn trên mạch, có chống dội phím.
  *
  *          Mỗi nút có điện trở kéo lên 3,3 V:
  *              không nhấn --> chân = 1
  *              đang nhấn  --> chân = 0
  ******************************************************************************
  */

#ifndef HW_BUTTON_H
#define HW_BUTTON_H

/* Kết quả quét nút */
typedef enum
{
    BUTTON_EVENT_NONE = 0,      /* Không có nút nào vừa được nhấn */
    BUTTON_EVENT_FAN = 1,       /* Vừa nhấn nút FAN */
    BUTTON_EVENT_LIGHT1 = 2,    /* Vừa nhấn nút LIGHT 1 */
    BUTTON_EVENT_LIGHT2 = 3,    /* Vừa nhấn nút LIGHT 2 */
    BUTTON_EVENT_DEHUM = 4      /* Vừa nhấn nút DEHUMIDIFER */
} Button_Event_t;

/**
  * @brief  Khởi tạo dữ liệu cho 4 nút nhấn.
  * @retval None
  */
void Button_Init(void);

/**
  * @brief  Quét 4 nút nhấn. Phải gọi liên tục trong vòng lặp chính.
  * @note   Mỗi lần nhấn chỉ báo một lần, dù người dùng giữ nút bao lâu.
  * @retval Tên nút vừa được nhấn, hoặc BUTTON_EVENT_NONE.
  */
Button_Event_t Button_Scan(void);

#endif /* HW_BUTTON_H */
