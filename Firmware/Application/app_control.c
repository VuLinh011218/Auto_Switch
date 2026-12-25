/**
  ******************************************************************************
  * @file    app_control.c
  * @brief   Chương trình chính: đọc nút và cảm biến, quyết định, xuất ra relay.
  *
  *          Mỗi vòng lặp gồm 4 bước:
  *            1. Đọc nút nhấn, cảm ứng và cảm biến.
  *            2. Quyết định relay nào bật, relay nào tắt.
  *            3. Xuất ra 4 relay.
  *            4. Cập nhật màn hình.
  *
  *          Thứ tự ưu tiên ở bước 2:
  *            nút nhấn trên mạch > nút MODE trên màn hình > luật MANUAL / AUTO
  ******************************************************************************
  */

#include "app_control.h"
#include "app_auto.h"
#include "hw_button.h"
#include "hw_delay.h"
#include "hw_ili9341.h"
#include "hw_relay.h"
#include "mid_touch.h"
#include "mid_ui.h"

/* Số đo mới nhất của các cảm biến */
Sensor_Data_t g_sensors;

/* Chế độ hiện tại. Khi vừa cấp điện luôn là MANUAL để không tự bật tải. */
System_Mode_t g_current_mode = MODE_MANUAL;

/**
  * @brief  Xử lý khi người dùng nhấn nút trên mạch.
  * @param  event: nút vừa được nhấn.
  * @retval None
  */
static void App_HandleButton(Button_Event_t event)
{
    /* Nhấn nút nghĩa là người dùng muốn tự điều khiển, nên rời chế độ AUTO */
    if (g_current_mode == MODE_AUTO)
    {
        g_current_mode = MODE_MANUAL;   /* Chuyển sang MANUAL */
        Auto_Reset();                   /* Xoá bộ đếm 5 phút */
    }

    /* Đảo trạng thái relay ứng với nút vừa nhấn */
    switch (event)
    {
        case BUTTON_EVENT_FAN:
            Relay_Toggle(RELAY_FAN);    /* Đảo relay quạt */
            break;

        case BUTTON_EVENT_LIGHT1:
            Relay_Toggle(RELAY_LIGHT1); /* Đảo relay đèn 1 */
            break;

        case BUTTON_EVENT_LIGHT2:
            Relay_Toggle(RELAY_LIGHT2); /* Đảo relay đèn 2 */
            break;

        case BUTTON_EVENT_DEHUM:
            Relay_Toggle(RELAY_DEHUM);  /* Đảo relay máy hút ẩm */
            break;

        default:
            /* Không có nút nào được nhấn: không làm gì */
            break;
    }
}

/**
  * @brief  Xử lý khi người dùng chạm nút MODE trên màn hình.
  * @retval None
  */
static void App_ChangeMode(void)
{
    /* Đảo chế độ */
    if (g_current_mode == MODE_AUTO)
    {
        g_current_mode = MODE_MANUAL;   /* Chuyển sang MANUAL */
    }
    else
    {
        g_current_mode = MODE_AUTO; /* Chuyển sang AUTO */
    }

    /* Xoá bộ đếm 5 phút của chế độ AUTO */
    Auto_Reset();

    /* Tắt hết tải để bắt đầu chế độ mới từ trạng thái an toàn */
    Relay_AllOff();
}

/**
  * @brief  Chế độ MANUAL: bật tắt tải theo nút chạm trên màn hình.
  * @param  target: nút vừa được chạm.
  * @retval None
  */
static void App_RunManual(Touch_Target_t target)
{
    /* Đảo trạng thái relay ứng với nút vừa chạm */
    switch (target)
    {
        case TOUCH_TARGET_FAN:
            Relay_Toggle(RELAY_FAN);    /* Đảo relay quạt */
            break;

        case TOUCH_TARGET_LIGHT1:
            Relay_Toggle(RELAY_LIGHT1); /* Đảo relay đèn 1 */
            break;

        case TOUCH_TARGET_LIGHT2:
            Relay_Toggle(RELAY_LIGHT2); /* Đảo relay đèn 2 */
            break;

        case TOUCH_TARGET_DEHUM:
            Relay_Toggle(RELAY_DEHUM);  /* Đảo relay máy hút ẩm */
            break;

        default:
            /* Không chạm nút tải nào: giữ nguyên trạng thái */
            break;
    }
}

void App_Init(void)
{
    /* Tắt cả 4 relay trước tiên để đảm bảo an toàn */
    Relay_Init();

    /* Bật bộ đếm micro giây, DHT22 cần dùng */
    HW_Delay_Init();

    /* Khởi tạo nút nhấn và cảm biến */
    Button_Init();
    Sensors_Init();                 /* Các cảm biến */

    /* Khởi tạo màn hình và cảm ứng */
    ILI9341_Init();
    Touch_Init();                   /* Chip cảm ứng */

    /* Vẽ khung giao diện */
    UI_Init();

    /* Chuẩn bị bộ đếm của chế độ AUTO */
    Auto_Reset();
}

void App_Loop(void)
{
    Button_Event_t button_event;    /* Nút vừa được nhấn */
    Touch_Target_t touch_target;    /* Nút vừa được chạm */
    bool is_auto_mode;              /* true = đang ở chế độ AUTO */

    /* ----- Bước 1: đọc nút nhấn, cảm ứng và cảm biến ----- */
    button_event = Button_Scan();
    touch_target = Touch_GetEvent();    /* Đọc cảm ứng */
    Sensors_Update(&g_sensors);         /* Đọc cảm biến */

    /* ----- Bước 2: quyết định relay nào bật, relay nào tắt ----- */
    if (button_event != BUTTON_EVENT_NONE)
    {
        /* Ưu tiên 1: có người nhấn nút trên mạch */
        App_HandleButton(button_event);
    }
    else if (touch_target == TOUCH_TARGET_MODE)
    {
        /* Ưu tiên 2: có người chạm nút MODE trên màn hình */
        App_ChangeMode();
    }
    else if (g_current_mode == MODE_MANUAL)
    {
        /* Chế độ MANUAL: làm theo nút chạm trên màn hình */
        App_RunManual(touch_target);
    }
    else
    {
        /* Chế độ AUTO: làm theo cảm biến */
        Auto_Run(&g_sensors);
    }

    /* ----- Bước 3: xuất trạng thái ra 4 relay ----- */
    Relay_Apply();

    /* ----- Bước 4: cập nhật màn hình ----- */
    if (g_current_mode == MODE_AUTO)
    {
        is_auto_mode = true;        /* Đang ở AUTO */
    }
    else
    {
        is_auto_mode = false;       /* Đang ở MANUAL */
    }
    UI_Update(&g_sensors, is_auto_mode);    /* Vẽ lại các phần có thay đổi */
}
