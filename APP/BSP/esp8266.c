#include "esp8266.h"

uint8_t ESP_Buff[BUFF_SIZE] = {0};

volatile uint16_t esp_rx_len = 0;

volatile uint8_t esp_rx_complete = 0;

volatile uint8_t tcp_rx_flag = 0;

volatile uint16_t TCP_DataLength = 0;

volatile uint32_t idle_isr_cnt = 0;

char TCPdata[4096] = {0};

extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart6;

static ESP_ACK parse_ipd(char *recvdata, uint16_t *data_length, char *data, uint16_t data_size)
{

    const char *start = strstr(recvdata, "+IPD");
    if (!start)
        return ESP_ERROR;

    start += 4;

    const char *p_comma = strchr(start, ',');
    const char *p_colon = strchr(start, ':');
    if (!p_comma || !p_colon)
        return ESP_ERROR;

    *data_length = atoi(p_comma + 1);
    uint16_t len = *data_length;

    if (len > data_size)
        return ESP_ERROR;

    memcpy(data, p_colon + 1, len);

    data[len] = '\0';
    return ESP_OK;
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t size)
{

    if (huart->Instance != USART6)
        return;

    if (HAL_UARTEx_GetRxEventType(huart) != HAL_UART_RXEVENT_IDLE)
        return;

    idle_isr_cnt++;

    if (parse_ipd((char *)ESP_Buff, (uint16_t *)&TCP_DataLength, TCPdata, 4096) == 0)
        tcp_rx_flag = 1;

    esp_rx_len = size;
    esp_rx_complete = 1;
}

void ESP_REST(void)
{

    HAL_GPIO_WritePin(ESP_RST_GPIO_Port, ESP_RST_Pin, GPIO_PIN_RESET);
    vTaskDelay(500);

    HAL_GPIO_WritePin(ESP_RST_GPIO_Port, ESP_RST_Pin, GPIO_PIN_SET);
    vTaskDelay(500);
}

void Start_Recv(void)
{
    esp_rx_complete = 0;
    memset(ESP_Buff, 0, BUFF_SIZE);

    if (huart6.RxState != HAL_UART_STATE_READY)
        HAL_UART_AbortReceive(&huart6);

    HAL_UARTEx_ReceiveToIdle_DMA(&huart6, ESP_Buff, BUFF_SIZE);
}

ESP_ACK ESP_SendCmd(const char *cmd, const char *ack, uint32_t timeout)
{
    HAL_StatusTypeDef hal_ret;

    HAL_UART_AbortReceive(&huart6);

    if (huart6.Instance)
    {
        __HAL_UART_CLEAR_PEFLAG(&huart6);
    }

    while (__HAL_UART_GET_FLAG(&huart6, UART_FLAG_RXNE))
    {
        (void)READ_REG(huart6.Instance->DR);
    }

    memset(ESP_Buff, 0, BUFF_SIZE);
    esp_rx_complete = 0;

    if (HAL_UARTEx_ReceiveToIdle_DMA(&huart6, ESP_Buff, BUFF_SIZE) != HAL_OK)
    {
        HAL_UART_AbortReceive(&huart6);
        vTaskDelay(pdMS_TO_TICKS(10));
        if (HAL_UARTEx_ReceiveToIdle_DMA(&huart6, ESP_Buff, BUFF_SIZE) != HAL_OK)
            return ESP_ERROR;
    }

    HAL_UART_Transmit(&huart6, (uint8_t *)cmd, strlen(cmd), 1000);

#ifdef ESP_DBG_ENABLE

    {
        char tx_log[256] = {0};
        int len = strlen(cmd);
        if (len > 0 && cmd[len - 1] == '\n')
            len--;
        if (len > 0 && cmd[len - 1] == '\r')
            len--;

        snprintf(tx_log, sizeof(tx_log), "[ESP TX] %.*s\r\n", len, cmd);

        HAL_UART_Transmit(&huart2, (uint8_t *)tx_log, strlen(tx_log), 0xfff);
    }
#endif

    uint32_t t_start = HAL_GetTick();
    uint16_t acc_len = 0;
    uint8_t rearm_err = 0;

    while (HAL_GetTick() - t_start < timeout)
    {

        if (esp_rx_complete)
        {
            esp_rx_complete = 0;
            acc_len += esp_rx_len;

#ifdef ESP_DBG_ENABLE

            {
                char rx_label[] = "[ESP RX] ";
                HAL_UART_Transmit(&huart2, (uint8_t *)rx_label, strlen(rx_label), 0xfff);

                HAL_UART_Transmit(&huart2, ESP_Buff, strlen((char *)ESP_Buff), 0xfff);
                HAL_UART_Transmit(&huart2, (uint8_t *)"\r\n", 2, 0xfff);
            }
#endif

            if (strstr((const char *)ESP_Buff, ack))
                return ESP_OK;

            if (acc_len < BUFF_SIZE)
            {
                hal_ret = HAL_UARTEx_ReceiveToIdle_DMA(&huart6, ESP_Buff + acc_len, BUFF_SIZE - acc_len);
                if (hal_ret != HAL_OK)
                    rearm_err = 1;
            }
            else
            {

                acc_len = 0;
                memset(ESP_Buff, 0, BUFF_SIZE);
                HAL_UARTEx_ReceiveToIdle_DMA(&huart6, ESP_Buff, BUFF_SIZE);
            }
        }
        if (rearm_err)
            break;

        vTaskDelay(pdMS_TO_TICKS(1));
    }

#ifdef ESP_DBG_ENABLE

    {
        char to_log[256] = {0};
        int len = strlen(cmd);
        if (len > 0 && cmd[len - 1] == '\n')
            len--;
        if (len > 0 && cmd[len - 1] == '\r')
            len--;
        snprintf(to_log, sizeof(to_log), "[ESP TIMEOUT] cmd=\"%.*s\" ack=\"%s\" buf=[%s]\r\n", len, cmd, ack, ESP_Buff);
        HAL_UART_Transmit(&huart2, (uint8_t *)to_log, strlen(to_log), 0xfff);
    }
#endif

    HAL_UART_AbortReceive(&huart6);
    return ESP_TIMEOUT;
}

ESP_ACK ESP_Connect_Wifi(const char *ssid, const char *pass)
{
    ESP_ACK ret;

    printf("[WiFi] 等待ESP8266就绪...\r\n");
    for (int i = 0; i < 5; i++)
    {

        ret = ESP_SendCmd("AT\r\n", "OK", 2000);
        if (ret == ESP_OK)
        {
            printf("[WiFi] ESP8266 AT就绪\r\n");
            break;
        }

        if (ret == ESP_ERROR)
            printf("[WiFi] DMA硬件错误，重试%d/5...\r\n", i + 1);
        else
            printf("[WiFi] AT无响应(超时)，重试%d/5...\r\n", i + 1);

        vTaskDelay(pdMS_TO_TICKS(500));
    }

    if (ret != ESP_OK)
    {
        printf("[WiFi] ESP8266无响应，放弃\r\n");
        return ret;
    }

    printf("[WiFi] 设置Station模式...\r\n");
    ret = ESP_SendCmd("AT+CWMODE=1\r\n", "OK", 2000);
    if (ret != ESP_OK)
    {
        printf("[WiFi] CWMODE设置失败\r\n");
        return ret;
    }
    printf("[WiFi] Station模式OK\r\n");
    vTaskDelay(pdMS_TO_TICKS(500));

    printf("[WiFi] 连接AP: %s...\r\n", ssid);
    char cmd[64] = {0};
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, pass);

    ret = ESP_SendCmd(cmd, "OK", 10000);
    if (ret != ESP_OK)
    {
        printf("[WiFi] AP连接失败\r\n");
        return ret;
    }
    printf("[WiFi] AP连接成功\r\n");
    return ESP_OK;
}

ESP_ACK ESP_Connect_TCP(const char *ServerIP, uint16_t ServerPort, uint32_t timeout)
{

    char cmd[100] = {0};

    sprintf(cmd, "AT+CIPSTART=\"TCP\",\"%s\",%d\r\n", ServerIP, ServerPort);

    ESP_ACK ret = ESP_SendCmd(cmd, "CONNECT", timeout);
    if (ret == ESP_OK)
        return ESP_OK;

    printf("TCP FAIL: %s (buf=%.60s)\r\n",
           ret == ESP_TIMEOUT ? "TIMEOUT" : "ERROR",
           ESP_Buff);
    return ret;
}

ESP_ACK ESP_SendToTCPServer(const char *txData, uint32_t timeout)
{
    char cmd[100] = {0};

    uint16_t len = strlen(txData);

    sprintf(cmd, "AT+CIPSEND=%d\r\n", len);
    if (ESP_OK != ESP_SendCmd(cmd, ">", timeout))
    {
        printf("CIPSEND wait '>' Timeout\r\n");

        return ESP_TIMEOUT;
    }

    if (ESP_OK == ESP_SendCmd(txData, "SEND OK", timeout))
        return ESP_OK;
    printf("Send TIMEOUT\r\n");
    return ESP_TIMEOUT;
}

void ESP_ReveToTVPServer(void)
{

}
