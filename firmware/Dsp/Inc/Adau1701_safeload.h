/*
 * Adau1701_safeload.h
 *
 *  Created on: 11 Sept 2026
 *      Author: maitj
 */

#ifndef INC_ADAU1701_SAFELOAD_H_
#define INC_ADAU1701_SAFELOAD_H_

#include "Adau1701.h"
#include <stdbool.h>

#define ADAU1701_SAFELOAD_DATA   0x0810
#define ADAU1701_SAFELOAD_ADDR   0x0815
#define ADAU1701_CORE_REG        0x081C
#define ADAU1701_CORE_IST_BIT        0x003C   // Initiate Safeload Transfer, Bit 5.

int32_t ADAU1701_FloatTo523(float f);
HAL_StatusTypeDef ADAU1701_SafeloadQueue(I2C_HandleTypeDef *hi2c,
                                         uint16_t memAddr,
                                         int32_t value,
                                         bool finished);
HAL_StatusTypeDef ADAU1701_SafeloadSingle(I2C_HandleTypeDef *hi2c,
                                          uint16_t memAddr,
                                          int32_t value);

#endif /* INC_ADAU1701_SAFELOAD_H_ */
