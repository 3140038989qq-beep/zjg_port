/*********************************************************************************************
* 文件：drv_key.h
* 作者：Zhouchj 2020.09.26
* 描述：KEY驱动头文件
* 修改：
* 注释：
*********************************************************************************************/
#ifndef __DRV_KEY_H_
#define __DRV_KEY_H_
#include "board.h"
#include "rtconfig.h"
#ifdef RT_USING_PIN
// KEY灯引脚对应序号，请参考 drv_gpio.c 文件
#define KEY1_PIN_NUM                  GET_PIN(B,12)                        // PB12
#define KEY2_PIN_NUM                  GET_PIN(B,13)                        // PB13
#define KEY3_PIN_NUM                  GET_PIN(B,14)                        // PB14
#define KEY4_PIN_NUM                  GET_PIN(B,15)                        // PB15

#define KEY1_NUM                      0x01
#define KEY2_NUM                      0x02
#define KEY3_NUM                      0x04
#define KEY4_NUM                      0x08


void key_pin_init(void);
unsigned char key_getState(void);

#endif // RT_USING_PIN
#endif // __DRV_KEY_H_
