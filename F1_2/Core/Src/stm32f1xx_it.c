#include "main.h"
#include "stm32f1xx_it.h"
#include "FreeRTOS.h"
#include "task.h"

void NMI_Handler(void)
{

   while (1)
  {
  }

}

void HardFault_Handler(void)
{

  while (1)
  {

  }
}

void MemManage_Handler(void)
{

  while (1)
  {

  }
}

void BusFault_Handler(void)
{

  while (1)
  {

  }
}

void UsageFault_Handler(void)
{

  while (1)
  {

  }
}

void DebugMon_Handler(void)
{

}

void SysTick_Handler(void)
{

  HAL_IncTick();
#if (INCLUDE_xTaskGetSchedulerState == 1 )
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
  {
#endif
  xPortSysTickHandler();
#if (INCLUDE_xTaskGetSchedulerState == 1 )
  }
#endif

}

void EXTI4_IRQHandler(void)
{

  HAL_GPIO_EXTI_IRQHandler(Key2_Pin);

}

void EXTI9_5_IRQHandler(void)
{

  HAL_GPIO_EXTI_IRQHandler(Key3_Pin);
  HAL_GPIO_EXTI_IRQHandler(Key4_Pin);

}

void EXTI15_10_IRQHandler(void)
{

  HAL_GPIO_EXTI_IRQHandler(Key1_Pin);

}
