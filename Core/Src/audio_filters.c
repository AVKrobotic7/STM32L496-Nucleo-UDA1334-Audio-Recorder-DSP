/*
 * audio_filters.c
 *
 *  Created on: 16 вер. 2026 р.
 *      Author: Fujitsu_PC
 */


/* Core/Src/audio_filters.c */
#include "audio_filters.h"

/* Фізично створюємо глобальний перемикач тут.
   За замовчуванням стартуємо з HPF (Режим 1) для чистого звуку без гулу 300 Гц */
volatile uint8_t current_filter_type = 1;

/**
  * @brief  Універсальний диспетчер фільтрації
  * @param  sample: поточний вхідний відцентрований семпл звуку з АЦП
  * @param  hpf: вказівник на структуру історії ВЧ-фільтра
  * @param  lpf: вказівник на структуру історії НЧ-фільтра
  * @param  notch: вказівник на структуру історії режекторного фільтра 50 Гц
  * @retval Оброблений 16-бітний семпл звуку залежно від вибраного типу фільтра
  */

/**
  * @brief  Універсальний диспетчер фільтрації з індивідуальним підсиленням (GAIN)
  * @retval Оброблений та збалансований за гучністю семпл звуку
  */
int16_t Audio_Filter_Execute(int16_t sample, HPF_State_t *hpf, LPF_State_t *lpf, Notch_State_t *notch) {

    switch (current_filter_type) {

        case 0: /* ----------------- РЕЖИМ 0: BYPASS (БЕЗ ОБРОБКИ) ----------------- */
            {
                /* ЗМЕНШУЄМО ПІДПИСИЛЕННЯ: Для Bypass коефіцієнт всього 0.5,
                   щоб потужний гул 300 Гц не зашкалював шкалу індикатора */
                int32_t out_bypass = (int32_t)sample;
                if (out_bypass < 0) out_bypass = -out_bypass;

                return (int16_t)(out_bypass * 0.5f);
            }

        case 1: /* ----------------- РЕЖИМ 1: HPF (ФІЛЬТР ВИСОКИХ ЧАСТОТ) ------------- */
            {
                float alpha_hpf = 0.85f;
                int16_t res_hpf = (int16_t)(alpha_hpf * hpf->prev_out + alpha_hpf * (sample - hpf->prev_in));

                hpf->prev_in = sample;
                hpf->prev_out = res_hpf;

                if (res_hpf < 0) res_hpf = -res_hpf;

                /* ЗБІЛЬШУЄМО ПІДПИСИЛЕННЯ (GAIN = 3.0): Гул зрізано, підсилюємо чистий голос */
                return (int16_t)(res_hpf * 3.0f);
            }

        case 2: /* ----------------- РЕЖИМ 2: LPF (ФІЛЬТР НИЗЬКИХ ЧАСТОТ) -------------- */
            {
                float alpha_lpf = 0.25f;
                int16_t res_lpf = (int16_t)(lpf->prev_out + alpha_lpf * (sample - lpf->prev_out));

                lpf->prev_out = res_lpf;

                if (res_lpf < 0) res_lpf = -res_lpf;

                /* ЗМЕНШУЄМО ПІДПИСИЛЕННЯ (GAIN = 0.6): LPF пропускає гул, утихомирюємо шкалу */
                return (int16_t)(res_lpf * 0.6f);
            }

        case 3: /* -------- РЕЖИМ 3: КАСКАД (ФІЛЬТР 1 + РЕЖЕКТОРНИЙ ФІЛЬТР 50 ГЦ) -------- */
            {
                // Крок А: Базовий HPF
                float alpha_hpf = 0.85f;
                float hpf_out = alpha_hpf * hpf->prev_out + alpha_hpf * (sample - hpf->prev_in);
                hpf->prev_in = sample;
                hpf->prev_out = (int16_t)hpf_out;

                // Крок Б: Режектор 50 Гц
                float b0 = 0.9902f, b1 = -1.9800f, b2 = 0.9902f;
                float a1 = -1.9800f, a2 = 0.9804f;
                float notch_out = b0 * hpf_out + b1 * notch->x1 + b2 * notch->x2 - a1 * notch->y1 - a2 * notch->y2;

                notch->x2 = notch->x1;
                notch->x1 = hpf_out;
                notch->y2 = notch->y1;
                notch->y1 = notch_out;

                int16_t final_res = (int16_t)notch_out;
                if (final_res < 0) final_res = -final_res;

                /* ЗБІЛЬШУЄМО ПІДПИСИЛЕННЯ (GAIN = 3.0): Ідеальний чистий звук голосу */
                return (int16_t)(final_res * 3.0f);
            }

        default:
            {
                int16_t abs_sample = sample;
                if (abs_sample < 0) abs_sample = -abs_sample;
                return abs_sample;
            }
    }
}
