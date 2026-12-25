/**
  ******************************************************************************
  * @file    hw_clock.c
  * @brief   Cấu hình xung nhịp, có đường dự phòng khi thạch anh ngoài bị hỏng.
  *
  *          Sơ đồ khi thạch anh tốt:
  *              Thạch anh 8 MHz  --> PLL nhân 9  --> 72 MHz
  *          Sơ đồ khi thạch anh hỏng:
  *              Dao động nội 8 MHz --> chia 2 --> PLL nhân 16 --> 64 MHz
  *
  * @note    Hàm SystemClock_Config() do CubeMX sinh ra sẽ treo máy khi thạch anh
  *          hỏng. Vì vậy dự án gọi HW_Clock_Init() thay cho hàm đó.
  ******************************************************************************
  */

#include "hw_clock.h"
#include "main.h"

/**
  * @brief  Chạy PLL từ thạch anh ngoài 8 MHz (HSE).
  * @retval HAL_OK nếu thạch anh chạy tốt, giá trị khác nếu thạch anh hỏng.
  */
static HAL_StatusTypeDef Clock_StartExternalCrystal(void)
{
    /* Tạo biến cấu hình và xoá toàn bộ về 0 */
    RCC_OscInitTypeDef osc_config = {0};
    HAL_StatusTypeDef status;       /* Kết quả do hàm HAL trả về */

    /* Chọn nguồn dao động là thạch anh ngoài */
    osc_config.OscillatorType = RCC_OSCILLATORTYPE_HSE;

    /* Bật thạch anh ngoài */
    osc_config.HSEState = RCC_HSE_ON;

    /* Không chia tần số thạch anh: giữ nguyên 8 MHz */
    osc_config.HSEPredivValue = RCC_HSE_PREDIV_DIV1;

    /* Bật bộ nhân tần PLL */
    osc_config.PLL.PLLState = RCC_PLL_ON;

    /* Đầu vào của PLL là thạch anh ngoài */
    osc_config.PLL.PLLSource = RCC_PLLSOURCE_HSE;

    /* Nhân 9 lần: 8 MHz x 9 = 72 MHz */
    osc_config.PLL.PLLMUL = RCC_PLL_MUL9;

    /* Ghi cấu hình xuống vi điều khiển và nhận kết quả */
    status = HAL_RCC_OscConfig(&osc_config);

    /* Trả kết quả về cho hàm gọi */
    return status;
}

/**
  * @brief  Chạy PLL từ dao động nội 8 MHz (HSI). Chỉ dùng khi thạch anh hỏng.
  * @retval HAL_OK nếu thành công.
  */
static HAL_StatusTypeDef Clock_StartInternalOscillator(void)
{
    /* Tạo biến cấu hình và xoá toàn bộ về 0 */
    RCC_OscInitTypeDef osc_config = {0};
    HAL_StatusTypeDef status;       /* Kết quả do hàm HAL trả về */

    /* Chọn nguồn dao động là dao động nội */
    osc_config.OscillatorType = RCC_OSCILLATORTYPE_HSI;

    /* Bật dao động nội */
    osc_config.HSIState = RCC_HSI_ON;

    /* Dùng giá trị hiệu chỉnh của nhà sản xuất. Nếu quên dòng này thì giá trị
     * là 0 và dao động nội sẽ chạy sai tần số. */
    osc_config.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;

    /* Bật bộ nhân tần PLL */
    osc_config.PLL.PLLState = RCC_PLL_ON;

    /* Đầu vào của PLL là dao động nội chia 2, tức là 4 MHz */
    osc_config.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;

    /* Nhân 16 lần: 4 MHz x 16 = 64 MHz */
    osc_config.PLL.PLLMUL = RCC_PLL_MUL16;

    /* Ghi cấu hình xuống vi điều khiển và nhận kết quả */
    status = HAL_RCC_OscConfig(&osc_config);

    /* Trả kết quả về cho hàm gọi */
    return status;
}

/**
  * @brief  Chuyển hệ thống sang chạy bằng PLL và chia xung cho các bus.
  * @retval HAL_OK nếu thành công.
  */
static HAL_StatusTypeDef Clock_ConfigBuses(void)
{
    /* Tạo biến cấu hình và xoá toàn bộ về 0 */
    RCC_ClkInitTypeDef bus_config = {0};
    HAL_StatusTypeDef status;       /* Kết quả do hàm HAL trả về */

    /* Chọn cấu hình xung của hệ thống (SYSCLK) */
    bus_config.ClockType = RCC_CLOCKTYPE_SYSCLK;

    /* Chọn thêm xung của CPU (HCLK) */
    bus_config.ClockType = bus_config.ClockType | RCC_CLOCKTYPE_HCLK;

    /* Chọn thêm xung của bus APB1 (PCLK1) */
    bus_config.ClockType = bus_config.ClockType | RCC_CLOCKTYPE_PCLK1;

    /* Chọn thêm xung của bus APB2 (PCLK2) */
    bus_config.ClockType = bus_config.ClockType | RCC_CLOCKTYPE_PCLK2;

    /* Hệ thống lấy xung từ PLL */
    bus_config.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;

    /* CPU chạy đủ tốc độ, không chia */
    bus_config.AHBCLKDivider = RCC_SYSCLK_DIV1;

    /* Bus APB1 chỉ chịu được tối đa 36 MHz nên phải chia 2 */
    bus_config.APB1CLKDivider = RCC_HCLK_DIV2;

    /* Bus APB2 chịu được 72 MHz nên không cần chia */
    bus_config.APB2CLKDivider = RCC_HCLK_DIV1;

    /* CPU chạy nhanh hơn 48 MHz thì phải chờ bộ nhớ Flash 2 chu kỳ */
    status = HAL_RCC_ClockConfig(&bus_config, FLASH_LATENCY_2);

    /* Trả kết quả về cho hàm gọi */
    return status;
}

/**
  * @brief  Chia xung cho bộ ADC.
  * @note   Theo datasheet, ADC của STM32F103 chỉ chạy đúng khi xung <= 14 MHz.
  *         72 MHz chia 6 = 12 MHz (hoặc 64 MHz chia 6 = 10,7 MHz) nên đều đạt.
  * @retval HAL_OK nếu thành công.
  */
static HAL_StatusTypeDef Clock_ConfigAdc(void)
{
    /* Tạo biến cấu hình và xoá toàn bộ về 0 */
    RCC_PeriphCLKInitTypeDef adc_clock_config = {0};
    HAL_StatusTypeDef status;       /* Kết quả do hàm HAL trả về */

    /* Chọn cấu hình xung cho ADC */
    adc_clock_config.PeriphClockSelection = RCC_PERIPHCLK_ADC;

    /* Lấy xung của bus APB2 chia 6 */
    adc_clock_config.AdcClockSelection = RCC_ADCPCLK2_DIV6;

    /* Ghi cấu hình xuống vi điều khiển và nhận kết quả */
    status = HAL_RCCEx_PeriphCLKConfig(&adc_clock_config);

    /* Trả kết quả về cho hàm gọi */
    return status;
}

void HW_Clock_Init(void)
{
    HAL_StatusTypeDef status;       /* Kết quả do hàm HAL trả về */

    /* Bước 1: thử chạy bằng thạch anh ngoài */
    status = Clock_StartExternalCrystal();

    /* Bước 2: nếu thạch anh hỏng thì chuyển sang dao động nội */
    if (status != HAL_OK)
    {
        status = Clock_StartInternalOscillator();   /* Chạy bằng dao động nội */
    }

    /* Nếu cả hai nguồn dao động đều hỏng thì dừng chương trình */
    if (status != HAL_OK)
    {
        Error_Handler();            /* Dừng tại đây */
    }

    /* Bước 3: đưa xung từ PLL tới CPU và các bus */
    status = Clock_ConfigBuses();

    /* Nếu có lỗi thì dừng chương trình */
    if (status != HAL_OK)
    {
        Error_Handler();            /* Dừng tại đây */
    }

    /* Bước 4: đặt xung cho bộ ADC */
    status = Clock_ConfigAdc();

    /* Nếu có lỗi thì dừng chương trình */
    if (status != HAL_OK)
    {
        Error_Handler();            /* Dừng tại đây */
    }
}
