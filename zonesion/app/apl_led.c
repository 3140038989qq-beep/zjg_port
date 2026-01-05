/*********************************************************************************************
* 文件：apl_led.c
* 作者：Zhouchj 2020.09.23
* 描述：LED线程源文件
* 修改：
* 注释：
*********************************************************************************************/
#include "apl_led.h"
#include "drv_led.h"
#include "apl_key.h"
#include "drivers/pin.h"

rt_thread_t led_thread = RT_NULL;

/*********************************************************************************************
* 名称：led_thread_entry()
* 功能：LED线程入口函数
* 参数：*parameter -> 入口参数
* 返回：无
* 修改：
* 注释：
*********************************************************************************************/
static void led_thread_entry(void *parameter)
{
  (void)parameter;
  rt_err_t result = RT_EOK;
  rt_uint32_t eventVal = 0;
  led_pin_init();                                               // LED引脚初始化
  while(1)
  {
    result = rt_event_recv(key_event,
                           KEY1_NUM | KEY2_NUM | KEY3_NUM | KEY4_NUM,// 接收4个按键事件
                           RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR,// 任意一个事件发生，完成后清除事件标志
                           RT_WAITING_FOREVER,                  // 一直等待
                           &eventVal);                          // 事件值
    if(result == RT_EOK)
    {
      if(eventVal & KEY1_NUM) {
        rt_pin_write(LED1_PIN_NUM, !rt_pin_read(LED1_PIN_NUM));
      }
      if(eventVal & KEY2_NUM) {
        rt_pin_write(LED2_PIN_NUM, !rt_pin_read(LED2_PIN_NUM));
      }
      if(eventVal & KEY3_NUM) {
        rt_pin_write(LED3_PIN_NUM, !rt_pin_read(LED3_PIN_NUM));
      }
      if(eventVal & KEY4_NUM) {
        rt_pin_write(LED4_PIN_NUM, !rt_pin_read(LED4_PIN_NUM));
      }
    }
  }
}

/*********************************************************************************************
* 名称：led_thread_init()
* 功能：LED线程初始化函数
* 参数：无
* 返回：   -1 -> led线程创建失败
*           0 -> led线程创建并启动成功
*       other -> led线程创建成功,启动失败
* 修改：
* 注释：
*********************************************************************************************/
int led_thread_init(void)
{
  led_thread = rt_thread_create("led",                          // 线程名称
                                led_thread_entry,               // 线程入口函数
                                RT_NULL,                        // 入口函数传入参数
                                256,                            // 线程堆栈大小
                                10,                             // 线程优先级
                                20);                            // 线程时间片
  if(led_thread == RT_NULL)
    return -1;
  return rt_thread_startup(led_thread);
}

