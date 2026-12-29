#ifndef __RF24G_KEY_HANDLER_H__
#define __RF24G_KEY_HANDLER_H__

#include "rf24g_key_driver.h"

#if (RF24GKEY_ENABLE)

// 2.4G 按键打印开关：1 = 按下时打印按键与事件，0 = 屏蔽打印
#define RF24G_KEY_PRINT_ENABLE 0

// 给【指向 2.4G 按键按下事件处理函数的指针类型】起别名
// 处理函数统一命名为 rf24g_28keys_event_r<行>c<列>_press_handle
typedef void (*rf24_key_handle_func_t)(void);

// 按键事件 -> 处理函数查表：只登记 *_PRESS，由 rf24_key_handle() 调用
extern const rf24_key_handle_func_t rf24_28keys_handle_func_buff[RF24G_28_KEY_EVENT_MAX];

#endif // RF24GKEY_ENABLE

#endif // end of file
