/*********************************************************************************************
* 文件: lis3dh_sample.h
* 作者：Zhouchj 2020.09.29
* 说明：LIS3DH设备例程头文件
* 修改：
* 注释：
*********************************************************************************************/
#ifndef __LIS3DH_SAMPLE_H_
#define __LIS3DH_SAMPLE_H_
#include <rtthread.h>
#ifdef RT_USING_I2C
#define LIS3DH_I2C_BUS_NAME           "i2c3"                    // I2C设备名称

#define	LIS3DHADDR                    0x19		                  //三轴的IIC地址
#define	LIS3DH_IDADDR                 0x0F		                  //三轴的ID地址
#define	LIS3DH_ID                     0x33		                  //三轴的ID
#define LIS3DH_CTRL_REG1              0x20
#define LIS3DH_CTRL_REG2              0x21
#define LIS3DH_CTRL_REG3              0x22
#define LIS3DH_CTRL_REG4              0x23
#define LIS3DH_OUT_X_L		            0x28
#define LIS3DH_OUT_X_H		            0x29
#define LIS3DH_OUT_Y_L		            0x2A
#define LIS3DH_OUT_Y_H		            0x2B
#define LIS3DH_OUT_Z_L		            0x2C
#define LIS3DH_OUT_Z_H		            0x2D

int lis3dh_init(void);
void lis3dh_read_data(float *accx,float *accy,float *accz);
#endif  // RT_USING_I2C
#endif // __I2C_SAMPLE_H_
