/* ========================================================================== */
/*   ФАЙЛ: Core/Src/keypad_task.c (ОКРЕМЕ ЗАВДАННЯ ОБРОБКИ КНОПОК)            */
/* ========================================================================== */
#include "main.h"
#include "cmsis_os2.h"
#include <stdint.h>

/* Експорт об'єктів для взаємодії з іншими задачами */
extern osMessageQueueId_t hButtonQueueHandle;
extern volatile uint8_t current_filter_type;

/**
  * @brief  Основна функція потоку опитування клавіатури та синьої кнопки B1
  *         Викликається автоматично через шлюз FreeRTOS
  */
void StartButtonTask(void *argument)
{
    (void)argument;

    uint16_t active_key = 0;
    uint8_t blue_btn_pressed = 0;

    /* АПАРАТНЕ НАЛАШТУВАННЯ ПІНІВ КНОПОК (Захист від CubeMX) */
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStructPrivate = {0};

    // 1. Клавіатура PE0 - PE3 (Вхід з підтяжкою до +3.3V)
    GPIO_InitStructPrivate.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3;
    GPIO_InitStructPrivate.Mode = GPIO_MODE_INPUT;
    GPIO_InitStructPrivate.Pull = GPIO_PULLUP;
    GPIO_InitStructPrivate.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStructPrivate);

    // 2. Синя кнопка B1 (PC13)
    GPIO_InitStructPrivate.Pin = GPIO_PIN_13;
    GPIO_InitStructPrivate.Mode = GPIO_MODE_INPUT;
    GPIO_InitStructPrivate.Pull = GPIO_NOPULL; // Використовуємо зовнішню схемну підтяжку плати
    HAL_GPIO_Init(GPIOC, &GPIO_InitStructPrivate);

    for(;;) {
        uint16_t detected_key = 0;

        /* ==================================================================== */
        /* 1. СКАНИРУВАННЯ СТАНДАРТНОЇ КЛАВІАТУРИ PE0 - PE3 (Зміна екранів)    */
        /* ==================================================================== */
        if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_RESET)      detected_key = 1;
        else if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_1) == GPIO_PIN_RESET) detected_key = 2;
        else if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_2) == GPIO_PIN_RESET) detected_key = 3;
        else if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_3) == GPIO_PIN_RESET) detected_key = 4;

        if (detected_key != 0 && detected_key != active_key) {
            osDelay(25); // Апаратний антидребезг фронту натискання

            if (detected_key == 1 && HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_RESET)      active_key = 1;
            else if (detected_key == 2 && HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_1) == GPIO_PIN_RESET) active_key = 2;
            else if (detected_key == 3 && HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_2) == GPIO_PIN_RESET) active_key = 3;
            else if (detected_key == 4 && HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_3) == GPIO_PIN_RESET) active_key = 4;

            if (active_key != 0) {
                /* Підпалюємо апаратний LD3 (PB14) як візуальний відгук на клік */
                HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);

                // Надсилаємо 2-байтний код кнопки в графічну чергу дисплея
                osMessageQueuePut(hButtonQueueHandle, &active_key, 0, 0);
            }
        }

        if (detected_key == 0 && active_key != 0) {
            active_key = 0;
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET); // Гасимо діагностичний LD3
        }

        /* ==================================================================== */
        /* 2. ТЕСТОВЕ СКАНУВАННЯ СИНЬОЇ КНОПКИ B1 (PC13) ДЛЯ ПЕРЕМИКАННЯ ФІЛЬТРІВ*/
        /* ==================================================================== */
        // На платах STM32 Nucleo/Discovery синя кнопка при натисканні видає апаратний HIGH
        if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_SET) {
            if (blue_btn_pressed == 0) {
                osDelay(20); // Антидребезг для синьої кнопки
                if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_SET) {
                    blue_btn_pressed = 1;

                    /* Спалах світлодіода PB14 підтверджує фіксацію кліку */
                    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);

                    // Циклічний менеджер вибору фільтрів: 0 -> 1 -> 2 -> 3 -> 0
                    current_filter_type++;
                    if (current_filter_type > 3) {
                        current_filter_type = 0;
                    }

                    osDelay(10);
                    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
                }
            }
        } else {
            blue_btn_pressed = 0; // Клавішу відпустили
        }

        osDelay(30); // Період неблокуючого опитування матриці кнопок
    }
}
