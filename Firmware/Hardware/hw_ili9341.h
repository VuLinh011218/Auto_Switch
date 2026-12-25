/**
  ******************************************************************************
  * @file    hw_ili9341.h
  * @brief   Điều khiển màn hình màu TFT 320 x 240 dùng chip ILI9341 (SPI1).
  *
  *          Màn hình đặt nằm NGANG: rộng 320, cao 240 điểm ảnh.
  *
  *          Gốc toạ độ (0, 0) nằm ở góc trên bên trái.
  *          Trục x hướng sang phải, trục y hướng xuống dưới.
  ******************************************************************************
  */

#ifndef HW_ILI9341_H
#define HW_ILI9341_H

#include <stdint.h>

/* Kích thước màn hình, đơn vị điểm ảnh */
#define ILI9341_WIDTH           320U
#define ILI9341_HEIGHT          240U

/* Cỡ chữ lớn nhất được hỗ trợ */
#define ILI9341_MAX_FONT_SIZE   4U

/* Mã màu RGB565: 5 bit đỏ, 6 bit xanh lá, 5 bit xanh dương */
#define COLOR_BLACK             0x0000U
#define COLOR_WHITE             0xFFFFU
#define COLOR_RED               0xF800U
#define COLOR_GREEN             0x07E0U
#define COLOR_YELLOW            0xFFE0U
#define COLOR_CYAN              0x07FFU
#define COLOR_DARKGRAY          0x31A6U
#define COLOR_LIGHTGRAY         0xD69AU

/**
  * @brief  Khởi động màn hình và xoá thành màu đen.
  * @retval None
  */
void ILI9341_Init(void);

/**
  * @brief  Tô kín một hình chữ nhật.
  * @param  x, y: toạ độ góc trên bên trái.
  * @param  width, height: chiều ngang và chiều cao.
  * @param  color: mã màu RGB565.
  * @retval None
  */
void ILI9341_FillRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);

/**
  * @brief  Tô kín cả màn hình bằng một màu.
  * @param  color: mã màu RGB565.
  * @retval None
  */
void ILI9341_Clear(uint16_t color);

/**
  * @brief  Vẽ một ký tự.
  * @param  x, y: toạ độ góc trên bên trái của ký tự.
  * @param  character: ký tự cần vẽ.
  * @param  text_color: màu chữ.
  * @param  back_color: màu nền.
  * @param  size: cỡ chữ. Cỡ 1 = 6 x 7 điểm ảnh, cỡ 2 = 12 x 14 điểm ảnh.
  * @retval None
  */
void ILI9341_DrawChar(uint16_t x, uint16_t y, char character,
                      uint16_t text_color, uint16_t back_color, uint8_t size);

/**
  * @brief  Vẽ một chuỗi ký tự trên một dòng.
  * @param  x, y: toạ độ góc trên bên trái của chuỗi.
  * @param  text: chuỗi cần vẽ.
  * @param  text_color: màu chữ.
  * @param  back_color: màu nền.
  * @param  size: cỡ chữ.
  * @retval None
  */
void ILI9341_DrawString(uint16_t x, uint16_t y, const char *text,
                        uint16_t text_color, uint16_t back_color, uint8_t size);

#endif /* HW_ILI9341_H */
