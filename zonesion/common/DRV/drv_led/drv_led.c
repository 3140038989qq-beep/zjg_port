/*********************************************************************************************
* 文件：drv_led.c
* 作者：Zhouchj 2020.09.23
* 描述：LED驱动源文件
* 修改：
* 注释：
*********************************************************************************************/
#include "drv_led.h"
#ifdef RT_USING_PIN
/*********************************************************************************************
* 名称：led_pin_init()
* 功能：LED引脚初始化
* 参数：无
* 返回：无
* 修改：
* 注释：
*********************************************************************************************/
void led_pin_init(void)
{
  rt_pin_mode(LED1_PIN_NUM, PIN_MODE_OUTPUT);                   // 设置LED1引脚为输出模式
  rt_pin_mode(LED2_PIN_NUM, PIN_MODE_OUTPUT);                   // 设置LED2引脚为输出模式
  rt_pin_mode(LED3_PIN_NUM, PIN_MODE_OUTPUT);                   // 设置LED3引脚为输出模式
  rt_pin_mode(LED4_PIN_NUM, PIN_MODE_OUTPUT);                   // 设置LED4引脚为输出模式
  
  rt_pin_write(LED1_PIN_NUM, PIN_LOW);                         // 设置LED1熄灭
  rt_pin_write(LED2_PIN_NUM, PIN_LOW);                         // 设置LED2熄灭
  rt_pin_write(LED3_PIN_NUM, PIN_LOW);                         // 设置LED3熄灭
  rt_pin_write(LED4_PIN_NUM, PIN_LOW);                         // 设置LED4熄灭
}

/*********************************************************************************************
* 名称：led_ctrl()
* 功能：LED控制
* 参数：cmd -> 控制值
* 返回：无
* 修改：
* 注释：
*********************************************************************************************/
void led_ctrl(unsigned char cmd)
{
  rt_pin_write(LED1_PIN_NUM, (cmd & LED1_NUM));
  rt_pin_write(LED2_PIN_NUM, (cmd & LED2_NUM));
  rt_pin_write(LED3_PIN_NUM, (cmd & LED3_NUM));
  rt_pin_write(LED4_PIN_NUM, (cmd & LED4_NUM));
}

#endif
