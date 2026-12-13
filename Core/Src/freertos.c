/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"
#include "gpio.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usbh_core.h"

/* Явно декларуємо прототип функції для компилятора, щоб зняти warning implicit declaration */
extern USBH_StatusTypeDef USBH_Process(USBH_HandleTypeDef *phost);
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 1024 * 4,
  //.priority = (osPriority_t) osPriorityLow,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for AnalogMIC */
osThreadId_t AnalogMICHandle;
const osThreadAttr_t AnalogMIC_attributes = {
  .name = "AnalogMIC",
  .stack_size = 4096 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for vDisplay */
osThreadId_t vDisplayHandle;
const osThreadAttr_t vDisplay_attributes = {
  .name = "vDisplay",
  .stack_size = 2048 * 4, // Наш захищений великий стек на 8 КБ
  /* БУЛО: .priority = (osPriority_t) osPriorityLow, */
  /* СТАЛО: Даємо нормальний пріоритет графічному потоку */
  //.priority = (osPriority_t) osPriorityNormal,
  .priority = (osPriority_t) osPriorityBelowNormal,
};

/* Definitions for KayBoard */
osThreadId_t KayBoardHandle;
const osThreadAttr_t KayBoard_attributes = {
  .name = "KayBoard",
  .stack_size = 256 * 4,
  /* БУЛО: .priority = (osPriority_t) osPriorityLow, */
  /* СТАЛО: Піднімаємо пріоритет кнопок, щоб вони пробивали навантаження USB! */
  .priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for hButtonQueue */
osMessageQueueId_t hButtonQueueHandle;
const osMessageQueueAttr_t hButtonQueue_attributes = {
  .name = "hButtonQueue"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);
void StartTask04(void *argument);

extern void MX_USB_HOST_Init(void);
void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationStackOverflowHook(xTaskHandle xTask, signed char *pcTaskName);

/* USER CODE BEGIN 4 */
void vApplicationStackOverflowHook(xTaskHandle xTask, signed char *pcTaskName)
{
   /* Run time stack overflow checking is performed if
   configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2. This hook function is
   called if a stack overflow is detected. */
   (void)xTask;
   (void)pcTaskName;
}
/* USER CODE END 4 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of hButtonQueue */
  hButtonQueueHandle = osMessageQueueNew (16, sizeof(uint16_t), &hButtonQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of AnalogMIC */
  AnalogMICHandle = osThreadNew(StartTask02, NULL, &AnalogMIC_attributes);

  /* creation of vDisplay */
  vDisplayHandle = osThreadNew(StartTask03, NULL, &vDisplay_attributes);

  /* creation of KayBoard */
  KayBoardHandle = osThreadNew(StartTask04, NULL, &KayBoard_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* init code for USB_HOST */
  /* USER CODE BEGIN StartDefaultTask */

  // ====================================================================
  // ЕТАП 1: ЧЕКАЄМО СТАБІЛІЗАЦІЇ СИСТЕМИ (ЗАПУСК ЕКРАНА, ЗВУКУ, ГОДИННИКА)
  // ====================================================================
  /* Даємо FreeRTOS рівно 500 мілісекунд, щоб повністю розгорнути графіку,
     ініціалізувати RTC-час та запустити DMA мікрофона без конфліктів! */
  osDelay(500);
  MX_USB_HOST_Init();

  /* Зв'язуємо таску з апаратним об'єктом USB та функцією живлення VBUS (PG6) */
  extern USBH_HandleTypeDef hUsbHostFS;
  extern void MX_DriverVbusFS(uint8_t state);

    extern volatile uint8_t system_audio_mode;
    extern volatile uint8_t is_recording;
    extern volatile uint8_t force_stop_usb_timeout;

  /* Одразу зупиняємо USB та ВИМИКАЄМО живлення +5V на флешку до натискання кнопки запису */
  USBH_Stop(&hUsbHostFS);
  MX_DriverVbusFS(0);

  /* ІНДИКАЦІЯ: При попаданні в дефолтну задачу запалюємо LED1 (PE11) */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_11, GPIO_PIN_SET);
  uint32_t rec_elapsed_ms = 0;
  /* Infinite loop */
  for(;;)
  {
	  /* Незалежний контроль часу запису та примусове вимкнення живлення USB */
	      if (system_audio_mode == 1 || is_recording == 1) {
	          rec_elapsed_ms += 100;

	          // Через 7.5 секунд (1.5 сек старт + 6 сек запису) примусово вирубаємо живлення флешки!
	          if (rec_elapsed_ms >= 7500) {
	              is_recording = 0;
	              force_stop_usb_timeout = 1;
	              system_audio_mode = 0;

	              // Фізично знімаємо +5V з PG6 -> USB миттєво розблоковується!
	              MX_DriverVbusFS(0);
	              rec_elapsed_ms = 0;
	          }
	      } else {
	          rec_elapsed_ms = 0;
	      }

	      osDelay(100);
	    }
  /* USER CODE END StartDefaultTask */
}


/* USER CODE BEGIN Header_StartTask02 */
/**
* @brief Function implementing the AnalogMIC thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */

  /* ІНДИКАЦІЯ: При попаданні в задачу звуку запалюємо LED2 (PE12) */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_12, GPIO_PIN_SET);

  extern void StartAudioTask(void *argument);

  // Перенаправляємо виконання у наш звуковий рушій
  StartAudioTask(argument);

  for(;;) { osDelay(1); }
  /* USER CODE END StartTask02 */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the vDisplay thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */

  /* ІНДИКАЦІЯ: При попаданні в задачу екрана запалюємо LED3 (PE13) */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_13, GPIO_PIN_SET);

  // Перенаправляємо виконання CubeMX-таски у ваш графічний файл GraphicsTask.c
  extern void StartGraphicsTask(void *argument);
  StartGraphicsTask(argument);

  for(;;) { osDelay(1); }
  /* USER CODE END StartTask03 */
}

/* USER CODE BEGIN Header_StartTask04 */
/**
* @brief Function implementing the KayBoard thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask04 */
void StartTask04(void *argument)
{
  /* Експортуємо прототип з нашого нового окремого файлу */
  extern void StartButtonTask(void *argument);

  /* Передаємо керування в keypad_task.c */
  StartButtonTask(argument);

  for(;;) { osDelay(1); }
}


/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */


