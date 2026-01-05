#include "stm32f4xx.h"
#include "ili9806.h"
#include "drv_lcd/font.h"
#include <rtdevice.h>

//LCD的画笔颜色和背景色
u16 POINT_COLOR=0x0000; //画笔颜色
u16 BACK_COLOR=0xFFFF;  //背景色
_lcd_dev lcd_dev;

// LCD程序中的延时
void LCD_delay(u32 nCount)
{
  extern void rt_hw_us_delay(rt_uint32_t us);
  rt_hw_us_delay(nCount);
}

//当mdk -O1时间优化时需要设置
//延时i
void opt_delay(u8 i)
{
  while(i--);
}

/*
****************************************************************
*功能: 写寄存器函数
*参数: regval  寄存器的值
****************************************************************
*/
void LCD_WR_REG(u16 regval)
{   
	*(__IO u16 *) (Bank1_LCD_C) = regval;		 
}

/*
****************************************************************
*功能: 写数据
*参数: data  写入的值
****************************************************************
*/
void LCD_WR_DATA(u16 data)
{
	*(__IO u16 *) (Bank1_LCD_D) = data;	
}

/*
****************************************************************
*功能: 读数据
*返回值: 读到的值
****************************************************************
*/
u16 LCD_RD_DATA(void)
{
	u16 data;
	data =*(__IO u16 *)Bank1_LCD_D;
	return data;
}

/*
****************************************************************
*功能: 写寄存器
*参数: 寄存器地址和数据
****************************************************************
*/
void LCD_WriteReg(u16 regval, u16 data)
{
	LCD_WR_REG(regval);
	LCD_WR_DATA(data);
}

/*
****************************************************************
*功能: 设定光标位置
*参数: 横纵坐标值
****************************************************************
*/
void LCD_SetCursor(u16 x, u16 y)	
{
	LCD_WR_REG(0X2A);		/* column address control set */
	LCD_WR_DATA(x>>8);	/* 先高8位，然后低8位 */
	LCD_WR_DATA(x&0xff);	/* 设置起始点和结束点*/
  
	LCD_WR_REG(0X2B);		/* page address control set */
	LCD_WR_DATA(y>>8);
	LCD_WR_DATA(y&0xff);		
}

/*
****************************************************************
*功能: 读取某个点的颜色
*参数: 横纵坐标值
****************************************************************
*/
u16 LCD_ReadPoint(u16 x, u16 y)
{
	u16 r=0,g=0,b=0,color =0;
	if(x>=lcd_dev.width||y>=lcd_dev.height)
    return 0;	//超过了范围,直接返回
	LCD_SetCursor(x,y);	
	LCD_WR_REG(0x2E);		//发送读GRAM指令
	r=LCD_RD_DATA();		//dummy Read	   
	LCD_delay(2);	
	r=LCD_RD_DATA();		//实际坐标颜色
	LCD_delay(2);	  
	b=LCD_RD_DATA(); 
	g=r&0XFF;		
	g<<=8;
	color = (((r>>11)<<11)|((g>>10)<<5)|(b>>11));
	return color;
}

/*
****************************************************************
*功能: 画点
*参数: 横纵坐标值
****************************************************************
*/
void LCD_DrawPoint(u16 x,u16 y)
{
	LCD_SetCursor(x,y);		//设置光标位置
	LCD_WR_REG(0x2C);		//开始写入GRAM
	LCD_WR_DATA(POINT_COLOR);     
}

/*
****************************************************************
*功能: 快速画点
*参数: 横纵坐标值
****************************************************************
*/

void LCD_Fast_DrawPoint(u16 x, u16 y, u16 color)
{
	LCD_WR_REG(0X2A);		/* column address control set */
	LCD_WR_DATA(x>>8);	/* 先高8位，然后低8位 */
	LCD_WR_DATA(x&0xff);	/* 设置起始点和结束点*/
  
	LCD_WR_REG(0X2B);		/* page address control set */
	LCD_WR_DATA(y>>8);
	LCD_WR_DATA(y&0xff);	
  
	LCD_WR_REG(0x2C);		//开始写入GRAM
	LCD_WR_DATA(color); 
}

/*
****************************************************************
*功能: 设置LCD扫描方向
*参数:
****************************************************************
*/
void LCD_Scan_Dir(u8 dir)
{
	u16 regval=0;
	u16 dirreg=0;
	u16 temp; 
	if(lcd_dev.dir == 1)//横屏显示
	{			   
		switch(dir)//方向转换
		{
    case 0:dir=6;break;
    case 1:dir=7;break;
    case 2:dir=4;break;
    case 3:dir=5;break;
    case 4:dir=1;break;
    case 5:dir=0;break;
    case 6:dir=3;break;
    case 7:dir=2;break;	     
		}
	} 
	
	switch(dir)
	{
  case L2R_U2D://从左到右,从上到下
    regval|=(0<<7)|(0<<6)|(0<<5); 
    break;
  case L2R_D2U://从左到右,从下到上
    regval|=(1<<7)|(0<<6)|(0<<5); 
    break;
  case R2L_U2D://从右到左,从上到下
    regval|=(0<<7)|(1<<6)|(0<<5); 
    break;
  case R2L_D2U://从右到左,从下到上
    regval|=(1<<7)|(1<<6)|(0<<5); 
    break;	 
  case U2D_L2R://从上到下,从左到右
    regval|=(0<<7)|(0<<6)|(1<<5); 
    break;
  case U2D_R2L://从上到下,从右到左
    regval|=(0<<7)|(1<<6)|(1<<5); 
    break;
  case D2U_L2R://从下到上,从左到右
    regval|=(1<<7)|(0<<6)|(1<<5); 
    break;
  case D2U_R2L://从下到上,从右到左
    regval|=(1<<7)|(1<<6)|(1<<5); 
    break;	
	}
	dirreg=0X36;
	LCD_WriteReg(dirreg,regval);
	if((regval&0X20)||lcd_dev.dir==1)
	{
		if(lcd_dev.width<lcd_dev.height)//交换X,Y
		{
			temp=lcd_dev.width;
			lcd_dev.width=lcd_dev.height;
			lcd_dev.height=temp;
 		}
	}
	else  
	{
		if(lcd_dev.width>lcd_dev.height)//交换X,Y
		{
			temp=lcd_dev.width;
			lcd_dev.width=lcd_dev.height;
			lcd_dev.height=temp;
 		}
	}
	LCD_WR_REG(0x2A); 
	LCD_WR_DATA(0);
	LCD_WR_DATA(0);
	LCD_WR_DATA((lcd_dev.width-1)>>8);
	LCD_WR_DATA((lcd_dev.width-1)&0XFF);
	LCD_WR_REG(0x2B); 
	LCD_WR_DATA(0);
	LCD_WR_DATA(0);
	LCD_WR_DATA((lcd_dev.height-1)>>8);
	LCD_WR_DATA((lcd_dev.height-1)&0XFF);
}

/*
****************************************************************
*功能: 设置LCD显示方向
*参数: 0  竖屏     1横屏
****************************************************************
*/
void LCD_Display_Dir(u8 dir)
{
	if(dir == 0 )	//竖屏
	{
		lcd_dev.dir = 0;
		lcd_dev.width = 480;
		lcd_dev.height = 854;
	}
	else
	{
		lcd_dev.dir = 1;
		lcd_dev.width = 854;
		lcd_dev.height = 480;
	}
	LCD_Scan_Dir(L2R_U2D);	//默认扫描方向
}

// LCD屏幕初始化
void TFTLCD_Init(void)
{
  // 硬件接口初始化
  extern void HAL_FSMC_GPIO_MspInit(void);
  HAL_FSMC_GPIO_MspInit();
  extern void HAL_FSMC_MspInit(void);
  HAL_FSMC_MspInit();

  LCD_delay(20);
  
  LCD_WR_REG(0XD3); 
  lcd_dev.id = LCD_RD_DATA();		//dummy read
  lcd_dev.id = LCD_RD_DATA();		//读到0x00
  lcd_dev.id = LCD_RD_DATA();		//读到0x98
  
  lcd_dev.id <<=8;
  lcd_dev.id  |= LCD_RD_DATA();	//读到0x06
  //printf("lcd id:0x%04x\r\n",lcd_dev.id);
  
	//************* Start Initial Sequence 
  LCD_WR_REG(0xFF); // EXTC Command Set enable register
  LCD_WR_DATA(0xFF);
  LCD_WR_DATA(0x98);
  LCD_WR_DATA(0x06);
  
  LCD_WR_REG(0xBA); // SPI Interface Setting
  LCD_WR_DATA(0x60);
  
  LCD_WR_REG(0xBC); // GIP 1
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x10);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x0B);
  LCD_WR_DATA(0x11);
  LCD_WR_DATA(0x32);
  LCD_WR_DATA(0x10);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x50);
  LCD_WR_DATA(0x52);
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x40);
  
  LCD_WR_REG(0xBD); // GIP 2
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x23);
  LCD_WR_DATA(0x45);
  LCD_WR_DATA(0x67);
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0x23);
  LCD_WR_DATA(0x45);
  LCD_WR_DATA(0x67);
  
  LCD_WR_REG(0xBE); // GIP 3
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x21);
  LCD_WR_DATA(0xAB);
  LCD_WR_DATA(0x60);
  LCD_WR_DATA(0x22);
  LCD_WR_DATA(0x22);
  LCD_WR_DATA(0x22);
  LCD_WR_DATA(0x22);
  LCD_WR_DATA(0x22);
  
  LCD_WR_REG(0xC7); // VCOM Control
  LCD_WR_DATA(0x30);
  
  LCD_WR_REG(0xED); // EN_volt_reg
  LCD_WR_DATA(0x7F);
  LCD_WR_DATA(0x0F);
  LCD_WR_DATA(0x00);
  
  LCD_WR_REG(0xC0); // Power Control 1
  LCD_WR_DATA(0x03);
  LCD_WR_DATA(0x0B);
  LCD_WR_DATA(0x0C);//0A  VGH VGL
  
  LCD_WR_REG(0xFD);//External Power Selection Set
  LCD_WR_DATA(0x0A);
  LCD_WR_DATA(0x00);
  
  LCD_WR_REG(0xFC); // LVGL
  LCD_WR_DATA(0x08);
  
  LCD_WR_REG(0xDF); // Engineering Setting
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x20);
  
  LCD_WR_REG(0xF3); // DVDD Voltage Setting
  LCD_WR_DATA(0x74);
  
  LCD_WR_REG(0xB4); // Display Inversion Control
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  
  LCD_WR_REG(0xB5); //Blanking Porch Control
  LCD_WR_DATA(0x08);
  LCD_WR_DATA(0x15);
  
  LCD_WR_REG(0xF7); // 480x854
  LCD_WR_DATA(0x81);
  
  LCD_WR_REG(0xB1); // Frame Rate Control
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x13);
  LCD_WR_DATA(0x13);
  
  LCD_WR_REG(0xF2); //Panel Timing Control
  LCD_WR_DATA(0x80);
  LCD_WR_DATA(0x04);
  LCD_WR_DATA(0x40);
  LCD_WR_DATA(0x28);
  
  LCD_WR_REG(0xC1); //Power Control 2
  LCD_WR_DATA(0x17);
  LCD_WR_DATA(0x71);//VGMP
  LCD_WR_DATA(0x71); //VGMN
  
  LCD_WR_REG(0xE0);        //P_Gamma
  LCD_WR_DATA(0x00); //P1
  LCD_WR_DATA(0x13); //P2
  LCD_WR_DATA(0x1A); //P3
  LCD_WR_DATA(0x0C); //P4
  LCD_WR_DATA(0x0E); //P5
  LCD_WR_DATA(0x0B); //P6
  LCD_WR_DATA(0x07); //P7
  LCD_WR_DATA(0x05); //P8
  LCD_WR_DATA(0x05); //P9
  LCD_WR_DATA(0x0A); //P10
  LCD_WR_DATA(0x0F); //P11
  LCD_WR_DATA(0x0F); //P12
  LCD_WR_DATA(0x0E); //P13
  LCD_WR_DATA(0x1C); //P14
  LCD_WR_DATA(0x16); //P15
  LCD_WR_DATA(0x00); //P16
  
  LCD_WR_REG(0xE1);        //N_Gamma
  LCD_WR_DATA(0x00); //P1
  LCD_WR_DATA(0x13); //P2
  LCD_WR_DATA(0x1A); //P3
  LCD_WR_DATA(0x0C); //P4
  LCD_WR_DATA(0x0E); //P5
  LCD_WR_DATA(0x0B); //P6
  LCD_WR_DATA(0x07); //P7
  LCD_WR_DATA(0x05); //P8
  LCD_WR_DATA(0x05); //P9
  LCD_WR_DATA(0x0A); //P10
  LCD_WR_DATA(0x0F); //P11
  LCD_WR_DATA(0x0F); //P12
  LCD_WR_DATA(0x0E); //P13
  LCD_WR_DATA(0x1C); //P14
  LCD_WR_DATA(0x16); //P15
  LCD_WR_DATA(0x00); //P16
  
  LCD_WR_REG(0x3A);
  LCD_WR_DATA(0x55); //55-16BIT,66-18BIT,77-24BIT
  
  LCD_WR_REG(0x36); //Memory Access Control
  LCD_WR_DATA(0x08); //08-设置BGR模式，解决颜色显示问题
  //*****************
  LCD_WR_REG(0x2A); //480
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x01);
  LCD_WR_DATA(0xdf);
  
  LCD_WR_REG(0x2B); //854
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x00);
  LCD_WR_DATA(0x03);
  LCD_WR_DATA(0x55);
  //*****************************
  LCD_WR_REG(0x11);
  LCD_delay(120);
  LCD_WR_REG(0x29);
  LCD_delay(25);
  LCD_WR_REG(0x2C);
  
  LCD_delay(10);
  //背光引脚初始化和启动背光
  rt_pin_mode(ILI_BKL_PIN, PIN_MODE_OUTPUT);
  rt_pin_write(ILI_BKL_PIN, 1);   //打开背光

  LCD_Display_Dir(1);   //0竖屏  1横屏
  LCD_Clear(BLACK);
}

/*
****************************************************************
*����: ��������
*����: ������ɫ��λ��
****************************************************************
*/
void LCD_Clear(u16 color)
{
	u16 x=0,y=0;
	u32 index=0;
	u32 totalpoint = lcd_dev.width;
	totalpoint *= lcd_dev.height;
  
	LCD_WR_REG(0X2A);		/* column address control set */
	LCD_WR_DATA(x>>8);	/* 先高8位，然后低8位 */
	LCD_WR_DATA(x&0xff);	/* 设置起始点和结束点*/
	LCD_WR_DATA((lcd_dev.width) >>8);
	LCD_WR_DATA((lcd_dev.width) &0xff);
  
	LCD_WR_REG(0X2B);		/* page address control set */
	LCD_WR_DATA(y>>8);
	LCD_WR_DATA(y&0xff);	
	LCD_WR_DATA((lcd_dev.height) >>8);
	LCD_WR_DATA((lcd_dev.height) &0xff);
	
	LCD_WR_REG(0x2C);			//写入GRAM
	
	for( index=0;index < totalpoint ; index++ )
	{
		LCD_WR_DATA( color );
	}
}

/*
****************************************************************
*功能: 填充函数
*参数: 填充的颜色和位置
****************************************************************
*/
void LCD_Fill(u16 x, u16 y, u16 width, u16 height, u16 color)
{
	u32 i = 0;
	
	LCD_WR_REG(0X2A);
	LCD_WR_DATA( x >> 8 );				/* 先高8位，然后低8位 */
	LCD_WR_DATA( x & 0xff );			/* column start   */ 
	LCD_WR_DATA( (x+width-1) >> 8 );	/* column end   */
	LCD_WR_DATA( (x+width-1) & 0xff );
	
  LCD_WR_REG(0X2B); 			     
	LCD_WR_DATA( y >> 8 );				/* page start   */
	LCD_WR_DATA( y & 0xff );
	LCD_WR_DATA( (y+height-1) >> 8);	/* page end     */
	LCD_WR_DATA( (y+height-1) & 0xff);
	
	LCD_WR_REG(0x2c);					/* memory write */
  
	for( i=0; i < width*height; i++ )
	{
		LCD_WR_DATA( color );
	}
}

/*
***********************************************************************
*功能: 画水平线
*参数: x1 y1  线起点位置
*		 x2 y2  线终点位置
***********************************************************************
*/
void LCD_DrawLine(u16 x1, u16 y1, u16 x2, u16 y2)
{
	u16 t; 
	int xerr=0,yerr=0,delta_x,delta_y,distance; 
	int incx,incy,uRow,uCol; 
	delta_x=x2-x1; //计算坐标增量
	delta_y=y2-y1; 
	uRow=x1; 
	uCol=y1; 
	if(delta_x>0)incx=1; //设置单步方向
	else if(delta_x==0)incx=0;//垂直线
	else {incx=-1;delta_x=-delta_x;} 
	if(delta_y>0)incy=1; 
	else if(delta_y==0)incy=0;//水平线
	else{incy=-1;delta_y=-delta_y;} 
	if( delta_x>delta_y)distance=delta_x; //选取基本增量坐标轴
	else distance=delta_y; 
	for(t=0;t<=distance+1;t++ )//画线输出
	{  
		LCD_DrawPoint(uRow, uCol);//画点
		xerr+=delta_x ; 
		yerr+=delta_y ; 
		if(xerr>distance) 
		{ 
			xerr-=distance; 
			uRow+=incx; 
		} 
		if(yerr>distance) 
		{ 
			yerr-=distance; 
			uCol+=incy; 
		} 
	}  
}  


/*
****************************************************************
*功能: 画矩形
*参数: 矩形对角坐标
****************************************************************
*/
void LCD_DrawRectangle(u16 x1, u16 y1, u16 x2, u16 y2)
{
	LCD_DrawLine(x1,y1,x2,y1);
	LCD_DrawLine(x1,y1,x1,y2);
	LCD_DrawLine(x1,y2,x2,y2);
	LCD_DrawLine(x2,y1,x2,y2);
}

/*
****************************************************************
*功能: 画圆
*参数: 原点坐标和半径
****************************************************************
*/
void LCD_Draw_Circle(u16 x,u16 y,u8 r)
{
	int a,b;
	int di;
	a=0;b=r;	  
	di=3-(r<<1);             //判断下个点位置的标志
	while(a<=b)
	{
		LCD_DrawPoint(x+a,y-b);             //5
 		LCD_DrawPoint(x+b,y-a);             //0           
		LCD_DrawPoint(x+b,y+a);             //4               
		LCD_DrawPoint(x+a,y+b);             //6 
		LCD_DrawPoint(x-a,y+b);             //1       
 		LCD_DrawPoint(x-b,y+a);             
		LCD_DrawPoint(x-a,y-b);             //2             
    LCD_DrawPoint(x-b,y-a);             //7     	         
		a++;
		//使用Bresenham算法画圆
		if(di<0)di +=4*a+6;	  
		else
		{
			di+=10+4*(a-b);   
			b--;
		}
	}
} 

/*
****************************************************************
*功能: 显示一个字符
*参数: 位置、字符、大小
****************************************************************
*/
void LCD_ShowChar(u16 x,u16 y,u8 num,u8 size,u8 mode)
{  							  
	u8 temp,t1,t;
	u16 y0=y;
	u8 csize=(size/8+((size%8)?1:0))*(size/2);		//得到字体一个字符对应点阵集所占的字节数
 	num=num-' ';//得到偏移后的值（ASCII字库是从空格开始取模，所以-' '就是对应字符的字库）
	for(t=0;t<csize;t++)
	{   
		if(size==12)temp=tft_asc2_1206[num][t]; 	 	//调用1206字体
		else if(size==16)temp=tft_asc2_1608[num][t];	//调用1608字体
		else if(size==24)temp=tft_asc2_2412[num][t];	//调用2412字体
		else return;								//没有的字库
		for(t1=0;t1<8;t1++)
		{			    
			if(temp&0x80)LCD_Fast_DrawPoint(x,y,POINT_COLOR);
			else if(mode==0)LCD_Fast_DrawPoint(x,y,BACK_COLOR);
			temp<<=1;
			y++;
			if(y>=lcd_dev.height)return;		//超区域了
			if((y-y0)==size)
			{
				y=y0;
				x++;
				if(x>=lcd_dev.width)return;	//超区域了
				break;
			}
		}  	 
	}  	    	   	 	  
}  

/*
****************************************************************
*功能: 幂函数
*参数:
****************************************************************
*/
u32 LCD_Pow(u8 m,u8 n)
{
	u32 result=1;	 
	while(n--)result*=m;    
	return result;
}

/*
****************************************************************
*功能: 显示数字
*参数: 位置、数值、长度、大小
****************************************************************
*/
void LCD_ShowNum(u16 x,u16 y,u32 num,u8 len,u8 size)
{         	
	u8 t,temp;
	u8 enshow=0;						   
	for(t=0;t<len;t++)
	{
		temp=(num/LCD_Pow(10,len-t-1))%10;
		if(enshow==0&&t<(len-1))
		{
			if(temp==0)
			{
				LCD_ShowChar(x+(size/2)*t,y,' ',size,0);
				continue;
			}else enshow=1; 
		}
	 	LCD_ShowChar(x+(size/2)*t,y,temp+'0',size,0); 
	}
} 

/*
****************************************************************
*功能: 显示字符串
*参数: 位置、数值、颜色、大小
****************************************************************
*/
void LCD_ShowString(u16 x,u16 y,u16 width,u16 height,u8 size,u8 *p)
{         
	u8 x0=x;
	width+=x;
	height+=y;
  while((*p<='~')&&(*p>=' '))//判断是不是非法字符!
  {       
    if(x>=width){x=x0;y+=size;}
    if(y>=height)break;//退出
    LCD_ShowChar(x,y,*p,size,0);
    x+=size/2;
    p++;
  }  
}

/*********************************************************************************************
* 下面四个函数为了兼容rtt官方的lcd驱动程序，用于emwin
*********************************************************************************************/
void rt_ili9806_Fast_DrawPoint(const char *pixel, int x, int y)
{
    uint16_t color = *((uint16_t *)pixel);
    LCD_SetCursor(x,y);
    LCD_WR_REG(0x2C);       //开始写入GRAM
    LCD_WR_DATA(color);
}

void rt_ili9806_ReadPoint(char *pixel, int x, int y)
{
  uint16_t *color = (uint16_t *)pixel;
  u16 r=0,g=0,b=0;
  if (x >= lcd_dev.width || y >= lcd_dev.height)
  {
      *color = 0; //超过了范围,直接返回
      return;
  }
  LCD_SetCursor(x,y);
  LCD_WR_REG(0X2E);               //9341/6804/3510/1963 发送读GRAM指令

  r=LCD_RD_DATA();                //dummy Read
  opt_delay(2);
  r=LCD_RD_DATA();                //实际坐标颜色

  opt_delay(2);
  b=LCD_RD_DATA();
  g=r&0XFF;                       //对于9341/5310/5510,第一次读取的是RG的值,R在前,G在后,各占8位
  g<<=8;

  *color=(((r>>11)<<11)|((g>>10)<<5)|(b>>11));      //ILI9341/NT35310/NT35510需要公式转换一下
}

//同种颜色画线
void rt_ili9806_HLine(const char *pixel, int x1, int x2, int y)
{
    int xsize = x2 - x1 + 1;
    LCD_SetCursor(x1,y);
    LCD_WR_REG(0x2C);       //开始写入GRAM
    uint16_t *p = (uint16_t *)pixel;
    for (; xsize > 0; xsize--)
        LCD_WR_DATA(*p);
}

//按点颜色画线
void rt_ili9806_BlitLine(const char *pixel, int x, int y, rt_size_t size)
{
    LCD_SetCursor(x, y);
    LCD_WR_REG(0x2C);       //开始写入GRAM
    uint16_t *p = (uint16_t *)pixel;
    for (; size > 0; size--, p++)
        LCD_WR_DATA(*p);
}
