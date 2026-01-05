#include "dev_w25qxx.h"
#ifdef RT_USING_SPI
#include <drivers/spi.h>
#include "drv_spi.h"

rt_uint16_t W25QXX_TYPE=W25Q64;           //默认是W25Q64

struct rt_spi_device *w25qxxDev = RT_NULL;
static uint8_t w25qxx_init_ok = 0;
static uint8_t cmd;

//注意W25Q128的处理地址不同，这里只适配了W25Q64
int w25qxx_init(void)
{
  if(w25qxx_init_ok == 1) return 0;
  
  rt_hw_spi_device_attach("spi1", "spi10", GPIOA, GPIO_PIN_15); // 设备挂载到SPI总线，抽象为 spi10 设备
  
  // 查找SPI设备
  w25qxxDev = (struct rt_spi_device *)rt_device_find(SPI_DEV_NAME);
  if(w25qxxDev == RT_NULL)
  {
    rt_kprintf("failed to find %s device!\n", SPI_DEV_NAME);
    return -1;
  }
  struct rt_spi_configuration cfg;
  cfg.data_width = 8;                                           // SPI数据宽度
  cfg.mode = RT_SPI_MODE_3 | RT_SPI_MSB;                        // SPI工作模式，支持模式0和3
  cfg.max_hz = 50 * 1000 * 1000;                                // SPI总线最大工作频率
  rt_spi_configure(w25qxxDev, &cfg);                            // 配置SPI总线

  W25QXX_TYPE= W25QXX_ReadID();
  rt_kprintf("read W25Qxx ID is: 0x%04X\n", W25QXX_TYPE);  // 打印读取SPI设备ID
  w25qxx_init_ok = 1;
  rt_thread_delay(100);                                      //初始化延时
  return 0;
}
INIT_COMPONENT_EXPORT(w25qxx_init);

void W25QXX_Write_Enable(void)      //写使能
{
  cmd=W25X_WriteEnable;
  rt_spi_send(w25qxxDev,&cmd,1);
}

//W25QXX写禁止
//将WEL清零
void W25QXX_Write_Disable(void)
{
  cmd=W25X_WriteDisable;
  rt_spi_send(w25qxxDev,&cmd,1);
}

//读取芯片ID
//返回值如下:
//0XEF13,表示芯片型号为W25Q80
//0XEF14,表示芯片型号为W25Q16
//0XEF15,表示芯片型号为W25Q32
//0XEF16,表示芯片型号为W25Q64
//0XEF17,表示芯片型号为W25Q128
//0XEF18,表示芯片型号为W25Q256
rt_uint16_t W25QXX_ReadID(void)
{
  rt_uint16_t Temp = 0;
  cmd = W25X_ManufactDeviceID;
  rt_uint8_t id[5] = {0};
  // 采用先发后读的方式，发送读取设备ID后读取5个字节数据
  rt_spi_send_then_recv(w25qxxDev, &cmd, 1, id, 5);
  Temp|=id[3];
  Temp|=id[4]<<8;
  return Temp;
}

//写W25QXX状态寄存器
//只有SPR,TB,BP2,BP1,BP0(bit 7,5,4,3,2)可以写!!!
void W25QXX_Write_SR(uint8_t regno,uint8_t sr)
{
  uint8_t command=0;
  rt_uint8_t  send_buf[4]={0};
    switch(regno)
    {
        case 1:
            command=W25X_WriteStatusReg1;    //写状态寄存器1指令
            break;
        case 2:
            command=W25X_WriteStatusReg2;    //写状态寄存器2指令
            break;
        case 3:
            command=W25X_WriteStatusReg3;    //写状态寄存器3指令
            break;
        default:
            command=W25X_WriteStatusReg1;
            break;
    }
  send_buf[0]=command;
  send_buf[1]=sr;
  rt_spi_send(w25qxxDev,&send_buf,2);
}

//读取W25QXX的状态寄存器，W25QXX一共有3个状态寄存器
//状态寄存器1：
//BIT7  6   5   4   3   2   1   0
//SPR   RV  TB BP2 BP1 BP0 WEL BUSY
//SPR:默认0,状态寄存器保护位,配合WP使用
//TB,BP2,BP1,BP0:FLASH区域写保护设置
//WEL:写使能锁定
//BUSY:忙标记位(1,忙;0,空闲)
//默认:0x00
//状态寄存器2：
//BIT7  6   5   4   3   2   1   0
//SUS   CMP LB3 LB2 LB1 (R) QE  SRP1
//状态寄存器3：
//BIT7      6    5    4   3   2   1   0
//HOLD/RST  DRV1 DRV0 (R) (R) WPS ADP ADS
//regno:状态寄存器号，范:1~3
//返回值:状态寄存器值
uint8_t W25QXX_ReadSR(uint8_t regno)
{
  uint8_t byte=0,command=0;
    switch(regno)
    {
        case 1:
            command=W25X_ReadStatusReg1;    //读状态寄存器1指令
            break;
        case 2:
            command=W25X_ReadStatusReg2;    //读状态寄存器2指令
            break;
        case 3:
            command=W25X_ReadStatusReg3;    //读状态寄存器3指令
            break;
        default:
            command=W25X_ReadStatusReg1;
            break;
    }
  rt_spi_send_then_recv(w25qxxDev,&command,1,&byte,1);  //一定要先发后读
  return byte;
}

//读取sPI FLASH
///在指定地址开始读取指定长度的数据
//pBuffer:数据存储区
//ReadAddr:开始读取的地址(24bit)
// NurByteToRead:要读取的字节数(最大65535)
void W25QXX_Read(rt_uint8_t* pBuffer,rt_uint32_t ReadAddr,rt_uint16_t NumByteToRead)
{
  rt_uint8_t  send_buf[4]={0};
  send_buf[0]=W25X_ReadData;
  send_buf[1]=(rt_uint8_t)((ReadAddr)>>16);
  send_buf[2]=(rt_uint8_t)((ReadAddr)>>8);
  send_buf[3]=(rt_uint8_t)((ReadAddr));
  W25QXX_Wait_Busy();

  rt_err_t err=rt_spi_send_then_recv(w25qxxDev, &send_buf, 4, pBuffer, NumByteToRead);
  if(err!=RT_EOK)rt_kprintf("W25QXX_Read data error");
}

//SPI在一页(0~65535)内写入少于256个字节的数据
//在指定地址开始写入最大256字节的数据
//pBuffer:数据存储区
//WriteAddr:开始写入的地址(24bit)
//NumByteToWrite:要写入的字节数(最大256),该数不应该超过该页的剩余字节数!!!
void W25QXX_Write_Page(uint8_t* pBuffer,uint32_t WriteAddr,uint16_t NumByteToWrite)
{
  W25QXX_Write_Enable();
  rt_uint8_t  send_buf[NumByteToWrite+4];

  send_buf[0]=W25X_PageProgram;           //发送写页命令
  send_buf[1]=(rt_uint8_t)((WriteAddr)>>16);
  send_buf[2]=(rt_uint8_t)((WriteAddr)>>8);
  send_buf[3]=(rt_uint8_t)((WriteAddr));
  for(uint16_t i=4;i<NumByteToWrite+4;i++){
    send_buf[i]=pBuffer[i-4];
  }
  rt_size_t num=rt_spi_send(w25qxxDev,&send_buf,NumByteToWrite+4);
  if(num!=NumByteToWrite+4)rt_kprintf("W25QXX_Write_Page error");
  W25QXX_Wait_Busy();
}

//无检验写SPI FLASH
//必须确保所写的地址范围内的数据全部为0XFF,否则在非0XFF处写入的数据将失败!
//具有自动换页功能
//在指定地址开始写入指定长度的数据,但是要确保地址不越界!
//pBuffer:数据存储区
//WriteAddr:开始写入的地址(24bit)
//NumByteToWrite:要写入的字节数(最大65535)
//CHECK OK
void W25QXX_Write_NoCheck(rt_uint8_t* pBuffer,rt_uint32_t WriteAddr,rt_uint16_t NumByteToWrite)
{
  rt_uint16_t pageremain;
  pageremain=256-WriteAddr%256; //单页剩余的字节数
  if(NumByteToWrite<=pageremain)pageremain=NumByteToWrite;//不大于256个字节
  while(1)
  {
    W25QXX_Write_Page(pBuffer,WriteAddr,pageremain);
    if(NumByteToWrite==pageremain)break;//写入结束了
    else //NumByteToWrite>pageremain
    {
      pBuffer+=pageremain;
      WriteAddr+=pageremain;

      NumByteToWrite-=pageremain;       //减去已经写入了的字节数
      if(NumByteToWrite>256)pageremain=256; //一次可以写入256个字节
      else pageremain=NumByteToWrite;     //不够256个字节了
    }
  };
}

//写SPI FLASH
//在指定地址开始写入指定长度的数据
//该函数带擦除操作!
//pBuffer:数据存储区
//WriteAddr:开始写入的地址(24bit)
//NumByteToWrite:要写入的字节数(最大65535)
rt_uint8_t W25QXX_BUFFER[4096];
void W25QXX_Write(rt_uint8_t* pBuffer,rt_uint32_t WriteAddr,rt_uint16_t NumByteToWrite)
{
  rt_uint32_t secpos;
  rt_uint16_t secoff;
  rt_uint16_t secremain;
  rt_uint16_t i;
  rt_uint8_t * W25QXX_BUF;
  W25QXX_BUF=W25QXX_BUFFER;
  secpos=WriteAddr/4096;//扇区地址
  secoff=WriteAddr%4096;//在扇区内的偏移
  secremain=4096-secoff;//扇区剩余空间大小
//  printf("ad:%X,nb:%X\r\n",WriteAddr,NumByteToWrite);//测试用
  if(NumByteToWrite<=secremain)secremain=NumByteToWrite;//不大于4096个字节
  while(1)
  {
    W25QXX_Read(W25QXX_BUF,secpos*4096,4096);//读出整个扇区的内容
    for(i=0;i<secremain;i++)//校验数据
    {
      if(W25QXX_BUF[secoff+i]!=0XFF)break;//需要擦除
    }
    if(i<secremain)//需要擦除
    {
      W25QXX_Erase_Sector(secpos);//擦除这个扇区
      for(i=0;i<secremain;i++)     //复制
      {
        W25QXX_BUF[i+secoff]=pBuffer[i];
      }
      W25QXX_Write_NoCheck(W25QXX_BUF,secpos*4096,4096);//写入整个扇区

    }else W25QXX_Write_NoCheck(pBuffer,WriteAddr,secremain);//写已经擦除了的,直接写入扇区剩余区间.
    if(NumByteToWrite==secremain)break;//写入结束了
    else//写入未结束
    {
      secpos++;//扇区地址增1
      secoff=0;//偏移位置为0

        pBuffer+=secremain;  //指针偏移
      WriteAddr+=secremain;//写地址偏移
        NumByteToWrite-=secremain;        //字节数递减
      if(NumByteToWrite>4096)secremain=4096;  //下一个扇区还是写不完
      else secremain=NumByteToWrite;      //下一个扇区可以写完了
    }
  };
}

//整片擦除
void W25QXX_Erase_Chip(void)
{
  W25QXX_Write_Enable();              //SET WEL
  W25QXX_Wait_Busy();
  cmd=W25X_ChipErase;
  rt_spi_send(w25qxxDev,&cmd,1);      //发送片擦除命令
  W25QXX_Wait_Busy();                 //等待芯片擦除结束
}

//擦除一个扇区
//Dst_Addr:扇区地址 根据实际容量设置
//擦除一个扇区的最少时间:150ms
void W25QXX_Erase_Sector(rt_uint32_t Dst_Addr)
{
  //监视falsh擦除情况,测试用
  //printf("fe:%x\r\n",Dst_Addr);
  Dst_Addr*=4096;
  W25QXX_Write_Enable();                  //SET WEL
  W25QXX_Wait_Busy();

  rt_uint8_t  send_buf[4]={0};
  send_buf[0]=W25X_SectorErase;
  send_buf[1]=(rt_uint8_t)((Dst_Addr)>>16);
  send_buf[2]=(rt_uint8_t)((Dst_Addr)>>8);
  send_buf[3]=(rt_uint8_t)((Dst_Addr));
  rt_size_t num=rt_spi_send(w25qxxDev,&send_buf,4);
  if(num!=4)rt_kprintf("W25QXX_Erase_Sector error");
  W25QXX_Wait_Busy();               //等待擦除完成
}

//等待空闲
void W25QXX_Wait_Busy(void)
{
  while((W25QXX_ReadSR(1) & 0x01) == 0x01) rt_thread_delay(1);
}


#ifdef RT_USING_SFUD
#include "spi_flash_sfud.h"
#include "dfs_fs.h"
static uint8_t w25qxx_sfud_init_ok = 0;
// 自动挂载列表
const struct dfs_mount_tbl mount_table[] =
{
  {"W25QXX", "/", "elm", 0, 0},                                 // 块设备驱动名称，路径，文件系统
  {0}
};
int w25qxx_sfud_init(void) 
{
  if(w25qxx_sfud_init_ok == 1) return 0;
  if(RT_NULL == rt_sfud_flash_probe("W25QXX", "spi10"))         // 将SPI设备“spi10”注册为块设备“W25QXX”，通过SFUD（串行闪存通用驱动程序）驱动程序库和SPI设备探测SPI闪存
  {        
    return RT_ERROR;
  }
  w25qxx_sfud_init_ok = 1;
  return RT_EOK;
}
INIT_COMPONENT_EXPORT(w25qxx_sfud_init);
#endif //SFUD_USING_SFDP
#endif //RT_USING_SPI
