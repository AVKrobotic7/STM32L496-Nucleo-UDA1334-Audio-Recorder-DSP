/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usbh_diskio.c (based on usbh_diskio_template.c v2.0.2)
  * @brief   USB Host Disk I/O driver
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
/* USER CODE BEGIN firstSection */
/* can be used to modify / undefine following code or add new definitions */
/* USER CODE END firstSection */

/* Includes ------------------------------------------------------------------*/
#include "ff_gen_drv.h"
#include "usbh_diskio.h"

/* USER CODE BEGIN Includes */
#include "cmsis_os2.h" // ФІКС: Підключаємо для підтримки неблокуючих тактів osDelay
#include "usbh_msc.h"  // Доступ до низькорівневих BOT процесів
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/

#define USB_DEFAULT_BLOCK_SIZE 512

/* Private variables ---------------------------------------------------------*/
extern USBH_HandleTypeDef  hUSB_Host;

/* Private function prototypes -----------------------------------------------*/
DSTATUS USBH_initialize (BYTE);
DSTATUS USBH_status (BYTE);
DRESULT USBH_read (BYTE, BYTE*, DWORD, UINT);

#if _USE_WRITE == 1
  DRESULT USBH_write (BYTE, const BYTE*, DWORD, UINT);
#endif /* _USE_WRITE == 1 */

#if _USE_IOCTL == 1
  DRESULT USBH_ioctl (BYTE, BYTE, void*);
#endif /* _USE_IOCTL == 1 */

const Diskio_drvTypeDef  USBH_Driver =
{
  USBH_initialize,
  USBH_status,
  USBH_read,
#if  _USE_WRITE == 1
  USBH_write,
#endif /* _USE_WRITE == 1 */
#if  _USE_IOCTL == 1
  USBH_ioctl,
#endif /* _USE_IOCTL == 1 */
};

/* USER CODE BEGIN beforeFunctionSection */
/* can be used to modify / undefine following code or add new code */
/* USER CODE END beforeFunctionSection */

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Initializes a Drive
  * @param  lun : lun id
  * @retval DSTATUS: Operation status
  */
DSTATUS USBH_initialize(BYTE lun)
{
  /* CAUTION : USB Host library has to be initialized in the application */

  return RES_OK;
}

/**
  * @brief  Gets Disk Status
  * @param  lun : lun id
  * @retval DSTATUS: Operation status
  */
DSTATUS USBH_status(BYTE lun)
{
  DRESULT res = RES_ERROR;

  /* АПАРАТНИЙ ТАКТ СТАРТУ: Увімкнення тактування та спалах LED5 (PE15) */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_SET);

  /*
   * Фізичний виклик апаратної бібліотеки ST Mass Storage Class.
   * Перевіряє, чи відповіла флешка на SCSI-команду TEST UNIT READY.
   */
  if(USBH_MSC_UnitIsReady(&hUSB_Host, lun))
  {
    res = RES_OK;

    /* УСПІХ ЗАЛІЗА: Запалюємо стабільний зелений LED6 (PB11),
       показуючи, що флешка пройшла UnitIsReady без помилок! */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_SET);
  }
  else
  {
    res = RES_ERROR;

    /* ЗБІЙ ГОТОВНОСТІ: Гасимо LED6, сигналізуючи про апаратну відмову */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_11, GPIO_PIN_RESET);
  }

  /* АПАРАТНИЙ ТАКТ ФІНІШУ: Гасимо стартовий маркер перевірки */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_15, GPIO_PIN_RESET);

  return res;
}


/* USER CODE BEGIN beforeReadSection */
/* can be used to modify previous code / undefine following code / add new code */
/* USER CODE END beforeReadSection */

/**
  * @brief  Reads Sector(s)
  * @param  lun : lun id
  * @param  *buff: Data buffer to store read data
  * @param  sector: Sector address (LBA)
  * @param  count: Number of sectors to read (1..128)
  * @retval DRESULT: Operation result
  */
DRESULT USBH_read(BYTE lun, BYTE *buff, DWORD sector, UINT count)
{
  DRESULT res = RES_ERROR;
  MSC_LUNTypeDef info;

  /* ФІКС: Ініціюємо асинхронне читання заліза */
  if(USBH_MSC_Read(&hUSB_Host, lun, sector, buff, count) == USBH_OK)
  {
    /* ФІКС: Пропускаємо такти планувальника FreeRTOS, доки йде Bulk-передача секторів */
    while (USBH_MSC_BOT_Process(&hUSB_Host, lun) == USBH_BUSY)
    {
      osDelay(1); // Дозволяє тасці USBH_Process оновлювати апаратні стейти хоста!
    }
    res = RES_OK;
  }
  else
  {
    USBH_MSC_GetLUNInfo(&hUSB_Host, lun, &info);

    switch (info.sense.asc)
    {
    case SCSI_ASC_LOGICAL_UNIT_NOT_READY:
    case SCSI_ASC_MEDIUM_NOT_PRESENT:
    case SCSI_ASC_NOT_READY_TO_READY_CHANGE:
      USBH_ErrLog ("USB Disk is not ready!");
      res = RES_NOTRDY;
      break;

    default:
      res = RES_ERROR;
      break;
    }
  }

  return res;
}

/* USER CODE BEGIN beforeWriteSection */
/* can be used to modify previous code / undefine following code / add new code */
/* USER CODE END beforeWriteSection */

/**
  * @brief  Writes Sector(s)
  * @param  lun : lun id
  * @param  *buff: Data to be written
  * @param  sector: Sector address (LBA)
  * @param  count: Number of sectors to write (1..128)
  * @retval DRESULT: Operation result
  */
#if _USE_WRITE == 1
DRESULT USBH_write(BYTE lun, const BYTE *buff, DWORD sector, UINT count)
{
  DRESULT res = RES_ERROR;
  MSC_LUNTypeDef info;

  /* ФІКС: Ініціюємо асинхронний запис аудіобуфера на флешку */
  if(USBH_MSC_Write(&hUSB_Host, lun, sector, (BYTE *)buff, count) == USBH_OK)
  {
    /* ФІКС FreeRTOS: Чекаємо, доки апаратний автомат вимиє дані на диск,
       не блокуючи при цьому графіку дисплея та оновлення годинника! */
    while (USBH_MSC_BOT_Process(&hUSB_Host, lun) == USBH_BUSY)
    {
      osDelay(1);
    }
    res = RES_OK;
  }
  else
  {
    USBH_MSC_GetLUNInfo(&hUSB_Host, lun, &info);

    switch (info.sense.asc)
    {
    case SCSI_ASC_WRITE_PROTECTED:
      USBH_ErrLog("USB Disk is Write protected!");
      res = RES_WRPRT;
      break;

    case SCSI_ASC_LOGICAL_UNIT_NOT_READY:
    case SCSI_ASC_MEDIUM_NOT_PRESENT:
    case SCSI_ASC_NOT_READY_TO_READY_CHANGE:
      USBH_ErrLog("USB Disk is not ready!");
      res = RES_NOTRDY;
      break;

    default:
      res = RES_ERROR;
      break;
    }
  }

  return res;
}
#endif /* _USE_WRITE == 1 */

/* USER CODE BEGIN beforeIoctlSection */
/* can be used to modify previous code / undefine following code / add new code */
/* USER CODE END beforeIoctlSection */

/**
  * @brief  I/O control operation
  * @param  lun : lun id
  * @param  cmd: Control code
  * @param  *buff: Buffer to send/receive control data
  * @retval DRESULT: Operation result
  */
#if _USE_IOCTL == 1
DRESULT USBH_ioctl(BYTE lun, BYTE cmd, void *buff)
{
  DRESULT res = RES_ERROR;
  MSC_LUNTypeDef info;

  switch (cmd)
  {
  /* Перевірка завершення всіх фонових процесів запису */
  case CTRL_SYNC:
    while (USBH_MSC_BOT_Process(&hUSB_Host, lun) == USBH_BUSY)
    {
      osDelay(1);
    }
    res = RES_OK;
    break;

  /* Отримання кількості секторів на диску (DWORD / uint32_t) */
  case GET_SECTOR_COUNT :
    if(USBH_MSC_GetLUNInfo(&hUSB_Host, lun, &info) == USBH_OK)
    {
      *(DWORD*)buff = info.capacity.block_nbr;
      res = RES_OK;
    }
    else
    {
      /* Дефолтний підстраховочний розмір для великих флешок, якщо хост ще думає */
      *(DWORD*)buff = 30000000;
      res = RES_OK;
    }
    break;

  /* ──────────────────────────────────────────────────────────────────── */
  /* СУВОРИЙ ФІКС ТИПУ ДАНИХ: Змінено DWORD на WORD згідно з ТЗ FatFs     */
  /* Запобігає затиранню оперативної пам'яті (Memory Corruption)          */
  /* ──────────────────────────────────────────────────────────────────── */
  case GET_SECTOR_SIZE :
    if(USBH_MSC_GetLUNInfo(&hUSB_Host, lun, &info) == USBH_OK)
    {
      /* За специфікацією FatFs тут має бути строго (WORD), тобто 2 байти! */
      *(WORD*)buff = (WORD)info.capacity.block_size;
      res = RES_OK;
    }
    else
    {
      /* Якщо залізо ще в процесі детекції — віддаємо 4096 з вашого ffconf.h */
      *(WORD*)buff = 4096;
      res = RES_OK;
    }
    break;
  /* ──────────────────────────────────────────────────────────────────── */

  /* Отримання розміру блоку стирання (DWORD) */
  case GET_BLOCK_SIZE :
    if(USBH_MSC_GetLUNInfo(&hUSB_Host, lun, &info) == USBH_OK)
    {
      *(DWORD*)buff = info.capacity.block_size / USB_DEFAULT_BLOCK_SIZE;
      if (*(DWORD*)buff == 0) *(DWORD*)buff = 1;
      res = RES_OK;
    }
    else
    {
      *(DWORD*)buff = 1;
      res = RES_OK;
    }
    break;

  default:
    res = RES_PARERR;
    break;
  }

  return res;
}
#endif /* _USE_IOCTL == 1 */


/* USER CODE BEGIN lastSection */
/* can be used to modify / undefine previous code or add new code */
/* USER CODE END lastSection */
