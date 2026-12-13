//AVkrobotics

#include "steem.h"
#include "ILI9486.h"
#include "font.h"
#include "graphics.h" // Обов'язково підключаємо наш новий модуль графіки!

// Конфігурація палітри кольорів (Чорний фон, білі лінії)
#define BG_COLOR        ILI9486_BLACK     // Чорний фон
#define LINE_COLOR      ILI9486_WHITE     // Білі контури та труби
#define TEXT_COLOR      ILI9486_YELLOW    // Жовтий текст
#define STEAM_COLOR     ILI9486_MAGENTA   // Пурпурова пара
#define VAL_COLOR       ILI9486_GREEN     // Зелені значення

int status = 0;
float u = 1;

/**
  * @brief  Зчитування стану цифрових пінів порту GPIOB
  */
int digitalRead(uint16_t pin) {
    return (HAL_GPIO_ReadPin(GPIOB, pin) == GPIO_PIN_SET) ? 1 : 0;
}

/**
  * @brief  Масштабування прямокутників (Y стиснуто в 2 рази через коефіцієнт 3.0f)
  */
void LCD_DrawRectScaled(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    uint16_t nx = (uint16_t)(x * 2.4f);
    uint16_t ny = (uint16_t)(y * 3.0f);
    uint16_t nw = (uint16_t)(w * 2.4f);
    uint16_t nh = (uint16_t)(h * 3.0f);
    
    ILI9486_FillRect(nx, ny, nw, 2, color);
    ILI9486_FillRect(nx, ny + nh - 2, nw, 2, color);
    ILI9486_FillRect(nx, ny, 2, nh, color);
    ILI9486_FillRect(nx + nw - 2, ny, 2, nh, color);
}

/**
  * @brief  Масштабування суцільних ліній (Y коефіцієнт 3.0f)
  */
void LCD_DrawLineScaled(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color) {
    uint16_t nx1 = (uint16_t)(x1 * 2.4f);
    uint16_t ny1 = (uint16_t)(y1 * 3.0f);
    uint16_t nx2 = (uint16_t)(x2 * 2.4f);
    uint16_t ny2 = (uint16_t)(y2 * 3.0f);

    if (nx1 == nx2) {
        ILI9486_FillRect(nx1, (ny1 < ny2 ? ny1 : ny2), 2, (ny1 < ny2 ? ny2 - ny1 : ny1 - ny2), color);
    } else if (ny1 == ny2) {
        ILI9486_FillRect((nx1 < nx2 ? nx1 : nx2), ny1, (nx1 < nx2 ? nx2 - nx1 : nx1 - nx2), 2, color);
    }
}

/**
  * @brief  Масштабування точок пари (Y коефіцієнт 3.0f)
  */
void LCD_DrawPixelScaled(uint16_t x, uint16_t y, uint16_t color) {
    uint16_t nx = (uint16_t)(x * 2.4f);
    uint16_t ny = (uint16_t)(y * 3.0f);
    ILI9486_FillRect(nx, ny, 3, 3, color);
}

/**
  * @brief  Масштабування тексту (Y коефіцієнт 3.0f)
  */
void LCD_DrawStringScaled(uint16_t x, uint16_t y, const char *str, const LCD_FontDef *font, uint8_t size, uint16_t color, uint16_t bgcolor) {
    uint16_t nx = (uint16_t)(x * 2.4f);
    uint16_t ny = (uint16_t)(y * 3.0f);
    ILI9486_DrawString(nx, ny, str, font, size, color, bgcolor);
}

/**
  * @brief  Головний цикл оновлення мнемосхеми та додаткових фігур
  */
void steem(void) {
    // ========================================================================
    // ВЕРХНЯ ЧАСТИНА (0-240 px): МНЕМОСХЕМА ПАРОГЕНЕРАТОРА
    // ========================================================================

    // Y98 water inlet tank
    LCD_DrawLineScaled(20, 7, 26, 7, LINE_COLOR);
    LCD_DrawStringScaled(1, 3, "Y98", &Font_5x8, 1, TEXT_COLOR, BG_COLOR);

    // steem generation & water tank
    LCD_DrawRectScaled(47, 28, 56, 30, LINE_COLOR);
    LCD_DrawRectScaled(26, 5, 20, 19, LINE_COLOR);

    // Насос (Pompe)
    LCD_DrawRectScaled(73, 14, 7, 7, LINE_COLOR);
    LCD_DrawRectScaled(68, 16, 2, 3, LINE_COLOR);
    LCD_DrawRectScaled(82, 16, 3, 3, LINE_COLOR);
    
    // Обв'язка клапана Y68 та труби
    LCD_DrawRectScaled(93, 20, 7, 7, LINE_COLOR);
    LCD_DrawLineScaled(84, 17, 95, 17, LINE_COLOR);
    LCD_DrawLineScaled(96, 17, 96, 20, LINE_COLOR);
    LCD_DrawLineScaled(96, 27, 97, 28, LINE_COLOR);
    LCD_DrawLineScaled(67, 17, 46, 17, LINE_COLOR);
    
    // Клапан зливу солі Y99
    LCD_DrawRectScaled(12, 57, 9, 6, LINE_COLOR);
    LCD_DrawLineScaled(21, 60, 59, 60, LINE_COLOR);
    LCD_DrawLineScaled(59, 60, 59, 57, LINE_COLOR);
    LCD_DrawLineScaled(12, 60, 3, 60, LINE_COLOR);

    // Нагрівач TE1
    LCD_DrawRectScaled(102, 47, 9, 8, LINE_COLOR);
    LCD_DrawLineScaled(102, 49, 69, 49, LINE_COLOR);
    LCD_DrawLineScaled(101, 53, 69, 53, LINE_COLOR);
    LCD_DrawLineScaled(68, 50, 68, 52, LINE_COLOR);

    // Датчик тиску PE3
    LCD_DrawRectScaled(10, 27, 29, 12, LINE_COLOR);
    LCD_DrawRectScaled(40, 30, 7, 2, LINE_COLOR);

    // Трубопровід пари вгорі
    LCD_DrawLineScaled(14, 8, 2, 8, LINE_COLOR);
    LCD_DrawLineScaled(102, 31, 123, 31, LINE_COLOR);
    LCD_DrawLineScaled(123, 31, 123, 6, LINE_COLOR);

    // B40 рівень води в баку
    status = digitalRead(GPIO_PIN_4);
    if (status == 1) {
        LCD_DrawRectScaled(18, 12, 8, 3, LINE_COLOR);
        LCD_DrawLineScaled(27, 12, 44, 12, LINE_COLOR);
        LCD_DrawLineScaled(27, 22, 44, 22, BG_COLOR);
    } else {
        LCD_DrawRectScaled(18, 12, 8, 3, LINE_COLOR);
        LCD_DrawLineScaled(27, 12, 44, 12, BG_COLOR);
        LCD_DrawLineScaled(27, 22, 44, 22, LINE_COLOR);
    }

    // B91 нижній рівень генератора
    status = digitalRead(GPIO_PIN_5);
    if (status == 1) {
        LCD_DrawRectScaled(38, 53, 9, 3, LINE_COLOR);
        LCD_DrawLineScaled(48, 55, 101, 55, LINE_COLOR);
    } else {
        LCD_DrawRectScaled(38, 53, 9, 3, LINE_COLOR);
        LCD_DrawLineScaled(48, 55, 101, 55, BG_COLOR);
        LCD_DrawLineScaled(47, 36, 102, 36, LINE_COLOR);
    }

    // B31 аварійне скидання тиску
    status = digitalRead(GPIO_PIN_7);
    LCD_DrawRectScaled(52, 22, 4, 6, LINE_COLOR);

    // B90 верхній рівень генератора
    status = digitalRead(GPIO_PIN_4);
    if (status == 1) {
        LCD_DrawRectScaled(38, 39, 9, 3, LINE_COLOR);
        LCD_DrawLineScaled(47, 36, 102, 36, LINE_COLOR);
    } else {
        LCD_DrawRectScaled(38, 39, 9, 3, LINE_COLOR);
        LCD_DrawLineScaled(47, 36, 102, 36, BG_COLOR);
    }

    // Текстові підписи
    LCD_DrawStringScaled(53, 1,   "pompe", &Font_5x8, 1, TEXT_COLOR, BG_COLOR);
    LCD_DrawStringScaled(104, 18, "Y68",   &Font_5x8, 1, TEXT_COLOR, BG_COLOR);
    LCD_DrawStringScaled(57, 18,  "B31",   &Font_5x8, 1, TEXT_COLOR, BG_COLOR);
    LCD_DrawStringScaled(112, 43, "TE1",   &Font_5x8, 1, TEXT_COLOR, BG_COLOR);
    LCD_DrawStringScaled(21, 35,  "B90",   &Font_5x8, 1, TEXT_COLOR, BG_COLOR);
    LCD_DrawStringScaled(21, 44,  "B91",   &Font_5x8, 1, TEXT_COLOR, BG_COLOR);
    LCD_DrawStringScaled(11, 25,  "PE3",   &Font_5x8, 1, TEXT_COLOR, BG_COLOR);
    LCD_DrawStringScaled(3, 12,   "B40",   &Font_5x8, 1, TEXT_COLOR, BG_COLOR);
    LCD_DrawStringScaled(3, 50,   "Y99",   &Font_5x8, 1, TEXT_COLOR, BG_COLOR);
    LCD_DrawStringScaled(90, 3,   "STEEM", &Font_5x8, 1, ILI9486_WHITE, BG_COLOR);

    // Анімація рідини
    LCD_DrawPixelScaled(30, 15, LINE_COLOR);
    LCD_DrawPixelScaled(34, 15, LINE_COLOR);
    LCD_DrawPixelScaled(38, 15, LINE_COLOR);
    LCD_DrawPixelScaled(31, 19, LINE_COLOR);
    LCD_DrawPixelScaled(120, 19, LINE_COLOR);
    LCD_DrawPixelScaled(40, 19, LINE_COLOR);

    // Бульбашки пари (Пурпурові)
    LCD_DrawPixelScaled(48, 39, STEAM_COLOR);
    LCD_DrawPixelScaled(55, 39, STEAM_COLOR);
    LCD_DrawPixelScaled(61, 39, STEAM_COLOR);
    LCD_DrawPixelScaled(68, 39, STEAM_COLOR);
    LCD_DrawPixelScaled(75, 39, STEAM_COLOR);
    LCD_DrawPixelScaled(83, 39, STEAM_COLOR);
    LCD_DrawPixelScaled(91, 39, STEAM_COLOR);
    LCD_DrawPixelScaled(98, 39, STEAM_COLOR);
    LCD_DrawPixelScaled(52, 45, STEAM_COLOR);
    LCD_DrawPixelScaled(59, 45, STEAM_COLOR);
    LCD_DrawPixelScaled(65, 45, STEAM_COLOR);
    LCD_DrawPixelScaled(71, 45, STEAM_COLOR);
    LCD_DrawPixelScaled(80, 45, STEAM_COLOR);
    LCD_DrawPixelScaled(87, 45, STEAM_COLOR);
    LCD_DrawPixelScaled(94, 45, STEAM_COLOR);
    LCD_DrawPixelScaled(100, 45, STEAM_COLOR);
    LCD_DrawPixelScaled(55, 50, STEAM_COLOR);
    LCD_DrawPixelScaled(49, 50, STEAM_COLOR);
    LCD_DrawPixelScaled(62, 50, STEAM_COLOR);
    LCD_DrawPixelScaled(72, 51, STEAM_COLOR);
    LCD_DrawPixelScaled(81, 51, STEAM_COLOR);
    LCD_DrawPixelScaled(90, 51, STEAM_COLOR);
    LCD_DrawPixelScaled(97, 51, STEAM_COLOR);

    // Рядок стану системи
    LCD_DrawStringScaled(52, 63, "GENERATOR:", &Font_5x8, 1, TEXT_COLOR, BG_COLOR);
    LCD_DrawStringScaled(105, 63, "WAIT",       &Font_5x8, 1, ILI9486_RED, BG_COLOR);

    // ========================================================================
    // НИЖНЯ ЧАСТИНА (240-480 px): ГЕОМЕТРИЧНІ ФІГУРИ (Абсолютні координати)
    // ========================================================================

    // 1. Декоративна розділювальна бірюзова лінія між пультами
    LCD_DrawLine(0, 240, 320, 240, ILI9486_CYAN);

    // Підпис нижнього пульта великим шрифтом
    ILI9486_DrawString(10, 250, "CONTROL PANEL", &Font_8x12, 1, ILI9486_WHITE, BG_COLOR);

    // 2. Окремий прямокутник (зелений контур)
    LCD_DrawRect(15, 280, 80, 60, ILI9486_GREEN);
    ILI9486_DrawString(25, 302, "TANK 1", &Font_5x8, 1, ILI9486_GREEN, BG_COLOR);

    // 3. Ідеальне векторне коло за алгоритмом Мічнера (жовте)
    LCD_DrawCircle(160, 310, 30, ILI9486_YELLOW);
    ILI9486_DrawString(148, 306, "VALVE", &Font_5x8, 1, ILI9486_YELLOW, BG_COLOR);

    // 4. Векторний трикутник за Брезенгемом (бірюзовий)
    LCD_DrawTriangle(235, 340, 270, 280, 305, 340, ILI9486_CYAN);
    ILI9486_DrawString(258, 318, "ALRM", &Font_5x8, 1, ILI9486_RED, BG_COLOR);

    // 5. Дві перехресні діагональні лінії в самому низу (пурпурові)
    LCD_DrawLine(15, 380, 305, 430, ILI9486_MAGENTA);
    LCD_DrawLine(15, 430, 305, 380, ILI9486_MAGENTA);

    // Центральна текстова плашка поверх ліній
    ILI9486_DrawString(85, 400, " SYSTEM OK 2026 ", &Font_8x12, 1, ILI9486_GREEN, BG_COLOR);

    // Системна задержка анімації
    HAL_Delay(500);
}


