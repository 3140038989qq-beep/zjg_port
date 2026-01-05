#ifndef __APL_KEY_H_
#define __APL_KEY_H_
#include <rtthread.h>
#include "drv_key.h"

#define KEY_MESSAGE_SIZE 32  // 按键消息缓冲区大小

extern rt_event_t key_event;
extern rt_mailbox_t key_mailbox;  // 用于发送按键消息的邮箱

int key_thread_init(void);

#endif // __APL_KEY_H_
