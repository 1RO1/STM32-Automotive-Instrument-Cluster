#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

#include "usart.h"
#include <stdio.h>

#include "ili9341.h"
#include "touch.h"
#include "w25q128.h"
#include "esp8266.h"
#include "led.h"

#include "ESP_MQTT.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "APP_lv_gui.h"
#include "APP_ota.h"
#include "ota_http.h"
#include "iwdg.h"
#include "APP_can.h"

osThreadId_t LVGLTaskHandle;
const osThreadAttr_t LVGLTask_attributes = {
  .name = "LVGLTask",
  .stack_size = 2048 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};

osThreadId_t Lv_page_showHandle;
const osThreadAttr_t Lv_page_show_attributes = {
  .name = "Lv_page_show",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

osThreadId_t espRxHandle;
const osThreadAttr_t espRx_attributes = {
  .name = "espRx",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};

osThreadId_t OTAHandle;
const osThreadAttr_t OTA_attributes = {
  .name = "OTA",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

osThreadId_t IWDGHandle;
const osThreadAttr_t IWDG_attributes = {
  .name = "IWDG",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

osThreadId_t CANHandleHandle;
const osThreadAttr_t CANHandle_attributes = {
  .name = "CANHandle",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

osSemaphoreId_t LVGL_READYHandle;
const osSemaphoreAttr_t LVGL_READY_attributes = {
  .name = "LVGL_READY"
};

osSemaphoreId_t OTA_READYHandle;
const osSemaphoreAttr_t OTA_READY_attributes = {
  .name = "OTA_READY"
};

void LVGL_Task(void *argument);
void Lv_show(void *argument);
void ESP_RxTask(void *argument);
void OTA_Task(void *argument);
void IWDG_Task(void *argument);
void CAN_Task(void *argument);

void MX_FREERTOS_Init(void);

void vApplicationTickHook(void);

__weak void vApplicationTickHook(void)
{

}

void MX_FREERTOS_Init(void) {

  LVGL_READYHandle = osSemaphoreNew(1, 0, &LVGL_READY_attributes);

  OTA_READYHandle = osSemaphoreNew(1, 0, &OTA_READY_attributes);

  LVGLTaskHandle = osThreadNew(LVGL_Task, NULL, &LVGLTask_attributes);

  Lv_page_showHandle = osThreadNew(Lv_show, NULL, &Lv_page_show_attributes);

  espRxHandle = osThreadNew(ESP_RxTask, NULL, &espRx_attributes);

  OTAHandle = osThreadNew(OTA_Task, NULL, &OTA_attributes);

  IWDGHandle = osThreadNew(IWDG_Task, NULL, &IWDG_attributes);

  CANHandleHandle = osThreadNew(CAN_Task, NULL, &CANHandle_attributes);

}

void LVGL_Task(void *argument)
{

  osSemaphoreAcquire(LVGL_READYHandle, osWaitForever);

  for (;;)
  {
    lv_timer_handler();
    vTaskDelay(pdMS_TO_TICKS(1));
  }

}

void Lv_show(void *argument)
{

  LCD_Init();
  TP_Init();
  W25Q128_Init();
  LED_Init();
  lv_init();
  lv_port_disp_init();
  lv_port_indev_init();

  lv_gui();
  gui_set_version(OTA_VERSION_STR);
  osSemaphoreRelease(LVGL_READYHandle);

  for (;;)
  {
    vTaskDelay(pdMS_TO_TICKS(100));
  }

}

void ESP_RxTask(void *argument)
{

  ESP_ACK ret;

  ESP_REST();
  ESP_MQTT_InitParam();

  ret = ESP_Connect_Wifi(USER_SSID, USER_PASS);
  if (ret != ESP_OK)
  {
    printf("WiFi连接失败,任务挂起\r\n");
    vTaskDelete(NULL);
  }
  printf("WiFi连接成功\r\n");
  gui_set_wifi(1);
  vTaskDelay(pdMS_TO_TICKS(1000));

  ret = ESP_MQTT_Connect(5000);
  if (ret != ESP_OK)
  {
    printf("MQTT连接失败,等待重连\r\n");
  }

  osSemaphoreRelease(OTA_READYHandle);
  printf("[ESP] Init complete, OTA_READY released\r\n");

  while (1)
  {
    ESP_MQTT_MsgProcess();
    vTaskDelay(pdMS_TO_TICKS(10));
  }

}

void OTA_Task(void *argument)
{

  APP_OTA_Run();

  gui_set_ota_download_callback(APP_OTA_RequestDownload);

#define OTA_CHECK_INTERVAL_MS 10000
#define OTA_POLL_INTERVAL_MS 500
  uint32_t next_check_tick = HAL_GetTick() + OTA_CHECK_INTERVAL_MS;

  for (;;)
  {
    vTaskDelay(pdMS_TO_TICKS(OTA_POLL_INTERVAL_MS));

    if (ota_download_requested)
    {
      ota_download_requested = 0;
      vTaskDelay(pdMS_TO_TICKS(200));
      APP_OTA_StartDownload();

      next_check_tick = HAL_GetTick() + OTA_CHECK_INTERVAL_MS;
      continue;
    }

    if (ota_busy)
    {
      continue;
    }

    if (HAL_GetTick() < next_check_tick)
    {
      continue;
    }
    next_check_tick = HAL_GetTick() + OTA_CHECK_INTERVAL_MS;

    osThreadSuspend(espRxHandle);
    vTaskDelay(pdMS_TO_TICKS(100));
    OTA_ESP_EnterCmdMode();
    ESP_MQTT_Disconnect(2000);
    OTA_ESP_CloseAllTCP();
    vTaskDelay(pdMS_TO_TICKS(100));

    OTA_Result ret = OTA_CheckTask();
    if (ret == OTA_OK && OTA_CompareVersion(ota_task.target_ver, OTA_VERSION_STR) > 0)
    {
      gui_set_ota_available(1);
    }
    else
    {
      gui_set_ota_available(0);
    }

    if (!ota_busy)
    {
      ESP_MQTT_Connect(5000);
      osThreadResume(espRxHandle);
    }
  }

}

void IWDG_Task(void *argument)
{

  for (;;)
  {
    if (!g_ota_stop_feed_dog)
    {
      HAL_IWDG_Refresh(&hiwdg);
    }
    osDelay(2000);
  }

}

void CAN_Task(void *argument)
{

  APP_CAN_Init();

  for (;;)
  {

    APP_CAN_Run();
    vTaskDelay(pdMS_TO_TICKS(5));
  }

}
