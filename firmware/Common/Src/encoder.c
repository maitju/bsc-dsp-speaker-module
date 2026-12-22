/*
 * encoder.c
 *
 *  Created on: 10 Mar 2026
 *      Author: maitj
 */

#include "encoder.h"
#define BTN_LONG_PRESS_MS 1000u
static volatile int16_t encoderCount = 0;
static volatile uint8_t buttonDown = 0;
static volatile uint32_t buttonTick = 0;
static volatile uint8_t buttonLongPressed = 0;
static volatile uint8_t buttonPressed = 0;
void Encoder_EXTI_Handler(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == ENC_A_Pin)
    {
        uint8_t a = HAL_GPIO_ReadPin(ENC_A_GPIO_Port, ENC_A_Pin);
        uint8_t b = HAL_GPIO_ReadPin(ENC_B_GPIO_Port, ENC_B_Pin);

        if (b != a) encoderCount--;
        else        encoderCount++;
    }

    if (GPIO_Pin == ENC_BTN_Pin)
    {
        if (HAL_GPIO_ReadPin(ENC_BTN_GPIO_Port, ENC_BTN_Pin) == GPIO_PIN_RESET){
            buttonDown = 1;
        	buttonTick = HAL_GetTick();
        	buttonLongPressed = 0;
        }
        else if(buttonDown){
        	buttonDown = 0;
        	if(buttonLongPressed == 0){
        		buttonPressed = 1; // ei olnud pikk vajutus, seega lühike.
        	}
        }
    }
}
int16_t Encoder_GetDelta(void)
{
    __disable_irq();
    int16_t d = encoderCount;
    encoderCount = 0;
    __enable_irq();
    return d;
}
uint8_t Encoder_ButtonPressed(void){
	__disable_irq();
	uint8_t state = buttonPressed;
	buttonPressed = 0;
	__enable_irq();
	return state;
}
uint8_t Encoder_ButtonLongPressed(void)
{
    uint8_t state = 0;
    __disable_irq();
    if(buttonDown && (buttonLongPressed == 0) && (HAL_GetTick() - buttonTick  >= BTN_LONG_PRESS_MS)){
    	buttonLongPressed = 1;
    	state = 1;
    }
    __enable_irq();
    return state;
}

