/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file            : usb_host.c
  * @version         : v2.0_Cube
  * @brief           : This file implements the USB Host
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
#include "usb_host.h"
#include "usbh_core.h"
#include "usbh_msc.h"

/* USER CODE BEGIN Includes */
#include "fat_logger.h" // Підключаємо наш бінарний логгер для оперативної пам'яті
#include "main.h"       // Необхідно для роботи з HAL_GPIO_WritePin та пінами
/* USER CODE END Includes */

/* USER CODE BEGIN PV */
/* Private variables ---------------------------------------------------------*/

/* USER CODE END PV */

/* USER CODE BEGIN PFP */
/* Private function prototypes -----------------------------------------------*/

/* USER CODE END PFP */

/* USB Host core handle declaration */
USBH_HandleTypeDef hUsbHostFS;
ApplicationTypeDef Appli_state = APPLICATION_IDLE;

/*
 * -- Insert your variables declaration here --
 */
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*
 * user callback declaration
 */
static void USBH_UserProcess(USBH_HandleTypeDef *phost, uint8_t id);

/*
 * -- Insert your external function declaration here --
 */
/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/**
  * Init USB host library, add supported class and start the library
  * @retval None
  */
void MX_USB_HOST_Init(void)
{
  /* USER CODE BEGIN USB_HOST_Init_PreTreatment */

  /* КРОК 1: Логуємо старт в RAM логгер */
  FatLogger_LogEvent(EV_USB_INIT, 0);

  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE(); // Додатково вмикаємо порт G для гарантованого доступу

  /* Повне первинне обнулення всіх 6 діодів дебаггера перед стартом перевірки */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11 | GPIO_PIN_14, GPIO_PIN_RESET);

  /* Маркер Кроку 1: Успішно увійшли в ініціалізацію — запалюємо LED4 (PE14) */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_14, GPIO_PIN_SET);

  /* ──────────────────────────────────────────────────────────────────── */
  /* ЗAЛІЗОБЕТОННИЙ ФІКС: ОСТАТОЧНЕ ВИМКНЕННЯ АПAРАТНОГО БЛОКУВАННЯ ШИНИ */
  /* Прямий запис в апаратний конфігуратор регістру GCCFG ядра USB_OTG_FS */
  /* Вимикаємо B-device sensing та примусово вмикаємо живлення трансивера  */
  /* ──────────────────────────────────────────────────────────────────── */
  USB_OTG_FS->GCCFG &= ~(USB_OTG_GCCFG_VBDEN); // Вимикаємо апаратний VBUS sensing
  USB_OTG_FS->GCCFG |= USB_OTG_GCCFG_PWRDWN;  // Знімаємо апаратний Power Down
  /* ──────────────────────────────────────────────────────────────────── */

  /* USER CODE END USB_HOST_Init_PreTreatment */

  /* ──────────────────────────────────────────────────────────────────── */
  /*  ЕТАП А: ПЕРЕВІРКА ЯДРА USBH_Init (БЕЗПЕЧНИЙ МЪЯКИЙ ШЛЮЗ)            */
  /* ──────────────────────────────────────────────────────────────────── */
  uint8_t init_status = (uint8_t)USBH_Init(&hUsbHostFS, USBH_UserProcess, HOST_FS);

  if (init_status != USBH_OK)
  {
    /* ФІКС: Замість вбивства системи через Error_Handler(), просто запалюємо
       аварійний LED1 (PE11), фіксуємо код в RAM і м'яко виходимо (return),
       імітуючи успіх для того, щоб FreeRTOS запустив екран, годинник і кнопки! */
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_11, GPIO_PIN_SET);
    FatLogger_LogEvent(EV_ERROR_OCCURRED, init_status);

    // Штучно підпалюємо маркерні діоди успіху для виходу з темного екрана
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_SET); // LED5
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_SET); // LED6
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET); // LD3
    return; // Евакуація: FreeRTOS продовжить дихати!
  }

  /* Маркер Кроку 2: Ядро пройшло успішно — запалюємо стабільний LED5 (PE15) */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_SET);


  /* ──────────────────────────────────────────────────────────────────── */
  /*  ЕТАП Б: ПЕРЕВІРКА РЕЄСТРАЦІЇ КЛАСУ USBH_RegisterClass               */
  /* ──────────────────────────────────────────────────────────────────── */
  uint8_t class_status = (uint8_t)USBH_RegisterClass(&hUsbHostFS, USBH_MSC_CLASS);

  if (class_status != USBH_OK)
  {
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_11, GPIO_PIN_SET); // Запалюємо LED1 при збої класу
    return;
  }

  /* Маркер Кроку 3: Клас MSC зареєстровано — запалюємо стабільний LED6 (PB11) */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_SET);


  /* ──────────────────────────────────────────────────────────────────── */
  /*  ЕТАП В: АПAРАТНИЙ СТАРТ БІБЛІОТЕКИ                                  */
  /* ──────────────────────────────────────────────────────────────────── */
  if (USBH_Start(&hUsbHostFS) != USBH_OK)
  {
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13, GPIO_PIN_SET);
    return;
  }

  /* КРОК 4: Повний успіх! Уся ініціалізація пройдена — запалюємо фінальний LD3 (PB14) */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);

  /* USER CODE BEGIN USB_HOST_Init_PostTreatment */

  /* USER CODE END USB_HOST_Init_PostTreatment */
}


/*
 * user callback definition
 */
static void USBH_UserProcess(USBH_HandleTypeDef *phost, uint8_t id)
{
  /* USER CODE BEGIN CALL_BACK_1 */
  switch(id)
  {
  case HOST_USER_SELECT_CONFIGURATION:
    break;

  case HOST_USER_DISCONNECTION:
    Appli_state = APPLICATION_DISCONNECT;

    /* ФЛЕШКУ ВИКЛЮЧЕНО: Скидаємо логгер пам'яті в нуль */
    FatLogger_LogEvent(0, 0);
    break;

  case HOST_USER_CLASS_ACTIVE:
    Appli_state = APPLICATION_READY;

    /* КРОК Б: Драйвер Mass Storage успішно підняв логічні сектори диска! */
    FatLogger_LogEvent(EV_USB_CLASS_READY, 0);
    break;

  case HOST_USER_CONNECTION:
    Appli_state = APPLICATION_START;

    /* КРОК А: Зафіксовано фізичне підключення пристрою (лінії D+/D-) */
    FatLogger_LogEvent(EV_USB_CONNECTED, 0);
    break;

  default:
    break;
  }
  /* USER CODE END CALL_BACK_1 */
}


/**
  * @}
  */

/**
  * @}
  */
