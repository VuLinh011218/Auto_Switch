/**
  ******************************************************************************
  * @file    hw_relay.c
  * @brief   Điều khiển 4 relay (kích mức THẤP).
  *
  *          Cách làm việc gồm 2 bước:
  *            1. Các hàm Set / Toggle / AllOff chỉ sửa mảng ghi nhớ trạng thái.
  *            2. Hàm Relay_Apply() xuất cả mảng ra chân vi điều khiển.
  ******************************************************************************
  */

#include "hw_relay.h"
#include "main.h"

/* Mảng ghi nhớ trạng thái của 4 relay */
static Relay_State_t s_relay_states[RELAY_COUNT];

/**
  * @brief  Xuất trạng thái ra một chân điều khiển relay.
  * @param  port: cổng GPIO của chân.
  * @param  pin: số chân.
  * @param  state: trạng thái cần xuất.
  * @retval None
  */
static void Relay_WritePin(GPIO_TypeDef *port, uint16_t pin, Relay_State_t state)
{
    if (state == RELAY_ON)          /* Yêu cầu bật */
    {
        /* Kích mức thấp: muốn bật relay thì đưa chân xuống 0 V */
        HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET);
    }
    else
    {
        /* Muốn tắt relay thì đưa chân lên 3,3 V */
        HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
    }
}

void Relay_Init(void)
{
    /* Ghi nhớ trạng thái tắt cho cả 4 relay */
    Relay_AllOff();

    /* Xuất ngay ra chân để tất cả tải đều tắt */
    Relay_Apply();
}

void Relay_Set(Relay_ID_t id, Relay_State_t state)
{
    /* Chỉ ghi khi số thứ tự hợp lệ, tránh ghi ra ngoài mảng */
    if (id < RELAY_COUNT)
    {
        s_relay_states[id] = state; /* Ghi nhớ trạng thái mới */
    }
}

void Relay_Toggle(Relay_ID_t id)
{
    Relay_State_t current_state;    /* Trạng thái hiện tại */

    /* Đọc trạng thái hiện tại */
    current_state = Relay_GetState(id);

    if (current_state == RELAY_ON)  /* Đang bật */
    {
        /* Đang bật thì chuyển thành tắt */
        Relay_Set(id, RELAY_OFF);
    }
    else
    {
        /* Đang tắt thì chuyển thành bật */
        Relay_Set(id, RELAY_ON);
    }
}

Relay_State_t Relay_GetState(Relay_ID_t id)
{
    /* Số thứ tự sai thì coi như relay đang tắt */
    if (id >= RELAY_COUNT)
    {
        return RELAY_OFF;
    }

    /* Trả về trạng thái đang ghi nhớ */
    return s_relay_states[id];
}

void Relay_AllOff(void)
{
    /* Tắt lần lượt từng relay */
    Relay_Set(RELAY_FAN, RELAY_OFF);
    Relay_Set(RELAY_LIGHT1, RELAY_OFF); /* Đèn 1 */
    Relay_Set(RELAY_LIGHT2, RELAY_OFF); /* Đèn 2 */
    Relay_Set(RELAY_DEHUM, RELAY_OFF);  /* Máy hút ẩm */
}

void Relay_Apply(void)
{
    /* Xuất trạng thái quạt ra chân PB4 */
    Relay_WritePin(RELAY_FAN_GPIO_Port, RELAY_FAN_Pin, s_relay_states[RELAY_FAN]);

    /* Xuất trạng thái đèn 1 ra chân PA15 */
    Relay_WritePin(RELAY_LIGHT1_GPIO_Port, RELAY_LIGHT1_Pin, s_relay_states[RELAY_LIGHT1]);

    /* Xuất trạng thái đèn 2 ra chân PB6 */
    Relay_WritePin(RELAY_LIGHT2_GPIO_Port, RELAY_LIGHT2_Pin, s_relay_states[RELAY_LIGHT2]);

    /* Xuất trạng thái máy hút ẩm ra chân PA12 */
    Relay_WritePin(RELAY_DEHUM_GPIO_Port, RELAY_DEHUM_Pin, s_relay_states[RELAY_DEHUM]);
}
