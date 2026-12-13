/*
 * audio_filters.h
 *
 *  Created on: 16 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

/* Core/Inc/audio_filters.h */
#ifndef __AUDIO_FILTERS_H
#define __AUDIO_FILTERS_H

#include <stdint.h>

/* Структури історії для фільтрів */
typedef struct {
    int16_t prev_in;
    int16_t prev_out;
} HPF_State_t;

typedef struct {
    int16_t prev_out;
} LPF_State_t;

/* Нова структура для режекторного фільтра 50 Гц (Notch 2-го порядку) */
typedef struct {
    float x1, x2; // Історія вхідних значень
    float y1, y2; // Історія вихідних значень
} Notch_State_t;

/* Глобальний індекс активного фільтра
   0 - Bypass, 1 - HPF, 2 - LPF, 3 - Каскад: HPF + Notch 50Hz */
extern volatile uint8_t current_filter_type;

/* Універсальний шлюз фільтрації для коллбеків DMA */
int16_t Audio_Filter_Execute(int16_t sample, HPF_State_t *hpf, LPF_State_t *lpf, Notch_State_t *notch);

#endif /* __AUDIO_FILTERS_H */
