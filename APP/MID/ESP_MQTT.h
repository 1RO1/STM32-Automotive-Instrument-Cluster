#ifndef __ESP_MQTT_H
#define __ESP_MQTT_H

#include "esp8266.h"

#include <stdint.h>

#include <string.h>

#include <stdio.h>

#define MQTT_BROKER_URL "mqtts.heclouds.com"

#define MQTT_BROKER_PORT 1883

#define MQTT_PRODUCT_ID "YourProductID"

#define MQTT_DEVICE_NAME "YourDeviceName"

#define MQTT_AUTH_PARAM "YourAuthParam"

#define MQTT_TOPIC_POST "$sys/%s/%s/thing/property/post"

#define MQTT_TOPIC_POST_REPLY "$sys/%s/%s/thing/property/post/reply"

#define MQTT_TOPIC_PROP_SET "$sys/%s/%s/thing/property/set"

#define USER_SSID "YourSSID"
#define USER_PASS "YourPassword"

typedef enum
{
    MQTT_STATE_IDLE = 0,
    MQTT_STATE_CFG_READY = 1,
    MQTT_STATE_CONNECTED = 2,
    MQTT_STATE_SUB_OK = 3,
    MQTT_STATE_ERR = 4
} MQTT_CONN_STATE;

typedef struct
{
    char product_id[64];
    char dev_name[64];
    char auth_param[256];

    char broker[64];
    uint16_t port;
    MQTT_CONN_STATE state;
} ESP_MQTT_HandleTypeDef;

extern ESP_MQTT_HandleTypeDef hmqtt;

void ESP_MQTT_InitParam(void);

ESP_ACK ESP_MQTT_Connect(uint32_t timeout);

ESP_ACK ESP_MQTT_PublishProperty(const char *json_data, uint32_t timeout);

void ESP_MQTT_MsgProcess(void);

ESP_ACK ESP_MQTT_Disconnect(uint32_t timeout);

#endif
