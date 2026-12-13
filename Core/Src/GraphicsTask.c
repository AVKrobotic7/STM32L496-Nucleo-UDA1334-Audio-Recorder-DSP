/*
 * GraphicsTask.c
 *
 *  Created on: 14 вер. 2026 р.
 *      Author: Fujitsu_PC
 */
/* ========================================================================== */
/*   ФАЙЛ: Core/Src/GraphicsTask.c — ЧАСТИНА 1 (ЛОГГЕР ПОДІЙ RAM В КАНВАC)    */
/* ========================================================================== */
#include "main.h"
#include "cmsis_os2.h"
#include "ILI9486.h"
#include "font.h"
#include "rtc.h"
#include "audio_filters.h"
#include "fat_logger.h" // Підключаємо бінарний логгер
#include <stdio.h>

#define CONSOLE_GRAY      0xB636
#define LOG_BG_LIGHTGRAY  0xD6BA // Біло-сірий колір фону для вікна подій за ТЗ

extern osMessageQueueId_t hButtonQueueHandle;
extern volatile uint16_t current_uv_level;
extern RTC_HandleTypeDef hrtc;
extern volatile uint16_t FAT_USER;
volatile uint8_t system_audio_mode = 0;

void StartGraphicsTask(void *argument) {
    (void)argument;
    osDelay(200);

    ILI9486_Clear(ILI9486_BLACK);
    ILI9486_DrawString(20, 20, "AUDIO SYSTEM", &Font_8x12, 2, ILI9486_CYAN, ILI9486_BLACK);

    /* Вертикальна текстова розмітка (Зміщено на 10px вниз) */
    ILI9486_DrawString(20, 80,  "STATUS  :", &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);
    ILI9486_DrawString(20, 100, "FREQ/IN :", &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);
    ILI9486_DrawString(20, 120, "PARAM   :", &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);

    /*
     * ТЗ ФІКС: МАЛЮЄМО НОВЕ БІЛО-СІРЕ ПОЛЕ ДЛЯ ПЕРЕЛІКУ ПОДІЙ (Під датою годинника)
     * Позиція справа: X від 275 до 465, Y від 45 до 140. Внутрішня область залітає LOG_BG_LIGHTGRAY
     */
    ILI9486_FillRect(275, 45,  192, 2,            ILI9486_WHITE);      // Верхня рамка
    ILI9486_FillRect(275, 140, 192, 2,            ILI9486_WHITE);      // Нижня рамка
    ILI9486_FillRect(275, 45,  2,   95,            ILI9486_WHITE);      // Ліва рамка
    ILI9486_FillRect(467, 45,  2,   95,            ILI9486_WHITE);      // Права рамка
    ILI9486_FillRect(277, 47,  190, 93,           LOG_BG_LIGHTGRAY);   // Заливка біло-сірим

    /* МОДЕРНІЗОВАНИЙ КОНТЕЙНЕР ГРАФІКИ ТА VU-МЕТРІВ ВНИЗУ */
    ILI9486_FillRect(35,  155, 412, 2,            CONSOLE_GRAY);
    ILI9486_FillRect(35,  255, 412, 2,            CONSOLE_GRAY);
    ILI9486_FillRect(35,  155, 2,   102,          CONSOLE_GRAY);
    ILI9486_FillRect(445, 155, 2,   102,          CONSOLE_GRAY);
    ILI9486_FillRect(37,  157, 408, 98,           CONSOLE_GRAY);

    /* ТОНКА БІЛА РАМКА ГОДИННИКА RTC У ВЕРХНЬОМУ КУТКУ */
    ILI9486_FillRect(360, 16, 102, 1,             ILI9486_WHITE);
    ILI9486_FillRect(360, 33, 102, 1,             ILI9486_WHITE);
    ILI9486_FillRect(360, 16, 1,   18,             ILI9486_WHITE);
    ILI9486_FillRect(462, 16, 1,   18,             ILI9486_WHITE);

    uint8_t rx_button = 0;
    uint32_t active_mode_code = 999;

    uint16_t last_width = 2;
    uint8_t last_displayed_mode = 0;
    uint8_t last_filter_displayed = 99;

    char time_str_buffer[16];
    uint8_t last_seconds_recorded = 99;
    uint16_t last_fat_user_state = 0xFFFF; // Для відстеження змін у логгері пам'яті

    static HPF_State_t hpf_spec = {0, 0};
    static LPF_State_t lpf_spec = {0};
    static Notch_State_t notch_spec = {0, 0, 0, 0};

    while(1) {
        if (hButtonQueueHandle != NULL) {
            osStatus_t status = osMessageQueueGet(hButtonQueueHandle, &rx_button, NULL, 10);
            if (status == osOK) {
                if (rx_button == 1)      { active_mode_code = 999; system_audio_mode = 0; }
                else if (rx_button == 2) { active_mode_code = 777; system_audio_mode = 1; }
                else if (rx_button == 3) { active_mode_code = 666; system_audio_mode = 2; }
                else if (rx_button == 4) { active_mode_code = 888; system_audio_mode = 0; }
            }
        }

        /* ОНОВЛЕННЯ ГОДИННИКА RTC */
        RTC_TimeTypeDef sTime = {0};
        RTC_DateTypeDef sDate = {0};
        HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
        HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

        if (sTime.Seconds != last_seconds_recorded) {
            last_seconds_recorded = sTime.Seconds;
            sprintf(time_str_buffer, "%02d:%02d:%02d", sTime.Hours, sTime.Minutes, sTime.Seconds);
            ILI9486_DrawString(372, 19, time_str_buffer, &Font_8x12, 1, ILI9486_YELLOW, ILI9486_BLACK);
        }

        // ====================================================================
        // ТЗ ФІКС: ДЕКОДУВАННЯ ПЕРЕМЕННОЇ FAT_USER ТА ВИВІД ЧЕРВОНИМ ШРИФТОМ ЗВЕРХУ ДОНИЗУ
        // ====================================================================
        if (FAT_USER != last_fat_user_state) {
            last_fat_user_state = FAT_USER;

            // Очищаємо внутрішню область біло-сірого консольного поля подій
            ILI9486_FillRect(277, 47, 190, 93, LOG_BG_LIGHTGRAY);

            uint16_t lines_y = 52; // Стартова координата Y для першого рядка подій

            if (FAT_USER & EV_F_MOUNT) {
                ILI9486_DrawString(282, lines_y, "-> f_mount", &Font_8x12, 1, ILI9486_RED, LOG_BG_LIGHTGRAY);
                lines_y += 11;
            }
            if (FAT_USER & EV_DISK_MOUNTED) {
                ILI9486_DrawString(282, lines_y, "-> DISK OK", &Font_8x12, 1, ILI9486_RED, LOG_BG_LIGHTGRAY);
                lines_y += 11;
            }
            if (FAT_USER & EV_F_OPEN) {
                ILI9486_DrawString(282, lines_y, "-> f_open", &Font_8x12, 1, ILI9486_RED, LOG_BG_LIGHTGRAY);
                lines_y += 11;
            }
            if (FAT_USER & EV_F_WRITE) {
                ILI9486_DrawString(282, lines_y, "-> f_write", &Font_8x12, 1, ILI9486_RED, LOG_BG_LIGHTGRAY);
                lines_y += 11;
            }
            if (FAT_USER & EV_BUF_READY) {
                ILI9486_DrawString(282, lines_y, "-> BUF_READY", &Font_8x12, 1, ILI9486_RED, LOG_BG_LIGHTGRAY);
                lines_y += 11;
            }
            if (FAT_USER & EV_F_CLOSE) {
                ILI9486_DrawString(282, lines_y, "-> f_close", &Font_8x12, 1, ILI9486_RED, LOG_BG_LIGHTGRAY);
                lines_y += 11;
            }

            // Якщо активовано біт апаратної помилки, виводимо її точний цифровий код
            if (FAT_USER & EV_ERROR_OCCURRED) {
                char err_txt_buf[20];
                sprintf(err_txt_buf, "ERR CODE: %d", FAT_ERROR_CODE);
                ILI9486_DrawString(282, lines_y, err_txt_buf, &Font_8x12, 1, ILI9486_RED, LOG_BG_LIGHTGRAY);
                ILI9486_DrawString(110, 80, "HAL CRASH RESET", &Font_8x12, 1, ILI9486_RED, ILI9486_BLACK);

            }
        }

        uint16_t current_width = (current_uv_level * 406) / 2200;
        if (current_width > 406) current_width = 406;

        // --- РЕЖИМ 888: 7-СМУГОВИЙ АНАЛІЗАТОР СПЕКТРА (ЧИСТИЙ СИГНАЛ АЦП) ---
        if (active_mode_code == 888) {
            if (last_displayed_mode != 1) {
                ILI9486_FillRect(110, 80, 160, 15, ILI9486_BLACK);
                ILI9486_FillRect(110, 100, 160, 15, ILI9486_BLACK);

                ILI9486_DrawString(110, 80,  "7-BAND ANALYSER", &Font_8x12, 1, ILI9486_MAGENTA, ILI9486_BLACK);
                ILI9486_DrawString(110, 100, "FFT / GOERTZEL  ", &Font_8x12, 1, ILI9486_CYAN,  ILI9486_BLACK);

                ILI9486_FillRect(37, 157, 408, 98, CONSOLE_GRAY);

                ILI9486_FillRect(35, 260, 420, 15, ILI9486_BLACK);
                ILI9486_DrawString(38,  260, "60",   &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);
                ILI9486_DrawString(93,  260, "125",  &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);
                ILI9486_DrawString(148, 260, "250",  &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);
                ILI9486_DrawString(203, 260, "500",  &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);
                ILI9486_DrawString(258, 260, "1K",   &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);
                ILI9486_DrawString(313, 260, "2K",   &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);
                ILI9486_DrawString(368, 260, "4K",   &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);

                last_displayed_mode = 1;
                last_filter_displayed = 99;
            }

            extern uint16_t adc_dma_buffer[];
            extern void Calculate_Spectrum_7Bins(const uint16_t *adc_samples, uint8_t *bars_out);

            uint8_t spectrum_bars[7] = {0};
            static uint8_t prev_bars[7] = {0};

            // Передаємо напряму 512 сирих семплів АЦП без випрямлення (DC прибирається всередині функції)
            Calculate_Spectrum_7Bins(adc_dma_buffer, spectrum_bars);

            for (uint8_t b = 0; b < 7; b++) {
                uint8_t h = spectrum_bars[b];
                if (h > 90) h = 90;
                uint8_t prev_h = prev_bars[b];
                uint16_t x_pos = 40 + (b * 55);

                if (h > prev_h) {
                    ILI9486_FillRect(x_pos, 254 - h, 30, h - prev_h, ILI9486_MAGENTA);
                } else if (h < prev_h) {
                    ILI9486_FillRect(x_pos, 254 - prev_h, 30, prev_h - h, CONSOLE_GRAY);
                }
                prev_bars[b] = h;
            }
        }


        /* ========================================================================== */
        /*   ФАЙЛ: Core/Src/GraphicsTask.c — ЧАСТИНА 2                                */
        /* ========================================================================== */

                // --- РЕЖИМ 777: ЗАПИС НА USB ФЛЕШКУ (ЧЕРВОНИЙ VU-МЕТР НА СІРОМУ) ---
                else if (active_mode_code == 777) {
                    if (last_displayed_mode != 3) {
                        ILI9486_FillRect(110, 80, 160, 15, ILI9486_BLACK);
                        ILI9486_FillRect(110, 100, 160, 15, ILI9486_BLACK);

                        ILI9486_DrawString(110, 80,  "STREAM RECORD", &Font_8x12, 1, ILI9486_RED,   ILI9486_BLACK);
                        ILI9486_DrawString(110, 100, "USB MASS EXT", &Font_8x12, 1, ILI9486_RED,   ILI9486_BLACK);

                        ILI9486_FillRect(37, 157, 408, 98, CONSOLE_GRAY);
                        if (last_displayed_mode == 1) ILI9486_FillRect(35, 260, 420, 15, ILI9486_BLACK);

                        last_width = 2;
                        last_displayed_mode = 3;
                        last_filter_displayed = 99;
                    }

                    if (current_width > last_width) {
                        ILI9486_FillRect(37 + last_width, 190, current_width - last_width, 30, ILI9486_RED);
                    } else if (current_width < last_width) {
                        ILI9486_FillRect(37 + current_width, 190, last_width - current_width, 30, CONSOLE_GRAY);
                    }
                    last_width = current_width;
                }

                // --- РЕЖИМ 999: РЕАЛЬНИЙ МІКРОФОН НА ЦАП (LIVE) ---
                else if (active_mode_code == 999) {
                    if (last_displayed_mode != 2) {
                        ILI9486_FillRect(110, 80, 160, 15, ILI9486_BLACK);
                        ILI9486_FillRect(110, 100, 160, 15, ILI9486_BLACK);

                        ILI9486_DrawString(110, 80,  "MIC PASSTHRU", &Font_8x12, 1, ILI9486_GREEN, ILI9486_BLACK);
                        ILI9486_DrawString(110, 100, "ANALOG 16KHZ", &Font_8x12, 1, ILI9486_BLUE,  ILI9486_BLACK);

                        ILI9486_FillRect(37, 157, 408, 98, CONSOLE_GRAY);
                        if (last_displayed_mode == 1) ILI9486_FillRect(35, 260, 420, 15, ILI9486_BLACK);

                        last_width = 2;
                        last_displayed_mode = 2;
                        last_filter_displayed = 99;
                    }

                    if (current_width > last_width) {
                        ILI9486_FillRect(37 + last_width, 190, current_width - last_width, 30, ILI9486_GREEN);
                    } else if (current_width < last_width) {
                        ILI9486_FillRect(37 + current_width, 190, last_width - current_width, 30, CONSOLE_GRAY);
                    }
                    last_width = current_width;
                }

                // --- РЕЖИМ 666: АПАРАТНЕ ВІДТВОРЕННЯ (БЛАКИТНИЙ VU-МЕТР НА СІРОМУ) ---
                else if (active_mode_code == 666) {
                    if (last_displayed_mode != 4) {
                        ILI9486_FillRect(110, 80, 160, 15, ILI9486_BLACK);
                        ILI9486_FillRect(110, 100, 160, 15, ILI9486_BLACK);

                        ILI9486_DrawString(110, 80,  "WAVE PLAYER ", &Font_8x12, 1, ILI9486_CYAN,  ILI9486_BLACK);
                        ILI9486_DrawString(110, 100, "FAT32 FS EXT", &Font_8x12, 1, ILI9486_CYAN,  ILI9486_BLACK);

                        ILI9486_FillRect(37, 157, 408, 98, CONSOLE_GRAY);
                        if (last_displayed_mode == 1) ILI9486_FillRect(35, 260, 420, 15, ILI9486_BLACK);

                        last_width = 2;
                        last_displayed_mode = 4;
                        last_filter_displayed = 99;
                    }

                    if (current_width > last_width) {
                        ILI9486_FillRect(37 + last_width, 190, current_width - last_width, 30, ILI9486_CYAN);
                    } else if (current_width < last_width) {
                        ILI9486_FillRect(37 + current_width, 190, last_width - current_width, 30, CONSOLE_GRAY);
                    }
                    last_width = current_width;
                }

                // ====================================================================
                //  ДИНАМІЧНЕ ОНОВЛЕННЯ НАЗВИ ФІЛЬТРА У ВЕРТИКАЛЬНОМУ РЯДКУ PARAM (Y = 120)
                // ====================================================================
                if (current_filter_type != last_filter_displayed) {
                    last_filter_displayed = current_filter_type;
                    ILI9486_FillRect(110, 120, 160, 15, ILI9486_BLACK); // Обмежено ширину затирання, щоб не стерти логгер праворуч!

                    if (current_filter_type == 0) {
                        ILI9486_DrawString(110, 120, "0:BYPASS (NO FILT)", &Font_8x12, 1, ILI9486_WHITE, ILI9486_BLACK);
                    }
                    else if (current_filter_type == 1) {
                        ILI9486_DrawString(110, 120, "1:HPF (CUT 300Hz) ", &Font_8x12, 1, ILI9486_GREEN, ILI9486_BLACK);
                    }
                    else if (current_filter_type == 2) {
                        ILI9486_DrawString(110, 120, "2:LPF (CUT HIGH)  ", &Font_8x12, 1, ILI9486_YELLOW, ILI9486_BLACK);
                    }
                    else if (current_filter_type == 3) {
                        ILI9486_DrawString(110, 120, "3:HPF + NOTCH 50Hz", &Font_8x12, 1, ILI9486_CYAN, ILI9486_BLACK);
                    }
                }

                osDelay(15);
            }
        }
