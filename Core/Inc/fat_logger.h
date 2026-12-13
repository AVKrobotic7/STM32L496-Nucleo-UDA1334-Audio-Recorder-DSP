/*
 * fat_logger.h
 *
 *  Created on: 20 вер. 2026 р.
 *      Author: Fujitsu_PC
 */
/* Core/Inc/fat_logger.h */
#ifndef __FAT_LOGGER_H
#define __FAT_LOGGER_H

#include <stdint.h>

/* ПОВНИЙ СИНХРОНІЗОВАНИЙ НАБІР МАСОК (І FatFs, і USB-Host разом!) */
#define EV_F_OPEN              (1 << 0)   // 00000000 00000001
#define EV_F_CLOSE             (1 << 1)   // 00000000 00000010
#define EV_F_MOUNT             (1 << 2)   // 00000000 00000100
#define EV_F_WRITE             (1 << 3)   // 00000000 00001000

/* Апаратні стани USB-хоста */
#define EV_USB_INIT            (1 << 4)   // 00000000 00010000 (Старт ініціалізації)
#define EV_USB_CONNECTED       (1 << 5)   // 00000000 00100000 (Флешку вставлено)
#define EV_USB_CLASS_READY     (1 << 6)   // 00000000 01000000 (Класс MSC готовий)

/* ФІКС: Повертаємо назви, які шукають AudioTask.c та GraphicsTask.c */
#define EV_DISK_MOUNTED        (1 << 6)   // Дублюємо біт успіху для FatFs
#define EV_BUF_READY           (1 << 7)   // 00000000 10000000 (Готовність банку пам'яті)
#define EV_USB_ERR_INIT        (1 << 7)   // Альтернатива для збою

#define EV_ERROR_OCCURRED      (1 << 8)   // 00000001 00000000 (Загальний прапорець помилки)

/* Глобальні системні змінні в оперативній пам'яті */
extern volatile uint16_t FAT_USER;
extern volatile uint16_t FAT_USER_OLD;
extern volatile uint8_t  FAT_ERROR_CODE;

/* Функція кодування події */
void FatLogger_LogEvent(uint16_t event_mask, uint8_t error_code);

#endif /* __FAT_LOGGER_H */
