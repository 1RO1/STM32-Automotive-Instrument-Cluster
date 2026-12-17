#ifndef __APP_CAN_H
#define __APP_CAN_H

#include <stdint.h>

#define CAN_ID_STATUS 0x201

#define ICON_SEATBELT 0x01
#define ICON_CAR      0x02
#define ICON_WARNING  0x04
#define ICON_BRAKE    0x08

void APP_CAN_Init(void);
void APP_CAN_SendStatus(void);
void APP_CAN_HandleKey(uint8_t icon_mask);
void APP_CAN_KeyScan(void);

#ifdef CAN_TEST_FLAG
void APP_CAN_Run(void);
#endif

#endif
