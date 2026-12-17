#ifndef __OTA_HTTP_H
#define __OTA_HTTP_H

#include "esp8266.h"
#include "ota_flags.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define OTA_SERVER_IP "iot-api.heclouds.com"

#define OTA_SERVER_PORT 80

#define OTA_PRODUCT_ID "YourProductID"
#define OTA_DEVICE_NAME "YourDeviceName"
#define OTA_USER_ID "YourUserID"

#define OTA_AUTHORIZATION "YourAuthorizationToken"

#define OTA_VERSION_MAJOR 1
#define OTA_VERSION_MINOR 0
#define OTA_VERSION_PATCH 0

#define OTA_VERSION_STR "V1.0.0"

#define OTA_VERSION_NUM "1.0.0"

typedef enum
{
    OTA_OK = 0,
    OTA_ERR_TCP = 1,
    OTA_ERR_SEND = 2,
    OTA_ERR_TIMEOUT = 3,
    OTA_ERR_NO_TASK = 4,
    OTA_ERR_PARSE = 5,
    OTA_ERR_DOWNLOAD = 6,
    OTA_ERR_FLASH = 7
} OTA_Result;

static inline const char *OTA_ResultStr(OTA_Result r)
{
    switch (r)
    {
    case OTA_OK:
        return "OK";
    case OTA_ERR_TCP:
        return "TCP_FAIL";
    case OTA_ERR_SEND:
        return "SEND_FAIL";
    case OTA_ERR_TIMEOUT:
        return "TIMEOUT";
    case OTA_ERR_NO_TASK:
        return "NO_TASK";
    case OTA_ERR_PARSE:
        return "PARSE_FAIL";
    case OTA_ERR_DOWNLOAD:
        return "DOWNLOAD_FAIL";
    case OTA_ERR_FLASH:
        return "FLASH_FAIL";
    default:
        return "UNKNOWN";
    }
}

typedef struct
{
    char target_ver[24];
    uint32_t tid;
    uint32_t size;
    char md5[33];
    uint8_t type;
    uint8_t valid;
} OTA_TaskInfo;

extern OTA_TaskInfo ota_task;

extern volatile uint8_t ota_download_progress;

OTA_Result OTA_ReportAndCheck(void);

OTA_Result OTA_ReportVersion(void);

OTA_Result OTA_CheckTask(void);

OTA_Result OTA_DownloadFirmware(uint16_t range_size);

void OTA_ESP_EnterCmdMode(void);

void OTA_ESP_CloseAllTCP(void);

void OTA_ESP_Cleanup(void);

void OTA_Disconnect(void);

int OTA_VerifyFirmware(uint32_t total_size, const char *expected_md5);

int OTA_CompareVersion(const char *new_ver, const char *cur_ver);

#endif
