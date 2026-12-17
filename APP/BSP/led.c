#include "led.h"
#include "main.h"

void LED_Init(void)
{
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);

    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
}

void LED_Set(LED_State state)
{
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin,
                      (state == LED_ON) ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void LED_Toggle(void)
{
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
}

void LED2_Set(LED_State state)
{
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin,
                      (state == LED_ON) ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void LED2_Toggle(void)
{
    HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
}
