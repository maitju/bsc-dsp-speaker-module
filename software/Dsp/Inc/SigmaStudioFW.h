/*
 * SigmaStudioFW.h
 *
 *  Created on: 7 Oct 2026
 *      Author: maitj
 */


#ifndef INC_SIGMASTUDIOFW_H_
#define INC_SIGMASTUDIOFW_H_

#include <stdint.h>
#include "Adau1701.h"
#include "i2c.h"
// SigmaStudio massiivide elemenditüüp
#define ADI_REG_TYPE  const uint8_t
//Milline I2Cga suhtleb STM32 ADAU1701ga.
#define ADAU1701_HI2C  (&hi2c1)


// devAddr jäetakse kasutamata: ADAU1701_Write kasutab oma ADAU1701_I2C_ADDR konstanti.
#define SIGMA_WRITE_REGISTER_BLOCK(devAddr, regAddr, length, pData) \
    ADAU1701_Write(ADAU1701_HI2C,                                  \
                   (uint16_t)(regAddr),                            \
                   (uint8_t *)(pData),                             \
                   (uint16_t)(length))


#define SIGMA_WRITE_DELAY(devAddr, length, pData)   HAL_Delay(50)
#define SIGMA_SET_WRITE_MODE(mode)                  ((void)0)

#endif /* INC_SIGMASTUDIOFW_H_ */
