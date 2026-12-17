#include "APP_ota.h"

#include "ota_http.h"
#include "ota_flags.h"
#include "ESP_MQTT.h"
#include "esp8266.h"
#include "APP_lv_gui.h"
#include "iwdg.h"

#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <string.h>

extern osSemaphoreId_t OTA_READYHandle;

extern osThreadId_t espRxHandle;

#define OTA_CHUNK_SIZE 3584

static void APP_OTA_SyncVersion(void);
static void APP_OTA_CheckFlags(uint32_t *up_flag);
static void APP_OTA_BackupFirmware(uint32_t fw_size);

volatile uint8_t ota_busy = 0;

volatile uint8_t ota_download_requested = 0;

volatile uint8_t g_ota_stop_feed_dog = 0;

void APP_OTA_RequestDownload(void)
{

    if (ota_busy)
    {
        printf("[OTA] Already downloading, ignore request\r\n");
        return;
    }
    printf("[OTA] Download requested by user\r\n");
    ota_download_requested = 1;
}

#define BACKUP_BUF_SIZE 4096

static uint8_t __attribute__((aligned(4))) backup_buf[BACKUP_BUF_SIZE];

void APP_OTA_Run(void)
{

    osSemaphoreAcquire(OTA_READYHandle, osWaitForever);

    osThreadSuspend(espRxHandle);

    vTaskDelay(pdMS_TO_TICKS(100));

    OTA_ESP_EnterCmdMode();
    ESP_MQTT_Disconnect(2000);
    OTA_ESP_CloseAllTCP();
    vTaskDelay(pdMS_TO_TICKS(100));

    APP_OTA_SyncVersion();

    uint32_t up_flag;
    APP_OTA_CheckFlags(&up_flag);

    if (up_flag == UPGRADE_MAGIC_COMMITTED)
    {

        printf("[OTA] BootLoader has flashed new firmware!\r\n");

        OTA_Result ret = OTA_ReportVersion();

        uint32_t fw_size = Flags_ReadFwSize();
        APP_OTA_BackupFirmware(fw_size);
        Flags_WriteBackupVer(OTA_VERSION_STR);
        Flags_WriteBackupFwSize(fw_size);

        Flags_WriteCurrentVer(OTA_VERSION_STR);
        Flags_SetProtectFlag(PROTECT_MAGIC_OK);

        Flags_ClearBootFailCnt();
        Flags_SetUpgradeFlag(UPGRADE_MAGIC_NONE);
        Flags_SaveDownloadedSize(0);
        Flags_WriteNewVer("");

        ESP_MQTT_Connect(5000);
        osThreadResume(espRxHandle);
        return;
    }
    else if (up_flag == UPGRADE_MAGIC_READY)
    {

        char saved_md5[33];
        Flags_ReadMd5(saved_md5);
        uint32_t fw_size = Flags_ReadFwSize();

        if (fw_size > 0 && OTA_VerifyFirmware(fw_size, saved_md5))
        {
            printf("[OTA] Firmware VERIFIED OK, ready for bootloader\r\n");

        }
        else
        {

            printf("[OTA] Firmware CORRUPTED, clearing\r\n");
            Flags_SetUpgradeFlag(UPGRADE_MAGIC_NONE);
            Flags_SaveDownloadedSize(0);
            Flags_WriteNewVer("");
        }
    }
    else
    {

        OTA_Result ret = OTA_ReportAndCheck();
        if (ret == OTA_OK)
        {

            if (OTA_CompareVersion(ota_task.target_ver, OTA_VERSION_STR) > 0)
            {

                gui_set_ota_available(1);

            }
            else
            {

            }
        }
        else
        {

        }
    }

    ESP_MQTT_Connect(5000);
    osThreadResume(espRxHandle);
}

void APP_OTA_StartDownload(void)
{
    printf("[OTA] User triggered download\r\n");

    ota_busy = 1;

    osThreadSuspend(espRxHandle);
    vTaskDelay(pdMS_TO_TICKS(100));
    OTA_ESP_EnterCmdMode();
    ESP_MQTT_Disconnect(2000);
    OTA_ESP_CloseAllTCP();
    vTaskDelay(pdMS_TO_TICKS(100));

    printf("[OTA] Downloading...\r\n");

    OTA_Result ret = OTA_DownloadFirmware(OTA_CHUNK_SIZE);
    printf("[OTA] OTA_DownloadFirmware returned: %s (%d)\r\n",
           OTA_ResultStr(ret), (int)ret);

    if (ret == OTA_OK)
    {
        printf("\r\n========================================\r\n");
        printf("[OTA] Download OK, rebooting...\r\n");
        printf("========================================\r\n\r\n");

        g_ota_stop_feed_dog = 1;

        IWDG->KR = 0x5555;
        IWDG->PR = 0x00;

        IWDG->RLR = 4000;

        IWDG->KR = 0xAAAA;

        while (1)
            ;

    }
    else
    {

        printf("[OTA] Download failed: %s\r\n", OTA_ResultStr(ret));
        ota_busy = 0;
        ESP_MQTT_Connect(5000);
        osThreadResume(espRxHandle);

        gui_ota_download_failed();

    }
}

static void APP_OTA_SyncVersion(void)
{
    char flags_ver[24];
    Flags_ReadCurrentVer(flags_ver);

    if (flags_ver[0] != '\0' && flags_ver[0] != 0xFF)
    {

        if (strcmp(flags_ver, OTA_VERSION_STR) != 0)
            printf("[OTA] WARNING: flags ver mismatch!\r\n");
    }
    else
    {

        Flags_WriteCurrentVer(OTA_VERSION_STR);
    }
}

static void APP_OTA_CheckFlags(uint32_t *up_flag)
{
    *up_flag = Flags_ReadUpgradeFlag();

    if (*up_flag != UPGRADE_MAGIC_NONE &&
        *up_flag != UPGRADE_MAGIC_READY &&
        *up_flag != UPGRADE_MAGIC_COMMITTED)
    {

        printf("[OTA] Flags uninitialized (0x%08lX), formatting...\r\n",
               (unsigned long)*up_flag);
        Flags_Format();

        *up_flag = UPGRADE_MAGIC_NONE;

    }
}

static void APP_OTA_BackupFirmware(uint32_t fw_size)
{

#define ZONE1_BASE 0x00000000U

#define ZONE2_BASE 0x00600000U

    uint32_t offset;
    uint32_t sector;

    if (fw_size == 0)
    {

        printf("[OTA] Backup skipped: fw_size=0\r\n");
        return;
    }

    for (sector = 0; sector < fw_size; sector += W25Q128_SECTOR_SIZE)
    {
        W25Q128_SectorErase(ZONE2_BASE + sector);
    }

    for (offset = 0; offset < fw_size; offset += BACKUP_BUF_SIZE)
    {

        uint32_t chunk = (fw_size - offset > BACKUP_BUF_SIZE)
                             ? BACKUP_BUF_SIZE
                             : (fw_size - offset);

        W25Q128_Read(ZONE1_BASE + offset, backup_buf, chunk);
        W25Q128_Write(ZONE2_BASE + offset, backup_buf, chunk);

    }

    printf("[OTA] Backup done (%lu bytes)\r\n", (unsigned long)fw_size);

}
