#ifndef __APP_CAN_H
#define __APP_CAN_H

#include <stdint.h>

#define CAN_ID_VEHICLE 0x200

typedef struct
{
    volatile uint16_t speed;
    volatile uint16_t rpm;
    volatile uint8_t  fuel;
    volatile uint8_t  temp;
} vehicle_data_t;

extern vehicle_data_t g_vehicle;

void APP_CAN_Init(void);

#ifdef CAN_TEST_FLAG
void APP_CAN_Run(void);
#else
void APP_CAN_Send(void);
#endif

#endif
