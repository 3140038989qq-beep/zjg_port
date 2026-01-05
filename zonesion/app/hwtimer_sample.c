/*********************************************************************************************
* 文件：adc_sample.c
* 作者：Zhouchj 2020.09.28
* 描述：HWTIMER设备例程源文件
* 修改：
* 注释：
*********************************************************************************************/
#include "hwtimer_sample.h"
#include "drivers/hwtimer.h"

#define HWTIMER_DEV_NAME              "timer3"

rt_device_t hw_dev = RT_NULL;

/*********************************************************************************************
* 名称：hwtimer_cb()
* 功能：HWTIMER设备超时回调函数
* 参数： dev -> 设备的句柄
*       size -> 大小
* 返回：   0 -> 始终返回0
* 修改：
* 注释：
*********************************************************************************************/
static rt_err_t hwtimer_cb(rt_device_t dev, rt_size_t size)
{
  rt_kprintf("device name: %s\n", dev->parent.name);
  rt_kprintf("tick is:%d\n", rt_tick_get());
  
  return RT_EOK;
}

/*********************************************************************************************
* 名称：hwtimer_init()
* 功能：HWTIMER设备初始化函数
* 参数：无
* 返回：   -1 -> HWTIMER设备使能失败
*       other -> HWTIMER设备使能成功
* 修改：
* 注释：
*********************************************************************************************/
int hwtimer_init(void)
{
  rt_err_t result= RT_EOK;
  rt_hwtimerval_t timeOut = {0};
  rt_hwtimer_mode_t mode;
  
  hw_dev = rt_device_find(HWTIMER_DEV_NAME);                    // 查找timer3设备
  if(hw_dev == RT_NULL)
  {
    rt_kprintf("failed to find %s device!\n", HWTIMER_DEV_NAME);
    return -1;
  }
  result = rt_device_open(hw_dev,  RT_DEVICE_OFLAG_RDWR);       // 打开timer3设备
  if(result != RT_EOK)
  {
    rt_kprintf("open %s device failed!\n", HWTIMER_DEV_NAME);
    return -1;
  }
  
  rt_device_set_rx_indicate(hw_dev, hwtimer_cb);                // 设置超时回调函数
  
  mode = HWTIMER_MODE_PERIOD;
  result = rt_device_control(hw_dev, HWTIMER_CTRL_MODE_SET, &mode);// 设置模式为周期性定时器
  if (result != RT_EOK)
  {
    rt_kprintf("set mode failed! errCode: %d\n", result);
    return result;
  }
  
  timeOut.sec = 5;                                              // 5秒
  timeOut.usec = 0;                                             // 0微妙
  if (rt_device_write(hw_dev, 0, &timeOut, sizeof(timeOut)) != sizeof(timeOut))// 设置超时时间
  {
    rt_kprintf("set timeout value failed!\n");
    return RT_ERROR;
  }
  
  return result;
}

