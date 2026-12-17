#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

#include "APP_can.h"

osThreadId CANTASKHandle;

void Can_Task(void const * argument);

void MX_FREERTOS_Init(void);

void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

static StaticTask_t xIdleTaskTCBBuffer;
static StackType_t xIdleStack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{
  *ppxIdleTaskTCBBuffer = &xIdleTaskTCBBuffer;
  *ppxIdleTaskStackBuffer = &xIdleStack[0];
  *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;

}

void MX_FREERTOS_Init(void) {

  osThreadDef(CANTASK, Can_Task, osPriorityNormal, 0, 256);
  CANTASKHandle = osThreadCreate(osThread(CANTASK), NULL);

}

void Can_Task(void const * argument)
{

  APP_CAN_Init();

  for(;;)
  {
    APP_CAN_KeyScan();
#ifdef CAN_TEST_FLAG
    APP_CAN_Run();
#endif
    osDelay(1);
  }

}
