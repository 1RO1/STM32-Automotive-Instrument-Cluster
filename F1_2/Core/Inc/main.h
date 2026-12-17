#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

void Error_Handler(void);

#define Key1_Pin GPIO_PIN_15
#define Key1_GPIO_Port GPIOA
#define Key1_EXTI_IRQn EXTI15_10_IRQn
#define Key2_Pin GPIO_PIN_4
#define Key2_GPIO_Port GPIOB
#define Key2_EXTI_IRQn EXTI4_IRQn
#define Key3_Pin GPIO_PIN_6
#define Key3_GPIO_Port GPIOB
#define Key3_EXTI_IRQn EXTI9_5_IRQn
#define Key4_Pin GPIO_PIN_8
#define Key4_GPIO_Port GPIOB
#define Key4_EXTI_IRQn EXTI9_5_IRQn

#ifdef __cplusplus
}
#endif

#endif
