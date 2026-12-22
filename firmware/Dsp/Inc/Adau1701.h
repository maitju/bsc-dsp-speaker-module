/*
 * Adau1701.h
 *
 *  Created on: 26 Feb 2026
 *      Author: maitj
 */

#ifndef INC_ADAU1701_H_
#define INC_ADAU1701_H_
#include "main.h"
#include "gpio.h"
#define ADAU1701_I2C_ADDR 0x68
#define ADAU1701_REG_IC_VERSION     0x00
#define ADAU1701_REG_PROGRAM 		0x0400
#define ADAU1701_REG_PARAMETER      0x0000
#define ADAU1701_I2C_TIMEOUT  1000
#define ADAU1701_ResetLow() \
    HAL_GPIO_WritePin(ADAU1701_RESET_GPIO_Port,  ADAU1701_RESET_Pin, GPIO_PIN_RESET)

#define ADAU1701_ResetHigh() \
    HAL_GPIO_WritePin(ADAU1701_RESET_GPIO_Port,  ADAU1701_RESET_Pin, GPIO_PIN_SET)

HAL_StatusTypeDef  ADAU1701_Init(I2C_HandleTypeDef *hi2c);
// Funktsioonid
HAL_StatusTypeDef ADAU1701_Write(I2C_HandleTypeDef *hi2c, uint16_t reg, uint8_t *data, uint16_t size);
HAL_StatusTypeDef ADAU1701_Read(I2C_HandleTypeDef *hi2c, uint16_t reg, uint8_t *data, uint16_t size);

HAL_StatusTypeDef ADAU1701_WriteRegister(I2C_HandleTypeDef *hi2c, uint16_t reg, uint8_t value);
HAL_StatusTypeDef ADAU1701_ReadRegister(I2C_HandleTypeDef *hi2c, uint16_t reg, uint8_t *value);

HAL_StatusTypeDef ADAU1701_Reset(I2C_HandleTypeDef *hi2c);

HAL_StatusTypeDef ADAU1701_LoadProgram(I2C_HandleTypeDef *hi2c, const uint8_t *prog, uint16_t size);
HAL_StatusTypeDef ADAU1701_LoadParameters(I2C_HandleTypeDef *hi2c, const uint8_t *param, uint16_t size);

#endif /* INC_ADAU1701_H_ */
