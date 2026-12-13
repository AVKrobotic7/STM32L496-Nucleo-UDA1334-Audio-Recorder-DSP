/*
 * AudioTask.c
 *
 *  Created on: 14 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

/* ========================================================================== */
/*   ФАЙЛ: Core/Src/AudioTask.c — ЧАСТИНА 1 із 2                              */
/* ========================================================================== */

#include "main.h"
#include "cmsis_os2.h"
#include "fatfs.h"
#include "ILI9486.h"
#include "font.h"
#include <string.h>
#include "AudioTask.h"
#include "gpio.h"
#include "tim.h"
#include "rtc.h"
#include "fat_logger.h"
#include "audio_filters.h"
#include "usb_host.h"
#include <stdio.h>

#define AUDIO_BUF_SIZE     1024 // Подвійний буфер АЦП (по 512 моно-семплів на половину)
#define USB_REC_BUF_SIZE   2048 // Подвійний буфер запису на флешку: 2 банки по 1024 семпла (2048 байт)

uint16_t adc_dma_buffer[AUDIO_BUF_SIZE];
int16_t  sai_dma_buffer[AUDIO_BUF_SIZE * 2]; // Стерео-буфер для ЦАП UDA1334 (Left + Right)
int16_t  rec_pcm_buffer[USB_REC_BUF_SIZE];   // 2048 слів = 4096 байт (2 банки по 2048 байт)

static volatile uint32_t rec_write_idx = 0;
static int32_t hpf_dac_in = 0, hpf_dac_out = 0; // Єдиний фільтр без розриву фази на стиках

/* Бінарний семафор FreeRTOS для миттєвого пробудження запису з переривання DMA */
osSemaphoreId_t hAudioDmaSem = NULL;

/* Прапорець примусового таймауту від незалежної задачі StartDefaultTask (freertos.c) */
volatile uint8_t force_stop_usb_timeout = 0;

/* Зовнішні змінні з main.c та інших модулів */
extern volatile uint16_t global_active_button;
extern RTC_HandleTypeDef hrtc;
extern ApplicationTypeDef Appli_state;

volatile uint8_t current_screen = 1;
volatile uint8_t is_recording = 0;
volatile uint32_t record_counter_ms = 0;
volatile uint16_t current_uv_level = 0;
char g_last_wav_filename[24] = "RECORD.WAV";

FIL usb_audio_file;
UINT bytes_processed;

/* Прапорець готовності банку пам'яті для дискового потоку */
volatile uint8_t usb_write_bank_ready = 0;

/* СТАТИЧНІ СТРУКТУРИ ІСТОРІЇ ФІЛЬТРІВ ДЛЯ ОБОХ БАНКІВ RAM */
static HPF_State_t hpf_half = {0, 0};
static LPF_State_t lpf_half = {0};
static Notch_State_t notch_half = {0, 0, 0, 0};

static HPF_State_t hpf_cplt = {0, 0};
static LPF_State_t lpf_cplt = {0};
static Notch_State_t notch_cplt = {0, 0, 0, 0};

/**
  * @brief  Допоміжна функція генерації WAV заголовка для 16кГц / 16-біт / Моно
  */
void Write_Wav_Header_16k(FIL* file, uint32_t data_size) {
    uint8_t header[44];
    uint32_t total_size = data_size + 36;
    uint32_t byte_rate = 16000 * 1 * 2; // Fs * Channels * (Bits/8)

    memcpy(header, "RIFF", 4);
    memcpy(header + 4, &total_size, 4);
    memcpy(header + 8, "WAVE", 4);
    memcpy(header + 12, "fmt ", 4);

    uint32_t subchunk1_size = 16;
    uint16_t audio_format = 1;  // PCM
    uint16_t num_channels = 1;  // Моно за замовчуванням
    uint32_t sample_rate = 16000;
    uint16_t block_align = 2;
    uint16_t bits_per_sample = 16;

    memcpy(header + 16, &subchunk1_size, 4);
    memcpy(header + 20, &audio_format, 2);
    memcpy(header + 22, &num_channels, 2);
    memcpy(header + 24, &sample_rate, 4);
    memcpy(header + 28, &byte_rate, 4);
    memcpy(header + 32, &block_align, 2);
    memcpy(header + 34, &bits_per_sample, 2);
    memcpy(header + 36, "data", 4);
    memcpy(header + 40, &data_size, 4);

    UINT bw;
    f_lseek(file, 0);
    f_write(file, header, 44, &bw);
}

/**
  * @brief  Головна задача FreeRTOS для обробки звуку та стрімінгу секторів на USB
  */
void StartAudioTask(void *argument) {
    (void)argument;

    extern ADC_HandleTypeDef hadc1;
    extern SAI_HandleTypeDef hsai_BlockA1;
    extern TIM_HandleTypeDef htim2;
    extern USBH_HandleTypeDef hUsbHostFS;
    extern void MX_DriverVbusFS(uint8_t state);

    static FATFS fs_disk;
    char full_filepath[32];
    uint8_t last_sec_shown = 255;

    if (hAudioDmaSem == NULL) {
        hAudioDmaSem = osSemaphoreNew(1, 0, NULL);
    }

    HAL_TIM_Base_Start(&htim2);
    usb_write_bank_ready = 0;

    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_dma_buffer, AUDIO_BUF_SIZE);
    HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)sai_dma_buffer, AUDIO_BUF_SIZE * 2);

    FRESULT res = FR_OK;
    uint32_t total_recorded_bytes = 0;
    uint8_t file_is_open = 0;
    extern volatile uint8_t system_audio_mode;

    for(;;) {
        /* ==================================================================== */
        /* КРОК 1: ВМИКАЄМО ЖИВЛЕННЯ ФЛЕШКИ, ЧЕКАЄМО 1.5 СЕК, ПЕРЕВІРЯЄМО DISK  */
        /* ==================================================================== */
        if (system_audio_mode == 1) {
            current_screen = 2;

            if (is_recording == 0 && file_is_open == 0) {
                FatLogger_LogEvent(0, 0);

                // 1. Вмикаємо живлення +5V на флешку (PG6) та запускаємо USB-хост
                ILI9486_FillRect(277, 47, 190, 93, 0xD6BA);
                ILI9486_DrawString(285, 52, "USB POWER ON...", &Font_8x12, 1, ILI9486_RED, 0xD6BA);

                MX_DriverVbusFS(1);
                USBH_Start(&hUsbHostFS);

                // 2. Чекаємо 1.5 сек на стабілізацію живлення та визначення флешки
                uint8_t usb_ready = 0;
                for (uint8_t w = 0; w < 30; w++) {
                    osDelay(50);
                    if (Appli_state == APPLICATION_READY && w >= 20) {
                        usb_ready = 1;
                        break;
                    }
                    if (system_audio_mode != 1) break;
                }

                if (system_audio_mode != 1) {
                    USBH_Stop(&hUsbHostFS);
                    MX_DriverVbusFS(0);
                    ILI9486_FillRect(277, 47, 190, 93, 0xD6BA);
                    continue;
                }

                if (!usb_ready) {
                    FatLogger_LogEvent(EV_ERROR_OCCURRED, 99);
                    USBH_Stop(&hUsbHostFS);
                    MX_DriverVbusFS(0);
                    system_audio_mode = 3;
                    continue;
                }

                ILI9486_FillRect(277, 47, 190, 93, 0xD6BA);

                // 3. Зчитуємо час RTC та монтуємо диск
                RTC_TimeTypeDef sTime = {0};
                RTC_DateTypeDef sDate = {0};
                HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
                HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

                sprintf(g_last_wav_filename, "AUD%02d%02d.WAV", sTime.Hours, sTime.Minutes);
                sprintf(full_filepath, "%s%s", USBHPath, g_last_wav_filename);

                FatLogger_LogEvent(EV_F_MOUNT, 0);
                res = f_mount(&fs_disk, (TCHAR const*)USBHPath, 1);

                if (res == FR_OK) {
                    FatLogger_LogEvent(EV_DISK_MOUNTED, 0);

                    FatLogger_LogEvent(EV_F_OPEN, 0);
                    res = f_open(&usb_audio_file, full_filepath, FA_CREATE_ALWAYS | FA_WRITE);

                    if (res == FR_OK) {
                        Write_Wav_Header_16k(&usb_audio_file, 0);
                        f_lseek(&usb_audio_file, 44);

                        // На час запису на USB тимчасово зупиняємо DMA навушників для розвантаження шини
                        HAL_SAI_DMAStop(&hsai_BlockA1);

                        total_recorded_bytes = 0;
                        rec_write_idx = 0;
                        usb_write_bank_ready = 0;
                        force_stop_usb_timeout = 0;
                        last_sec_shown = 255;
                        file_is_open = 1;
                        is_recording = 1;
                    } else {
                        FatLogger_LogEvent(EV_F_OPEN, (uint8_t)res);
                        f_mount(NULL, (TCHAR const*)USBHPath, 0);
                        USBH_Stop(&hUsbHostFS);
                        MX_DriverVbusFS(0);
                        system_audio_mode = 3;
                    }
                } else {
                    FatLogger_LogEvent(EV_F_MOUNT, (uint8_t)res);
                    USBH_Stop(&hUsbHostFS);
                    MX_DriverVbusFS(0);
                    system_audio_mode = 3;
                }
            }
        }
/* --- КІНЕЦЬ ЧАСТИНИ 1 із 2 (Далі вставляти ЧАСТИНУ 2 із 2) --- */
        /* ========================================================================== */
        /*   ФАЙЛ: Core/Src/AudioTask.c — ЧАСТИНА 2 із 2                              */
        /* ========================================================================== */

                /* ==================================================================== */
                /* КРОК 2: ПОТОКОВИЙ ЗАПИС ПО 2048 БАЙТ ТА ЗВОРОТНИЙ ВІДЛІК НА ЕКРАНІ  */
                /* ==================================================================== */
                if (is_recording == 1 && file_is_open == 1) {

                    // Виводимо зворотний відлік секунд (5..0 SEC) прямо під час запису
                    uint8_t sec_left = (total_recorded_bytes >= 160000) ? 0 : (5 - (total_recorded_bytes / 32000));
                    if (sec_left != last_sec_shown && force_stop_usb_timeout == 0) {
                        last_sec_shown = sec_left;
                        char rec_str[24];
                        sprintf(rec_str, "REC LEFT: %d S", sec_left);
                        ILI9486_FillRect(277, 47, 190, 26, 0xD6BA);
                        ILI9486_DrawString(285, 52, rec_str, &Font_8x12, 1, ILI9486_RED, 0xD6BA);
                    }

                    if (osSemaphoreAcquire(hAudioDmaSem, 100) == osOK) {
                        uint8_t bank = usb_write_bank_ready;
                        usb_write_bank_ready = 0;

                        if (bank == 1 && force_stop_usb_timeout == 0) {
                            res = f_write(&usb_audio_file, (uint8_t*)&rec_pcm_buffer[0], 2048, &bytes_processed);
                            if (res == FR_OK) total_recorded_bytes += bytes_processed;
                        }
                        else if (bank == 2 && force_stop_usb_timeout == 0) {
                            res = f_write(&usb_audio_file, (uint8_t*)&rec_pcm_buffer[USB_REC_BUF_SIZE / 2], 2048, &bytes_processed);
                            if (res == FR_OK) total_recorded_bytes += bytes_processed;
                        }
                    }

                    /* ================================================================ */
                    /* КРОК 3: ФІНІШ НА 5 СЕКУНДАХ (160000 БАЙТ) АБО ПО СТОП / ТАЙМАУТУ  */
                    /* ================================================================ */
                    if (system_audio_mode != 1 || res != FR_OK || total_recorded_bytes >= 160000 || force_stop_usb_timeout == 1) {
                        is_recording = 0;

                        FatLogger_LogEvent(EV_F_CLOSE, (res != FR_OK) ? (uint8_t)res : 0);

                        if (force_stop_usb_timeout == 0 && res == FR_OK) {
                            Write_Wav_Header_16k(&usb_audio_file, total_recorded_bytes);
                            f_sync(&usb_audio_file);
                            f_close(&usb_audio_file);
                        }

                        // Повністю відмонтовуємо диск, зупиняємо USB та ВИМИКАЄМО ЖИВЛЕННЯ флешки!
                        f_mount(NULL, (TCHAR const*)USBHPath, 0);
                        osDelay(30);
                        USBH_Stop(&hUsbHostFS);
                        MX_DriverVbusFS(0); // Вимикаємо +5V на PG6 -> система миттєво оживає!

                        // Відновлюємо звук на навушники UDA1334 після завершення запису
                        memset(sai_dma_buffer, 0, sizeof(sai_dma_buffer));
                        HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)sai_dma_buffer, AUDIO_BUF_SIZE * 2);

                        file_is_open = 0;
                        rec_write_idx = 0;
                        force_stop_usb_timeout = 0;
                        last_sec_shown = 255;
                        current_screen = 1;
                        system_audio_mode = (res != FR_OK && force_stop_usb_timeout == 0) ? 3 : 0;
                    }
                }
                else {
                    usb_write_bank_ready = 0;
                    osDelay(10);
                }
            }
        }

        /* ========================================================================== */
        /*   КРУГОВІ КОЛЛБЕКИ DMA PING-PONG (12-BIT ADC -> 16-BIT STEREO UDA1334)     */
        /* ========================================================================== */

        static inline void Process_Audio_Block(uint32_t start_idx, uint32_t end_idx, HPF_State_t *hpf, LPF_State_t *lpf, Notch_State_t *notch) {
            uint32_t sum = 0;

            for (uint32_t i = start_idx; i < end_idx; i++) {
                int16_t raw_val = (int16_t)adc_dma_buffer[i] - 2048;

                // Посилений зріз низьких частот (215/256) прибирає пульсації живлення від флешки ("вертоліт")
                int32_t clean_ac = ((hpf_dac_out * 215) >> 8) + (raw_val - hpf_dac_in);
                hpf_dac_in = raw_val;
                hpf_dac_out = clean_ac;

                int32_t pcm32 = clean_ac * 14;
                if (pcm32 > 30000)  pcm32 = 30000;
                if (pcm32 < -30000) pcm32 = -30000;
                int16_t pcm16 = (int16_t)pcm32;

                if (is_recording == 1) {
                    rec_pcm_buffer[rec_write_idx++] = pcm16;
                    if (rec_write_idx == USB_REC_BUF_SIZE / 2) {
                        usb_write_bank_ready = 1;
                        if (hAudioDmaSem != NULL) osSemaphoreRelease(hAudioDmaSem);
                    } else if (rec_write_idx >= USB_REC_BUF_SIZE) {
                        usb_write_bank_ready = 2;
                        rec_write_idx = 0;
                        if (hAudioDmaSem != NULL) osSemaphoreRelease(hAudioDmaSem);
                    }
                } else {
                    sai_dma_buffer[i * 2]     = pcm16;
                    sai_dma_buffer[i * 2 + 1] = pcm16;

                    int16_t filtered_val = Audio_Filter_Execute(raw_val, hpf, lpf, notch);
                    if (filtered_val > 2047)  filtered_val = 2047;
                    if (filtered_val < -2048) filtered_val = -2048;
                    sum += (filtered_val < 0) ? -filtered_val : filtered_val;
                }
            }

            if (is_recording == 0) {
                current_uv_level = sum / (AUDIO_BUF_SIZE / 2);
            }
        }

        void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc) {
            (void)hadc;
            HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_SET);
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET);

            Process_Audio_Block(0, AUDIO_BUF_SIZE / 2, &hpf_half, &lpf_half, &notch_half);
        }

        void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc) {
            (void)hadc;
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_SET);
            HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);

            Process_Audio_Block(AUDIO_BUF_SIZE / 2, AUDIO_BUF_SIZE, &hpf_cplt, &lpf_cplt, &notch_cplt);
        }
        /* --- КІНЕЦЬ ФАЙЛУ AudioTask.c (ЧАСТИНА 2 із 2) --- */
