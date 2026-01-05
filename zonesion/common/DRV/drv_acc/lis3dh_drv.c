/*********************************************************************************************
* 文件: lis3dh_sample.c
* 作者：Zhouchj 2020.09.29
* 说明：I2C设备例程源文件
* 修改：
* 注释：
*********************************************************************************************/
#include "drivers/i2c.h"
#ifdef RT_USING_I2C
#include "lis3dh_drv.h"
static struct rt_i2c_bus_device *lis3dh_bus = RT_NULL;

/*********************************************************************************************
* 名称：lis3dh_write_reg()
* 功能：向lis3dh设备寄存器中写数据
* 参数： *bus -> I2C设备对象句柄
*         reg -> 寄存器
*       *data -> 数据
*         len -> 数据长度
* 返回：是否写入成功
* 修改：
* 注释：
*********************************************************************************************/
static rt_err_t lis3dh_write_reg(struct rt_i2c_bus_device *bus, rt_uint8_t reg, rt_uint8_t *data, rt_uint8_t len)
{
  rt_uint8_t buf[4] = {0};
  struct rt_i2c_msg msgs;
  buf[0] = reg;
  for(unsigned char i=0; i<len-1; i++)
    buf[i+1] = data[i];
  msgs.addr = LIS3DHADDR;
  msgs.flags = RT_I2C_WR;
  msgs.buf = buf;
  msgs.len = len;
  if(rt_i2c_transfer(bus, &msgs, len))
    return RT_EOK;
  else
    return -RT_ERROR;
}

/*********************************************************************************************
* 名称：lis3dh_read_reg()
* 功能：读取lis3dh设备寄存器数据
* 参数： *bus -> I2C设备对象句柄
*        addr -> 寄存器地址
*         len -> 读取数据长度
*        *buf -> 读取数据
* 返回：是否读取成功
* 修改：
* 注释：
*********************************************************************************************/
static rt_err_t lis3dh_read_reg(struct rt_i2c_bus_device *bus, rt_uint8_t addr, rt_uint8_t len, rt_uint8_t *buf)
{
  struct rt_i2c_msg msgs;
  lis3dh_write_reg(bus, addr, 0, 1);
  msgs.addr = LIS3DHADDR;
  msgs.flags = RT_I2C_RD;
  msgs.buf = buf;
  msgs.len = len;
  if(rt_i2c_transfer(bus, &msgs, len))
    return RT_EOK;
  else
    return -RT_ERROR;
}

/*********************************************************************************************
* 名称：lis3dh_read_data()
* 功能：读取lis3dh数据
* 参数：无
* 返回：加速度数据
* 修改：
* 注释：
*********************************************************************************************/
void lis3dh_read_data(float *accx,float *accy,float *accz)
{
  unsigned char accxl,accxh,accyl,accyh,acczl,acczh;
  lis3dh_read_reg(lis3dh_bus, LIS3DH_OUT_X_L, 1, &accxl);
  lis3dh_read_reg(lis3dh_bus, LIS3DH_OUT_X_H, 1, &accxh);
  if(accxh & 0x80){
    *accx = (float)(((int)accxh << 4 | (int)accxl >> 4)-4096)/2048*9.8*4;
  }
  else{
    *accx = (float)((int)accxh << 4 | (int)accxl >> 4)/2048*9.8*4;
  }
  
  lis3dh_read_reg(lis3dh_bus, LIS3DH_OUT_Y_L, 1, &accyl);
  lis3dh_read_reg(lis3dh_bus, LIS3DH_OUT_Y_H, 1, &accyh);
  if(accyh & 0x80){
    *accy = (float)(((int)accyh << 4 | (int)accyl >> 4)-4096)/2048*9.8*4;
  }
  else{
    *accy = (float)((int)accyh << 4 | (int)accyl >> 4)/2048*9.8*4;
  }
   
  lis3dh_read_reg(lis3dh_bus, LIS3DH_OUT_Z_L, 1, &acczl);
  lis3dh_read_reg(lis3dh_bus, LIS3DH_OUT_Z_H, 1, &acczh);
  if(acczh & 0x80){
    *accz = (float)(((int)acczh << 4 | (int)acczl >> 4)-4096)/2048*9.8*4;
  }
  else{
    *accz = (float)((int)acczh << 4 | (int)acczl >> 4)/2048*9.8*4;
  }
}

/*********************************************************************************************
* 名称：lis3dh_init()
* 功能：LIS3DH初始化
* 参数：无
* 返回：初始化是否成功
* 修改：
* 注释：
*********************************************************************************************/
int lis3dh_init(void)
{
  lis3dh_bus = (struct rt_i2c_bus_device *)rt_device_find(LIS3DH_I2C_BUS_NAME);
  if(lis3dh_bus == RT_NULL)
  {
    rt_kprintf("failed to find %s device!\n", LIS3DH_I2C_BUS_NAME);
    return -1;
  }
  unsigned char id = 0;
  lis3dh_read_reg(lis3dh_bus, LIS3DH_IDADDR, 1, &id);
  if(LIS3DH_ID != id)                                           //读取设备ID
    return 1;
  rt_thread_mdelay(50);                                         //短延时
  unsigned char cmd = 0x97;
  if(lis3dh_write_reg(lis3dh_bus, LIS3DH_CTRL_REG1, &cmd, 2))   //1.25kHz，x,y,z输出使能
    return 1;
  rt_thread_mdelay(50);                                         //短延时
  cmd = 0x10;
  if(lis3dh_write_reg(lis3dh_bus, LIS3DH_CTRL_REG4, &cmd, 2))   //4G量程
    return 1;
  return 0;
}

#endif
