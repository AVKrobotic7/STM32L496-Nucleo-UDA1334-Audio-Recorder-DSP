/*
 * AudioTask.h
 *
 *  Created on: 14 вер. 2026 р.
 *      Author: Fujitsu_PC
 */

#ifndef __AUDIOTASK_H
#define __AUDIOTASK_H

#include "main.h"
#include "ff.h"

/* Аудіопараметри для STM32L496 */
#define AUDIO_SAMPLE_RATE   16000  // Частота дискретизації 16 кГц
#define AUDIO_CHANNELS      1      // Моно (мікрофон MAX4466)
#define AUDIO_BUF_SIZE      1024   // Загальний розмір DMA буфера (512 на половину)

/* Прототипи аудіо-задач та системних функцій заголовка */
void StartAudioTask(void *argument);
void Write_Wav_Header_16k(FIL* file, uint32_t data_size);

#endif /* __AUDIOTASK_H */
