/**
  ******************************************************************************
  * @file    hw_delay.c
  * @brief   Tạo trễ micro giây bằng bộ đếm chu kỳ DWT của lõi Cortex-M3.
  *
  *          CPU chạy 72 MHz nghĩa là mỗi micro giây có 72 chu kỳ. Bộ đếm DWT
  *          tự tăng thêm 1 sau mỗi chu kỳ, nên đếm đủ 72 là được 1 micro giây.
  ******************************************************************************
  */

#include "hw_delay.h"
#include "main.h"

/* Một giây có 1 000 000 micro giây */
#define MICROSECONDS_PER_SECOND     1000000U

void HW_Delay_Init(void)
{
    /* Cho phép khối đo đạc (trong đó có DWT) hoạt động */
    CoreDebug->DEMCR = CoreDebug->DEMCR | CoreDebug_DEMCR_TRCENA_Msk;

    /* Đưa bộ đếm về 0 */
    DWT->CYCCNT = 0U;

    /* Bắt đầu đếm chu kỳ */
    DWT->CTRL = DWT->CTRL | DWT_CTRL_CYCCNTENA_Msk;
}

uint32_t HW_Delay_GetCycles(void)
{
    /* Trả về giá trị đang có trong bộ đếm */
    return DWT->CYCCNT;
}

uint32_t HW_Delay_UsToCycles(uint32_t time_us)
{
    uint32_t cycles_per_us;         /* Số chu kỳ trong 1 us */
    uint32_t cycles;                /* Số chu kỳ cần tìm */

    /* Tính số chu kỳ trong 1 micro giây, ví dụ 72 000 000 / 1 000 000 = 72 */
    cycles_per_us = SystemCoreClock / MICROSECONDS_PER_SECOND;

    /* Nhân với số micro giây cần đổi */
    cycles = time_us * cycles_per_us;

    /* Trả kết quả */
    return cycles;
}

void HW_Delay_Us(uint32_t time_us)
{
    uint32_t start_cycles;          /* Thời điểm bắt đầu */
    uint32_t wait_cycles;           /* Số chu kỳ cần chờ */
    uint32_t elapsed_cycles;        /* Số chu kỳ đã trôi qua */

    /* Ghi lại thời điểm bắt đầu chờ */
    start_cycles = HW_Delay_GetCycles();

    /* Đổi thời gian cần chờ ra số chu kỳ */
    wait_cycles = HW_Delay_UsToCycles(time_us);

    /* Lúc đầu chưa có chu kỳ nào trôi qua */
    elapsed_cycles = 0U;

    /* Lặp cho tới khi trôi qua đủ số chu kỳ */
    while (elapsed_cycles < wait_cycles)
    {
        /* Thời gian đã trôi qua = hiện tại - lúc bắt đầu.
         * Phép trừ số không dấu vẫn đúng cả khi bộ đếm bị tràn về 0. */
        elapsed_cycles = HW_Delay_GetCycles() - start_cycles;
    }
}
