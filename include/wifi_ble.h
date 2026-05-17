#ifndef WIFI_BLE_H
#define WIFI_BLE_H

#include <Arduino.h>
#include <WiFi.h>
#include <BluetoothSerial.h>

extern BluetoothSerial SerialBT;

// WiFi 函数
void wifi_connect(const char* ssid, const char* password);
void wifi_disconnect();
bool wifi_is_connected();
String wifi_get_ip();

// 蓝牙函数
void bt_init(const char* deviceName = "ESP32_Robot");
void bt_stop();
bool bt_is_connected();
void bt_send(const String& data);
String bt_receive();

// 统一初始化
void network_init();
void update_network_led();

#endif // WIFI_BLE_H
