#ifndef __ESP8266_H
#define __ESP8266_H

#include "stm32f4xx_hal.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define BUFF_SIZE 4096

typedef enum
{
    ESP_OK = 0,
    ESP_ERROR = 1,
    ESP_TIMEOUT = 2
} ESP_ACK;

extern volatile uint32_t idle_isr_cnt;
extern volatile uint16_t esp_rx_len;
extern volatile uint8_t esp_rx_complete;
extern volatile uint8_t tcp_rx_flag;
extern volatile uint16_t TCP_DataLength;
extern char TCPdata[4096];
extern uint8_t ESP_Buff[4096];

void Start_Recv(void);

void ESP_REST(void);

ESP_ACK ESP_SendCmd(const char *cmd, const char *ack, uint32_t timeout);

ESP_ACK ESP_Connect_Wifi(const char *ssid, const char *pass);

ESP_ACK ESP_Connect_TCP(const char *ServerIP, uint16_t ServerPort, uint32_t timeout);

ESP_ACK ESP_SendToTCPServer(const char *txData, uint32_t timeout);

void ESP_ReveToTVPServer(void);

#endif
