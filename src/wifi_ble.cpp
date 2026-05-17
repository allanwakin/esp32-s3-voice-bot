#include <WiFi.h>
#include <BluetoothSerial.h>
#include "config.h"

// 蓝牙串口
BluetoothSerial SerialBT;

// 连接状态
bool wifiConnected = false;
bool btConnected = false;

// ==================== WiFi 连接 ====================

void wifi_connect(const char* ssid, const char* password) {
  Serial.printf("[WiFi] 正在连接 %s...\n", ssid);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    
    if (millis() - startTime > WIFI_CONNECT_TIMEOUT) {
      Serial.println("\n[WiFi] 连接超时!");
      wifiConnected = false;
      return;
    }
  }
  
  Serial.println();
  Serial.printf("[WiFi] 连接成功! IP: %s\n", WiFi.localIP().toString().c_str());
  wifiConnected = true;
}

void wifi_disconnect() {
  WiFi.disconnect(true);
  wifiConnected = false;
  Serial.println("[WiFi] 已断开连接");
}

bool wifi_is_connected() {
  return WiFi.status() == WL_CONNECTED;
}

String wifi_get_ip() {
  return WiFi.localIP().toString();
}

// ==================== 蓝牙连接 ====================

void bt_init(const char* deviceName = "ESP32_Robot") {
  SerialBT.begin(deviceName);
  btConnected = true;
  Serial.printf("[蓝牙] 设备名称: %s\n", deviceName);
  Serial.println("[蓝牙] 等待连接...");
}

void bt_stop() {
  SerialBT.end();
  btConnected = false;
  Serial.println("[蓝牙] 已关闭");
}

bool bt_is_connected() {
  return SerialBT.hasClient();
}

// 蓝牙发送数据
void bt_send(const String& data) {
  if (btConnected && SerialBT.hasClient()) {
    SerialBT.println(data);
  }
}

// 蓝牙接收数据 (非阻塞)
String bt_receive() {
  String received = "";
  if (SerialBT.available()) {
    received = SerialBT.readStringUntil('\n');
    received.trim();
  }
  return received;
}

// ==================== 网络状态指示 ====================

void update_network_led() {
  static bool lastState = false;
  bool currentState = wifi_is_connected();
  
  if (currentState != lastState) {
    digitalWrite(LED_BUILTIN, currentState ? HIGH : LOW);
    lastState = currentState;
  }
}

// ==================== 初始化网络 ====================

void network_init() {
  // 初始化板载LED
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  
  // 连接WiFi
  if (appConfig.wifi_ssid.length() > 0) {
    wifi_connect(appConfig.wifi_ssid.c_str(), appConfig.wifi_password.c_str());
  } else {
    Serial.println("[网络] 未配置WiFi，跳过WiFi连接");
  }
  
  // 初始化蓝牙
  bt_init("ESP32_VoiceBot");
}
