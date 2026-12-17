#include "tim.h"
#include "delay.h"

#define DELAY_TIM1_GUARD 200000U

void delay_us(uint16_t us)
{
    uint32_t guard = 0;

    __HAL_TIM_SET_COUNTER(&htim1, 0);

    HAL_TIM_Base_Start(&htim1);

    while (__HAL_TIM_GET_COUNTER(&htim1) < us)

    {
        if (++guard > DELAY_TIM1_GUARD)
        {
            break;

        }
    }
    HAL_TIM_Base_Stop(&htim1);

}

void delay_ms(uint16_t ms)
{
    for (uint16_t i = 0; i < ms; i++)
    {
        delay_us(1000);
    }
}
