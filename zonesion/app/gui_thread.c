/*********************************************************************************************
* 文件: gui_thread.c
* 作者：Zhouchj 2020.10.12
* 说明：GUI例程源文件
* 修改：增加按键数据在LCD上显示的功能
* 注释：
*********************************************************************************************/
#include "gui_thread.h"
#include "stm32f4xx.h"
#include "GUI.h"
#include "WM.h"
#include "apl_key.h"
#include "elab_infrared_a_drv.h"

extern GUI_CONST_STORAGE GUI_FONT GUI_Fontsong16;
extern GUI_CONST_STORAGE GUI_FONT GUI_Fontsong24;

extern rt_event_t key_event;
extern rt_mailbox_t key_mailbox;  // 按键消息邮箱

GUI_COLOR color[3][2] = {
  {0x00FFFF, 0x0000FF},                                         // 黄色 -> 红色
  {0xFFFF00, 0x00FF00},                                         // 青色 -> 绿色
  {0xFF00FF, 0xFF0000},                                         // 紫色 -> 蓝色
};

// 红外传感器控制相关变量
static rt_bool_t infrared_enabled = RT_FALSE;  // 红外传感器状态，默认为关闭
static rt_thread_t infrared_thread_handle = RT_NULL;  // 红外线程句柄

/*********************************************************************************************
* 名称：emwin_init()
* 功能：emWin初始化
* 参数：无
* 返回：无
* 修改：
* 注释：
*********************************************************************************************/
void emwin_init(void)
{
  __HAL_RCC_CRC_CLK_ENABLE();                                   // 开启CRC时钟
  GUI_Init();                                                   // emWin初始化
  WM_SetCreateFlags(WM_CF_MEMDEV);                              // 窗口启用内存设备
  GUI_UC_SetEncodeUTF8();                                       // 使用UTF-8编码
}

/*********************************************************************************************
* 名称：gui_thread_entry()
* 功能：GUI线程入口函数
* 参数：*parameter -> 入口参数(暂无)
* 返回：无
* 修改：增加按键事件接收和LCD显示功能
* 注释：
*********************************************************************************************/
void gui_thread_entry(void *parameter)
{
  (void)parameter;
  rt_uint32_t recved_event = 0;
  rt_err_t result;
  
  emwin_init();                                           			// 进行emwin的初始化工作
  GUI_SetBkColor(GUI_WHITE);                                    // 设置背景颜色
  GUI_Clear();                                                  // 清除当前窗口，刷新为背景颜色
  
  // 显示标题
  GUI_SetColor(GUI_BLACK);                                      // 设置当前前景色
  GUI_GotoXY(10, 10);                                           // 跳转到指定位置
  GUI_SetFont(&GUI_Font32B_ASCII);                              // 设置当前字体
  GUI_DispString("按键显示测试");                               // 显示标题
  
  // 显示初始提示信息
  GUI_SetColor(GUI_DARKGRAY);                                   // 设置当前前景色
  GUI_GotoXY(10, 60);                                           // 跳转到指定位置
  GUI_SetFont(&GUI_Fontsong24);                                 // 设置当前字体
  GUI_DispString("请按下按键：");                              // 显示提示信息
  
  // 显示按键信息区域
  GUI_SetColor(GUI_BLACK);                                      // 设置当前前景色
  GUI_GotoXY(10, 120);                                          // 跳转到指定位置
  GUI_SetFont(&GUI_Fontsong24);                                 // 设置当前字体
  GUI_DispString("当前按键：无");                               // 显示初始按键信息
  
  // 显示串口消息标题
  GUI_SetColor(GUI_BLACK);                                      // 设置当前前景色
  GUI_GotoXY(10, 180);                                          // 跳转到指定位置
  GUI_SetFont(&GUI_Fontsong24);                                 // 设置当前字体
  GUI_DispString("串口消息：");                                  // 显示串口消息标题
  
  // 显示串口消息区域
  GUI_SetColor(GUI_LIGHTGRAY);                                  // 设置当前前景色
  GUI_GotoXY(10, 220);                                          // 跳转到指定位置
  GUI_SetFont(&GUI_Fontsong24);                                 // 设置当前字体
  GUI_DispString("无消息");                                     // 显示初始串口消息
  
  while(1){
    rt_err_t mb_result;
    rt_ubase_t key_value = 0;
    char message[32];
    
    // 等待按键事件，超时时间为50ms
    result = rt_event_recv(key_event, 
                          KEY1_NUM | KEY2_NUM | KEY3_NUM | KEY4_NUM, 
                          RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, 
                          50, 
                          &recved_event);
    
    if (result == RT_EOK) {                                     // 成功接收到按键事件
      GUI_SetColor(GUI_WHITE);                                  // 设置背景色
      GUI_FillRect(10, 120, 400, 150);                          // 清除按键信息区域
      
      GUI_SetColor(GUI_BLACK);                                  // 设置当前前景色
      GUI_GotoXY(10, 120);                                      // 跳转到指定位置
      GUI_SetFont(&GUI_Fontsong24);                             // 设置当前字体
      
      // 根据接收到的按键事件显示不同的按键信息
      switch(recved_event) {
        case KEY1_NUM:
          GUI_DispString("当前按键：按键1");                    // 显示按键1信息
          break;
        case KEY2_NUM:
          GUI_DispString("当前按键：按键2");                    // 显示按键2信息
          break;
        case KEY3_NUM:
          GUI_DispString("当前按键：按键3");                    // 显示按键3信息
          break;
        case KEY4_NUM:
          // 切换红外传感器状态
          infrared_enabled = !infrared_enabled;
          if (infrared_enabled) {
            GUI_DispString("当前按键：红外开启");                    // 显示红外开启信息
            // 如果红外线程未运行，则启动它
            if (infrared_thread_handle == RT_NULL) {
              infrared_thread_handle = rt_thread_find("infrared");
            }
            if (infrared_thread_handle != RT_NULL) {
              rt_thread_resume(infrared_thread_handle);
              rt_kprintf("Infrared sensor enabled!");
            }
          } else {
            GUI_DispString("当前按键：红外关闭");                    // 显示红外关闭信息
            // 暂停红外线程
            if (infrared_thread_handle != RT_NULL) {
              rt_thread_suspend(infrared_thread_handle);
              rt_kprintf("Infrared sensor disabled!");
            }
          }
          break;
        default:
          GUI_DispString("当前按键：无");                      // 显示无按键信息
          break;
      }
    }
    
    // 尝试接收按键消息（非阻塞）
    mb_result = rt_mb_recv(key_mailbox, &key_value, 0);
    if (mb_result == RT_EOK) {
      // 清除串口消息区域
      GUI_SetColor(GUI_WHITE);                                  // 设置背景色
      GUI_FillRect(10, 220, 400, 250);                          // 清除串口消息区域
      
      // 格式化串口消息
      rt_sprintf(message, "按键弹起，发送事件：0x%02X", key_value);
      
      // 显示新的串口消息
      GUI_SetColor(GUI_LIGHTGRAY);                              // 设置当前前景色
      GUI_GotoXY(10, 220);                                      // 跳转到指定位置
      GUI_SetFont(&GUI_Fontsong24);                             // 设置当前字体
      GUI_DispString(message);                                  // 显示串口消息
    }
    
    GUI_Delay(10);                                       				// GUI刷新并延时
  }
}

/*********************************************************************************************
* 名称：gui_thread_init()
* 功能：GUI线程初始化
* 参数：无
* 返回：初始化是否成功
* 修改：
* 注释：
*********************************************************************************************/
int gui_thread_init(void)
{
  rt_thread_t gui_thread = RT_NULL;
  
  // 初始化红外传感器线程
  if (infrared_thread_init() != 0) {
    rt_kprintf("Failed to init infrared thread!");
    return -1;
  }
  
  // 默认情况下关闭红外传感器
  infrared_thread_handle = rt_thread_find("infrared");
  if (infrared_thread_handle != RT_NULL) {
    rt_thread_suspend(infrared_thread_handle);
    rt_kprintf("Infrared sensor disabled by default!");
  }
  
  gui_thread = rt_thread_create("gui",                          // 线程名称
                                gui_thread_entry,               // 线程入口函数
                                RT_NULL,                        // 线程入口函数传入参数
                                2048,                           // 线程堆栈大小
                                5,                             // 线程优先级
                                20);                            // 时间片
  if(gui_thread == RT_NULL)
    return -1;
  return rt_thread_startup(gui_thread);                         // 启动线程
}

