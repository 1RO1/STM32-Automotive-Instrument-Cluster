#ifndef __LED_H
#define __LED_H

#include <stdint.h>
#include "gpio.h"

typedef enum
{
    LED_OFF = 0,
    LED_ON = 1
} LED_State;

void LED_Init(void);

void LED_Set(LED_State state);
void LED_Toggle(void);
void LED2_Set(LED_State state);
void LED2_Toggle(void);

#endif
