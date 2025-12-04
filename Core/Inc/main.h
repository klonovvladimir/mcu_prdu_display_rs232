/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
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
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "device.h"
#include "stdTimer.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
#define SYS_I2C hi2c1
#define SOFTWARE_VERSION	0x0100
#define RAP_HAL_EEPROM_I2C SYS_I2C
#define W5500_SPIH	hspi2
#define RAPBUS_UART huart1
#define DEVICE_SLAVE

#define UART_DISPLAY huart2
#define UART_RAMON	huart3

#define LINK_TIMEOUT 1000

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */


/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */


/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define BOX_OUT_Pin GPIO_PIN_1
#define BOX_OUT_GPIO_Port GPIOA
#define BOX_IN_Pin GPIO_PIN_6
#define BOX_IN_GPIO_Port GPIOA
#define BOX_IN_EXTI_IRQn EXTI9_5_IRQn
#define BOX_POL_Pin GPIO_PIN_7
#define BOX_POL_GPIO_Port GPIOA
#define W5500_INT_Pin GPIO_PIN_2
#define W5500_INT_GPIO_Port GPIOB
#define SPI_NSS_W5500_Pin GPIO_PIN_12
#define SPI_NSS_W5500_GPIO_Port GPIOB
#define LED_Pin GPIO_PIN_4
#define LED_GPIO_Port GPIOB
#define USER_GPIO_1_Pin GPIO_PIN_6
#define USER_GPIO_1_GPIO_Port GPIOB
#define USER_GPIO_0_Pin GPIO_PIN_7
#define USER_GPIO_0_GPIO_Port GPIOB
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
