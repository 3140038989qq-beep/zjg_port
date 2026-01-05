/*********************************************************************************************
* 文件: elab_infrared_a_drv.h
* 作者：xxx
* 说明：eLab_Infrared_A红外传感器驱动头文件
* 修改：
* 注释：
*********************************************************************************************/
#ifndef __ELAB_INFRARED_A_H_
#define __ELAB_INFRARED_A_H_
#include <rtthread.h>
#include <rtdevice.h>
#include <stdint.h>
#include "board.h"

#define INFRARED_PIN    GET_PIN(B, 11)  // 红外传感器引脚PB11
#define BUZZER_PIN      GET_PIN(G, 1)   // 蜂鸣器引脚PG1
#define INFRARED_THRESHOLD    1   // 红外传感器触发阈值
#define ALARM_DURATION_MS     1000  // 报警持续时间(ms)
#define INFRARED_THREAD_STACK_SIZE  1024  // 线程栈大小
#define INFRARED_THREAD_PRIORITY    12  // 线程优先级
#define INFRARED_THREAD_TIMESLICE   20  // 线程时间片

int infrared_init(void);
int read_infrared(void);
void buzzer_alarm(uint8_t enable);
int infrared_thread_init(void);

#endif // __ELAB_INFRARED_A_H_
