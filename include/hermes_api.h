#ifndef HERMES_API_H
#define HERMES_API_H

#include <Arduino.h>

// 对话历史管理
void hermes_clear_history();
void hermes_add_to_history(const String& role, const String& content);
String hermes_get_history();

// 设置网关
void hermes_set_gateway(const String& url);

// 发送消息
String hermes_send_message(const String& message);
String hermes_local_fallback(const String& message);
String hermes_chat(const String& message);

// 解析控制指令
bool hermes_parse_control(const String& reply, String& command);

// 初始化
bool hermes_init();

#endif // HERMES_API_H
