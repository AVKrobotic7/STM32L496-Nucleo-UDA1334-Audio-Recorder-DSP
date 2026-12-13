#ifndef __GRAPHICS_H
#define __GRAPHICS_H

#include "main.h"

/* ПРОТОТИПИ БАЗОВИХ ГЕОМЕТРИЧНИХ ФУНКЦІЙ */

// Лінія за будь-якими координатами (Алгоритм Брезенгема)
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);

// Контур прямокутника (не зафарбований)
void LCD_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

// Контур кола (Алгоритм Мічнера/Брезенгема для кола)
void LCD_DrawCircle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color);

// Контур трикутника за трьома точками
void LCD_DrawTriangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t x3, uint16_t y3, uint16_t color);

// Вивід повноколірної картинки/іконки з масиву пікселів (RGB565 Bitmap)
void LCD_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *image_data);

#endif /* __GRAPHICS_H */
