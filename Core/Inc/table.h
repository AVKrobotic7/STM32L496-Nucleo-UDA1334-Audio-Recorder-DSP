#ifndef __TABLE_H
#define __TABLE_H

#include "main.h"

/// Оголошення функції сітки на 9 рядків (без rows_count)
void ILI9486_DrawScreenTable(uint16_t line_color, uint16_t bg_color);

// Оголошення функції заповнення даними
void ILI9486_FillTableTestData(void);

#endif /* __TABLE_H */
