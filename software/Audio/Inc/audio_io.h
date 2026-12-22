/*
 * audio_io.h
 *
 *  Created on: 22 Oct 2026
 *      Author: maitj
 */

#ifndef INC_AUDIO_IO_H_
#define INC_AUDIO_IO_H_
#include <stdint.h>
#define SAMPLE_RATE		48000
#define AUDIO_BLOCK		1024 //Frame DMA poole kohta (L+R)

void     Audio_Start(void);
void     Audio_Stop(void);
uint8_t  Audio_GetBlock(float *x, float *y);
uint32_t Audio_Overruns(void);
//#define FFT_SIZE        (AUDIO_SAMPLES / 2)

#endif /* INC_AUDIO_IO_H_ */
