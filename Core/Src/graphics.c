#include "graphics.h"
#include "ILI9486.h" // Для доступу до ILI9486_DrawPixel, FillRect, WriteBus та SetAddressWindow

#include <stdlib.h>  // Для функції обчислення модуля abs()
#include "GraphicsTask.h"

/**
  * @brief  Малювання лінії в будь-якому напрямку (Швидкий алгоритм Брезенгема)
  */
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color) {
    // Якщо лінія строго вертикальна або горизонтальна — використовуємо супершвидкий FillRect
    if (x1 == x2) {
        ILI9486_FillRect(x1, (y1 < y2 ? y1 : y2), 1, (y1 < y2 ? y2 - y1 + 1 : y1 - y2 + 1), color);
        return;
    }
    if (y1 == y2) {
        ILI9486_FillRect((x1 < x2 ? x1 : x2), y1, (x1 < x2 ? x2 - x1 + 1 : x1 - x2 + 1), 1, color);
        return;
    }

    int16_t dx = abs(x2 - x1);
    int16_t dy = abs(y2 - y1);
    int16_t sx = (x1 < x2) ? 1 : -1;
    int16_t sy = (y1 < y2) ? 1 : -1;
    int16_t err = dx - dy;

    while (1) {
    	void ILI9486_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
        
        if (x1 == x2 && y1 == y2) break;
        
        int16_t e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

/**
  * @brief  Малювання контуру прямокутника (через 4 швидкі лінії FillRect)
  */
void LCD_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (w == 0 || h == 0) return;
    ILI9486_FillRect(x, y, w, 1, color);          // Верхня межа
    ILI9486_FillRect(x, y + h - 1, w, 1, color);  // Нижня межа
    ILI9486_FillRect(x, y, 1, h, color);          // Ліва межа
    ILI9486_FillRect(x + w - 1, y, 1, h, color);  // Права межа
}

/**
  * @brief  Малювання контуру кола (Швидкий алгоритм Midpoint/Bresenham)
  */
void LCD_DrawCircle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color) {
    int16_t x = 0;
    int16_t y = r;
    int16_t d = 3 - 2 * r;

    while (x <= y) {
    	void ILI9486_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
    	void ILI9486_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
    	void ILI9486_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
    	void ILI9486_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
    	void ILI9486_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
    	void ILI9486_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
    	void ILI9486_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
    	void ILI9486_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
        
        if (d < 0) {
            d += 4 * x + 6;
        } else {
            d += 4 * (x - y) + 10;
            y--;
        }
        x++;
    }
}

/**
  * @brief  Малювання контуру трикутника за трьома точками
  */
void LCD_DrawTriangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t x3, uint16_t y3, uint16_t color) {
    LCD_DrawLine(x1, y1, x2, y2, color);
    LCD_DrawLine(x2, y2, x3, y3, color);
    LCD_DrawLine(x3, y3, x1, y1, color);
}

/**
  * @brief  Високошвидкісний вивід кольорової картинки (Bitmap) з масиву пікселів RGB565
  * @param  image_data: Указатель на масив, де кожен піксель займає 16 біт (uint16_t)
  */
void LCD_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *image_data) {
    // Перевірка виходу за межі матриці 320x480
    if ((x + w > ILI9486_WIDTH) || (y + h > ILI9486_HEIGHT)) return;

    // Відкриваємо на дисплеї вікно під габарити картинки всього один раз
    ILI9486_SetAddressWindow(x, y, x + w - 1, y + h - 1);

    ILI9486_RS_DATA();
    ILI9486_CS_LOW();

    uint32_t total_pixels = w * h;

    // Стрім байт кольору напряму в порт на максимальній швидкості шини
    for (uint32_t i = 0; i < total_pixels; i++) {
        uint16_t pixel_color = image_data[i];
        
        // Старший байт
        ILI9486_WriteBus((uint8_t)(pixel_color >> 8));
        ILI9486_CTRL_PORT->BSRR = (uint32_t)ILI9486_PIN_WR << 16; // WR = 0
        ILI9486_CTRL_PORT->BSRR = ILI9486_PIN_WR;                 // WR = 1
        
        // Молодший байт
        ILI9486_WriteBus((uint8_t)(pixel_color & 0xFF));
        ILI9486_CTRL_PORT->BSRR = (uint32_t)ILI9486_PIN_WR << 16; // WR = 0
        ILI9486_CTRL_PORT->BSRR = ILI9486_PIN_WR;                 // WR = 1
    }

    ILI9486_CS_HIGH();
}
