#ifndef __STEEM_H
#define __STEEM_H

#include "main.h"

/* Экспортируем периферию для работы с АЦП */
//extern ADC_HandleTypeDef hadc;

/* Прототипы функций модуля управления парогенератором */
int digitalRead(uint16_t pin);
void steem(void);

#endif /* __STEEM_H */
