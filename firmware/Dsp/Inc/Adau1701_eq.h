/*
 * Adau1701_eq.h
 *
 *  Created on: 15 Sept 2026
 *      Author: maitj
 */

#ifndef INC_ADAU1701_EQ_H_
#define INC_ADAU1701_EQ_H_
#include <math.h>
#include "Adau1701_safeload.h"
#include <stdint.h>
#define EQ_BAND_COUNT 3
// void EQ_CalcPeaking(float f0, float Q, float gainDb, float fs, int32_t out[5]); Static nkn nüüd, varem oli siin mainis testimiseks.
HAL_StatusTypeDef EQ_SetBand(I2C_HandleTypeDef *hi2c, uint8_t band,
                             float f0, float Q, float gainDb);
HAL_StatusTypeDef EQ_SetHighPass(I2C_HandleTypeDef *hi2c, float f0, uint8_t on);
#endif /* INC_ADAU1701_EQ_H_ */
