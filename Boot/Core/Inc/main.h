#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"

void Error_Handler(void);

#define W25Q138_CS_Pin GPIO_PIN_14
#define W25Q138_CS_GPIO_Port GPIOB

#ifdef __cplusplus
}
#endif

#endif
