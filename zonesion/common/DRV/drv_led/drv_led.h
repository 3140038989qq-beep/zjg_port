/*********************************************************************************************
* 文件：drv_led.h
* 作者：Zhouchj 2020.09.23
* 描述：LED驱动头文件
* 修改：
* 注释：
*********************************************************************************************/
#ifndef __DRV_LED_H_
#define __DRV_LED_H_
#include "drivers/pin.h"
#include "board.h"
#ifdef RT_USING_PIN
// LED灯引脚对应序号，请参考 drv_gpio.c 文件
#define LED1_PIN_NUM                  GET_PIN(G,0)
#define LED2_PIN_NUM                  GET_PIN(F,15)
#define LED3_PIN_NUM                  GET_PIN(F,14)
#define LED4_PIN_NUM                  GET_PIN(F,13)

#define LED1_NUM                      0x01
#define LED2_NUM                      0x02
#define LED3_NUM                      0x04
#define LED4_NUM                      0x08

void led_pin_init(void);
void led_ctrl(unsigned char cmd);

#endif //#ifdef RT_USING_PIN
#endif // __DRV_LED_H_
