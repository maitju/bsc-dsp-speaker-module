/*
 * Adau1701.c
 *
 *  Created on: 26 Feb 2026
 *      Author: maitj
 */
#include "SigmaStudioFW.h"
#include "Adau1701.h"
#include "Gen/ADAU1701_DSP_IC_1.h"
HAL_StatusTypeDef ADAU1701_Write(I2C_HandleTypeDef *hi2c, uint16_t reg, uint8_t *data, uint16_t size){
    return HAL_I2C_Mem_Write(hi2c, ADAU1701_I2C_ADDR,
                             reg, I2C_MEMADD_SIZE_16BIT,
                             data, size, ADAU1701_I2C_TIMEOUT);
}
HAL_StatusTypeDef ADAU1701_Read(I2C_HandleTypeDef *hi2c, uint16_t reg, uint8_t *data, uint16_t size){
    return HAL_I2C_Mem_Read(hi2c, ADAU1701_I2C_ADDR,
                            reg, I2C_MEMADD_SIZE_16BIT,
                            data, size, ADAU1701_I2C_TIMEOUT);
}
HAL_StatusTypeDef ADAU1701_WriteRegister(I2C_HandleTypeDef *hi2c, uint16_t reg, uint8_t value){
    return ADAU1701_Write(hi2c, reg, &value, 1);
}
HAL_StatusTypeDef ADAU1701_ReadRegister(I2C_HandleTypeDef *hi2c, uint16_t reg, uint8_t *value){
    return ADAU1701_Read(hi2c, reg, value, 1);
}
HAL_StatusTypeDef ADAU1701_Init(I2C_HandleTypeDef *hi2c){
	//HAL_StatusTypeDef status;
	//Startup sequence
	ADAU1701_ResetLow();
	HAL_Delay(200);
	ADAU1701_ResetHigh();
	HAL_Delay(250);
	//ADAU1701 generated function.
	default_download_IC_1();
	return HAL_OK;

}
