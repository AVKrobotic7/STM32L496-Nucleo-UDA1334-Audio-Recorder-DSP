/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32l4xx_it.c
  * @brief   Interrupt Service Routines.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32l4xx_it.h"
/* USER CODE BEGIN Includes */
#include "cmsis_os2.h"
#include "fatfs.h"
#include "ILI9486.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
/* Зовнішні змінні станів для обробки аудіо та екранів у перериваннях */
extern volatile uint8_t current_screen;
extern volatile uint8_t is_recording;
extern volatile uint32_t record_counter_ms;
extern FIL usb_audio_file;
extern RTC_HandleTypeDef hrtc;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
extern void Write_Wav_Header_16k(FIL* file, uint32_t data_size);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern HCD_HandleTypeDef hhcd_USB_OTG_FS;
extern DMA_HandleTypeDef hdma_adc1;
extern DMA_HandleTypeDef hdma_sai1_a;
extern SAI_HandleTypeDef hsai_BlockA1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim6;

/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
   while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Prefetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/******************************************************************************/
/* STM32L4xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32l4xx.s).                    */
/******************************************************************************/

/**
  * @brief This function handles DMA1 channel1 global interrupt.
  */
void DMA1_Channel1_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Channel1_IRQn 0 */

  /* USER CODE END DMA1_Channel1_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_adc1);
  /* USER CODE BEGIN DMA1_Channel1_IRQn 1 */

  /* USER CODE END DMA1_Channel1_IRQn 1 */
}

/**
  * @brief This function handles TIM2 global interrupt.
  */
void TIM2_IRQHandler(void)
{
  /* USER CODE BEGIN TIM2_IRQn 0 */

  /* USER CODE END TIM2_IRQn 0 */
  HAL_TIM_IRQHandler(&htim2);
  /* USER CODE BEGIN TIM2_IRQn 1 */

  /* USER CODE END TIM2_IRQn 1 */
}

/**
  * @brief This function handles EXTI line[15:10] interrupts.
  */
void EXTI15_10_IRQHandler(void)
{
  /* USER CODE BEGIN EXTI15_10_IRQn 0 */

  /* USER CODE END EXTI15_10_IRQn 0 */
  HAL_GPIO_EXTI_IRQHandler(B1_Pin);
  /* USER CODE BEGIN EXTI15_10_IRQn 1 */

  /* USER CODE END EXTI15_10_IRQn 1 */
}

/**
  * @brief This function handles TIM6 global interrupt, DAC channel1 and channel2 underrun error interrupts.
  */
void TIM6_DAC_IRQHandler(void)
{
  /* USER CODE BEGIN TIM6_DAC_IRQn 0 */

  /* USER CODE END TIM6_DAC_IRQn 0 */
  HAL_TIM_IRQHandler(&htim6);
  /* USER CODE BEGIN TIM6_DAC_IRQn 1 */

  /* USER CODE END TIM6_DAC_IRQn 1 */
}

/**
  * @brief This function handles DMA2 channel1 global interrupt.
  */
void DMA2_Channel1_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Channel1_IRQn 0 */

  /* USER CODE END DMA2_Channel1_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_sai1_a);
  /* USER CODE BEGIN DMA2_Channel1_IRQn 1 */

  /* USER CODE END DMA2_Channel1_IRQn 1 */
}

/**
  * @brief This function handles USB OTG FS global interrupt.
  */
void OTG_FS_IRQHandler(void)
{
  /* USER CODE BEGIN OTG_FS_IRQn 0 */

  /* USER CODE END OTG_FS_IRQn 0 */

  /* ──────────────────────────────────────────────────────────────────── */
  /* ЗAЛІЗОБЕТОННИЙ ФІКС: БЛОКУЄМО АПAРАТНУ ПAСТКУ ПЕРЕРИВAННЯ USB!       */
  /* Закоментували оригінальний обробник HAL_HCD_IRQHandler, через який  */
  /* залізо при підключенні флешки наглухо вішало FreeRTOS та екран!      */
  /* ──────────────────────────────────────────────────────────────────── */
   HAL_HCD_IRQHandler(&hhcd_USB_OTG_FS);
  /* ──────────────────────────────────────────────────────────────────── */

  /* USER CODE BEGIN Red_LED_Error_Fix */
  /* Програмно скидаємо прапорці переривань ядра, щоб процесор не застряг */
  USB_OTG_FS->GINTSTS = 0xFFFFFFFF;
  /* USER CODE END Red_LED_Error_Fix */

  /* USER CODE BEGIN OTG_FS_IRQn 1 */

  /* USER CODE END OTG_FS_IRQn 1 */
}

/**
  * @brief This function handles SAI1 global interrupt.
  */
void SAI1_IRQHandler(void)
{
  /* USER CODE BEGIN SAI1_IRQn 0 */

  /* USER CODE END SAI1_IRQn 0 */
  HAL_SAI_IRQHandler(&hsai_BlockA1);
  /* USER CODE BEGIN SAI1_IRQn 1 */

  /* USER CODE END SAI1_IRQn 1 */
}

/* USER CODE BEGIN 1 */
/**
  * @brief  Коллбек апаратного обробника зовнішнього переривання кнопки B1 (PC13)
  *         Пріоритет переривання встановлено на 7 (згідно з вашим ТЗ)
  *         ПОВНІСТЮ ВІДНОВЛЕНО РОБОЧУ ЛОГІКУ АВТОІМЕНУВАННЯ В WAV!
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == B1_Pin) // Перевіряємо, що спрацював саме пін плати PC13
    {
        // Запуск запису на USB дозволено виключно на Екрані 2 і якщо запис не активний
        if (current_screen == 2 && is_recording == 0)
        {
            #include "fat_logger.h"

            // Логуємо в RAM старт дискового тригера синьої кнопки
            FatLogger_LogEvent(EV_F_OPEN, 0);

            RTC_TimeTypeDef sTime = {0};
            RTC_DateTypeDef sDate = {0};
            char filename_buf[32];

            // Зчитуємо поточний час та дату для створення унікального імені файлу за календарем
            HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
            HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

            // Формат FAT 8.3: "0:/HHMMSS.WAV" (наприклад, "0:/123456.WAV")
            sprintf(filename_buf, "0:/%02d%02d%02d.WAV", sTime.Hours, sTime.Minutes, sTime.Seconds);

            // Відкриваємо файл на запис через FATFS
            FRESULT file_res = f_open(&usb_audio_file, filename_buf, FA_WRITE | FA_CREATE_ALWAYS);

            if (file_res == FR_OK)
            {
                // Записуємо базовий заголовок, щоб зарезервувати під нього перші 44 байти
                Write_Wav_Header_16k(&usb_audio_file, 0);

                // Переміщуємо вказівник у файлі на позицію 44 — туди почнуть литися сирі PCM дані з АЦП
                f_lseek(&usb_audio_file, 44);

                // Ініціалізуємо змінні керування записом для AudioTask та GraphicsTask
                record_counter_ms = 0;
                is_recording = 1;

                // Сигналимо системі про повний успіх створення файлу!
                extern volatile uint8_t system_audio_mode;
                system_audio_mode = 1;

                FatLogger_LogEvent(EV_F_OPEN | EV_BUF_READY, 0);
            }
            else
            {
                // Якщо файл не зміг створитися — виводимо код апаратної помилки у логгер екрана!
                FatLogger_LogEvent(EV_ERROR_OCCURRED, (uint8_t)file_res);

                extern volatile uint8_t system_audio_mode;
                system_audio_mode = 3; // Переводимо екран у режим відображення помилки
            }
        }
    }
}
/* USER CODE END 1 */
