#include "sd_card.h"
#include "cmsis_os.h"

extern SPI_HandleTypeDef hspi3; // Наш апаратний SPI3 із CubeMX

FATFS SDFatFS;  /* Хендлер файлової системи */
FIL MyFile;     /* Хендлер файлу */

/**
  * @brief  Низькорівнева відправка/прийом одного байта через SPI3
  */
static uint8_t SPI3_RxTxByte(uint8_t byte) {
    uint8_t res_byte = 0xFF;
    HAL_SPI_TransmitReceive(&hspi3, &byte, &res_byte, 1, HAL_MAX_DELAY);
    return res_byte;
}

/**
  * @brief  Ініціалізація та монтування SD-карти у файлову систему
  */
/**
  * @brief  Ініціалізація та монтування SD-карти з поверненням сирого коду помилки
  */
/**
  * @brief  Безпечна ініціалізація карти без блокування та зависання
  */
FRESULT SD_Card_Init(void) {
    FRESULT res;
    
    SD_CS_HIGH();
    HAL_Delay(5);

    // М'який старт: даємо карті синхронізацію
    for (uint8_t i = 0; i < 10; i++) {
        SPI3_RxTxByte(0xFF);
    }

    // ІСПРАВЛЕНО: Останній параметр змінюємо з 1 на 0 (Deferred mount).
    // Тепер функція не опитує карту до першого звернення до файлу,
    // що повністю виключає зависання заліза на старті!
    res = f_mount(&SDFatFS, "0/", 0);

    return res;
}




/**
  * @brief  Безпечне читання даних із файлу на SD-карті
  */
FRESULT SD_Card_ReadFile(const char *filename, uint8_t *buffer, uint32_t bytes_to_read, uint32_t *bytes_read) {
    FRESULT res;
    
    res = f_open(&MyFile, filename, FA_READ);
    if (res == FR_OK) {
        res = f_read(&MyFile, buffer, bytes_to_read, (UINT*)bytes_read);
        f_close(&MyFile);
    }
    
    return res;
}


