/*********************************************************************************************
* 文件: i2c_sample.c
* 作者：Zhouchj 2020.09.29
* 说明：I2C设备例程源文件
* 修改：
* 注释：
*********************************************************************************************/
#include "drivers/i2c.h"
#ifdef RT_USING_I2C
#include "bh1750_drv.h"
#ifndef PKG_USING_BH1750_LATEST_VERSION
static struct rt_i2c_bus_device *i2c_bus = RT_NULL; 
float lightVal = 0.0f;

/*********************************************************************************************
* 名称：write_reg()
* 功能：向I2C从设备寄存器中写数据
* 参数： *bus -> I2C设备对象句柄
*         reg -> 寄存器
*       *data -> 数据
* 返回：是否写入成功
* 修改：
* 注释：
*********************************************************************************************/
static rt_err_t write_reg(struct rt_i2c_bus_device *bus, rt_uint8_t reg, rt_uint8_t *data)
{
  rt_uint8_t buf[4] = {0};
  struct rt_i2c_msg msgs;
  buf[0] = reg;
  msgs.addr = BH1750_SlaveAddress;
  msgs.flags = RT_I2C_WR;
  msgs.buf = buf;
  msgs.len = 1;
  if(rt_i2c_transfer(bus, &msgs, 1) == 1)
    return RT_EOK;
  else
    return -RT_ERROR;
}

/*********************************************************************************************
* 名称：read_regs()
* 功能：读取I2C从设备寄存器数据
* 参数： *bus -> I2C设备对象句柄
*         len -> 读取数据长度
*        *buf -> 读取数据
* 返回：是否读取成功
* 修改：
* 注释：
*********************************************************************************************/
static rt_err_t read_regs(struct rt_i2c_bus_device *bus, rt_uint8_t len, rt_uint8_t *buf)
{
  struct rt_i2c_msg msgs;
  msgs.addr = BH1750_SlaveAddress;
  msgs.flags = RT_I2C_RD;
  msgs.buf = buf;
  msgs.len = len;
  if(rt_i2c_transfer(bus, &msgs, 1) == 1)
    return RT_EOK;
  else
    return -RT_ERROR;
}

/*********************************************************************************************
* 名称：bh1750_get_data()
* 功能：读取光照度值
* 参数：无
* 返回：光照度值
* 修改：
* 注释：
*********************************************************************************************/
float bh1750_get_data(void)
{
  rt_uint8_t temp[2] = {0};
  write_reg(i2c_bus, BH1750_H1MODE, 0);
  rt_thread_mdelay(200);
  read_regs(i2c_bus, 2, temp);
  lightVal = (temp[0]<<8 | temp[1]) / 1.2f;
  return lightVal;
}

/*********************************************************************************************
* 名称：bh1750_init()
* 功能：bh1750_init初始化
* 参数：无
* 返回：初始化是否成功
* 修改：
* 注释：
*********************************************************************************************/
int bh1750_init(void)
{
  i2c_bus = (struct rt_i2c_bus_device *)rt_device_find(BH1750_I2C_BUS_NAME);
  if(i2c_bus == RT_NULL)
  {
    rt_kprintf("failed to find %s device!\n", BH1750_I2C_BUS_NAME);
    return -1;
  }
  write_reg(i2c_bus, BH1750_POWER, 0);
  return 0;
}
#endif //PKG_USING_BH1750_LATEST_VERSION
#endif
