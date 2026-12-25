/**
  ******************************************************************************
  * @file    mid_touch.c
  * @brief   Xử lý chạm màn hình: mỗi lần chạm chỉ tạo ra một sự kiện.
  *
  *          Cách làm: khi đã nhận một lần chạm thì "khoá" lại. Chỉ mở khoá khi
  *          người dùng đã nhấc tay lên đủ 50 ms.
  ******************************************************************************
  */

#include "mid_touch.h"
#include "hw_xpt2046.h"
#include "main.h"

/* Phải nhấc tay đủ 50 ms mới được tính là đã thả */
#define TOUCH_RELEASE_TIME_MS   50U

/* true = đã nhận lần chạm này rồi, chờ người dùng nhấc tay */
static bool s_is_locked;

/* Thời điểm gần nhất còn thấy ngón tay trên màn hình */
static uint32_t s_last_touch_time;

/**
  * @brief  Tìm xem ngón tay đang chạm vào nút nào.
  * @retval Nút đang được chạm, hoặc TOUCH_TARGET_NONE.
  */
static Touch_Target_t Touch_FindTarget(void)
{
    uint16_t x;                     /* Toạ độ ngang */
    uint16_t y;                     /* Toạ độ dọc */
    bool is_ok;                     /* true = làm thành công */
    Touch_Target_t target;          /* Nút đang được chạm */

    /* Đọc toạ độ điểm chạm */
    is_ok = XPT2046_GetTouch(&x, &y);

    /* Toạ độ không hợp lệ thì coi như không chạm nút nào */
    if (is_ok == false)
    {
        return TOUCH_TARGET_NONE;
    }

    /* Hỏi giao diện xem toạ độ này thuộc nút nào */
    target = UI_GetTouchTarget(x, y);

    return target;
}

void Touch_Init(void)
{
    /* Khởi tạo chip cảm ứng */
    XPT2046_Init();

    /* Ban đầu chưa có lần chạm nào */
    s_is_locked = false;
    s_last_touch_time = 0U;         /* Chưa có mốc thời gian */
}

Touch_Target_t Touch_GetEvent(void)
{
    uint32_t current_time;          /* Thời gian hiện tại (ms) */
    uint32_t release_time;          /* Thời gian đã nhấc tay (ms) */
    bool is_touched;                /* true = đang có ngón tay */
    Touch_Target_t target;          /* Nút đang được chạm */

    /* Lấy thời gian hiện tại */
    current_time = HAL_GetTick();

    /* Kiểm tra có ngón tay trên màn hình không */
    is_touched = XPT2046_IsTouched();

    /* ----- Trường hợp 1: không có ngón tay ----- */
    if (is_touched == false)
    {
        /* Tính xem đã nhấc tay được bao lâu */
        release_time = current_time - s_last_touch_time;

        /* Nhấc tay đủ lâu thì mở khoá để nhận lần chạm tiếp theo */
        if (release_time >= TOUCH_RELEASE_TIME_MS)
        {
            s_is_locked = false;    /* Mở khoá */
        }

        return TOUCH_TARGET_NONE;
    }

    /* ----- Trường hợp 2: đang có ngón tay ----- */

    /* Ghi lại thời điểm còn thấy ngón tay */
    s_last_touch_time = current_time;

    /* Đã nhận lần chạm này rồi thì không báo lại nữa */
    if (s_is_locked == true)
    {
        return TOUCH_TARGET_NONE;
    }

    /* Tìm nút đang được chạm */
    target = Touch_FindTarget();

    /* Chạm trúng một nút thì khoá lại, chờ người dùng nhấc tay */
    if (target != TOUCH_TARGET_NONE)
    {
        s_is_locked = true;         /* Khoá lại */
    }

    return target;
}
