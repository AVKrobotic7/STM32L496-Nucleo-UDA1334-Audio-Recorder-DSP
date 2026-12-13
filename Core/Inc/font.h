#ifndef __FONT_H
#define __FONT_H

#include "main.h"

typedef struct {
    const uint8_t *data;
    uint8_t width;
    uint8_t height;
} LCD_FontDef;

// ОБЯЗАТЕЛЬНО ЭКСПОРТИРУЕМ ОБА ШРИФТА ДЛЯ MAIN.C:
extern const LCD_FontDef Font_8x12;
extern const LCD_FontDef Font_5x8;
extern const LCD_FontDef Font_Table;
// ОБЯЗАТЕЛЬНО ОБЪЯВЛЯЕМ ПРОТОТИПЫ ФУНКЦИЙ:
/* Прототипи функцій для виводу тексту */
void ILI9486_DrawChar(uint16_t x, uint16_t y, char ch, const LCD_FontDef *font, uint8_t size, uint16_t color, uint16_t bgcolor);
void ILI9486_DrawString(uint16_t x, uint16_t y, const char *str, const LCD_FontDef *font, uint8_t size, uint16_t color, uint16_t bgcolor);
#endif /* __FONT_H */

