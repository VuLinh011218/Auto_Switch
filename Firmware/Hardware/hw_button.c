/**
  ******************************************************************************
  * @file    hw_button.c
  * @brief   Đọc 4 nút nhấn và chống dội phím.
  *
  *          Dội phím: khi nhấn, lá kim loại trong nút rung lên khiến tín hiệu
  *          nhảy 0-1-0-1 trong vài mili giây. Cách xử lý: chỉ tin tín hiệu khi
  *          nó đứng yên đủ 20 ms.
  ******************************************************************************
  */

#include "hw_button.h"
#include "main.h"
#include <stdbool.h>

/* Tín hiệu phải đứng yên ít nhất 20 ms mới được tin */
#define BUTTON_DEBOUNCE_TIME_MS     20U

/* Số nút nhấn trên mạch */
#define BUTTON_COUNT                4

/* Dữ liệu cần nhớ cho mỗi nút */
typedef struct
{
    GPIO_TypeDef *port;             /* Cổng GPIO nối với nút */
    uint16_t pin;                   /* Số chân nối với nút */
    Button_Event_t event;           /* Sự kiện báo ra khi nút được nhấn */
    GPIO_PinState last_reading;     /* Mức đọc được ở lần quét trước */
    GPIO_PinState stable_state;     /* Mức đã ổn định sau khi chống dội */
    uint32_t last_change_time;      /* Thời điểm tín hiệu thay đổi gần nhất */
} Button_t;

/* Danh sách 4 nút nhấn */
static Button_t s_buttons[BUTTON_COUNT];

/**
  * @brief  Điền dữ liệu ban đầu cho một nút.
  * @param  button: nút cần khởi tạo.
  * @param  port: cổng GPIO nối với nút.
  * @param  pin: số chân nối với nút.
  * @param  event: sự kiện báo ra khi nút được nhấn.
  * @retval None
  */
static void Button_Setup(Button_t *button, GPIO_TypeDef *port, uint16_t pin, Button_Event_t event)
{
    /* Ghi nhớ nút nằm ở chân nào */
    button->port = port;
    button->pin = pin;              /* Số chân */

    /* Ghi nhớ nút này báo sự kiện gì */
    button->event = event;

    /* Ban đầu coi như nút chưa được nhấn (mức 1) */
    button->last_reading = GPIO_PIN_SET;
    button->stable_state = GPIO_PIN_SET;    /* Trạng thái ổn định */

    /* Chưa có lần thay đổi nào */
    button->last_change_time = 0U;
}

/**
  * @brief  Kiểm tra một nút có vừa được nhấn hay không.
  * @param  button: nút cần kiểm tra.
  * @retval true nếu nút vừa được nhấn, false nếu không.
  */
static bool Button_IsJustPressed(Button_t *button)
{
    GPIO_PinState reading;          /* Mức vừa đọc được */
    uint32_t current_time;          /* Thời gian hiện tại (ms) */
    uint32_t stable_time;           /* Thời gian tín hiệu đứng yên (ms) */

    /* Lấy thời gian hiện tại (mili giây) */
    current_time = HAL_GetTick();

    /* Đọc mức điện áp trên chân nút */
    reading = HAL_GPIO_ReadPin(button->port, button->pin);

    /* Nếu tín hiệu vừa thay đổi thì bắt đầu tính giờ lại từ đầu */
    if (reading != button->last_reading)
    {
        button->last_reading = reading;             /* Nhớ mức mới */
        button->last_change_time = current_time;    /* Nhớ thời điểm thay đổi */
    }

    /* Tính xem tín hiệu đã đứng yên được bao lâu */
    stable_time = current_time - button->last_change_time;

    /* Chưa đứng yên đủ lâu: có thể đang dội phím nên bỏ qua */
    if (stable_time < BUTTON_DEBOUNCE_TIME_MS)
    {
        return false;
    }

    /* Tín hiệu ổn định nhưng không khác lần trước: không có gì mới */
    if (reading == button->stable_state)
    {
        return false;
    }

    /* Tới đây là nút đã thật sự đổi trạng thái, ghi nhớ trạng thái mới */
    button->stable_state = reading;

    /* Mức 0 nghĩa là nút vừa được nhấn xuống */
    if (reading == GPIO_PIN_RESET)
    {
        return true;
    }

    /* Mức 1 nghĩa là nút vừa được nhả ra, không cần báo */
    return false;
}

void Button_Init(void)
{
    /* Tên chân lấy từ main.h và khớp với chữ in trên mạch */

    /* Nút FAN */
    Button_Setup(&s_buttons[0], BTN_FAN_GPIO_Port, BTN_FAN_Pin, BUTTON_EVENT_FAN);

    /* Nút LIGHT 1 */
    Button_Setup(&s_buttons[1], BTN_LIGHT1_GPIO_Port, BTN_LIGHT1_Pin, BUTTON_EVENT_LIGHT1);

    /* Nút LIGHT 2 */
    Button_Setup(&s_buttons[2], BTN_LIGHT2_GPIO_Port, BTN_LIGHT2_Pin, BUTTON_EVENT_LIGHT2);

    /* Nút DEHUMIDIFER */
    Button_Setup(&s_buttons[3], BTN_DEHUM_GPIO_Port, BTN_DEHUM_Pin, BUTTON_EVENT_DEHUM);
}

Button_Event_t Button_Scan(void)
{
    int i;                          /* Biến đếm của vòng lặp */
    bool is_pressed;                /* true = nút vừa được nhấn */

    /* Kiểm tra lần lượt từng nút */
    for (i = 0; i < BUTTON_COUNT; i++)
    {
        /* Hỏi xem nút thứ i có vừa được nhấn không */
        is_pressed = Button_IsJustPressed(&s_buttons[i]);

        /* Có thì báo ngay. Các nút còn lại sẽ được kiểm tra ở vòng lặp sau,
         * nên hai nút nhấn cùng lúc vẫn được nhận đủ cả hai. */
        if (is_pressed == true)
        {
            return s_buttons[i].event;
        }
    }

    /* Không có nút nào vừa được nhấn */
    return BUTTON_EVENT_NONE;
}
