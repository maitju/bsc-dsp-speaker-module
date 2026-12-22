/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define ADAU1701_SDATA_IN_Pin GPIO_PIN_2
#define ADAU1701_SDATA_IN_GPIO_Port GPIOC
#define ADAU1701_SDATA_OUT_Pin GPIO_PIN_3
#define ADAU1701_SDATA_OUT_GPIO_Port GPIOC
#define ADAU1701_RESET_Pin GPIO_PIN_1
#define ADAU1701_RESET_GPIO_Port GPIOA
#define LCD_DC_Pin GPIO_PIN_4
#define LCD_DC_GPIO_Port GPIOA
#define LCD_CS_Pin GPIO_PIN_5
#define LCD_CS_GPIO_Port GPIOA
#define LCD_MOSI_Pin GPIO_PIN_7
#define LCD_MOSI_GPIO_Port GPIOA
#define LCD_RES_Pin GPIO_PIN_4
#define LCD_RES_GPIO_Port GPIOC
#define OUT_0_Pin GPIO_PIN_1
#define OUT_0_GPIO_Port GPIOB
#define ADAU1701_LRCLK_Pin GPIO_PIN_12
#define ADAU1701_LRCLK_GPIO_Port GPIOB
#define ADAU1701_BCLK_Pin GPIO_PIN_13
#define ADAU1701_BCLK_GPIO_Port GPIOB
#define ENC_BTN_Pin GPIO_PIN_6
#define ENC_BTN_GPIO_Port GPIOC
#define ENC_BTN_EXTI_IRQn EXTI9_5_IRQn
#define ENC_B_Pin GPIO_PIN_7
#define ENC_B_GPIO_Port GPIOC
#define ENC_B_EXTI_IRQn EXTI9_5_IRQn
#define ENC_A_Pin GPIO_PIN_8
#define ENC_A_GPIO_Port GPIOC
#define ENC_A_EXTI_IRQn EXTI9_5_IRQn
#define LCD_SCK_Pin GPIO_PIN_3
#define LCD_SCK_GPIO_Port GPIOB
#define DSP_SCL_Pin GPIO_PIN_6
#define DSP_SCL_GPIO_Port GPIOB
#define DSP_SDA_Pin GPIO_PIN_7
#define DSP_SDA_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
