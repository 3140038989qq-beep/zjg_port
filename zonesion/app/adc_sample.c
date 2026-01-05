/*********************************************************************************************
* 文件：adc_sample.c
* 作者：Zhouchj 2020.09.28
* 描述：ADC例程源文件
* 修改：
* 注释：
*********************************************************************************************/
#include "adc_sample.h"
#include "drivers/adc.h"

rt_adc_device_t adc_dev = RT_NULL;

/*********************************************************************************************
* 名称：air_open()
* 功能：空气质量、烟雾使用ADC设备初始化
* 参数：无
* 返回：   -1 -> ADC设备使能失败
*       other -> ADC设备使能成功
* 修改：
* 注释：
*********************************************************************************************/
int adc_open(void)
{
  if(adc_dev == RT_NULL) return -1;
  if(rt_adc_enable(adc_dev, AIR_ADC_CHANNEL)==RT_EOK && rt_adc_enable(adc_dev, GAS_ADC_CHANNEL)==RT_EOK) {
    return 0;
  }
  return -1;
}

/*********************************************************************************************
* 名称：adc_getVal()
* 功能：获取空气质量传感器值
* 参数：要获取的传感器通道
* 返回：   -1 -> ADC设备未打开
*       other -> ADC值
* 修改：
* 注释：
*********************************************************************************************/
int adc_getVal(uint8_t channel)
{
  if(adc_dev != RT_NULL)
  {
    int value = 0;
    if(channel == AIR_ADC_CHANNEL || channel == GAS_ADC_CHANNEL) {
      value = rt_adc_read(adc_dev, channel);
      /* rt_kprintf("ADC value: %d\n", value); */
      return value;
    }
  }
  /* rt_kprintf("ADC drive not open!\n"); */
  return -1;
}

/*********************************************************************************************
* 名称：adc_close()
* 功能：关闭空气质量ADC采集
* 参数：无
* 返回：-1 -> 关闭失败
*        0 -> 关闭成功
* 修改：
* 注释：
*********************************************************************************************/
int adc_close(void)
{
  if(adc_dev == RT_NULL)
  {
    /* rt_kprintf("ADC drive not on!\n"); */
    return -1;
  }
  rt_err_t result = RT_ERROR;
  if(rt_adc_enable(adc_dev, AIR_ADC_CHANNEL)==RT_EOK && rt_adc_enable(adc_dev, GAS_ADC_CHANNEL)==RT_EOK) {
    result = RT_EOK;
  }
  if(result == RT_EOK)
    adc_dev = RT_NULL;
  return result;
}

