/*********************************************************************************************
* 文件：apl_key.c
* 作者：Zhouchj 2020.09.26
* 描述：KEY线程源文件
* 修改：添加邮箱功能，用于发送按键消息到GUI线程
* 注释：
*********************************************************************************************/
#include "apl_key.h"

rt_event_t key_event = RT_NULL;
rt_mailbox_t key_mailbox = RT_NULL;  // 按键消息邮箱
rt_thread_t key_thread = RT_NULL;

static char message_pool[KEY_MESSAGE_SIZE];  // 消息池

/*********************************************************************************************
* 名称：key_thread_entry()
* 功能：KEY线程入口函数
* 参数：*parameter -> 入口参数
* 返回：无
* 修改：
* 注释：
*********************************************************************************************/
static void key_thread_entry(void *parameter)
{
  (void)parameter;
  unsigned char keyVal = 0;
  unsigned char lastKeyVal = 0;
  key_pin_init();
  while(1)
  {
    keyVal = key_getState();  // 获取当前按键状态
    
    if (keyVal != 0 && lastKeyVal == 0)  // 按键刚刚按下
    {
      // 可以在这里添加按键按下事件处理
      // 但通常我们只在按键弹起时处理事件，以避免重复触发
    } else if (keyVal == 0 && lastKeyVal != 0)  // 按键刚刚弹起
    {
      rt_sprintf(message_pool, "按键弹起，发送事件：0x%02X", lastKeyVal);  // 格式化消息
      rt_kprintf("%s\n", message_pool);  // 串口打印
      rt_event_send(key_event, lastKeyVal);  // 发送按键事件
      rt_mb_send(key_mailbox, lastKeyVal);  // 发送按键值到邮箱
    }
    
    lastKeyVal = keyVal;  // 更新上一次按键状态
    
    rt_thread_mdelay(20);  // 缩短延时，提高检测灵敏度
  }
}

/*********************************************************************************************
* 名称：key_thread_init()
* 功能：KEY线程入口函数
* 参数：无
* 返回：   -1 -> key线程创建失败
*           0 -> key线程创建并启动成功
*       other -> key线程创建成功,启动失败
* 修改：
* 注释：
*********************************************************************************************/
int key_thread_init(void)
{
  // 创建按键事件
  key_event = rt_event_create("key",                            // 事件名称
                              RT_IPC_FLAG_FIFO);                // 先进先出模式
  if(key_event == RT_NULL)
    return -1;
  
  // 创建按键消息邮箱
  key_mailbox = rt_mb_create("key_mb",                        // 邮箱名称
                             16,                               // 邮箱容量
                             RT_IPC_FLAG_FIFO);                // 先进先出模式
  if(key_mailbox == RT_NULL)
  {
    rt_event_delete(key_event);
    return -1;
  }
  
  key_thread = rt_thread_create("key",                          // 线程名称
                                key_thread_entry,               // 线程入口函数
                                RT_NULL,                        // 入口函数入口参数
                                512,                            // 线程堆栈大小
                                8,                              // 线程优先级
                                20);                            // 时间片
  if(key_thread == RT_NULL)
  {
    rt_event_delete(key_event);
    rt_mb_delete(key_mailbox);
    return -1;
  }
  return rt_thread_startup(key_thread);                         // 启动线程
}
