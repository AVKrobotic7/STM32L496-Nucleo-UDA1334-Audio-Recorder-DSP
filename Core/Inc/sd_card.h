#ifndef __SD_CARD_H
#define __SD_CARD_H

#include "main.h"
#include "fatfs.h"

/* МАКРОСИ ДЛЯ КЕРУВАННЯ ПІНОМ CS (sd_ss = PD2) */
// ІСПРАВЛЕНО: Додано правильні круглі дужки навколо типів зміщення BSRR
#define SD_CS_LOW()   GPIOD->BSRR = ((uint32_t)GPIO_PIN_2 << 16)  // Активація карти (0)
#define SD_CS_HIGH()  GPIOD->BSRR = (uint32_t)GPIO_PIN_2          // Деактивація карти (1)

/* ПРОТОТИПИ ФУНКЦІЙ */
FRESULT SD_Card_Init(void);
FRESULT SD_Card_ReadFile(const char *filename, uint8_t *buffer, uint32_t bytes_to_read, uint32_t *bytes_read);

#endif /* __SD_CARD_H */

