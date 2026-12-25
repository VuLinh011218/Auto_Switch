/**
  ******************************************************************************
  * @file    hw_relay.h
  * @brief   Điều khiển 4 relay đóng ngắt tải 220V.
  *
  *          Mạch dùng opto PC817 kích mức THẤP:
  *              chân = 0 (0 V)   --> relay ĐÓNG (bật tải)
  *              chân = 1 (3,3 V) --> relay NGẮT (tắt tải)
  ******************************************************************************
  */

#ifndef HW_RELAY_H
#define HW_RELAY_H

/* Tên của 4 relay. Số thứ tự này cũng là vị trí trong mảng trạng thái. */
typedef enum
{
    RELAY_FAN = 0,      /* Relay K1: quạt */
    RELAY_LIGHT1 = 1,   /* Relay K3: đèn 1 */
    RELAY_LIGHT2 = 2,   /* Relay K2: đèn 2 */
    RELAY_DEHUM = 3,    /* Relay K4: máy hút ẩm */
    RELAY_COUNT = 4     /* Tổng số relay */
} Relay_ID_t;

/* Hai trạng thái của relay */
typedef enum
{
    RELAY_OFF = 0,      /* Tải đang tắt */
    RELAY_ON = 1        /* Tải đang bật */
} Relay_State_t;

/**
  * @brief  Khởi tạo: tắt cả 4 relay để an toàn khi vừa cấp điện.
  * @retval None
  */
void Relay_Init(void);

/**
  * @brief  Ghi nhớ trạng thái mong muốn cho một relay.
  * @note   Relay chỉ thật sự nhảy khi gọi Relay_Apply().
  * @param  id: relay cần đặt.
  * @param  state: RELAY_ON hoặc RELAY_OFF.
  * @retval None
  */
void Relay_Set(Relay_ID_t id, Relay_State_t state);

/**
  * @brief  Đảo trạng thái một relay: đang bật thành tắt, đang tắt thành bật.
  * @note   Relay chỉ thật sự nhảy khi gọi Relay_Apply().
  * @param  id: relay cần đảo.
  * @retval None
  */
void Relay_Toggle(Relay_ID_t id);

/**
  * @brief  Đọc trạng thái đang ghi nhớ của một relay.
  * @param  id: relay cần đọc.
  * @retval RELAY_ON hoặc RELAY_OFF.
  */
Relay_State_t Relay_GetState(Relay_ID_t id);

/**
  * @brief  Ghi nhớ trạng thái TẮT cho cả 4 relay.
  * @note   Relay chỉ thật sự nhảy khi gọi Relay_Apply().
  * @retval None
  */
void Relay_AllOff(void);

/**
  * @brief  Xuất trạng thái đang ghi nhớ ra 4 chân điều khiển relay.
  * @retval None
  */
void Relay_Apply(void);

#endif /* HW_RELAY_H */
