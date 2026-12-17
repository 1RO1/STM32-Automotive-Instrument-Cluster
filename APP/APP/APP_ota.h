#ifndef __APP_OTA_H
#define __APP_OTA_H

#include <stdint.h>

void APP_OTA_Run(void);

void APP_OTA_StartDownload(void);

extern volatile uint8_t ota_busy;

extern volatile uint8_t ota_download_requested;

extern volatile uint8_t g_ota_stop_feed_dog;

void APP_OTA_RequestDownload(void);

#endif
