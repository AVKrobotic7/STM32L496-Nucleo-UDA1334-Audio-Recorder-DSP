#ifndef __ILI9486_H
#define __ILI9486_H

#include "main.h"

#define ILI9486_WIDTH       480  // Переводимо в альбомну орієнтацію за ТЗ
#define ILI9486_HEIGHT      320

#define ILI9486_BLACK       0x0000
#define ILI9486_WHITE       0x2FFF
#define ILI9486_RED         0xF800
#define ILI9486_GREEN       0x07E0
#define ILI9486_BLUE        0x001F
#define ILI9486_YELLOW      0xFFE0
#define ILI9486_CYAN        0x07FF
#define ILI9486_MAGENTA     0xF81F

#define ILI9486_DATA_PORT   GPIOF
#define ILI9486_CTRL_PORT   GPIOC
#define ILI9486_PIN_RS      GPIO_PIN_0
#define ILI9486_PIN_WR      GPIO_PIN_1
#define ILI9486_PIN_RD      GPIO_PIN_2
#define ILI9486_PIN_CS      GPIO_PIN_3
#define ILI9486_PIN_RST     GPIO_PIN_4

#define ILI9486_RD_HIGH()   ILI9486_CTRL_PORT->BSRR = ILI9486_PIN_RD
#define ILI9486_CS_LOW()    ILI9486_CTRL_PORT->BSRR = (uint32_t)ILI9486_PIN_CS << 16
#define ILI9486_CS_HIGH()   ILI9486_CTRL_PORT->BSRR = ILI9486_PIN_CS
#define ILI9486_RS_CMD()    ILI9486_CTRL_PORT->BSRR = (uint32_t)ILI9486_PIN_RS << 16
#define ILI9486_RS_DATA()   ILI9486_CTRL_PORT->BSRR = ILI9486_PIN_RS

#define ILI9486_WR_LOW()    { ILI9486_CTRL_PORT->BSRR = (uint32_t)ILI9486_PIN_WR << 16; __NOP(); __NOP(); }
#define ILI9486_WR_HIGH()   { ILI9486_CTRL_PORT->BSRR = ILI9486_PIN_WR; __NOP(); }

void ILI9486_Init(void);
void ILI9486_WriteCmd(uint8_t cmd);
void ILI9486_WriteData(uint8_t data);
void ILI9486_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void ILI9486_Clear(uint16_t color);
void ILI9486_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
// Замініть старий рядок на цей:

__STATIC_INLINE void ILI9486_WriteBus(uint8_t value) {
    ILI9486_DATA_PORT->BSRR = 0x00FF0000; // Очищення нижніх 8 біт
    ILI9486_DATA_PORT->BSRR = (uint32_t)value;
}

#endif
