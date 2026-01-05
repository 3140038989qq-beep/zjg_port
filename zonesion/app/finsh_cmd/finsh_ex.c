#include <rtthread.h>
#include <stdio.h>
#include "drv_hut21d/htu21d_drv.h"
#include "drv_pressure/fbm320_drv.h"
#include "drv_acc/lis3dh_drv.h"
#include "drv_bh1750/bh1750_drv.h"
#include <stdlib.h>
#include "drv_stepper/drv_stepMotor.h"
#include "adc_sample.h"
#include "drivers/hwtimer.h"
#include "hwtimer_sample.h"
#include <rtdevice.h>
#include <sys/time.h>
#include "dev_w25qxx/dev_w25qxx.h"

rt_uint32_t FLASH_SIZE=8*1024*1024;    //W25Q64的容量为64Mb,即8M字节,最大地址是8*1024*1024
int i2cDrv(int argc, char **argv)
{
  float readdata[3];
  char tempBuf[64] = {0};
  if(!rt_strcmp(argv[1], "temp")) {
    // 获取当前温湿度值，并打包
    sprintf(tempBuf, "T = %.1f ℃, H = %.1f%%\n", read_temp(), read_humi());
    rt_kprintf(tempBuf);
  } else if(!rt_strcmp(argv[1], "press")) {
    // 获取当前大气压力，并打包
    fbm320_read_data(readdata, readdata+1);
    sprintf(tempBuf, "Pressure = %.1fhPa\n", readdata[1]/100.f);
    rt_kprintf(tempBuf);
  } else if(!rt_strcmp(argv[1], "acc")) {
    // 获取当前加速度值，并打包
    lis3dh_read_data(readdata, readdata+1, readdata+2);
    sprintf(tempBuf, "acc[x] = %.1f, acc[y] = %.1f, acc[z] = %.1f\n", readdata[0], readdata[1], readdata[2]);
    rt_kprintf(tempBuf);
  } else if(!rt_strcmp(argv[1], "light")) {
    // 获取当前光照度，并打包
    readdata[0] = bh1750_get_data();
    sprintf(tempBuf, "Light = %.1flux\n", readdata[0]);
    rt_kprintf(tempBuf);
  }
  return 0;
}
MSH_CMD_EXPORT(i2cDrv, i2c driver sample);



int stepmotor(int argc, char **argv)
{
  if(argc == 2)
  {
    drv_stepMotor_ctrl(atoi(argv[1]));
  }
  else
    rt_kprintf("Please input 'stepmotor <dir(0-stop 1-> 2-<)>'\n");
  return 0;
}
MSH_CMD_EXPORT(stepmotor, stepmotor driver sample);


int adcDrv(int argc, char **argv)
{
  rt_err_t result = RT_EOK;
  if(!rt_strcmp(argv[1], "open"))
  {
    result = adc_open();                                        // 使能ADC
    if(result == RT_EOK)
      rt_kprintf("adc enable success!\n");
    else
      rt_kprintf("adc enable failed, errCode:%d\n", result);
  }
  else if(!rt_strcmp(argv[1], "get"))
  {
    if(!rt_strcmp(argv[2], "air")) {
      adc_getVal(AIR_ADC_CHANNEL);
    } else if(!rt_strcmp(argv[2], "gas")) {
      adc_getVal(GAS_ADC_CHANNEL);
    }
  }
  else if(!rt_strcmp(argv[1], "close"))
  {
    result = adc_close();                                       // 失能ADC
    if(result == RT_EOK)
      rt_kprintf("adc disable success!\n");
    else
      rt_kprintf("adc disable failed, errCode:%d\n", result);
  }
  else
    rt_kprintf("Please input 'adcDrv <open|get|close>'\n");
  return 0;
}
MSH_CMD_EXPORT(adcDrv, adc driver sample);


int hwtimerDrv(int argc, char **argv)
{
  rt_hwtimerval_t timeOut = {0};
  if(!rt_strcmp(argv[1], "read"))
  {
    rt_device_read(hw_dev, 0, &timeOut, sizeof(timeOut));       // 读取HWTIMER设备当前时间
    rt_kprintf("read: sec = %d, usec = %d\n", timeOut.sec, timeOut.usec);
  } else if(!rt_strcmp(argv[1], "set")) {
    rt_hwtimerval_t timeOut = {0};
    timeOut.sec = atoi(argv[2]);
    timeOut.usec = atoi(argv[3]);
    if(timeOut.sec == 0 && timeOut.usec == 0) {
      rt_kprintf("Error Time Set! Please Input \"hwtimerDrv set <sec> <usec>\"");
      return 0;
    }
    if (rt_device_write(hw_dev, 0, &timeOut, sizeof(timeOut)) != sizeof(timeOut))// 设置超时时间
    {
      rt_kprintf("set timeout value failed!\n");
      return RT_ERROR;
    }
  }
  return 0;
}
MSH_CMD_EXPORT(hwtimerDrv, hwtimer driver sample);

int rtcDrv(int argc, char **argv)
{
  rt_err_t result = RT_EOK;
  if(!rt_strcmp(argv[1], "setDate"))
  {
    if(argc < 5)                                                // 判断指令是否带有参数
    {
      rt_kprintf("Please enter date parameters<y m d>!\n");
      return 0;
    }
    unsigned short year = atoi(argv[2]);                        // 获取指令参数年月日
    unsigned char mon = atoi(argv[3]);
    unsigned char day = atoi(argv[4]);
    if(mon > 12)
      mon = 12;
    if(day > 31)
      day = 31;
    result = set_date(year, mon, day);                          // 设置年月日
    if(result == RT_EOK)
      rt_kprintf("set date: %d.%d.%d\n", year, mon, day);
    else
      rt_kprintf("setting date failed!\n");
  }
  else if(!rt_strcmp(argv[1], "setTime"))
  {
    if(argc < 5)                                                // 判断指令是否带有参数
    {
      rt_kprintf("Please enter time parameters<h m s>!\n");
      return 0;
    }
    unsigned char hour = atoi(argv[2]);                         // 获取指令参数时分秒
    unsigned char min = atoi(argv[3]);
    unsigned char sec = atoi(argv[4]);
    if(hour >= 24)
      hour = 0;
    if(min >= 60)
      min = 0;
    if(sec >= 60)
      sec = 0;
    result = set_time(hour, min, sec);                          // 设置时间
    if(result == RT_EOK)
      rt_kprintf("set time: %d:%d:%d\n", hour, min, sec);
    else
      rt_kprintf("setting time failed!\n");
  }
  else if(!rt_strcmp(argv[1], "get"))
  {
    time_t now;
    now = time(RT_NULL);                                        // 获取当前日期及时间
    rt_kprintf("date: %s\n", ctime(&now));
  }
  else
    rt_kprintf("Please input 'rtcDrv <get|setDate|setTime>'\n");
  return 0;
}
MSH_CMD_EXPORT(rtcDrv, rtc driver sample);

int spiflash(int argc, char **argv)
{
  if(!rt_strcmp(argv[1], "write"))
  {
    if(argc < 3)                                                // 检测指令是否包含参数
    {
      rt_kprintf("Please enter write <address data>!\n");
      return 0;
    }
    rt_uint32_t address=atoi(argv[2]);
    if(address>FLASH_SIZE || address<0){
      rt_kprintf("address exceeds length!\n");
      return 0;
    }
    char tempBuf[128] = {0};
    snprintf(tempBuf, sizeof(tempBuf), "%s\n", argv[3]);
    W25QXX_Write((rt_uint8_t*)tempBuf,address,strlen(tempBuf));
  }
  else if(!rt_strcmp(argv[1], "read"))
  {
    rt_uint32_t address=atoi(argv[2]);
    rt_uint16_t length=atoi(argv[3]);
    if(address>FLASH_SIZE || address<0){
      rt_kprintf("address exceeds length!\n");
      return 0;
    }
    if(length>1000 || length<=0){
      rt_kprintf("read length is too loog!\n");
      return 0;
    }
    char* readdata=rt_malloc(length+1);
    memset(readdata,0,length+1);
    W25QXX_Read((rt_uint8_t*)readdata,address,length);
    rt_kprintf("readdata is: %s \r\n",readdata);
  }
  else
    rt_kprintf("Please input 'spiflash <write|read>'\n");
  return 0;
}
MSH_CMD_EXPORT(spiflash, spiflash readwrite sample);
