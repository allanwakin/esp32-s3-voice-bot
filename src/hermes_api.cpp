#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"

// ==================== Hermes Agent 对话接口 ====================
// Hermes Agent 通常通过以下方式调用:
// 1. 本地 HTTP 网关 (推荐: 运行在局域网电脑上)
// 2. Nous Research API (如果有开放API)
// 
// 这里实现方案1: 通过局域网网关转发对话请求

// 对话上下文 (简单实现，仅保留最近几条)
#define MAX_HISTORY  5
String conversationHistory[MAX_HISTORY];
int historyCount = 0;

// ==================== 对话历史管理 ====================

void hermes_clear_history() {
  historyCount = 0;
  for (int i = 0; i < MAX_HISTORY; i++) {
    conversationHistory[i] = "";
  }
  Serial.println("[Hermes] 对话历史已清空");
}

void hermes_add_to_history(const String& role, const String& content) {
  // 简单的FIFO队列
  if (historyCount < MAX_HISTORY) {
    conversationHistory[historyCount++] = role + ": " + content;
  } else {
    // 移除最旧的，插入新的
    for (int i = 0; i < MAX_HISTORY - 1; i++) {
      conversationHistory[i] = conversationHistory[i + 1];
    }
    conversationHistory[MAX_HISTORY - 1] = role + ": " + content;
  }
}

String hermes_get_history() {
  String history = "";
  for (int i = 0; i < historyCount; i++) {
    history += conversationHistory[i] + "\n";
  }
  return history;
}

// ==================== 通过局域网网关调用 Hermes ====================

// 网关地址 (需要在 config.json 中配置)
// 例如: "http://192.168.1.100:8080/hermes"
String hermes_gateway_url = "";

void hermes_set_gateway(const String& url) {
  hermes_gateway_url = url;
  Serial.printf("[Hermes] 网关地址: %s\n", url.c_str());
}

// 发送消息到 Hermes Agent (通过网关)
// 返回回复文本，失败返回空字符串
String hermes_send_message(const String& message) {
  if (hermes_gateway_url.length() == 0) {
    Serial.println("[Hermes] 未配置网关地址!");
    Serial.println("[Hermes] 提示: 请在 data/config.json 中设置 hermes_gateway_url");
    return "";
  }
  
  if (!wifi_is_connected()) {
    Serial.println("[Hermes] WiFi未连接!");
    return "";
  }
  
  HTTPClient http;
  http.begin(hermes_gateway_url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(HTTP_TIMEOUT);
  
  // 构建请求体
  DynamicJsonDocument doc(2048);
  doc["message"] = message;
  doc["history"] = hermes_get_history();
  doc["user_id"] = "esp32s3_robot";
  
  String requestBody;
  serializeJson(doc, requestBody);
  
  Serial.printf("[Hermes] 发送消息: %s\n", message.c_str());
  
  int httpCode = http.POST(requestBody);
  
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("[Hermes] 请求失败: %d\n", httpCode);
    http.end();
    return "";
  }
  
  String payload = http.getString();
  http.end();
  
  // 解析响应
  DynamicJsonDocument respDoc(4096);
  DeserializationError error = deserializeJson(respDoc, payload);
  
  if (error) {
    Serial.printf("[Hermes] JSON解析失败: %s\n", error.c_str());
    return "";
  }
  
  String reply = respDoc["reply"].as<String>();
  
  if (reply.length() == 0) {
    Serial.println("[Hermes] 收到空回复");
    return "";
  }
  
  Serial.printf("[Hermes] 回复: %s\n", reply.c_str());
  
  // 添加到历史
  hermes_add_to_history("user", message);
  hermes_add_to_history("assistant", reply);
  
  return reply;
}

// ==================== 直接调用 Hermes (模拟) ====================
// 当没有网关时，提供一些本地回复作为备用

String hermes_local_fallback(const String& message) {
  // 简单的关键词回复
  String msg = message;
  msg.toLowerCase();
  
  if (msg.indexOf("你好") >= 0 || msg.indexOf("hello") >= 0) {
    return "你好！我是ESP32语音机器人，有什么可以帮你的吗？";
  }
  if (msg.indexOf("名字") >= 0 || msg.indexOf("叫什么") >= 0) {
    return "我叫小E，是你的桌面语音助手！";
  }
  if (msg.indexOf("前进") >= 0 || msg.indexOf("走") >= 0) {
    return "好的，我向前走啦！";
  }
  if (msg.indexOf("后退") >= 0) {
    return "好的，我向后退！";
  }
  if (msg.indexOf("停止") >= 0 || msg.indexOf("别动") >= 0) {
    return "好的，我停下来了！";
  }
  if (msg.indexOf("天气") >= 0) {
    return "抱歉，我还没有联网查天气的功能呢！";
  }
  if (msg.indexOf("时间") >= 0) {
    return "现在是北京时间，具体时间我还在学习中！";
  }
  
  return "你说的是: " + message + "。我还在学习更多对话能力哦！";
}

// 智能发送: 优先使用网关，失败则使用本地回复
String hermes_chat(const String& message) {
  String reply = hermes_send_message(message);
  
  if (reply.length() == 0) {
    Serial.println("[Hermes] 网关调用失败，使用本地回复");
    reply = hermes_local_fallback(message);
    Serial.printf("[Hermes] 本地回复: %s\n", reply.c_str());
  }
  
  return reply;
}

// ==================== 处理对话 + 控制指令 ====================

// 解析对话中的控制指令 (如 "前进", "后退")
// 返回 true 表示有控制指令，需要在主循环中处理
bool hermes_parse_control(const String& reply, String& command) {
  String reply_lower = reply;
  reply_lower.toLowerCase();
  
  if (reply_lower.indexOf("前进") >= 0 || reply_lower.indexOf("走") >= 0) {
    command = "forward";
    return true;
  }
  if (reply_lower.indexOf("后退") >= 0) {
    command = "backward";
    return true;
  }
  if (reply_lower.indexOf("左转") >= 0) {
    command = "left";
    return true;
  }
  if (reply_lower.indexOf("右转") >= 0) {
    command = "right";
    return true;
  }
  if (reply_lower.indexOf("停止") >= 0) {
    command = "stop";
    return true;
  }
  
  return false;
}

// ==================== 初始化 ====================

bool hermes_init() {
  Serial.println("[Hermes] 初始化对话模块...");
  
  // 从配置加载网关地址
  if (appConfig.hermes_api_url.length() > 0) {
    hermes_set_gateway(appConfig.hermes_api_url);
  } else {
    Serial.println("[Hermes] 未配置网关地址，将使用本地回复模式");
    Serial.println("[Hermes] 提示: 设置网关可实现完整的AI对话能力");
  }
  
  hermes_clear_history();
  
  Serial.println("[Hermes] 初始化完成");
  return true;
}
