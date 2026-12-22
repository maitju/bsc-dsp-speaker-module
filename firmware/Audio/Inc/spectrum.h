/*
 * spectrum.h
 *
 *  Created on: 22 Oct 2026
 *      Author: maitj
 */

#ifndef INC_SPECTRUM_H_
#define INC_SPECTRUM_H_

#include <stdint.h>
#include "audio_io.h"


#define NFFT   4096
#define HOP_SIZE    (NFFT / 2)      // 50% overlapi
#define BINS   (NFFT / 2 + 1)

void Spectrum_Init(void);
void Spectrum_Reset(void);
void Spectrum_AddBlock(const float *x, const float *y);   //Audio_Block samplid kumbagi
uint16_t Spectrum_FindDelay(void);
uint32_t Spectrum_Count(void);
const float *Spectrum_Data(void);
const float *Spectrum_Raw(void);


#endif /* INC_SPECTRUM_H_ */
