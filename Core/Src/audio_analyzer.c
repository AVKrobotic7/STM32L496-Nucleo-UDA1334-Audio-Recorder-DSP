/*
 * audio_analyzer.c
 *
 *  Created on: 16 вер. 2026 р.
 *      Author: AVKrobotics
 */

/* Core/Src/audio_analyzer.c */
#include "audio_analyzer.h"
#include <math.h>
#include <stdlib.h>

/*
 * 7 смуг спектра для частоти дискретизації Fs = 16000 Гц (вікно N = 512 семплів):
 * 60 Гц, 125 Гц, 250 Гц, 500 Гц, 1000 Гц, 2000 Гц, 4000 Гц
 * Формула Q14: Coeff = 2 * cos(2 * PI * F_target / 16000) * 16384
 */
static const int32_t GOERTZEL_COEFF[7] = {
    32759, // 60 Гц
    32728, // 125 Гц
    32610, // 250 Гц
    32138, // 500 Гц
    30274, // 1000 Гц
    23170, // 2000 Гц
    0      // 4000 Гц (cos(pi/2) = 0)
};

// Індивідуальні дільники чутливості для вирівнювання АЧХ мікрофона (низькі частоти потужніші, високі слабші)
static const uint32_t BAND_SCALE[7] = {
    180000, // 60 Гц (приглушуємо фоновий рокіт)
    120000, // 125 Гц
    80000,  // 250 Гц
    50000,  // 500 Гц
    35000,  // 1000 Гц (1K)
    25000,  // 2000 Гц (2K)
    15000   // 4000 Гц (4K)
};

void Calculate_Spectrum_7Bins(const uint16_t *adc_samples, uint8_t *bars_out) {
    // Попередньо прибираємо постійну складову (DC offset) та накладаємо просте вікно Ханна,
    // щоб прибрати розтікання спектра між сусідніми стовпчиками!
    static int32_t windowed[512];
    int32_t mean = 0;
    for (uint16_t i = 0; i < 512; i++) {
        mean += (int32_t)adc_samples[i];
    }
    mean >>= 9; // Ділимо на 512 (точний нуль тиші!)

    for (uint16_t i = 0; i < 512; i++) {
        int32_t s = (int32_t)adc_samples[i] - mean;
        // Трикутне вікно (Бартлетта): 0 на краях буфера, 256 у центрі — прибирає хаос на стиках!
        int32_t win = (i < 256) ? i : (511 - i);
        windowed[i] = (s * win) >> 8;
    }

    for (uint8_t bin = 0; bin < 7; bin++) {
        int64_t q0 = 0, q1 = 0, q2 = 0;
        int64_t coeff = GOERTZEL_COEFF[bin];

        for (uint16_t i = 0; i < 512; i++) {
            q0 = (int64_t)windowed[i] + ((coeff * q1) >> 14) - q2;
            q2 = q1;
            q1 = q0;
        }

        // Обчислення енергії в 64-бітній арифметиці (без переповнення int32_t!)
        int64_t energy = ((q1 * q1) + (q2 * q2) - ((coeff * q1 * q2) >> 14)) >> 16;
        if (energy < 0) energy = 0;

        // Квадратний корінь (амплітуда замість квадрата потужності) для плавного ходу стовпчиків
        uint32_t mag = (uint32_t)sqrt((double)energy);
        uint32_t bar_height = (mag * 90) / (BAND_SCALE[bin] / 500);

        if (bar_height > 90) bar_height = 90;
        bars_out[bin] = (uint8_t)bar_height;
    }
}
