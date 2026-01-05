/*********************************************************************************************
* 文件: elab_infrared_a_drv.c
* 作者：xxx
* 说明：eLab_Infrared_A红外传感器驱动实现
* 修改：
* 注释：
*********************************************************************************************/
#include "elab_infrared_a_drv.h"

static rt_uint32_t detect_count = 0;  // 检测次数计数器

/*********************************************************************************************
* 名称：infrared_init()
* 功能：红外传感器和蜂鸣器初始化
* 参数：无
* 返回：初始化是否成功
* 注释：配置引脚为输入/输出模式
*********************************************************************************************/
int infrared_init(void)
{
    // 初始化红外传感器引脚（输入模式）
    rt_pin_mode(INFRARED_PIN, PIN_MODE_INPUT);
    // 初始化蜂鸣器引脚（输出模式）
    rt_pin_mode(BUZZER_PIN, PIN_MODE_OUTPUT);
    // 默认关闭蜂鸣器
    buzzer_alarm(0);
    return 0;
}

/*********************************************************************************************
* 名称：read_infrared()
* 功能：读取红外传感器值
* 参数：无
* 返回：传感器值（1表示检测到，0表示未检测到，根据实际硬件调整）
* 注释：实际返回值需根据传感器输出特性调整
*********************************************************************************************/
int read_infrared(void)
{
    // 读取引脚电平（假设高电平表示检测到目标）
    return rt_pin_read(INFRARED_PIN);
}

/*********************************************************************************************
* 名称：buzzer_alarm()
* 功能：控制蜂鸣器报警
* 参数：enable - 1:报警 0:关闭
* 返回：无
* 注释：高电平报警还是低电平报警需根据硬件电路调整
*********************************************************************************************/
void buzzer_alarm(uint8_t enable)
{
    if (enable)
    {
        rt_pin_write(BUZZER_PIN, PIN_HIGH);  // 蜂鸣器响
    }
    else
    {
        rt_pin_write(BUZZER_PIN, PIN_LOW);   // 蜂鸣器关闭
    }
}

/*********************************************************************************************
* 名称：infrared_thread_entry()
* 功能：红外传感器线程入口函数
* 参数：*parameter -> 入口参数(暂无)
* 返回：无
* 注释：实现红外传感器检测和蜂鸣器控制逻辑
*********************************************************************************************/
static void infrared_thread_entry(void *parameter)
{
    (void)parameter;
    int infrared_val;
    
    while (1)
    {
        // 读取红外传感器值
        infrared_val = read_infrared();

        // 判断是否超过阈值
        if (infrared_val >= INFRARED_THRESHOLD)
        {
            detect_count++;  // 计数加1
            rt_kprintf("Detected! Count: %d\n", detect_count);

            // 触发蜂鸣器报警
            buzzer_alarm(1);
            rt_thread_mdelay(ALARM_DURATION_MS);  // 持续报警
            buzzer_alarm(0);                      // 关闭报警
        }

        rt_thread_mdelay(100);  // 检测间隔100ms
    }
}

/*********************************************************************************************
* 名称：infrared_thread_init()
* 功能：红外传感器线程初始化
* 参数：无
* 返回：初始化是否成功
* 注释：创建红外传感器线程并启动
*********************************************************************************************/
int infrared_thread_init(void)
{
    rt_thread_t infrared_thread = RT_NULL;
    
    // 初始化红外传感器和蜂鸣器
    if (infrared_init() != 0)
    {
        rt_kprintf("Infrared sensor init failed!\n");
        return -1;
    }
    
    // 创建红外传感器线程
    infrared_thread = rt_thread_create("infrared",
                                      infrared_thread_entry,
                                      RT_NULL,
                                      INFRARED_THREAD_STACK_SIZE,
                                      INFRARED_THREAD_PRIORITY,
                                      INFRARED_THREAD_TIMESLICE);
    if (infrared_thread == RT_NULL)
    {
        rt_kprintf("Infrared thread create failed!\n");
        return -1;
    }
    
    // 启动线程
    rt_thread_startup(infrared_thread);
    rt_kprintf("Infrared thread init success!\n");
    
    return 0;
}
