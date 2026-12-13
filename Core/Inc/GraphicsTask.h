/*
 * GraphicsTask.h
 *
 *  Created on: 14 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef __GRAPHICSTASK_H
#define __GRAPHICSTASK_H

#include "main.h"

/* Номера екранів згідно з техзавданням проекту */
#define SCREEN_LIVE_MIC     1  // Екран 1: Мікрофон на ЦАП + UV-рівень
#define SCREEN_USB_RECORD   2  // Екран 2: Запис на USB (6 секунд відліку)
#define SCREEN_USB_PLAYER   3  // Екран 3: Відтворення файлів з USB
#define SCREEN_FFT_GRAPH    4  // Екран 4: Графік рівня частот (Спектр)

/* Прототипи функцій та задач */
void StartGraphicsTask(void *argument);

#endif /* __GRAPHICSTASK_H */
