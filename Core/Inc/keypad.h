#ifndef __KEYPAD_H
#define __KEYPAD_H

#include "main.h"

/* Константи для повернення кодів кнопок */
#define KEY_NONE    '\0'

/* Прототипи функцій */
void Keypad_Init(void);
char Keypad_Scan(void);
void Keypad_GetInputString(char *out_buffer, uint16_t max_len, uint16_t start_x, uint16_t start_y, uint16_t box_width);

#endif /* __KEYPAD_H */
