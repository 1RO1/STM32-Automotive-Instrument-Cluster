#include "main.h"
#include "stm32f4xx_it.h"

#include "esp8266.h"
extern UART_HandleTypeDef huart6;
extern uint8_t usart6_idle_flag;

extern DMA_HandleTypeDef hdma_spi1_tx;
extern DMA_HandleTypeDef hdma_spi3_tx;
extern DMA_HandleTypeDef hdma_usart6_rx;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart6;
extern TIM_HandleTypeDef htim7;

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

void DMA1_Stream5_IRQHandler(void)
{

  HAL_DMA_IRQHandler(&hdma_spi3_tx);

}

void USART2_IRQHandler(void)
{

  HAL_UART_IRQHandler(&huart2);

}

void TIM7_IRQHandler(void)
{

  HAL_TIM_IRQHandler(&htim7);

}

void DMA2_Stream1_IRQHandler(void)
{

  HAL_DMA_IRQHandler(&hdma_usart6_rx);

}

void DMA2_Stream3_IRQHandler(void)
{

  HAL_DMA_IRQHandler(&hdma_spi1_tx);

}

void USART6_IRQHandler(void)
{

  HAL_UART_IRQHandler(&huart6);

}
