/*********************************************************************************************
* 文件：drv_led.c
* 作者：Zhouchj 2020.09.26
* 描述：LED驱动源文件
* 修改：
* 注释：
*********************************************************************************************/
#include "drivers/pin.h"
#ifdef RT_USING_PIN
#include "drv_key.h"

/*********************************************************************************************
* 名称：key_pin_init()
* 功能：KEY引脚初始化
* 参数：无
* 返回：无
* 修改：
* 注释：
*********************************************************************************************/
void key_pin_init(void)
{
  rt_pin_mode(KEY1_PIN_NUM, PIN_MODE_INPUT_PULLUP);             // 设置KEY1引脚为上拉输入模式
  rt_pin_mode(KEY2_PIN_NUM, PIN_MODE_INPUT_PULLUP);             // 设置KEY2引脚为上拉输入模式
  rt_pin_mode(KEY3_PIN_NUM, PIN_MODE_INPUT_PULLUP);             // 设置KEY3引脚为上拉输入模式
  rt_pin_mode(KEY4_PIN_NUM, PIN_MODE_INPUT_PULLUP);             // 设置KEY4引脚为上拉输入模式
}

/*********************************************************************************************
* 名称：key_getState()
* 功能：KEY按键扫描
* 参数：无
* 返回：按键状态
* 修改：
* 注释：
*********************************************************************************************/
unsigned char key_getState(void)
{
  unsigned char keyVal = 0;
  if(rt_pin_read(KEY1_PIN_NUM) == 0)
    keyVal |= KEY1_NUM;
  if(rt_pin_read(KEY2_PIN_NUM) == 0)
    keyVal |= KEY2_NUM;
  if(rt_pin_read(KEY3_PIN_NUM) == 0)
    keyVal |= KEY3_NUM;
  if(rt_pin_read(KEY4_PIN_NUM) == 0)
    keyVal |= KEY4_NUM;
  return keyVal;
}

#endif
