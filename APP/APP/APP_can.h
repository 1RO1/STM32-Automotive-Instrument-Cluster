#ifndef __APP_CAN_H
#define __APP_CAN_H

#include <stdint.h>

#define CAN_ID_VEHICLE 0x200
#define CAN_ID_STATUS 0x201

#define ICON_SEATBELT 0x01
#define ICON_CAR 0x02
#define ICON_WARNING 0x04
#define ICON_BRAKE 0x08

typedef struct
{
    volatile uint16_t speed;

    volatile uint16_t rpm;
    volatile uint8_t fuel;

    volatile uint8_t temp;

    volatile uint8_t icons;

} vehicle_data_t;

extern vehicle_data_t g_vehicle;

void APP_CAN_Init(void);

void APP_CAN_Run(void);

#endif
