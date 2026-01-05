#ifndef __DEV_W25QXX_H_
#define __DEV_W25QXX_H_
#include <stm32f4xx_hal.h>
#include <rtthread.h>
#include <string.h>
#ifdef RT_USING_SPI
#include <drivers/spi.h>
#define SPI_DEV_NAME                  "spi10"                   // SPI设备名称

//W25XÏµÁÐ/QÏµÁÐÐ¾Æ¬ÁÐ±í
//W25Q80  ID  0XEF13
//W25Q16  ID  0XEF14
//W25Q32  ID  0XEF15
//W25Q64  ID  0XEF16
//W25Q128 ID  0XEF17
//W25Q256 ID  0XEF18
#define W25Q80  0XEF13
#define W25Q16  0XEF14
#define W25Q32  0XEF15
#define W25Q64  0XEF16
#define W25Q128 0XEF17
#define W25Q256 0XEF18

#define NM25Q80   0X5213
#define NM25Q16   0X5214
#define NM25Q32   0X5215
#define NM25Q64   0X5216
#define NM25Q128  0X5217
#define NM25Q256  0X5218

//////////////////////////////////////////////////////////////////////////////////
//指令表
#define W25X_WriteEnable    0x06
#define W25X_WriteDisable   0x04
#define W25X_ReadStatusReg1   0x05
#define W25X_ReadStatusReg2   0x35
#define W25X_ReadStatusReg3   0x15
#define W25X_WriteStatusReg1    0x01
#define W25X_WriteStatusReg2    0x31
#define W25X_WriteStatusReg3    0x11
#define W25X_ReadData     0x03
#define W25X_FastReadData   0x0B
#define W25X_FastReadDual   0x3B
#define W25X_PageProgram    0x02
#define W25X_BlockErase     0xD8
#define W25X_SectorErase    0x20
#define W25X_ChipErase      0xC7
#define W25X_PowerDown      0xB9
#define W25X_ReleasePowerDown 0xAB
#define W25X_DeviceID     0xAB
#define W25X_ManufactDeviceID 0x90
#define W25X_JedecDeviceID    0x9F
#define W25X_Enable4ByteAddr    0xB7
#define W25X_Exit4ByteAddr      0xE9


int w25qxx_init(void);
rt_uint16_t W25QXX_ReadID(void);
void W25QXX_Write_Enable(void);
void W25QXX_Write_Disable(void);
void W25QXX_Write_SR(uint8_t regno,uint8_t sr);
uint8_t W25QXX_ReadSR(uint8_t regno);
void W25QXX_Write_Page(uint8_t* pBuffer,uint32_t WriteAddr,uint16_t NumByteToWrite);
void W25QXX_Write_NoCheck(rt_uint8_t* pBuffer,rt_uint32_t WriteAddr,rt_uint16_t NumByteToWrite);
void W25QXX_Write(rt_uint8_t* pBuffer,rt_uint32_t WriteAddr,rt_uint16_t NumByteToWrite);
void W25QXX_Read(rt_uint8_t* pBuffer,rt_uint32_t ReadAddr,rt_uint16_t NumByteToRead);
void W25QXX_Erase_Chip(void);
void W25QXX_Erase_Sector(rt_uint32_t Dst_Addr);
void W25QXX_Wait_Busy(void);

#ifdef RT_USING_SFUD
int w25qxx_sfud_init(void);
#endif  //SFUD_USING_SFDP

#endif  //RT_USING_SPI
#endif // __DEV_W25QXX_H_
