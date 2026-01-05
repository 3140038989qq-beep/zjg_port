#include "stm32f4xx_hal.h"

#ifdef HAL_UART_MODULE_ENABLED
void HAL_UART_MspInit(UART_HandleTypeDef* huart)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(huart->Instance == USART1)
  {
    __HAL_RCC_USART1_CLK_ENABLE();                              // 使能USART1时钟
    __HAL_RCC_GPIOA_CLK_ENABLE();                               // 使能GPIOA时钟
    /*  USART1 引脚配置
    PA9  ------> USART1_TX
    PA10 ------> USART1_RX 
    */
    GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10;               // 选择PIN_9, PIN10
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;                     // 复用推挽输出
    GPIO_InitStruct.Pull = GPIO_PULLUP;                         // 上拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;          // 高速
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;                // 复用为USART1
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);                     // 按上述配置初始化GA9，PA10

    HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);                    // 设置USART1中断优先级，抢占优先级0，子优先级0
    HAL_NVIC_EnableIRQ(USART1_IRQn);                            // 使能USART1中断
  }
  else if(huart->Instance == USART6)
  {
    __HAL_RCC_USART6_CLK_ENABLE();                               // 使能时钟
    __HAL_RCC_GPIOG_CLK_ENABLE();                               // 使能时钟
    /*  USART 引脚配置
    PG14  ------> USART6_TX
    PG9   ------> USART6_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_14;              // 选择PIN
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;                     // 复用推挽输出
    GPIO_InitStruct.Pull = GPIO_PULLUP;                         // 上拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;          // 高速
    GPIO_InitStruct.Alternate = GPIO_AF8_USART6;                // 复用
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);                     // 按上述配置初始化

    HAL_NVIC_SetPriority(USART6_IRQn, 0, 0);                    // 设置UART中断优先级，抢占优先级0，子优先级0
    HAL_NVIC_EnableIRQ(USART6_IRQn);                            // 使能UART中断
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* huart)
{
  if(huart->Instance == USART1)
  {
    __HAL_RCC_USART1_CLK_DISABLE();                             // 失能USART1时钟
    /*  USART1 引脚配置
    PA9  ------> USART1_TX
    PA10 ------> USART1_RX 
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9|GPIO_PIN_10);             // 将PA9，PA10初始化为默认值
    HAL_NVIC_DisableIRQ(USART1_IRQn);                           // 失能USART1中断
  }
  else if(huart->Instance == USART6)
  {
    __HAL_RCC_USART6_CLK_DISABLE();                              // 失能UART时钟
    /*  USART 引脚配置
    PG14  ------> USART6_TX
    PG9   ------> USART6_RX
    */
    HAL_GPIO_DeInit(GPIOG, GPIO_PIN_9|GPIO_PIN_14);            // 将PIN初始化为默认值
    HAL_NVIC_DisableIRQ(USART6_IRQn);                            // 失能UART中断
  }
}

#endif
