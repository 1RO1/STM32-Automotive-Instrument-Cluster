#include "APP_can.h"

#include "can.h"
#include "main.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

static volatile uint8_t g_icons = 0;

typedef enum {
    KEY_IDLE = 0,
    KEY_PRESS_DBNC,
    KEY_PRESSED,
    KEY_RELEASE_DBNC
} key_state_t;

#define KEY_SCAN_MS  1
#define KEY_DBNC_MS  20

#define KEY_DBNC_CNT (KEY_DBNC_MS / KEY_SCAN_MS)

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    uint8_t       icon;
    key_state_t   state;
    uint8_t       cnt;
} key_t;

static key_t g_keys[4] = {
    { Key1_GPIO_Port, Key1_Pin, ICON_SEATBELT, KEY_IDLE, 0 },
    { Key2_GPIO_Port, Key2_Pin, ICON_CAR,      KEY_IDLE, 0 },
    { Key3_GPIO_Port, Key3_Pin, ICON_WARNING,  KEY_IDLE, 0 },
    { Key4_GPIO_Port, Key4_Pin, ICON_BRAKE,    KEY_IDLE, 0 },
};

#ifdef CAN_TEST_FLAG

static void dbg_send(const char *s)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)s, (uint16_t)strlen(s), 100);
}
#endif

void APP_CAN_Init(void)
{
#ifdef CAN_TEST_FLAG
    CAN_FilterTypeDef filter = {0};

    hcan.Init.Mode = CAN_MODE_SILENT_LOOPBACK;
    if (HAL_CAN_Init(&hcan) != HAL_OK)
    {
        Error_Handler();
    }

    filter.FilterBank = 0;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterIdHigh = 0;
    filter.FilterIdLow = 0;
    filter.FilterMaskIdHigh = 0;
    filter.FilterMaskIdLow = 0;
    filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    filter.FilterActivation = ENABLE;
    if (HAL_CAN_ConfigFilter(&hcan, &filter) != HAL_OK)
    {
        Error_Handler();
    }
#endif

    if (HAL_CAN_Start(&hcan) != HAL_OK)
    {
        Error_Handler();
    }
}

void APP_CAN_SendStatus(void)
{
    CAN_TxHeaderTypeDef tx;
    uint32_t mailbox;
    uint8_t data[1];

    tx.StdId = CAN_ID_STATUS;
    tx.ExtId = 0;
    tx.IDE = CAN_ID_STD;
    tx.RTR = CAN_RTR_DATA;
    tx.DLC = 1;
    tx.TransmitGlobalTime = DISABLE;
    data[0] = g_icons;

    HAL_CAN_AddTxMessage(&hcan, &tx, data, &mailbox);
}

void APP_CAN_HandleKey(uint8_t icon_mask)
{
    g_icons ^= icon_mask;
    APP_CAN_SendStatus();
}

void APP_CAN_KeyScan(void)
{
    uint8_t i;

    for (i = 0; i < 4; i++)
    {
        key_t *k = &g_keys[i];

        uint8_t level = (HAL_GPIO_ReadPin(k->port, k->pin) == GPIO_PIN_SET) ? 1u : 0u;

        switch (k->state)
        {
        case KEY_IDLE:

            if (level == 0u)
            {
                k->state = KEY_PRESS_DBNC;
                k->cnt = 0;
            }
            break;

        case KEY_PRESS_DBNC:

            if (level == 0u)
            {
                if (++k->cnt >= KEY_DBNC_CNT)
                {
                    k->state = KEY_PRESSED;
                    APP_CAN_HandleKey(k->icon);

                }
            }
            else
            {
                k->state = KEY_IDLE;

            }
            break;

        case KEY_PRESSED:

            if (level == 1u)
            {
                k->state = KEY_RELEASE_DBNC;
                k->cnt = 0;
            }
            break;

        case KEY_RELEASE_DBNC:

            if (level == 1u)
            {
                if (++k->cnt >= KEY_DBNC_CNT)
                {
                    k->state = KEY_IDLE;
                }
            }
            else
            {
                k->state = KEY_PRESSED;

            }
            break;
        }
    }
}

#ifdef CAN_TEST_FLAG

void APP_CAN_Run(void)
{
    CAN_RxHeaderTypeDef rx;
    uint8_t data[8];
    char buf[48];

    while (HAL_CAN_GetRxMessage(&hcan, CAN_RX_FIFO0, &rx, data) == HAL_OK)
    {

        sprintf(buf, "[RX id=0x%03X DLC=%d data0=0x%02X]\r\n",
                (unsigned)rx.StdId, (int)rx.DLC, (unsigned)data[0]);
        dbg_send(buf);
    }
}
#endif
