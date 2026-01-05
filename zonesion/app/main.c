/*********************************************************************************************
* 文件：main.c
* 作者：Zhouchj 2020.09.23
* 描述：用户main函数源文件
* 修改：
* 注释：
*********************************************************************************************/
#include <rtthread.h>
#include <rtdevice.h>
#include "drv_bh1750/bh1750_drv.h"
#include "htu21d_drv.h"
#include "fbm320_drv.h"
#include "drv_stepper/drv_stepMotor.h"
#include "drivers/adc.h"
#include "adc_sample.h"
#include "hwtimer_sample.h"
#include "drv_led.h"
#include <sys/time.h>
#include <string.h>
#include "dev_w25qxx.h"
#include "spi_storage.h"
#include "gui_thread.h"
#include "apl_led.h"
#include "apl_key.h"
#include "ir_sensor_drv/elab_infrared_a_drv.h"
#include "drv_lcd/ili9806.h"
#include "drv_lcd/drv_lcd.h"


// 1. RTC时间结构
typedef struct {
    rt_uint16_t year;
    rt_uint8_t month;
    rt_uint8_t day;
    rt_uint8_t hour;
    rt_uint8_t minute;
    rt_uint8_t second;
} rtc_time_t;

// 2. 传感器数据结构
typedef struct {
    float light;    // 光照强度（lux）
    float temp;     // 温度（℃）
    float humi;     // 湿度（%）
    float press;    // 压力（hPa）
    rt_uint16_t infrared;  // 红外传感器状态
    rt_uint16_t adc_air;   // 空气质量ADC值
    rt_uint16_t adc_gas;   // 燃气传感器ADC值
    rt_tick_t tick; // 采集时间戳（ms）
} sensor_data_t;

// 3. 全局数据结构
typedef struct {
    sensor_data_t sensor;
    rtc_time_t rtc;
} system_data_t;

// 4. 全局数据对象
system_data_t g_system_data;

// 5. IPC对象（进程间通信对象）
static rt_mailbox_t sensor_mb = RT_NULL;  // 传感器数据邮箱 - 用于传感器采集线程向显示线程发送数据
static rt_mutex_t lcd_mutex = RT_NULL;    // LCD显示互斥量 - 保护LCD显示缓冲区，防止显示冲突
static rt_mutex_t sensor_mutex = RT_NULL;  // 传感器数据互斥量 - 保护传感器数据，防止数据竞争

// 6. 传感器状态标记
static int fbm320_initialized = 0; // 标记FBM320压力传感器是否初始化成功

// 6. 函数声明
// 线程入口函数
static void sensor_collect_thread_entry(void *parameter);  // 传感器数据采集线程入口
static void lcd_display_thread_entry(void *parameter);     // LCD显示线程入口
static void rtc_update_thread_entry(void *parameter);      // RTC时间更新线程入口
//static void key_direct_thread_entry(void *parameter);      // 直接按键处理线程入口（已不再使用）

// 线程初始化函数
static int sensor_collect_thread_init(void);  // 传感器数据采集线程初始化
static int lcd_display_thread_init(void);     // LCD显示线程初始化
static int rtc_update_thread_init(void);      // RTC时间更新线程初始化
//static int key_direct_thread_init(void);      // 直接按键处理线程初始化（已不再使用）

// 数据更新函数
static void update_sensor_data(void);  // 更新传感器数据
static void update_rtc_time(void);     // 更新RTC时间

// IPC初始化函数
static int ipc_init(void);  // 初始化IPC对象

// 系统初始化函数
static int system_init(void);  // 初始化所有系统组件

// 3. 手动浮点转字符串（支持1位小数，避免%f依赖）
// 由于嵌入式系统中printf的%f可能不被支持，因此实现了此函数
static void float_to_str(float value, char *buf, rt_size_t buf_len) {
    // 参数检查：确保缓冲区有效且大小足够
    if (buf == RT_NULL || buf_len < 6) return;

    // 分离整数部分和小数部分
    int integer = (int)value;  // 获取整数部分
    int decimal = (int)((value - integer) * 10 + 0.5); // 获取1位小数并四舍五入
    
    // 格式化字符串
    rt_snprintf(buf, buf_len, "%d.%d", integer, decimal);
}



// 9. 读取ADC值
// 从指定ADC通道读取模拟值并返回
static rt_uint16_t read_adc_value(rt_uint8_t channel)
{
    int value = -1;
    
    // 根据通道选择正确的ADC通道
    if (channel == 0) {
        value = adc_getVal(AIR_ADC_CHANNEL);  // 通道0：空气质量传感器
    } else if (channel == 1) {
        value = adc_getVal(GAS_ADC_CHANNEL);   // 通道1：燃气传感器
    }
    
    // 错误处理：如果读取失败返回0
    if (value < 0)
        return 0;
    
    return (rt_uint16_t)value;  // 返回ADC值（0-4095）
}

// 10. 更新传感器数据
// 功能：负责读取所有传感器数据，处理后存储到全局变量并发送到邮箱供显示线程使用
// 流程：
// 1. 数据缓冲区管理：使用循环缓冲区避免数据覆盖
// 2. 传感器数据读取：依次读取各个传感器的原始数据
// 3. 时间戳记录：记录数据采集的时间点
// 4. 数据保护：使用互斥量保护全局传感器数据
// 5. 数据发送：将处理后的数据发送到邮箱队列
// 6. 缓冲区更新：更新缓冲区索引，循环使用
// 7. 调试输出：打印传感器数据，用于调试和监控
static void update_sensor_data(void)
{
    // 使用静态数组存储传感器数据，避免数据覆盖问题
    // 设计思路：4个缓冲区循环使用，确保在高频率采集时数据不会丢失
    // 缓冲区大小：4个sensor_data_t结构体，每个结构体约40字节（根据实际定义）
    static sensor_data_t sensor_data[4];  // 传感器数据缓冲区数组
    static int data_index = 0;  // 当前使用的缓冲区索引，循环范围0-3
    
    // 获取当前数据缓冲区
    // 每次采集使用一个新的缓冲区，避免数据覆盖
    sensor_data_t *data_ptr = &sensor_data[data_index];
    
    // 读取光照强度（BH1750传感器）
    // 接口：I2C，地址：0x23
    // 数据格式：浮点数，单位：lux（勒克斯）
    // 测量范围：0.11-100000 lux
    data_ptr->light = bh1750_get_data();
    
    // 读取温湿度（HTU21D传感器）
    // 接口：I2C，地址：0x40
    // 数据格式：浮点数
    // 温度范围：-40-125℃，分辨率：0.01℃
    // 湿度范围：0-100%，分辨率：0.01%
    data_ptr->temp = read_temp();  // 读取温度值
    data_ptr->humi = read_humi();  // 读取湿度值
    
    // 读取压力（FBM320传感器）
    // 接口：I2C，地址：0x6D
    // 数据格式：浮点数，单位：hPa（百帕）
    // 测量范围：300-1100 hPa
    float temp;  // 局部变量，用于接收传感器内部温度（未使用）
    if (fbm320_initialized) {
        // 读取压力数据，检查返回值
        if (fbm320_read_data(&temp, &data_ptr->press) == 0) {
            // 读取成功，数据已经更新到data_ptr->press
        } else {
            // 读取失败，设置压力值为0.0
            data_ptr->press = 0.0;
            /* rt_kprintf("FBM320数据读取失败！\n"); */
        }
    } else {
        data_ptr->press = 0.0;  // 如果传感器未初始化，设置压力值为0.0
    }
    
    // 读取红外传感器状态
    // 接口：GPIO
    // 数据格式：无符号16位整数
    // 工作原理：检测物体反射的红外光，返回值大于阈值表示检测到物体
    // 阈值定义：INFRARED_THRESHOLD（在头文件中定义）
    data_ptr->infrared = read_infrared();
    
    // 读取ADC值（空气质量和燃气传感器）
    // 接口：ADC
    // 数据格式：无符号16位整数，范围：0-4095
    // 通道分配：
    //   通道0：空气质量传感器 - 检测空气质量指数
    //   通道1：燃气传感器 - 检测燃气浓度
    data_ptr->adc_air = read_adc_value(0);  // 通道0：空气质量传感器
    data_ptr->adc_gas = read_adc_value(1);  // 通道1：燃气传感器
    
    // 设置时间戳
    // 功能：记录数据采集的时间点，用于数据分析、调试和时间同步
    // 单位：毫秒（从系统启动开始计数）
    data_ptr->tick = rt_tick_get();
    
    // 获取传感器数据互斥量
    // 功能：保护全局传感器数据，防止多线程访问冲突
    // 等待方式：无限等待，直到获取互斥量
    if (rt_mutex_take(sensor_mutex, RT_WAITING_FOREVER) == RT_EOK)
    {
        // 更新全局传感器数据
        // 将当前采集的传感器数据复制到全局系统数据对象
        g_system_data.sensor = *data_ptr;
        
        // 释放传感器数据互斥量
        // 允许其他线程访问传感器数据
        rt_mutex_release(sensor_mutex);
    }
    
    // 发送数据到邮箱
    // 功能：将传感器数据发送到邮箱队列，供显示线程使用
    // 发送方式：非阻塞发送，数据指针作为邮件内容
    // 注意：邮箱大小必须足够容纳16个邮件（在ipc_init中设置）
    rt_mb_send(sensor_mb, (rt_uint32_t)data_ptr);
    
    // 更新数据索引，循环使用缓冲区
    // 实现循环缓冲区机制：0→1→2→3→0...
    data_index = (data_index + 1) % 4;
    
    // 将传感器数据存储到SPI Flash
    // 注意：这里直接使用data_ptr指向的数据，不需要额外复制
    if (spi_storage_save_sensor_data((const sensor_storage_data_t *)data_ptr) != RT_EOK)
    {
        rt_kprintf("传感器数据存储失败！\n");
    }
    
    // 注释掉串口打印，仅在LCD上显示传感器数据
    // 串口只用于Finsh命令交互
    /*
    // 打印传感器数据
    // 功能：用于调试和监控系统运行状态
    // 数据格式化：将浮点数转换为字符串（支持1位小数）
    char light_str[16];  // 光照强度字符串缓冲区
    char temp_str[16];   // 温度字符串缓冲区
    char humi_str[16];   // 湿度字符串缓冲区
    char press_str[16];  // 压力字符串缓冲区
    
    // 转换浮点数为字符串，避免使用printf的%f（嵌入式系统可能不支持）
    float_to_str(data_ptr->light, light_str, sizeof(light_str));
    float_to_str(data_ptr->temp, temp_str, sizeof(temp_str));
    float_to_str(data_ptr->humi, humi_str, sizeof(humi_str));
    float_to_str(data_ptr->press, press_str, sizeof(press_str));
    
    // 输出传感器数据到控制台
    rt_kprintf("传感器数据：光照=%slux，温度=%s℃，湿度=%s%%，压力=%shPa，红外=%d，空气质量ADC=%d，燃气ADC=%d\n", 
               light_str, temp_str, humi_str, press_str, 
               data_ptr->infrared, data_ptr->adc_air, data_ptr->adc_gas);
    */
}

// 11. 传感器数据采集线程入口函数
// 线程优先级：10
// 线程栈大小：1024字节
// 功能：周期性采集所有传感器数据，每1秒执行一次
static void sensor_collect_thread_entry(void *parameter)
{
    (void)parameter;  // 忽略参数
    
    // 线程主循环
    while (1)
    {
        // 更新传感器数据
        // 读取所有传感器数据并发送到邮箱
        update_sensor_data();
        
        // 等待1秒
        // 控制传感器采集频率为每秒一次
        rt_thread_mdelay(1000);
    }
}



// 12. 传感器数据采集线程初始化
// 功能：创建并启动传感器数据采集线程
static int sensor_collect_thread_init(void)
{
    rt_thread_t thread = RT_NULL;  // 线程句柄
    
    // 创建传感器数据采集线程
    // 参数：线程名称、入口函数、参数、栈大小、优先级、时间片
    thread = rt_thread_create("sensor_collect",
                             sensor_collect_thread_entry,
                             RT_NULL,
                             1024,  // 栈大小：1024字节
                             10,    // 优先级：10（数值越小优先级越高）
                             20);   // 时间片：20个tick
    
    // 检查线程创建是否成功
    if (thread == RT_NULL)
    {
        rt_kprintf("传感器数据采集线程创建失败！\n");
        return -RT_ERROR;
    }
    
    // 启动线程
    rt_thread_startup(thread);
    rt_kprintf("传感器数据采集线程启动成功\n");
    
    return RT_EOK;
}

// 13. LCD显示线程入口函数
// 线程优先级：8
// 线程栈大小：1024字节
// 功能：从邮箱接收传感器数据，并在LCD上实时显示
// 流程：
// 1. 邮箱接收：从传感器数据邮箱接收最新数据
// 2. 事件接收：监听按键事件
// 3. 互斥量保护：获取LCD互斥量，防止显示冲突
// 4. 显示更新：清空LCD并显示所有传感器数据和时间
// 5. 互斥量释放：允许其他线程更新LCD显示
static void lcd_display_thread_entry(void *parameter)
{
    (void)parameter;  // 忽略参数
    
    sensor_data_t *sensor_data;  // 传感器数据指针，指向从邮箱接收的数据
    rt_uint32_t event = 0;       // 按键事件
    rt_uint32_t background_color = GRAYBLUE;  // 背景颜色，初始为灰蓝色
    rt_uint32_t title_color = WHITE;          // 标题颜色，初始为白色
    
    // 字符串缓冲区，用于格式化显示数据
    // 避免使用动态内存分配，提高嵌入式系统稳定性
    char light_str[16];    // 光照强度字符串缓冲区
    char temp_str[16];     // 温度字符串缓冲区
    char humi_str[16];     // 湿度字符串缓冲区
    char press_str[16];    // 压力字符串缓冲区
    char adc_str[16];      // ADC值字符串缓冲区
    char time_str[32];     // 时间字符串缓冲区（需容纳完整日期时间格式）
    
    // 线程主循环
    // 持续运行，处理传感器数据并更新LCD显示
    while (1)
    {
        // 等待传感器数据或按键事件
        // 使用rt_event_recv等待按键事件，超时时间100ms
        // 这样既可以响应按键事件，也能定期检查传感器数据
        if (rt_event_recv(key_event, KEY1_NUM | KEY2_NUM | KEY3_NUM | KEY4_NUM, RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, 
                          RT_TICK_PER_SECOND/10, &event) == RT_EOK)
        {
            rt_kprintf("接收到按键事件：0x%02X\n", event);  // 添加调试信息
            // 处理按键事件
            // 按键1：打印传感器数据
            if (event & KEY1_NUM)
            {
                // 获取当前传感器数据用于打印
                sensor_data_t current_data;
                
                // 获取传感器数据互斥量
                if (rt_mutex_take(sensor_mutex, RT_WAITING_FOREVER) == RT_EOK)
                {
                    // 复制当前传感器数据
                    current_data = g_system_data.sensor;
                    
                    // 释放传感器数据互斥量
                    rt_mutex_release(sensor_mutex);
                    
                    // 转换浮点数为字符串
                    char light_str[16];  // 光照强度字符串缓冲区
                    char temp_str[16];   // 温度字符串缓冲区
                    char humi_str[16];   // 湿度字符串缓冲区
                    char press_str[16];  // 压力字符串缓冲区
                    
                    float_to_str(current_data.light, light_str, sizeof(light_str));
                    float_to_str(current_data.temp, temp_str, sizeof(temp_str));
                    float_to_str(current_data.humi, humi_str, sizeof(humi_str));
                    float_to_str(current_data.press, press_str, sizeof(press_str));
                    
                    // 打印传感器数据到串口
                    rt_kprintf("传感器数据：光照=%slux，温度=%s℃，湿度=%s%%，压力=%shPa\n", 
                               light_str, temp_str, humi_str, press_str);
                }
            }
            // 按键2：打印RTC时间
            else if (event & KEY2_NUM)
            {
                // 打印RTC时间
                rt_kprintf("RTC时间：%d-%02d-%02d %02d:%02d:%02d\n", 
                          g_system_data.rtc.year, g_system_data.rtc.month, g_system_data.rtc.day,
                          g_system_data.rtc.hour, g_system_data.rtc.minute, g_system_data.rtc.second);
            }
            // 按键3：打印ADC数据
            else if (event & KEY3_NUM)
            {
                // 获取当前传感器数据用于打印
                sensor_data_t current_data;
                
                // 获取传感器数据互斥量
                if (rt_mutex_take(sensor_mutex, RT_WAITING_FOREVER) == RT_EOK)
                {
                    // 复制当前传感器数据
                    current_data = g_system_data.sensor;
                    
                    // 释放传感器数据互斥量
                    rt_mutex_release(sensor_mutex);
                    
                    // 打印ADC数据到串口
                    rt_kprintf("ADC数据：空气质量=%d，燃气=%d\n", 
                               current_data.adc_air, current_data.adc_gas);
                }
            }
            // 按键4：控制红外传感器开关
            else if (event & KEY4_NUM)
            {
                // 红外传感器控制逻辑在gui_thread.c中实现
                // 这里不需要额外处理
            }
        }
        
        // 从邮箱接收传感器数据（非阻塞）
        if (rt_mb_recv(sensor_mb, (rt_ubase_t *)&sensor_data, RT_WAITING_NO) == RT_EOK)
        {
            // 获取LCD显示互斥量
            // 保护LCD显示缓冲区，防止多个线程同时更新显示导致冲突
            // 等待模式：无限等待，确保最终能获取互斥量
            if (rt_mutex_take(lcd_mutex, RT_WAITING_FOREVER) == RT_EOK)
            {
                // 清空LCD显示区域
                // 使用当前背景颜色填充整个屏幕
                LCD_Clear(background_color);
                
                // 设置字体和颜色
                POINT_COLOR = title_color;
                
                // 显示标题
                // 参数：x坐标(10)、y坐标(10)、宽度(800)、高度(30)、字体大小(24)、内容
                // 位置：屏幕左上角
                LCD_ShowString(10, 10, 800, 30, 24, (u8*)"传感器数据监控");
                
                // 显示光照强度
                // 1. 转换为字符串：使用float_to_str函数，支持1位小数
                float_to_str(sensor_data->light, light_str, sizeof(light_str));
                // 2. 显示标签："光照强度: "
                LCD_ShowString(10, 50, 800, 30, 24, (u8*)"光照强度: ");
                // 3. 显示数值：光照强度值
                LCD_ShowString(150, 50, 800, 30, 24, (u8*)light_str);
                // 4. 显示单位：" lux"
                LCD_ShowString(250, 50, 800, 30, 24, (u8*)" lux");
                
                // 显示温度
                // 同样的显示逻辑，位置在光照强度下方(y=90)
                float_to_str(sensor_data->temp, temp_str, sizeof(temp_str));
                LCD_ShowString(10, 90, 800, 30, 24, (u8*)"温度: ");
                LCD_ShowString(150, 90, 800, 30, 24, (u8*)temp_str);
                LCD_ShowString(250, 90, 800, 30, 24, (u8*)" °C");
                
                // 显示湿度
                // 位置在温度下方(y=130)
                float_to_str(sensor_data->humi, humi_str, sizeof(humi_str));
                LCD_ShowString(10, 130, 800, 30, 24, (u8*)"湿度: ");
                LCD_ShowString(150, 130, 800, 30, 24, (u8*)humi_str);
                LCD_ShowString(250, 130, 800, 30, 24, (u8*)" %");
                
                // 显示压力
                // 位置在湿度下方(y=170)
                float_to_str(sensor_data->press, press_str, sizeof(press_str));
                LCD_ShowString(10, 170, 800, 30, 24, (u8*)"压力: ");
                LCD_ShowString(150, 170, 800, 30, 24, (u8*)press_str);
                LCD_ShowString(250, 170, 800, 30, 24, (u8*)" hPa");
                
                // 显示红外传感器状态
                // 位置在压力下方(y=210)
                LCD_ShowString(10, 210, 800, 30, 24, (u8*)"红外传感器: ");
                // 根据红外传感器阈值判断状态
                // INFRARED_THRESHOLD是预定义的阈值宏
                if (sensor_data->infrared >= INFRARED_THRESHOLD)
                {
                    LCD_ShowString(150, 210, 800, 30, 24, (u8*)"检测到物体");
                }
                else
                {
                    LCD_ShowString(150, 210, 800, 30, 24, (u8*)"未检测到物体");
                }
                
                // 显示空气质量ADC值
                // 位置在红外传感器状态下方(y=250)
                // 使用rt_snprintf格式化整数到字符串
                rt_snprintf(adc_str, sizeof(adc_str), "%d", sensor_data->adc_air);
                LCD_ShowString(10, 250, 800, 30, 24, (u8*)"空气质量ADC: ");
                LCD_ShowString(150, 250, 800, 30, 24, (u8*)adc_str);
                
                // 显示燃气传感器ADC值
                // 位置在空气质量ADC值下方(y=290)
                rt_snprintf(adc_str, sizeof(adc_str), "%d", sensor_data->adc_gas);
                LCD_ShowString(10, 290, 800, 30, 24, (u8*)"燃气传感器ADC: ");
                LCD_ShowString(150, 290, 800, 30, 24, (u8*)adc_str);
                
                // 显示RTC时间
                // 位置在燃气传感器ADC值下方(y=330)
                // 格式化字符串：YYYY-MM-DD HH:MM:SS
                rt_snprintf(time_str, sizeof(time_str), "%d-%02d-%02d %02d:%02d:%02d",
                            g_system_data.rtc.year, g_system_data.rtc.month, g_system_data.rtc.day,
                            g_system_data.rtc.hour, g_system_data.rtc.minute, g_system_data.rtc.second);
                LCD_ShowString(10, 330, 800, 30, 24, (u8*)"当前时间: ");
                LCD_ShowString(150, 330, 800, 30, 24, (u8*)time_str);
                
                // 释放LCD显示互斥量
                // 允许其他线程（如GUI线程）更新LCD显示
                // 必须在临界区结束时释放，否则会导致死锁
                rt_mutex_release(lcd_mutex);
            }
        }
        
        // 等待100ms
        // 控制显示更新频率，避免过度占用CPU资源
        // 平衡显示实时性和系统资源消耗
        rt_thread_mdelay(100);
    }
}

// 14. LCD显示线程初始化
// 功能：创建并启动LCD显示线程
static int lcd_display_thread_init(void)
{
    rt_thread_t thread = RT_NULL;  // 线程句柄
    
    // 创建LCD显示线程
    // 参数：线程名称、入口函数、参数、栈大小、优先级、时间片
    thread = rt_thread_create("lcd_display",
                             lcd_display_thread_entry,
                             RT_NULL,
                             1024,  // 栈大小：1024字节
                             8,     // 优先级：8（数值越小优先级越高）
                             20);   // 时间片：20个tick
    
    // 检查线程创建是否成功
    if (thread == RT_NULL)
    {
        rt_kprintf("LCD显示线程创建失败！\n");
        return -RT_ERROR;
    }
    
    // 启动线程
    rt_thread_startup(thread);
    rt_kprintf("LCD显示线程启动成功\n");
    
    return RT_EOK;
}

/* 不再需要直接按键处理线程，按键检测逻辑已集成到main函数主循环中
// 18. 直接按键处理线程入口函数
// 线程优先级：9
// 线程栈大小：512字节
// 功能：直接检测按键状态并打印对应数据，无需事件机制
static void key_direct_thread_entry(void *parameter)
{
    (void)parameter;  // 忽略参数
    
    unsigned char key_val = 0;  // 按键状态值
    unsigned char last_key_val = 0;  // 上一次按键状态值
    
    // 线程主循环
    while (1)
    {
        // 直接读取按键状态
        key_val = key_getState();
        
        // 检查按键是否有变化（按下事件）
        if (key_val != last_key_val && key_val != 0)
        {
            // 获取传感器数据互斥量
            if (rt_mutex_take(sensor_mutex, RT_WAITING_FOREVER) == RT_EOK)
            {
                // 复制当前传感器数据
                sensor_data_t current_data = g_system_data.sensor;
                
                // 释放传感器数据互斥量
                rt_mutex_release(sensor_mutex);
                
                // 转换浮点数为字符串的缓冲区
                char light_str[16];  // 光照强度字符串缓冲区
                char temp_str[16];   // 温度字符串缓冲区
                char humi_str[16];   // 湿度字符串缓冲区
                char press_str[16];  // 压力字符串缓冲区
                
                // 根据按键状态打印对应数据
                switch (key_val)
                {
                    case KEY1_NUM:  // 按键1：打印基本传感器数据
                        // 转换浮点数为字符串
                        float_to_str(current_data.light, light_str, sizeof(light_str));
                        float_to_str(current_data.temp, temp_str, sizeof(temp_str));
                        float_to_str(current_data.humi, humi_str, sizeof(humi_str));
                        float_to_str(current_data.press, press_str, sizeof(press_str));
                        
                        // 打印传感器数据到串口
                        rt_kprintf("传感器数据：光照=%slux，温度=%s℃，湿度=%s%%，压力=%shPa\n", 
                                   light_str, temp_str, humi_str, press_str);
                        break;
                        
                    case KEY2_NUM:  // 按键2：打印RTC时间
                        // 打印RTC时间
                        rt_kprintf("RTC时间：%d-%02d-%02d %02d:%02d:%02d\n", 
                                  g_system_data.rtc.year, g_system_data.rtc.month, g_system_data.rtc.day,
                                  g_system_data.rtc.hour, g_system_data.rtc.minute, g_system_data.rtc.second);
                        break;
                        
                    case KEY3_NUM:  // 按键3：打印ADC数据
                        // 打印ADC数据到串口
                        rt_kprintf("ADC数据：空气质量=%d，燃气=%d\n", 
                                   current_data.adc_air, current_data.adc_gas);
                        break;
                        
                    case KEY4_NUM:  // 按键4：打印完整传感器数据
                        // 转换浮点数为字符串
                        float_to_str(current_data.light, light_str, sizeof(light_str));
                        float_to_str(current_data.temp, temp_str, sizeof(temp_str));
                        float_to_str(current_data.humi, humi_str, sizeof(humi_str));
                        float_to_str(current_data.press, press_str, sizeof(press_str));
                        
                        // 打印完整传感器数据到串口
                        rt_kprintf("完整传感器数据：光照=%slux，温度=%s℃，湿度=%s%%，压力=%shPa，红外=%d，空气质量ADC=%d，燃气ADC=%d\n", 
                                   light_str, temp_str, humi_str, press_str, 
                                   current_data.infrared, current_data.adc_air, current_data.adc_gas);
                        break;
                        
                    default:
                        break;
                }
            }
        }
        
        // 更新上一次按键状态
        last_key_val = key_val;
        
        // 等待100ms，避免频繁检测
        rt_thread_mdelay(100);
    }
}

// 19. 直接按键处理线程初始化
// 功能：创建并启动直接按键处理线程
static int key_direct_thread_init(void)
{
    rt_thread_t thread = RT_NULL;  // 线程句柄
    
    // 创建直接按键处理线程
    // 参数：线程名称、入口函数、参数、栈大小、优先级、时间片
    thread = rt_thread_create("key_direct",
                             key_direct_thread_entry,
                             RT_NULL,
                             512,   // 栈大小：512字节（较小，因为功能简单）
                             9,     // 优先级：9（数值越小优先级越高）
                             20);   // 时间片：20个tick
    
    // 检查线程创建是否成功
    if (thread == RT_NULL)
    {
        rt_kprintf("直接按键处理线程创建失败！\n");
        return -RT_ERROR;
    }
    
    // 启动线程
    rt_thread_startup(thread);
    rt_kprintf("直接按键处理线程启动成功\n");
    
    return RT_EOK;
}
*/

// 15. RTC时间更新线程入口函数
// 线程优先级：11
// 线程栈大小：512字节
// 功能：周期性更新RTC时间，每1秒执行一次
static void rtc_update_thread_entry(void *parameter)
{
    (void)parameter;  // 忽略参数
    
    // 线程主循环
    while (1)
    {
        // 更新RTC时间
        // 获取系统时间并更新全局时间变量
        update_rtc_time();
        
        // 等待1秒
        // 控制时间更新频率为每秒一次
        rt_thread_mdelay(1000);
    }
}

// 16. RTC时间更新线程初始化
// 功能：创建并启动RTC时间更新线程
static int rtc_update_thread_init(void)
{
    rt_thread_t thread = RT_NULL;  // 线程句柄
    
    // 创建RTC时间更新线程
    // 参数：线程名称、入口函数、参数、栈大小、优先级、时间片
    thread = rt_thread_create("rtc_update",
                             rtc_update_thread_entry,
                             RT_NULL,
                             512,   // 栈大小：512字节（较小，因为功能简单）
                             11,    // 优先级：11（数值越小优先级越高）
                             20);   // 时间片：20个tick
    
    // 检查线程创建是否成功
    if (thread == RT_NULL)
    {
        rt_kprintf("RTC时间更新线程创建失败！\n");
        return -RT_ERROR;
    }
    
    // 启动线程
    rt_thread_startup(thread);
    rt_kprintf("RTC时间更新线程启动成功\n");
    
    return RT_EOK;
}

// 7. 初始化IPC对象
static int ipc_init(void)
{
    // 创建传感器数据邮箱
    sensor_mb = rt_mb_create("sensor_mb", sizeof(sensor_data_t) * 16, RT_IPC_FLAG_FIFO);
    if (sensor_mb == RT_NULL)
    {
        rt_kprintf("传感器数据邮箱创建失败！\n");
        return -RT_ERROR;
    }

    // 创建LCD显示互斥量
    lcd_mutex = rt_mutex_create("lcd_mutex", RT_IPC_FLAG_FIFO);
    if (lcd_mutex == RT_NULL)
    {
        rt_kprintf("LCD显示互斥量创建失败！\n");
        rt_mb_delete(sensor_mb);
        return -RT_ERROR;
    }

    // 创建传感器数据互斥量
    sensor_mutex = rt_mutex_create("sensor_mutex", RT_IPC_FLAG_FIFO);
    if (sensor_mutex == RT_NULL)
    {
        rt_kprintf("传感器数据互斥量创建失败！\n");
        rt_mb_delete(sensor_mb);
        rt_mutex_delete(lcd_mutex);
        return -RT_ERROR;
    }

    return RT_EOK;
}

// 8. 初始化所有组件
// 功能：负责初始化系统所有硬件组件、外设和线程
// 初始化顺序逻辑：
// 1. IPC对象优先初始化：确保后续线程间通信的基础结构准备就绪
// 2. 传感器初始化：为数据采集做准备
// 3. 外设初始化：为数据处理和存储做准备
// 4. 控制设备初始化：为系统交互做准备
// 5. GUI线程最后初始化：确保所有数据源和控制设备已就绪
static int system_init(void)
{
    // 初始化IPC对象 - 优先初始化
    // 包含：传感器数据邮箱、LCD显示互斥量、传感器数据互斥量
    // 作用：确保线程间通信的基础结构准备就绪
    if (ipc_init() != RT_EOK)
    {
        return -RT_ERROR;
    }

    // 初始化BH1750光照传感器
    // 接口：I2C，地址：0x23
    // 功能：测量环境光照强度（lux）
    if (bh1750_init() != RT_EOK) {
        rt_kprintf("BH1750传感器初始化失败！\n");
        return -RT_ERROR;
    }
    rt_kprintf("BH1750传感器初始化成功\n");

    // 初始化HTU21D温湿度传感器
    // 接口：I2C，地址：0x40
    // 功能：测量环境温度（℃）和湿度（%）
    if (htu21d_init() != RT_EOK) {
        rt_kprintf("HTU21D传感器初始化失败！\n");
        return -RT_ERROR;
    }
    rt_kprintf("HTU21D传感器初始化成功\n");

    // 初始化FBM320压力传感器
    // 接口：I2C，地址：0x6D
    // 功能：测量大气压力（hPa）
    if (fbm320_init() != RT_EOK) {
        rt_kprintf("FBM320传感器初始化失败！\n");
        fbm320_initialized = 0;
        // 不返回错误，继续初始化其他组件
    } else {
        rt_kprintf("FBM320传感器初始化成功\n");
        fbm320_initialized = 1;
    }

    // 初始化红外传感器线程
    // 接口：GPIO
    // 功能：检测物体存在状态
    if (infrared_thread_init() != 0)
    {
        rt_kprintf("红外传感器线程初始化失败！\n");
        return -RT_ERROR;
    }
    rt_kprintf("红外传感器线程初始化成功\n");

    // 初始化ADC设备
    // 功能：测量空气质量和燃气浓度的模拟信号
    // 通道分配：通道0-空气质量，通道1-燃气浓度
    extern rt_adc_device_t adc_dev;
    adc_dev = (rt_adc_device_t)rt_device_find(ADC_DEV_NAME);
    if(adc_dev == RT_NULL)
    {
        rt_kprintf("ADC设备初始化失败！\n");
    }
    else
    {
        // 打开ADC通道
        if (adc_open() == 0) {
            rt_kprintf("ADC设备初始化成功\n");
        } else {
            rt_kprintf("ADC通道打开失败！\n");
        }
    }

    // 初始化SPI Flash
    // 接口：SPI
    // 功能：用于存储传感器数据和系统配置
    w25qxx_init();
    rt_kprintf("SPI Flash初始化成功\n");
    
    // 初始化SPI存储模块
    // 功能：提供传感器数据的SPI Flash存储功能
    if (spi_storage_init() != RT_EOK)
    {
        rt_kprintf("SPI存储模块初始化失败！\n");
        return -RT_ERROR;
    }
    rt_kprintf("SPI存储模块初始化成功\n");

    // 初始化步进电机
    // 接口：GPIO
    // 功能：支持精确位置控制
    if (drv_stepMotor_init() != 0) {
        rt_kprintf("步进电机初始化失败！\n");
        return -RT_ERROR;
    }
    rt_kprintf("步进电机初始化成功\n");

    // 初始化LED和按键线程
    // LED功能：状态指示和控制
    // 按键功能：用户输入和系统控制
    led_thread_init();
    if (key_thread_init() != 0)
    {
        rt_kprintf("按键线程初始化失败！\n");
        return -RT_ERROR;
    }
    rt_kprintf("LED和按键线程初始化成功\n");

    // 初始化GUI线程
    // 功能：提供图形化用户界面
    // 注意：最后初始化GUI线程，确保所有数据源已就绪
    gui_thread_init();
    rt_kprintf("GUI线程初始化成功\n");

    return RT_EOK;
}

// 17. 更新RTC时间
// 功能：获取系统RTC时间并更新全局时间变量
// 流程：
// 1. 获取当前系统时间：使用标准C库time函数获取当前时间戳
// 2. 时间格式转换：将时间戳转换为本地时间结构
// 3. 更新全局时间：将转换后的时间信息存储到全局系统数据对象
// 4. 调试输出：打印当前时间信息用于调试
static void update_rtc_time(void)
{
    // 时间变量定义
    time_t now;         // 时间戳变量，存储自1970-01-01 00:00:00 UTC以来的秒数
    struct tm *time_info;  // 时间结构指针，用于存储分解后的时间信息
    
    // 获取当前系统时间戳
    // 使用标准C库函数time()，获取当前系统时间
    time(&now);
    
    // 将时间戳转换为本地时间结构
    // localtime()函数将time_t类型的时间戳转换为struct tm类型的本地时间
    time_info = localtime(&now);
    
    // 更新全局RTC时间变量
    // 注意：struct tm结构体的时间字段需要适当调整
    g_system_data.rtc.year = time_info->tm_year + 1900;  // 年份：tm_year是自1900年以来的年数，需要加1900
    g_system_data.rtc.month = time_info->tm_mon + 1;      // 月份：tm_mon范围是0-11，需要加1
    g_system_data.rtc.day = time_info->tm_mday;           // 日期：tm_mday范围是1-31，直接使用
    g_system_data.rtc.hour = time_info->tm_hour;          // 小时：tm_hour范围是0-23
    g_system_data.rtc.minute = time_info->tm_min;         // 分钟：tm_min范围是0-59
    g_system_data.rtc.second = time_info->tm_sec;         // 秒：tm_sec范围是0-61（考虑闰秒）
    
    /*
    // 打印RTC时间
    // 用于调试和监控系统时间状态
    rt_kprintf("当前时间：%d-%d-%d %d:%d:%d\n", 
               g_system_data.rtc.year, g_system_data.rtc.month, g_system_data.rtc.day,
               g_system_data.rtc.hour, g_system_data.rtc.minute, g_system_data.rtc.second);
    */
}



// 9. main函数 - 系统入口点
// 功能：系统初始化、线程创建和启动，以及主循环维护
// 初始化流程：
// 1. 系统组件初始化(system_init)：
//    - 初始化IPC对象(邮箱、互斥量)
//    - 初始化所有传感器模块(BH1750、HTU21D、FBM320、红外传感器)
//    - 初始化ADC设备用于空气质量和燃气浓度检测
//    - 初始化SPI Flash用于数据存储
//    - 初始化步进电机用于精确位置控制
//    - 初始化LED和按键线程用于状态指示和用户输入
//    - 初始化GUI线程用于图形化界面
// 2. 线程创建与启动：
//    - 传感器数据采集线程：优先级10，栈大小1024字节，1秒采集一次数据
//    - LCD显示线程：优先级8，栈大小1024字节，从邮箱接收数据并显示
//    - RTC时间更新线程：优先级11，栈大小512字节，1秒更新一次时间
// 3. 主循环：
//    - 保持系统运行，定期延时1秒以让出CPU资源
//    - 所有功能都由独立线程处理，主循环仅用于维持系统运行
// 错误处理：
//    - 每一步初始化失败都会输出错误信息并返回-1
//    - 确保在错误情况下系统不会进入不稳定状态
int main(void)
{
    // 初始化系统组件 - 第一步
    // 初始化顺序：IPC对象 → 传感器 → ADC → SPI Flash → 步进电机 → LED/按键 → GUI
    // 这样的顺序确保了所有依赖关系都被正确处理
    if (system_init() != RT_EOK)
    {
        rt_kprintf("系统初始化失败！\n");
        return -1; // 初始化失败，退出程序
    }

    // 启动传感器数据采集线程 - 第二步
    // 该线程负责：
    // 1. 每秒采集一次所有传感器数据
    // 2. 将数据存储到循环缓冲区
    // 3. 通过互斥量保护全局传感器数据
    // 4. 将数据发送到邮箱供显示线程使用
    if (sensor_collect_thread_init() != RT_EOK)
    {
        rt_kprintf("传感器采集线程初始化失败！\n");
        return -1; // 线程创建失败，退出程序
    }

    // 启动LCD显示线程 - 第三步
    // 该线程负责：
    // 1. 从邮箱接收传感器数据
    // 2. 通过互斥量保护LCD显示缓冲区
    // 3. 在LCD上实时显示传感器数据和时间
    // 4. 每秒更新一次显示内容
    // 注意：该线程优先级高于采集线程(8>10)，确保显示的实时性
    if (lcd_display_thread_init() != RT_EOK)
    {
        rt_kprintf("LCD显示线程初始化失败！\n");
        return -1; // 线程创建失败，退出程序
    }

    // 启动RTC时间更新线程 - 第四步
    // 该线程负责：
    // 1. 每秒更新一次系统时间
    // 2. 将系统时间转换为"YYYY-MM-DD HH:MM:SS"格式
    // 3. 更新全局时间变量供其他线程使用
    // 注意：该线程优先级低于采集线程(11<10)，时间更新优先级相对较低
    if (rtc_update_thread_init() != RT_EOK)
    {
        rt_kprintf("RTC更新线程初始化失败！\n");
        return -1; // 线程创建失败，退出程序
    }
    
    /* 不再需要单独的直接按键处理线程，按键检测逻辑已集成到main函数主循环中
    // 启动直接按键处理线程 - 第五步
    // 该线程负责：
    // 1. 直接检测按键状态，无需事件机制
    // 2. 根据按键状态打印对应传感器数据、RTC时间和ADC数据
    // 3. 优先级为9，高于采集线程(10)但低于显示线程(8)
    if (key_direct_thread_init() != RT_EOK)
    {
        rt_kprintf("直接按键处理线程初始化失败！\n");
        return -1; // 线程创建失败，退出程序
    }
    */

    // 系统启动成功提示
    // 此时所有线程已经创建并启动，系统进入正常运行状态
    rt_kprintf("系统启动成功！\n");

    // 主循环 - 第五步
    // 功能：保持系统运行，通过事件机制处理按键状态
    // 直接按键控制逻辑已注释掉，改用事件驱动方式
    /*
    unsigned char key_val = 0;
    unsigned char last_key_val = 0;
    
    while (1)
    {
        // 直接检测按键状态
        key_val = key_getState();
        
        // 检查按键是否有变化（按下事件）
        if (key_val != last_key_val && key_val != 0)
        {
            // 获取传感器数据互斥量
            if (rt_mutex_take(sensor_mutex, RT_WAITING_FOREVER) == RT_EOK)
            {
                // 复制当前传感器数据
                sensor_data_t current_data = g_system_data.sensor;
                
                // 释放传感器数据互斥量
                rt_mutex_release(sensor_mutex);
                
                // 转换浮点数为字符串的缓冲区
                char light_str[16];  // 光照强度字符串缓冲区
                char temp_str[16];   // 温度字符串缓冲区
                char humi_str[16];   // 湿度字符串缓冲区
                char press_str[16];  // 压力字符串缓冲区
                
                // 根据按键状态打印对应数据
                switch (key_val)
                {
                    case KEY1_NUM:  // 按键1：打印基本传感器数据
                        // 转换浮点数为字符串
                        float_to_str(current_data.light, light_str, sizeof(light_str));
                        float_to_str(current_data.temp, temp_str, sizeof(temp_str));
                        float_to_str(current_data.humi, humi_str, sizeof(humi_str));
                        float_to_str(current_data.press, press_str, sizeof(press_str));
                        
                        // 打印传感器数据到串口
                        rt_kprintf("传感器数据：光照=%slux，温度=%s℃，湿度=%s%%，压力=%shPa\n", 
                                   light_str, temp_str, humi_str, press_str);
                        break;
                        
                    case KEY2_NUM:  // 按键2：打印RTC时间
                        // 打印RTC时间
                        rt_kprintf("RTC时间：%d-%02d-%02d %02d:%02d:%02d\n", 
                                  g_system_data.rtc.year, g_system_data.rtc.month, g_system_data.rtc.day,
                                  g_system_data.rtc.hour, g_system_data.rtc.minute, g_system_data.rtc.second);
                        break;
                        
                    case KEY3_NUM:  // 按键3：打印ADC数据
                        // 打印ADC数据到串口
                        rt_kprintf("ADC数据：空气质量=%d，燃气=%d\n", 
                                   current_data.adc_air, current_data.adc_gas);
                        break;
                        
                    case KEY4_NUM:  // 按键4：打印完整传感器数据
                        // 转换浮点数为字符串
                        float_to_str(current_data.light, light_str, sizeof(light_str));
                        float_to_str(current_data.temp, temp_str, sizeof(temp_str));
                        float_to_str(current_data.humi, humi_str, sizeof(humi_str));
                        float_to_str(current_data.press, press_str, sizeof(press_str));
                        
                        // 打印完整传感器数据到串口
                        rt_kprintf("完整传感器数据：光照=%slux，温度=%s℃，湿度=%s%%，压力=%shPa，红外=%d，空气质量ADC=%d，燃气ADC=%d\n", 
                                   light_str, temp_str, humi_str, press_str, 
                                   current_data.infrared, current_data.adc_air, current_data.adc_gas);
                        break;
                        
                    default:
                        break;
                }
            }
        }
        
        // 更新上一次按键状态
        last_key_val = key_val;
        
        // 让出CPU资源，让其他线程有机会执行
        rt_thread_mdelay(100);
    }
    */
    
    // 保持main函数不退出
    while (1)
    {
        rt_thread_mdelay(1000);
    }

    return 0;
}

