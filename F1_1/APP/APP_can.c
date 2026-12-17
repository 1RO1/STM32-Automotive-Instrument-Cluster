#include "APP_can.h"

#include "can.h"
#include "usart.h"
#include "main.h"
#include <stdio.h>

vehicle_data_t g_vehicle = {0};

#ifdef CAN_TEST_FLAG

#define RX_BUF_SIZE 64
static volatile uint8_t  rx_buf[RX_BUF_SIZE];
static volatile uint16_t rx_head = 0;
static volatile uint16_t rx_tail = 0;

static uint8_t rx_byte;

void APP_CAN_Init(void)
{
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
    filter.FilterFIFOAssignment = CAN_RX_FIFO0;
    filter.FilterActivation = ENABLE;
    if (HAL_CAN_ConfigFilter(&hcan, &filter) != HAL_OK)
    {
        Error_Handler();
    }

    if (HAL_CAN_Start(&hcan) != HAL_OK)
    {
        Error_Handler();
    }

    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    uint16_t next;

    if (huart->Instance != USART1)
    {
        return;
    }

    next = (uint16_t)(rx_head + 1) % RX_BUF_SIZE;
    if (next != rx_tail)
    {
        rx_buf[rx_head] = rx_byte;
        rx_head = next;
    }

    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

void APP_CAN_Run(void)
{
    CAN_TxHeaderTypeDef tx;
    CAN_RxHeaderTypeDef rxh;
    uint8_t data[8];
    uint32_t mailbox;

    tx.StdId = CAN_ID_VEHICLE;
    tx.ExtId = 0;
    tx.IDE = CAN_ID_STD;
    tx.RTR = CAN_RTR_DATA;
    tx.DLC = 1;
    tx.TransmitGlobalTime = DISABLE;

    while (rx_tail != rx_head)
    {
        data[0] = rx_buf[rx_tail];
        if (HAL_CAN_AddTxMessage(&hcan, &tx, data, &mailbox) != HAL_OK)
        {
            break;
        }

        rx_tail = (uint16_t)(rx_tail + 1) % RX_BUF_SIZE;
    }

    while (HAL_CAN_GetRxMessage(&hcan, CAN_RX_FIFO0, &rxh, data) == HAL_OK)
    {

        HAL_UART_Transmit(&huart1, data, rxh.DLC, 10);
    }
}

#else

static uint8_t  rx_byte;
static char     line_buf[64];
static uint16_t line_len = 0;

void APP_CAN_Init(void)
{

    if (HAL_CAN_Start(&hcan) != HAL_OK)
    {
        Error_Handler();
    }

    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    int s, r, f, t;

    if (huart->Instance != USART1)
    {
        return;
    }

    if (rx_byte == '\n')
    {

        line_buf[line_len] = '\0';

        if (sscanf(line_buf, "%d,%d,%d,%d", &s, &r, &f, &t) == 4)
        {

            g_vehicle.speed = (uint16_t)s;
            g_vehicle.rpm   = (uint16_t)r;
            g_vehicle.fuel  = (uint8_t)f;
            g_vehicle.temp  = (uint8_t)t;
        }
        line_len = 0;
    }
    else if (rx_byte != '\r' && line_len < sizeof(line_buf) - 1)
    {

        line_buf[line_len++] = (char)rx_byte;
    }

    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

void APP_CAN_Send(void)
{
    CAN_TxHeaderTypeDef tx;
    uint32_t mailbox;
    uint8_t data[8];

    tx.StdId = CAN_ID_VEHICLE;
    tx.ExtId = 0;
    tx.IDE = CAN_ID_STD;
    tx.RTR = CAN_RTR_DATA;
    tx.DLC = 8;
    tx.TransmitGlobalTime = DISABLE;

    data[0] = (uint8_t)(g_vehicle.speed & 0xFF);
    data[1] = (uint8_t)((g_vehicle.speed >> 8) & 0xFF);

    data[2] = (uint8_t)(g_vehicle.rpm & 0xFF);
    data[3] = (uint8_t)((g_vehicle.rpm >> 8) & 0xFF);

    data[4] = (uint8_t)g_vehicle.fuel;
    data[5] = (uint8_t)g_vehicle.temp;

    data[6] = 0;
    data[7] = 0;

    HAL_CAN_AddTxMessage(&hcan, &tx, data, &mailbox);
}

#endif
