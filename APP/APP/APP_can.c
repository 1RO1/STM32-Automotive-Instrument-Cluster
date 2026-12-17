#include "APP_can.h"

#include "can.h"
#include "usart.h"

#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

vehicle_data_t g_vehicle = {0};

#ifdef can_test

static char dbg_line[32];
static uint8_t dbg_len = 0;
static uint8_t dbg_rx_byte;
static volatile uint8_t dbg_line_ready = 0;

#endif

void APP_CAN_Init(void)
{
    CAN_FilterTypeDef filter;
    HAL_StatusTypeDef st;

    hcan1.Init.Mode = CAN_MODE_NORMAL;
    st = HAL_CAN_Init(&hcan1);
    if (st != HAL_OK)
    {

        printf("[CAN] HAL_CAN_Init FAILED st=%d err=0x%08lX\r\n",
               (int)st, (unsigned long)hcan1.ErrorCode);
        return;
    }

    filter.FilterBank = 0;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterIdHigh = 0x0000;
    filter.FilterIdLow = 0x0000;
    filter.FilterMaskIdHigh = 0x0000;
    filter.FilterMaskIdLow = 0x0000;
    filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    filter.FilterActivation = CAN_FILTER_ENABLE;
    filter.SlaveStartFilterBank = 14;

    st = HAL_CAN_ConfigFilter(&hcan1, &filter);
    if (st != HAL_OK)
    {
        printf("[CAN] HAL_CAN_ConfigFilter FAILED st=%d\r\n", (int)st);

        return;
    }

    st = HAL_CAN_Start(&hcan1);
    if (st != HAL_OK)
    {
        printf("[CAN] HAL_CAN_Start FAILED st=%d err=0x%08lX\r\n",
               (int)st, (unsigned long)hcan1.ErrorCode);
        return;
    }
    printf("[CAN] started, waiting for frames...\r\n");

#ifdef can_test

    HAL_UART_Receive_IT(&huart2, &dbg_rx_byte, 1);
#endif
}

void APP_CAN_Run(void)
{
    CAN_RxHeaderTypeDef rx;
    uint8_t data[8];

    while (HAL_CAN_GetRxMessage(&hcan1, CAN_RX_FIFO0, &rx, data) == HAL_OK)
    {

        switch (rx.StdId)
        {
        case CAN_ID_VEHICLE:

            g_vehicle.speed = (uint16_t)(data[0] | (data[1] << 8));
            g_vehicle.rpm = (uint16_t)(data[2] | (data[3] << 8));
            g_vehicle.fuel = data[4];
            g_vehicle.temp = data[5];
            break;

        case CAN_ID_STATUS:

            g_vehicle.icons = data[0];
            break;

        default:

            break;
        }
    }
}

#ifdef can_test

static void APP_CAN_DebugSend(const char *line)
{

    int speed, rpm, fuel, temp, icons;
    CAN_TxHeaderTypeDef tx;
    uint32_t mailbox;
    uint8_t data[8];

    if (sscanf(line, "%d,%d,%d,%d,%d", &speed, &rpm, &fuel, &temp, &icons) != 5)
    {
        printf("[CAN] bad input, expect: speed,rpm,fuel,temp,icons\r\n");
        return;
    }

    printf("[CAN] TX: %d,%d,%d,%d,%d\r\n", speed, rpm, fuel, temp, icons);

    tx.StdId = CAN_ID_VEHICLE;
    tx.ExtId = 0;
    tx.IDE = CAN_ID_STD;
    tx.RTR = CAN_RTR_DATA;
    tx.DLC = 8;
    tx.TransmitGlobalTime = DISABLE;

    data[0] = (uint8_t)(speed & 0xFF);
    data[1] = (uint8_t)((speed >> 8) & 0xFF);
    data[2] = (uint8_t)(rpm & 0xFF);
    data[3] = (uint8_t)((rpm >> 8) & 0xFF);
    data[4] = (uint8_t)fuel;
    data[5] = (uint8_t)temp;
    data[6] = 0;
    data[7] = 0;

    HAL_CAN_AddTxMessage(&hcan1, &tx, data, &mailbox);

    tx.StdId = CAN_ID_STATUS;
    tx.DLC = 1;
    data[0] = (uint8_t)icons;
    HAL_CAN_AddTxMessage(&hcan1, &tx, data, &mailbox);

}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART2)
    {
        return;
    }

    if (dbg_rx_byte == '\n' || dbg_rx_byte == '\r')
    {
        if (dbg_len > 0)
        {
            dbg_line[dbg_len] = '\0';
            dbg_len = 0;
            dbg_line_ready = 1;

        }
    }
    else if (dbg_len < sizeof(dbg_line) - 1)
    {

        dbg_line[dbg_len++] = (char)dbg_rx_byte;
    }

    HAL_UART_Receive_IT(&huart2, &dbg_rx_byte, 1);
}

void APP_CAN_DebugPoll(void)
{
    if (dbg_line_ready)
    {

        dbg_line_ready = 0;
        APP_CAN_DebugSend(dbg_line);
    }
}
#endif
