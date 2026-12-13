/*
 * fat_logger.c
 *
 *  Created on: 20 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

/* Core/Src/fat_logger.c */
#include "fat_logger.h"

/* Фізичне виділення пам'яті в RAM */
volatile uint16_t FAT_USER = 0;
volatile uint16_t FAT_USER_OLD = 0;
volatile uint8_t  FAT_ERROR_CODE = 0;

/**
  * @brief  Кодує подію в 2 байти оперативної пам'яті
  * @param  event_mask: бітова маска поточної події
  * @param  error_code: апаратний код помилки FatFs або USB (якщо є)
  */
void FatLogger_LogEvent(uint16_t event_mask, uint8_t error_code) {
    // Зберігаємо попереднє значення перед оновленням
    FAT_USER_OLD = FAT_USER;

    // Встановлюємо біт поточної події (або скидаємо при ініціалізації)
    if (event_mask == 0) {
        FAT_USER = 0;
    } else {
        FAT_USER |= event_mask;
    }

    // Якщо зафіксовано помилку, кодуємо старший байт та зберігаємо код
    if (error_code != 0) {
        FAT_USER |= EV_ERROR_OCCURRED;
        FAT_ERROR_CODE = error_code;
    }
}

