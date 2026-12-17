#include "ESP_MQTT.h"

ESP_MQTT_HandleTypeDef hmqtt = {0};

void ESP_MQTT_InitParam(void)
{

    memset(&hmqtt, 0, sizeof(ESP_MQTT_HandleTypeDef));

    strcpy(hmqtt.product_id, MQTT_PRODUCT_ID);
    strcpy(hmqtt.dev_name, MQTT_DEVICE_NAME);
    strcpy(hmqtt.auth_param, MQTT_AUTH_PARAM);
    strcpy(hmqtt.broker, MQTT_BROKER_URL);
    hmqtt.port = MQTT_BROKER_PORT;

    hmqtt.state = MQTT_STATE_IDLE;
}

static ESP_ACK ESP_MQTT_SetUserCfg(uint32_t timeout)
{
    char cmd_buf[512] = {0};

    sprintf(cmd_buf, "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n",
            hmqtt.dev_name, hmqtt.product_id, hmqtt.auth_param);

    ESP_ACK ret = ESP_SendCmd(cmd_buf, "OK", timeout);
    if (ret == ESP_OK)
    {

        hmqtt.state = MQTT_STATE_CFG_READY;
    }

    return ret;
}

static ESP_ACK ESP_MQTT_ConnectBroker(uint32_t timeout)
{
    char cmd_buf[128] = {0};

    sprintf(cmd_buf, "AT+MQTTCONN=0,\"%s\",%d,1\r\n", hmqtt.broker, hmqtt.port);
    ESP_ACK ret = ESP_SendCmd(cmd_buf, "OK", timeout);

    if (ret == ESP_OK)
    {

        hmqtt.state = MQTT_STATE_CONNECTED;
    }
    return ret;
}

static ESP_ACK ESP_MQTT_SubscribeTopic(uint32_t timeout)
{

    char sub_cmd[128] = {0};
    char topic_buf[96] = {0};
    ESP_ACK ret;

    sprintf(topic_buf, MQTT_TOPIC_POST_REPLY, hmqtt.product_id, hmqtt.dev_name);
    sprintf(sub_cmd, "AT+MQTTSUB=0,\"%s\",0\r\n", topic_buf);
    ret = ESP_SendCmd(sub_cmd, "OK", timeout);
    if (ret != ESP_OK)
        return ret;

    memset(topic_buf, 0, sizeof(topic_buf));
    sprintf(topic_buf, MQTT_TOPIC_PROP_SET, hmqtt.product_id, hmqtt.dev_name);
    memset(sub_cmd, 0, sizeof(sub_cmd));
    sprintf(sub_cmd, "AT+MQTTSUB=0,\"%s\",0\r\n", topic_buf);
    ret = ESP_SendCmd(sub_cmd, "OK", timeout);
    if (ret == ESP_OK)
    {

        hmqtt.state = MQTT_STATE_SUB_OK;
    }
    return ret;
}

ESP_ACK ESP_MQTT_Connect(uint32_t timeout)
{
    ESP_ACK ret;

    ret = ESP_MQTT_SetUserCfg(timeout);
    if (ret != ESP_OK)
    {

        printf("[MQTT] 鉴权失败\r\n");
        hmqtt.state = MQTT_STATE_ERR;
        return ret;
    }

    vTaskDelay(pdMS_TO_TICKS(300));

    ret = ESP_MQTT_ConnectBroker(timeout);
    if (ret != ESP_OK)
    {

        printf("[MQTT] 连接失败\r\n");
        hmqtt.state = MQTT_STATE_ERR;
        return ret;
    }

    vTaskDelay(pdMS_TO_TICKS(300));

    ret = ESP_MQTT_SubscribeTopic(timeout);
    if (ret != ESP_OK)
    {

        printf("[MQTT] 订阅失败\r\n");
        hmqtt.state = MQTT_STATE_ERR;
        return ret;
    }

    return ESP_OK;
}

ESP_ACK ESP_MQTT_PublishProperty(const char *json_data, uint32_t timeout)
{

    if (hmqtt.state != MQTT_STATE_SUB_OK)
    {
        printf("[MQTT] 禁止发布\r\n");
        return ESP_ERROR;
    }

    char pub_cmd[1024] = {0};
    char topic_buf[96] = {0};
    char escaped_json[512] = {0};

    int j = 0;

    for (int i = 0; json_data[i] != '\0' && j < (int)sizeof(escaped_json) - 2; i++)
    {

        if (json_data[i] == '"' || json_data[i] == ',')
            escaped_json[j++] = '\\';
        escaped_json[j++] = json_data[i];
    }

    escaped_json[j] = '\0';

    sprintf(topic_buf, MQTT_TOPIC_POST, hmqtt.product_id, hmqtt.dev_name);

    sprintf(pub_cmd, "AT+MQTTPUB=0,\"%s\",\"%s\",0,0\r\n", topic_buf, escaped_json);

    ESP_ACK ret = ESP_SendCmd(pub_cmd, "OK", timeout);
    if (ret == ESP_OK)
    {

    }
    else
    {

        printf("[MQTT] 属性上报超时/失败\r\n");
    }
    return ret;
}

void ESP_MQTT_MsgProcess(void)
{

    if (tcp_rx_flag == 0)
        return;

    tcp_rx_flag = 0;

}

ESP_ACK ESP_MQTT_Disconnect(uint32_t timeout)
{
    ESP_ACK ret = ESP_SendCmd("AT+MQTTCLEAN=0\r\n", "OK", timeout);

    hmqtt.state = MQTT_STATE_IDLE;
    return ret;
}
