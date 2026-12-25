/**
  ******************************************************************************
  * @file    hw_font5x7.h
  * @brief   Bộ chữ 5 x 7 điểm ảnh dùng cho màn hình.
  ******************************************************************************
  */

#ifndef HW_FONT5X7_H
#define HW_FONT5X7_H

#include <stdint.h>

/* Kích thước của một chữ */
#define FONT_CHAR_WIDTH         5       /* Bề ngang chữ */
#define FONT_CHAR_HEIGHT        7       /* Chiều cao chữ */
#define FONT_CELL_WIDTH         6       /* Bề ngang chữ + 1 cột trống ngăn cách */

/* Bộ chữ gồm các ký tự ASCII từ dấu cách tới dấu ~ */
#define FONT_FIRST_CHAR         ' '
#define FONT_LAST_CHAR          '~'
#define FONT_CHAR_COUNT         95

/**
  * Bảng hình dạng các chữ. Mỗi chữ gồm 5 byte, mỗi byte là một cột.
  * Trong mỗi cột: bit 0 là điểm trên cùng, bit 6 là điểm dưới cùng.
  */
extern const uint8_t g_font5x7[FONT_CHAR_COUNT][FONT_CHAR_WIDTH];

#endif /* HW_FONT5X7_H */
