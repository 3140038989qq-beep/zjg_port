#ifndef _DRV_LCD_H_
#define _DRV_LCD_H_

#include "stdio.h"
#include "stm32f4xx.h"
#ifdef HAL_SRAM_MODULE_ENABLED
#include <rtthread.h>
#include "rtdevice.h"
#include <drv_common.h>
#include "drv_lcd/ili9806.h"

#define LCD_WIDTH       ILI9806_WIDE
#define LCD_HEIGHT      ILI9806_HIGH

#endif      //HAL_SRAM_MODULE_ENABLED
#endif
