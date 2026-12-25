/**
  ******************************************************************************
  * @file    mid_ui.c
  * @brief   Vẽ giao diện trên màn hình nằm ngang 320 x 240.
  *
  *          Bố cục màn hình:
  *              +---------------------------------------------+
  *              |  SMART ROOM              [ MODE: MANUAL ]   |  Tiêu đề và nút chế độ
  *              +----------------------+----------------------+
  *              |     TEMPERATURE      |       HUMIDITY       |
  *              |       29.4 C         |        65.2 %        |  Nhiệt độ và độ ẩm
  *              +----------------------+----------------------+
  *              |      LDR: 2216       |     PIR: NO ONE      |  Ánh sáng và chuyển động
  *              +----------------------+----------------------+
  *              |  LIGHT 1        OFF  |  LIGHT 2        OFF  |
  *              +----------------------+----------------------+  4 nút điều khiển tải
  *              |  FAN            OFF  |  DEHUM          OFF  |
  *              +----------------------+----------------------+
  *
  *          4 nút tải trên màn hình xếp giống hệt 4 nút nhấn trên mạch, nhờ vậy
  *          người dùng nhìn màn hình là biết phải nhấn nút nào.
  ******************************************************************************
  */

#include "mid_ui.h"
#include "hw_ili9341.h"
#include "hw_font5x7.h"
#include <stdio.h>
#include <string.h>

/* ==================== MÀU SẮC ==================== */

/* Màu nền xanh đen của tiêu đề và các ô số đo */
#define COLOR_CARD_BG           0x18C3U

/* ==================== CỠ CHỮ ==================== */

#define FONT_SMALL              1U      /* Chữ nhỏ: cao 7 điểm ảnh */
#define FONT_MEDIUM             2U      /* Chữ vừa: cao 14 điểm ảnh */
#define FONT_LARGE              3U      /* Chữ lớn: cao 21 điểm ảnh */

/* ==================== VỊ TRÍ CÁC PHẦN ==================== */

/* Một vùng hình chữ nhật trên màn hình */
typedef struct
{
    uint16_t x;             /* Mép trái */
    uint16_t y;             /* Mép trên */
    uint16_t width;         /* Bề ngang */
    uint16_t height;        /* Chiều cao */
} UI_Area_t;

/* Thanh tiêu đề và đường kẻ ngay bên dưới */
static const UI_Area_t s_area_header = {0U, 0U, 320U, 38U};
static const UI_Area_t s_area_line   = {0U, 38U, 320U, 2U};

/* Nút đổi chế độ, nằm ở góc trên bên phải */
static const UI_Area_t s_area_mode   = {160U, 4U, 154U, 30U};

/* Hàng 1: ô nhiệt độ và ô độ ẩm */
static const UI_Area_t s_area_temp   = {6U, 46U, 151U, 54U};
static const UI_Area_t s_area_humid  = {163U, 46U, 151U, 54U};

/* Hàng 2: ô ánh sáng và ô chuyển động */
static const UI_Area_t s_area_ldr    = {6U, 106U, 151U, 26U};
static const UI_Area_t s_area_pir    = {163U, 106U, 151U, 26U};

/* Hàng 3 và hàng 4: 4 nút tải, xếp giống 4 nút nhấn trên mạch */
static const UI_Area_t s_area_light1 = {6U, 138U, 151U, 45U};
static const UI_Area_t s_area_light2 = {163U, 138U, 151U, 45U};
static const UI_Area_t s_area_fan    = {6U, 189U, 151U, 45U};
static const UI_Area_t s_area_dehum  = {163U, 189U, 151U, 45U};

/* Vị trí của chữ trong từng phần */
#define HEADER_TEXT_X           10U     /* Tên hệ thống */
#define HEADER_TEXT_Y           12U
#define CLIMATE_TITLE_Y         53U     /* Dòng chữ TEMPERATURE và HUMIDITY */
#define CLIMATE_VALUE_Y         69U     /* Số nhiệt độ và số độ ẩm */
#define TEMP_VALUE_X            27U
#define HUMID_VALUE_X           184U
#define LDR_TEXT_X              27U     /* Số đo ánh sáng */
#define LDR_TEXT_Y              112U
#define BUTTON_TEXT_MARGIN      10U     /* Khoảng cách từ chữ tới mép nút tải */

/* ==================== HẰNG SỐ KHÁC ==================== */

/* Độ dài bộ nhớ chứa một dòng chữ */
#define TEXT_BUFFER_SIZE        20U

/* Chỉ vẽ lại số đo ánh sáng khi thay đổi từ 5 đơn vị trở lên */
#define LDR_REDRAW_STEP         5U

/* ==================== NỘI DUNG ĐANG HIỂN THỊ ==================== */

/* Ghi nhớ những gì đang có trên màn hình để biết phần nào cần vẽ lại */
static bool s_need_draw_all;                        /* true = phải vẽ lại tất cả */
static bool s_shown_auto_mode;                      /* Chế độ đang hiển thị */
static bool s_shown_dht_valid;                      /* Có đang hiện số nhiệt độ, độ ẩm không */
static int32_t s_shown_temperature;                 /* Nhiệt độ x 10 đang hiển thị */
static int32_t s_shown_humidity;                    /* Độ ẩm x 10 đang hiển thị */
static uint16_t s_shown_ldr;                        /* Ánh sáng đang hiển thị */
static bool s_shown_motion;                         /* Chuyển động đang hiển thị */
static Relay_State_t s_shown_relays[RELAY_COUNT];   /* Trạng thái 4 nút tải đang hiển thị */

/* ==================== CÁC HÀM VẼ CƠ BẢN ==================== */

/**
  * @brief  Tô kín một vùng bằng một màu.
  * @param  area: vùng cần tô.
  * @param  color: màu cần tô.
  * @retval None
  */
static void UI_FillArea(const UI_Area_t *area, uint16_t color)
{
    /* Lấy vị trí và kích thước của vùng rồi tô màu */
    ILI9341_FillRect(area->x, area->y, area->width, area->height, color);
}

/**
  * @brief  Tính bề ngang của một dòng chữ.
  * @param  text: dòng chữ.
  * @param  size: cỡ chữ.
  * @retval Bề ngang, đơn vị điểm ảnh.
  */
static uint16_t UI_GetTextWidth(const char *text, uint8_t size)
{
    uint16_t text_width;            /* Bề ngang dòng chữ */

    /* Đếm số ký tự của dòng chữ */
    text_width = (uint16_t)strlen(text);

    /* Nhân với bề ngang của một ký tự */
    text_width = text_width * FONT_CELL_WIDTH;

    /* Nhân với cỡ chữ */
    text_width = text_width * size;

    return text_width;
}

/**
  * @brief  Tính vị trí ngang để dòng chữ nằm giữa một vùng.
  * @param  area: vùng chứa chữ.
  * @param  text: dòng chữ.
  * @param  size: cỡ chữ.
  * @retval Vị trí ngang của ký tự đầu tiên.
  */
static uint16_t UI_GetCenterX(const UI_Area_t *area, const char *text, uint8_t size)
{
    uint16_t text_x;                /* Vị trí ngang của chữ */

    /* Tính khoảng trống còn thừa theo chiều ngang */
    text_x = area->width - UI_GetTextWidth(text, size);

    /* Chia đôi khoảng trống cho hai bên */
    text_x = text_x / 2U;

    /* Cộng thêm vị trí của vùng */
    text_x = text_x + area->x;

    return text_x;
}

/**
  * @brief  Tính vị trí dọc để dòng chữ nằm giữa một vùng.
  * @param  area: vùng chứa chữ.
  * @param  size: cỡ chữ.
  * @retval Vị trí dọc của dòng chữ.
  */
static uint16_t UI_GetCenterY(const UI_Area_t *area, uint8_t size)
{
    uint16_t text_height;           /* Chiều cao dòng chữ */
    uint16_t text_y;                /* Vị trí dọc của chữ */

    /* Chiều cao dòng chữ = chiều cao một ký tự x cỡ chữ */
    text_height = FONT_CHAR_HEIGHT * size;

    /* Tính khoảng trống còn thừa theo chiều dọc */
    text_y = area->height - text_height;

    /* Chia đôi khoảng trống cho hai phía */
    text_y = text_y / 2U;

    /* Cộng thêm vị trí của vùng */
    text_y = text_y + area->y;

    return text_y;
}

/**
  * @brief  Tô nền một vùng rồi viết chữ cỡ vừa ở chính giữa.
  * @param  area: vùng cần vẽ.
  * @param  text: dòng chữ.
  * @param  text_color: màu chữ.
  * @param  back_color: màu nền.
  * @retval None
  */
static void UI_DrawLabel(const UI_Area_t *area, const char *text, uint16_t text_color, uint16_t back_color)
{
    uint16_t text_x;                /* Vị trí ngang của chữ */
    uint16_t text_y;                /* Vị trí dọc của chữ */

    /* Tô nền */
    UI_FillArea(area, back_color);

    /* Tìm vị trí để chữ nằm chính giữa theo chiều ngang */
    text_x = UI_GetCenterX(area, text, FONT_MEDIUM);

    /* Tìm vị trí để chữ nằm chính giữa theo chiều dọc */
    text_y = UI_GetCenterY(area, FONT_MEDIUM);

    /* Viết chữ */
    ILI9341_DrawString(text_x, text_y, text, text_color, back_color, FONT_MEDIUM);
}

/**
  * @brief  Vẽ một nút tải: tên nằm bên trái, trạng thái nằm bên phải.
  * @param  area: vùng của nút.
  * @param  name: tên tải, ví dụ "FAN".
  * @param  state: trạng thái của relay.
  * @retval None
  */
static void UI_DrawLoadButton(const UI_Area_t *area, const char *name, Relay_State_t state)
{
    const char *state_text;         /* Chữ ON hoặc OFF */
    uint16_t text_color;            /* Màu chữ */
    uint16_t back_color;            /* Màu nền */
    uint16_t name_x;                /* Vị trí ngang của tên tải */
    uint16_t state_x;               /* Vị trí ngang của chữ ON, OFF */
    uint16_t text_y;                /* Vị trí dọc của cả hai chữ */

    if (state == RELAY_ON)          /* Relay đang bật */
    {
        /* Đang bật: chữ đen trên nền xanh lá */
        state_text = "ON";
        text_color = COLOR_BLACK;   /* Chữ đen */
        back_color = COLOR_GREEN;   /* Nền xanh lá */
    }
    else
    {
        /* Đang tắt: chữ trắng trên nền xám */
        state_text = "OFF";
        text_color = COLOR_WHITE;   /* Chữ trắng */
        back_color = COLOR_DARKGRAY;    /* Nền xám */
    }

    /* Tên tải nằm cách mép trái của nút 10 điểm ảnh */
    name_x = area->x + BUTTON_TEXT_MARGIN;

    /* Bắt đầu từ mép phải của nút */
    state_x = area->x + area->width;

    /* Lùi vào 10 điểm ảnh */
    state_x = state_x - BUTTON_TEXT_MARGIN;

    /* Lùi thêm đúng bằng bề ngang của chữ ON hoặc OFF */
    state_x = state_x - UI_GetTextWidth(state_text, FONT_MEDIUM);

    /* Cả hai chữ đều nằm giữa theo chiều dọc */
    text_y = UI_GetCenterY(area, FONT_MEDIUM);

    /* Tô nền cho nút */
    UI_FillArea(area, back_color);

    /* Viết tên tải */
    ILI9341_DrawString(name_x, text_y, name, text_color, back_color, FONT_MEDIUM);

    /* Viết trạng thái */
    ILI9341_DrawString(state_x, text_y, state_text, text_color, back_color, FONT_MEDIUM);
}

/**
  * @brief  Vẽ khung của ô nhiệt độ hoặc ô độ ẩm, chưa có số đo.
  * @param  area: vùng của ô.
  * @param  title: tên của ô.
  * @retval None
  */
static void UI_DrawClimateCard(const UI_Area_t *area, const char *title)
{
    uint16_t title_x;               /* Vị trí ngang của tên ô */

    /* Tô nền cho ô */
    UI_FillArea(area, COLOR_CARD_BG);

    /* Tìm vị trí để tên ô nằm chính giữa */
    title_x = UI_GetCenterX(area, title, FONT_SMALL);

    /* Viết tên ô */
    ILI9341_DrawString(title_x, CLIMATE_TITLE_Y, title, COLOR_LIGHTGRAY, COLOR_CARD_BG, FONT_SMALL);
}

/**
  * @brief  Đổi số thực ra số nguyên đã nhân 10, có làm tròn.
  * @note   Ví dụ 29,4 thành 294 và -0,5 thành -5.
  * @param  value: số thực cần đổi.
  * @retval Số nguyên đã nhân 10.
  */
static int32_t UI_ToTenths(float value)
{
    float scaled_value;             /* Giá trị đã nhân 10 */

    /* Nhân 10 để giữ lại một chữ số sau dấu phẩy */
    scaled_value = value * 10.0f;

    /* Khi đổi sang số nguyên, C cắt bỏ phần lẻ. Muốn làm tròn đúng thì phải
     * cộng thêm 0,5 cho số dương và trừ bớt 0,5 cho số âm. */
    if (scaled_value >= 0.0f)
    {
        scaled_value = scaled_value + 0.5f; /* Số dương: cộng 0,5 */
    }
    else
    {
        scaled_value = scaled_value - 0.5f; /* Số âm: trừ 0,5 */
    }

    return (int32_t)scaled_value;
}

/**
  * @brief  Viết một số đo có một chữ số thập phân, ví dụ "29.4 C".
  * @param  x: vị trí ngang của dòng chữ.
  * @param  tenths: số đo đã nhân 10.
  * @param  unit: ký hiệu đơn vị.
  * @param  color: màu chữ.
  * @retval None
  */
static void UI_DrawTenths(uint16_t x, int32_t tenths, char unit, uint16_t color)
{
    char number_text[TEXT_BUFFER_SIZE]; /* Chuỗi chứa số và đơn vị */
    char full_text[TEXT_BUFFER_SIZE];   /* Chuỗi đã thêm dấu cách cho đủ dài */
    int positive_value;                 /* Giá trị đã bỏ dấu âm */
    int whole_part;                     /* Phần nguyên */
    int decimal_part;                   /* Phần thập phân */

    /* Bỏ dấu âm để tách số cho dễ */
    positive_value = (int)tenths;
    if (positive_value < 0)         /* Nếu là số âm */
    {
        positive_value = -positive_value;   /* Đổi thành số dương */
    }

    /* Tách phần nguyên và phần thập phân, ví dụ 294 thành 29 và 4 */
    whole_part = positive_value / 10;
    decimal_part = positive_value % 10; /* Phần thập phân */

    /* Ghép thành chuỗi. Số âm thì tự thêm dấu trừ ở đầu. */
    if (tenths < 0)
    {
        /* Số âm, ví dụ "-5.2 C" */
        snprintf(number_text, sizeof(number_text), "-%d.%d %c", whole_part, decimal_part, unit);
    }
    else
    {
        /* Số dương, ví dụ "29.4 C" */
        snprintf(number_text, sizeof(number_text), "%2d.%d %c", whole_part, decimal_part, unit);
    }

    /* Thêm dấu cách cho đủ 7 ký tự để xoá sạch chữ cũ dài hơn trên màn hình */
    snprintf(full_text, sizeof(full_text), "%-7s", number_text);

    /* Vẽ lên màn hình */
    ILI9341_DrawString(x, CLIMATE_VALUE_Y, full_text, color, COLOR_CARD_BG, FONT_LARGE);
}

/* ==================== CẬP NHẬT TỪNG PHẦN ==================== */

/**
  * @brief  Cập nhật nút chế độ.
  * @param  is_auto_mode: true = đang ở chế độ AUTO.
  * @retval None
  */
static void UI_UpdateMode(bool is_auto_mode)
{
    bool need_draw;                 /* true = cần vẽ lại */

    /* Mặc định chỉ vẽ khi được yêu cầu vẽ lại tất cả */
    need_draw = s_need_draw_all;

    /* Chế độ vừa thay đổi thì cũng phải vẽ */
    if (is_auto_mode != s_shown_auto_mode)
    {
        need_draw = true;           /* Cần vẽ lại */
    }

    /* Không có gì mới thì thoát */
    if (need_draw == false)
    {
        return;
    }

    /* Ghi nhớ chế độ sắp hiển thị */
    s_shown_auto_mode = is_auto_mode;

    if (is_auto_mode == true)       /* Đang ở AUTO */
    {
        /* AUTO: nền xanh lá */
        UI_DrawLabel(&s_area_mode, "MODE: AUTO", COLOR_BLACK, COLOR_GREEN);
    }
    else
    {
        /* MANUAL: nền vàng */
        UI_DrawLabel(&s_area_mode, "MODE: MANUAL", COLOR_BLACK, COLOR_YELLOW);
    }
}

/**
  * @brief  Cập nhật ô nhiệt độ và ô độ ẩm.
  * @param  sensors: số đo của các cảm biến.
  * @retval None
  */
static void UI_UpdateClimate(const Sensor_Data_t *sensors)
{
    int32_t temperature;            /* Nhiệt độ x 10 */
    int32_t humidity;               /* Độ ẩm x 10 */
    bool need_draw_temperature;     /* true = cần vẽ lại nhiệt độ */
    bool need_draw_humidity;        /* true = cần vẽ lại độ ẩm */

    /* Mặc định chỉ vẽ khi được yêu cầu vẽ lại tất cả */
    need_draw_temperature = s_need_draw_all;
    need_draw_humidity = s_need_draw_all;   /* Ô độ ẩm */

    /* Cảm biến vừa hỏng hoặc vừa hoạt động lại thì vẽ lại cả hai ô */
    if (sensors->dht_valid != s_shown_dht_valid)
    {
        need_draw_temperature = true;   /* Cần vẽ lại nhiệt độ */
        need_draw_humidity = true;      /* Cần vẽ lại độ ẩm */
    }

    /* Ghi nhớ tình trạng cảm biến sắp hiển thị */
    s_shown_dht_valid = sensors->dht_valid;

    /* Cảm biến chưa có số đo hoặc bị hỏng: hiện dấu gạch thay cho số */
    if (sensors->dht_valid == false)
    {
        if (need_draw_temperature == true)  /* Ô nhiệt độ */
        {
            /* Dấu gạch thay cho số nhiệt độ */
            ILI9341_DrawString(TEMP_VALUE_X, CLIMATE_VALUE_Y, "--.- C ",
                               COLOR_YELLOW, COLOR_CARD_BG, FONT_LARGE);
        }
        if (need_draw_humidity == true) /* Ô độ ẩm */
        {
            /* Dấu gạch thay cho số độ ẩm */
            ILI9341_DrawString(HUMID_VALUE_X, CLIMATE_VALUE_Y, "--.- % ",
                               COLOR_CYAN, COLOR_CARD_BG, FONT_LARGE);
        }
        return;
    }

    /* Đổi số đo ra số nguyên để so sánh và hiển thị */
    temperature = UI_ToTenths(sensors->temperature);
    humidity = UI_ToTenths(sensors->humidity);  /* Độ ẩm x 10 */

    /* Nhiệt độ khác với số đang hiển thị thì phải vẽ lại */
    if (temperature != s_shown_temperature)
    {
        need_draw_temperature = true;   /* Cần vẽ lại nhiệt độ */
    }

    /* Độ ẩm khác với số đang hiển thị thì phải vẽ lại */
    if (humidity != s_shown_humidity)
    {
        need_draw_humidity = true;  /* Cần vẽ lại độ ẩm */
    }

    /* Ghi nhớ rồi vẽ số nhiệt độ mới */
    if (need_draw_temperature == true)
    {
        s_shown_temperature = temperature;                              /* Ghi nhớ số mới */
        UI_DrawTenths(TEMP_VALUE_X, temperature, 'C', COLOR_YELLOW);    /* Vẽ số mới */
    }

    /* Ghi nhớ rồi vẽ số độ ẩm mới */
    if (need_draw_humidity == true)
    {
        s_shown_humidity = humidity;                                /* Ghi nhớ số mới */
        UI_DrawTenths(HUMID_VALUE_X, humidity, '%', COLOR_CYAN);    /* Vẽ số mới */
    }
}

/**
  * @brief  Cập nhật ô ánh sáng.
  * @param  ldr_value: số đo ánh sáng từ 0 tới 4095.
  * @retval None
  */
static void UI_UpdateLight(uint16_t ldr_value)
{
    char text[TEXT_BUFFER_SIZE];    /* Chuỗi sẽ vẽ lên màn hình */
    uint16_t difference;            /* Độ chênh lệch với số đang hiển thị */
    bool need_draw;                 /* true = cần vẽ lại */

    /* Mặc định chỉ vẽ khi được yêu cầu vẽ lại tất cả */
    need_draw = s_need_draw_all;

    /* Tính độ chênh lệch với số đang hiển thị, luôn lấy số lớn trừ số bé */
    if (ldr_value > s_shown_ldr)
    {
        difference = ldr_value - s_shown_ldr;   /* Số mới lớn hơn */
    }
    else
    {
        difference = s_shown_ldr - ldr_value;   /* Số cũ lớn hơn hoặc bằng */
    }

    /* Thay đổi đủ nhiều thì mới vẽ lại để chữ không bị nháy liên tục */
    if (difference >= LDR_REDRAW_STEP)
    {
        need_draw = true;           /* Cần vẽ lại */
    }

    /* Không có gì mới thì thoát */
    if (need_draw == false)
    {
        return;
    }

    /* Ghi nhớ số sắp hiển thị */
    s_shown_ldr = ldr_value;

    /* Ghép thành chuỗi rồi vẽ lên màn hình */
    snprintf(text, sizeof(text), "LDR: %4u", (unsigned int)ldr_value);
    /* Vẽ chuỗi lên màn hình */
    ILI9341_DrawString(LDR_TEXT_X, LDR_TEXT_Y, text, COLOR_WHITE, COLOR_CARD_BG, FONT_MEDIUM);
}

/**
  * @brief  Cập nhật ô chuyển động.
  * @param  is_motion: true = đang có chuyển động.
  * @retval None
  */
static void UI_UpdateMotion(bool is_motion)
{
    bool need_draw;                 /* true = cần vẽ lại */

    /* Mặc định chỉ vẽ khi được yêu cầu vẽ lại tất cả */
    need_draw = s_need_draw_all;

    /* Tình trạng chuyển động vừa thay đổi thì cũng phải vẽ */
    if (is_motion != s_shown_motion)
    {
        need_draw = true;           /* Cần vẽ lại */
    }

    /* Không có gì mới thì thoát */
    if (need_draw == false)
    {
        return;
    }

    /* Ghi nhớ tình trạng sắp hiển thị */
    s_shown_motion = is_motion;

    if (is_motion == true)          /* Đang có chuyển động */
    {
        /* Có người: nền đỏ, chữ trắng */
        UI_DrawLabel(&s_area_pir, "PIR: MOTION", COLOR_WHITE, COLOR_RED);
    }
    else
    {
        /* Không có người: nền xanh đen, chữ xám */
        UI_DrawLabel(&s_area_pir, "PIR: NO ONE", COLOR_LIGHTGRAY, COLOR_CARD_BG);
    }
}

/**
  * @brief  Cập nhật một nút tải nếu relay của nó vừa đổi trạng thái.
  * @param  id: relay tương ứng với nút.
  * @param  area: vùng của nút.
  * @param  name: tên tải viết trên nút.
  * @retval None
  */
static void UI_UpdateLoadButton(Relay_ID_t id, const UI_Area_t *area, const char *name)
{
    Relay_State_t state;            /* Trạng thái của relay */
    bool need_draw;                 /* true = cần vẽ lại */

    /* Lấy trạng thái hiện tại của relay */
    state = Relay_GetState(id);

    /* Mặc định chỉ vẽ khi được yêu cầu vẽ lại tất cả */
    need_draw = s_need_draw_all;

    /* Relay vừa đổi trạng thái thì cũng phải vẽ */
    if (state != s_shown_relays[id])
    {
        need_draw = true;           /* Cần vẽ lại */
    }

    /* Cần vẽ thì ghi nhớ trạng thái mới rồi vẽ nút */
    if (need_draw == true)
    {
        s_shown_relays[id] = state; /* Ghi nhớ trạng thái mới */
        UI_DrawLoadButton(area, name, state);   /* Vẽ lại nút */
    }
}

/**
  * @brief  Kiểm tra một điểm có nằm trong một vùng hay không.
  * @param  x: toạ độ ngang của điểm.
  * @param  y: toạ độ dọc của điểm.
  * @param  area: vùng cần kiểm tra.
  * @retval true nếu nằm trong vùng.
  */
static bool UI_IsInsideArea(uint16_t x, uint16_t y, const UI_Area_t *area)
{
    uint16_t right;                 /* Mép phải của vùng */
    uint16_t bottom;                /* Mép dưới của vùng */

    /* Tính mép phải */
    right = area->x + area->width;

    /* Tính mép dưới */
    bottom = area->y + area->height;

    /* Nằm bên trái vùng */
    if (x < area->x)
    {
        return false;
    }

    /* Nằm bên phải vùng */
    if (x >= right)
    {
        return false;
    }

    /* Nằm phía trên vùng */
    if (y < area->y)
    {
        return false;
    }

    /* Nằm phía dưới vùng */
    if (y >= bottom)
    {
        return false;
    }

    /* Nằm giữa cả bốn mép */
    return true;
}

/* ==================== CÁC HÀM CHO TẦNG TRÊN GỌI ==================== */

void UI_Init(void)
{
    /* Xoá màn hình */
    ILI9341_Clear(COLOR_BLACK);

    /* Vẽ nền thanh tiêu đề */
    UI_FillArea(&s_area_header, COLOR_CARD_BG);

    /* Vẽ đường kẻ dưới thanh tiêu đề */
    UI_FillArea(&s_area_line, COLOR_CYAN);

    /* Viết tên hệ thống */
    ILI9341_DrawString(HEADER_TEXT_X, HEADER_TEXT_Y, "SMART ROOM", COLOR_CYAN, COLOR_CARD_BG, FONT_MEDIUM);

    /* Vẽ khung ô nhiệt độ */
    UI_DrawClimateCard(&s_area_temp, "TEMPERATURE");

    /* Vẽ khung ô độ ẩm */
    UI_DrawClimateCard(&s_area_humid, "HUMIDITY");

    /* Vẽ nền ô ánh sáng */
    UI_FillArea(&s_area_ldr, COLOR_CARD_BG);

    /* Chưa có số đo nào trên màn hình nên lần cập nhật đầu phải vẽ tất cả.
     * Nút chế độ, ô chuyển động và 4 nút tải cũng được vẽ trong lần đó. */
    s_need_draw_all = true;
}

Touch_Target_t UI_GetTouchTarget(uint16_t x, uint16_t y)
{
    bool is_inside;                 /* true = điểm chạm nằm trong nút */

    /* Nút đổi chế độ */
    is_inside = UI_IsInsideArea(x, y, &s_area_mode);
    if (is_inside == true)          /* Trúng nút này */
    {
        return TOUCH_TARGET_MODE;
    }

    /* Nút đèn 1 */
    is_inside = UI_IsInsideArea(x, y, &s_area_light1);
    if (is_inside == true)          /* Trúng nút này */
    {
        return TOUCH_TARGET_LIGHT1;
    }

    /* Nút đèn 2 */
    is_inside = UI_IsInsideArea(x, y, &s_area_light2);
    if (is_inside == true)          /* Trúng nút này */
    {
        return TOUCH_TARGET_LIGHT2;
    }

    /* Nút quạt */
    is_inside = UI_IsInsideArea(x, y, &s_area_fan);
    if (is_inside == true)          /* Trúng nút này */
    {
        return TOUCH_TARGET_FAN;
    }

    /* Nút máy hút ẩm */
    is_inside = UI_IsInsideArea(x, y, &s_area_dehum);
    if (is_inside == true)          /* Trúng nút này */
    {
        return TOUCH_TARGET_DEHUM;
    }

    /* Chạm vào khoảng trống giữa các nút */
    return TOUCH_TARGET_NONE;
}

void UI_Update(const Sensor_Data_t *sensors, bool is_auto_mode)
{
    /* Cập nhật nút chế độ */
    UI_UpdateMode(is_auto_mode);

    /* Cập nhật ô nhiệt độ và ô độ ẩm */
    UI_UpdateClimate(sensors);

    /* Cập nhật ô ánh sáng */
    UI_UpdateLight(sensors->ldr_raw);

    /* Cập nhật ô chuyển động */
    UI_UpdateMotion(sensors->pir_motion);

    /* Cập nhật nút đèn 1 */
    UI_UpdateLoadButton(RELAY_LIGHT1, &s_area_light1, "LIGHT 1");

    /* Cập nhật nút đèn 2 */
    UI_UpdateLoadButton(RELAY_LIGHT2, &s_area_light2, "LIGHT 2");

    /* Cập nhật nút quạt */
    UI_UpdateLoadButton(RELAY_FAN, &s_area_fan, "FAN");

    /* Cập nhật nút máy hút ẩm */
    UI_UpdateLoadButton(RELAY_DEHUM, &s_area_dehum, "DEHUM");

    /* Đã vẽ đủ mọi thứ, từ lần sau chỉ vẽ phần thay đổi */
    s_need_draw_all = false;
}
