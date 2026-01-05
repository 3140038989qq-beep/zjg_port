#include "stm32f4xx_hal.h"

#ifdef HAL_ADC_MODULE_ENABLED
void HAL_ADC_MspInit(ADC_HandleTypeDef* hadc)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(hadc->Instance == ADC1)
  {
    __HAL_RCC_ADC1_CLK_ENABLE();                                // 使能ADC1时钟
    __HAL_RCC_GPIOC_CLK_ENABLE();                               // 使能GPIOC时钟
    /*      ADC1 引脚配置
    PC0  ------> ADC123_CHANNEL10  Gas
    PC4  ------> ADC12_CHANNEL14  Air
    */
    GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_4;                // 配置引脚
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;                    // 模拟模式
    GPIO_InitStruct.Pull = GPIO_NOPULL;                         // 无上下拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;          // 高速
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);                     // 按上述设置配置
  }
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef* hadc)
{
  if(hadc->Instance == ADC1)
  {
    __HAL_RCC_ADC1_CLK_DISABLE();                               // 失能ADC1时钟
    /*      ADC1 引脚配置
    PC0  ------> ADC123_CHANNEL10  Gas
    PC4  ------> ADC12_CHANNEL14  Air
    */
    HAL_GPIO_DeInit(GPIOC, GPIO_PIN_0|GPIO_PIN_4);              // 初始化为默认值
  }
}

#endif


