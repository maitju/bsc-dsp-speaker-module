/*
 * encoder.h
 *
 *  Created on: 10 Mar 2026
 *      Author: maitj
 */

#ifndef INC_ENCODER_H_
#define INC_ENCODER_H_

#include "stm32f4xx_hal.h"
#include "main.h"
void Encoder_EXTI_Handler(uint16_t GPIO_Pin);
int16_t Encoder_GetDelta(void);
uint8_t Encoder_ButtonPressed(void);
uint8_t Encoder_ButtonLongPressed(void);


#endif /* INC_ENCODER_H_ */
