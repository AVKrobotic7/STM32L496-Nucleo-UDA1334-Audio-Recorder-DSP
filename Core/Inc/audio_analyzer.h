/*
 * audio_analyzer.h
 *
 *  Created on: 16 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

/* Core/Inc/audio_analyzer.h */
#ifndef __AUDIO_ANALYZER_H
#define __AUDIO_FILTERS_H
#include <stdint.h>

/**
  * @brief  Розрахунок енергії 5 частотних смуг за алгоритмом Герцеля
  * @param  adc_samples: Покажчик на сирий буфер ADC (256 елементів)
  * @param  bars_out: Масив з 5 байт для збереження висоти смужок (0-100 пікселів)
  */

void Calculate_Spectrum_5Bins(const uint16_t *adc_samples, uint8_t *bars_out);
#endif
