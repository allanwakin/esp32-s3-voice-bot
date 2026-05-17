#include <Arduino.h>
#include <WiFi.h>
#include <SPIFFS.h>
#include "config.h"
#include "wifi_ble.h"
#include "audio_manager.h"
#include "wake_word.h"
#include "asr_tts.h"
#include "hermes_api.h"
#include "motor_driver.h"

// ==================== 全局变量 ====================

RobotState robotState = STATE_IDLE;
AppConfig appConfig;
unsigned long stateEnterTime = 0;
unsigned long idleBlinkTimer = 0;
bool ledState = false;

// ==================== 配置加载 ====================

bool load_config() {
  Serial.println("[配置] 加载配置文件...");
  
  if (!SPIFFS.begin(true)) {
    Serial.println("[配置] SPIFFS 挂载失败!");
    return false;
  }
  
  if (!SPIFFS.exists("/config.json")) {
    Serial.println("[配置] config.json 不存在，使用默认值");
    // 创建默认配置
    appConfig.wifi_ssid = "";
    appConfig.wifi_password = "";
    appConfig.asr_api_key = "";
    appConfig.tts_api_key = "";
    appConfig.hermes_api_key = "";
    appConfig.hermes_api_url = "";
    return false;
  }
  
  File configFile = SPIFFS.open("/config.json", "r");
  if (!configFile) {
    Serial.println("[配置] 无法打开 config.json");
    return false;
  }
  
  size_t size = configFile.size();
  std::unique_ptr<char[]> buf(new char[size]);
  configFile.readBytes(buf.get(), size);
  configFile.close();
  
  DynamicJsonDocument doc(1024);
  DeserializationError error = deserializeJson(doc, buf.get());
  
  if (error) {
    Serial.printf("[配置] JSON解析失败: %s\n", error.c_str());
    return false;
  }
  
  appConfig.wifi_ssid = doc["wifi_ssid"].as<String>();
  appConfig.wifi_password = doc["wifi_password"].as<String>();
  appConfig.asr_api_key = doc["asr_api_key"].as<String>();
  appConfig.tts_api_key = doc["tts_api_key"].as<String>();
  appConfig.hermes_api_key = doc["hermes_api_key"].as<String>();
  appConfig.hermes_api_url = doc["hermes_api_url"].as<String>();
  
  Serial.println("[配置] 加载完成!");
  Serial.printf("      WiFi SSID: %s\n", appConfig.wifi_ssid.length() > 0 ? appConfig.wifi_ssid.c_str() : "(未配置)");
  Serial.printf("      Hermes网关: %s\n", appConfig.hermes_api_url.length() > 0 ? appConfig.hermes_api_url.c_str() : "(未配置)");
  
  return true;
}

// ==================== 状态机 ====================

void change_state(RobotState newState) {
  if (robotState == newState) return;
  
  Serial.printf("[状态] %d -> %d\n", robotState, newState);
  robotState = newState;
  stateEnterTime = millis();
  
  // 进入新状态的初始化
  switch (newState) {
    case STATE_IDLE:
      wake_word_enable();
      digitalWrite(WAKE_LED_PIN, LOW);
      break;
      
    case STATE_WAKE_DETECTED:
      wake_word_disable();
      digitalWrite(WAKE_LED_PIN, HIGH);
      audio_play_wake_sound();
      break;
      
    case STATE_LISTENING:
      digitalWrite(WAKE_LED_PIN, HIGH);
      audio_play_listen_sound();
      Serial.println("[状态] 请开始说话...");
      break;
      
    case STATE_PROCESSING:
      digitalWrite(WAKE_LED_PIN, HIGH);
      Serial.println("[状态] 处理中...");
      break;
      
    case STATE_SPEAKING:
      digitalWrite(WAKE_LED_PIN, HIGH);
      break;
      
    case STATE_MOVING:
      digitalWrite(WAKE_LED_PIN, HIGH);
      break;
      
    case STATE_ERROR:
      digitalWrite(WAKE_LED_PIN, LOW);
      audio_play_error_sound();
      break;
  }
}

// ==================== 空闲状态处理 ====================

void handle_idle() {
  // 每2秒闪烁LED
  unsigned long now = millis();
  if (now - idleBlinkTimer > 2000) {
    ledState = !ledState;
    digitalWrite(LED_BUILTIN, ledState);
    idleBlinkTimer = now;
  }
  
  // 检测唤醒词
  if (wake_word_check()) {
    change_state(STATE_WAKE_DETECTED);
  }
  
  // 检查串口命令
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    if (cmd == "wake") {
      change_state(STATE_WAKE_DETECTED);
    } else if (cmd == "test") {
      motor_test();
    } else if (cmd == "forward") {
      robot_forward();
      delay(1000);
      motor_stop();
    }
  }
  
  // 检查蓝牙命令
  String btCmd = bt_receive();
  if (btCmd.length() > 0) {
    Serial.printf("[蓝牙] 收到: %s\n", btCmd.c_str());
    if (btCmd == "wake") {
      change_state(STATE_WAKE_DETECTED);
    } else {
      robot_execute_command(btCmd);
    }
  }
  
  // 更新网络状态指示
  update_network_led();
}

// ==================== 唤醒状态处理 ====================

void handle_wake_detected() {
  // 唤醒后，等待1秒后进入监听状态
  if (millis() - stateEnterTime > 1000) {
    change_state(STATE_LISTENING);
  }
}

// ==================== 监听状态处理 ====================

void handle_listening() {
  static bool recording = false;
  static int16_t* audioBuf = nullptr;
  static size_t maxSamples = 0;
  static size_t recordedSamples = 0;
  
  if (!recording) {
    // 开始录音 (最多5秒)
    maxSamples = AUDIO_SAMPLE_RATE * 5;
    audioBuf = (int16_t*)malloc(maxSamples * sizeof(int16_t));
    
    if (!audioBuf) {
      Serial.println("[监听] 内存分配失败!");
      change_state(STATE_ERROR);
      return;
    }
    
    recordedSamples = 0;
    recording = true;
    Serial.println("[监听] 录音中...");
  }
  
  // 录音循环
  if (recordedSamples < maxSamples) {
    size_t toRead = min((size_t)1024, maxSamples - recordedSamples);
    size_t read = audio_record(audioBuf + recordedSamples, toRead);
    
    if (read > 0) {
      recordedSamples += read;
    }
    
    // 检测是否停止说话 (能量低于阈值持续一段时间)
    static unsigned long silenceStart = 0;
    if (recordedSamples > AUDIO_SAMPLE_RATE * 1) {  // 至少录了1秒
      float rms = audio_calculate_rms(audioBuf + recordedSamples - 256, 256);
      if (rms < 1000) {
        if (silenceStart == 0) silenceStart = millis();
        if (millis() - silenceStart > 1000) {  // 静音1秒后结束
          Serial.println("[监听] 检测到静音，结束录音");
          recording = false;
        }
      } else {
        silenceStart = 0;
      }
    }
    
    // 超时 (5秒)
    if (millis() - stateEnterTime > 5000) {
      Serial.println("[监听] 录音超时");
      recording = false;
    }
  } else {
    recording = false;
  }
  
  // 录音完成，进入处理状态
  if (!recording && audioBuf != nullptr) {
    // 将录音数据保存到全局，切换到处理状态
    // 实际应用中应该用队列或更大的缓冲区
    // 这里简化处理，直接处理
    if (recordedSamples > AUDIO_SAMPLE_RATE * 0.5) {  // 至少0.5秒
      Serial.printf("[监听] 录音完成: %d 采样\n", recordedSamples);
      
      // 识别语音
      String text = asr_recognize(audioBuf, recordedSamples);
      free(audioBuf);
      audioBuf = nullptr;
      
      if (text.length() > 0) {
        Serial.printf("[对话] 用户说: %s\n", text.c_str());
        
        // 发送到Hermes对话
        String reply = hermes_chat(text);
        
        if (reply.length() > 0) {
          // 检查是否有控制指令
          String command;
          if (hermes_parse_control(reply, command)) {
            // 执行控制指令
            if (robot_execute_command(command)) {
              change_state(STATE_MOVING);
            } else {
              change_state(STATE_SPEAKING);
            }
          } else {
            // 仅对话回复
            change_state(STATE_SPEAKING);
          }
          
          // 播放/显示回复
          tts_speak_simple(reply);
        } else {
          Serial.println("[对话] 未收到回复");
          change_state(STATE_IDLE);
        }
      } else {
        Serial.println("[监听] 未识别到语音");
        audio_play_error_sound();
        change_state(STATE_IDLE);
      }
    } else {
      Serial.println("[监听] 录音太短");
      free(audioBuf);
      audioBuf = nullptr;
      change_state(STATE_IDLE);
    }
  }
}

// ==================== 处理状态 ====================

void handle_processing() {
  // 通常处理很快，这里仅作状态指示
  if (millis() - stateEnterTime > 5000) {
    change_state(STATE_IDLE);
  }
}

// ==================== 说话状态处理 ====================

void handle_speaking() {
  // 等待TTS播放完成 (这里简化处理，2秒后返回空闲)
  if (millis() - stateEnterTime > 2000) {
    change_state(STATE_IDLE);
  }
}

// ==================== 运动状态处理 ====================

void handle_moving() {
  // 更新电机状态 (处理定时运动)
  robot_update();
  
  // 运动完成后返回空闲
  if (!robot_is_moving() && (millis() - stateEnterTime > 3000)) {
    change_state(STATE_IDLE);
  }
}

// ==================== 错误状态处理 ====================

void handle_error() {
  if (millis() - stateEnterTime > 2000) {
    change_state(STATE_IDLE);
  }
}

// ==================== 系统状态输出 ====================

unsigned long lastStatusPrint = 0;

void print_status() {
  unsigned long now = millis();
  if (now - lastStatusPrint > 10000) {  // 每10秒打印一次
    Serial.println("========== 系统状态 ==========");
    Serial.printf("  状态: %d\n", robotState);
    Serial.printf("  WiFi: %s\n", wifi_is_connected() ? "已连接" : "未连接");
    if (wifi_is_connected()) {
      Serial.printf("  IP: %s\n", wifi_get_ip().c_str());
    }
    Serial.printf("  蓝牙: %s\n", bt_is_connected() ? "已连接" : "未连接");
    Serial.printf("  对话历史: %d 条\n", historyCount);
    Serial.println("==============================");
    lastStatusPrint = now;
  }
}

// ==================== Arduino 标准函数 ====================

void setup() {
  // 初始化串口
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n==============================");
  Serial.println("  ESP32-S3 语音聊天机器人");
  Serial.println("==============================\n");
  
  // 初始化引脚
  pinMode(WAKE_LED_PIN, OUTPUT);
  digitalWrite(WAKE_LED_PIN, LOW);
  
  // 加载配置
  if (!load_config()) {
    Serial.println("[系统] 使用默认配置");
  }
  
  // 初始化网络
  network_init();
  
  // 初始化I2S音频
  if (!i2s_init()) {
    Serial.println("[系统] 音频初始化失败!");
  }
  
  // 初始化唤醒词
  if (!wake_word_init()) {
    Serial.println("[系统] 唤醒词初始化失败!");
  }
  
  // 初始化ASR/TTS
  if (!asr_tts_init()) {
    Serial.println("[系统] ASR/TTS初始化失败!");
  }
  
  // 初始化Hermes对话
  if (!hermes_init()) {
    Serial.println("[系统] Hermes初始化失败!");
  }
  
  // 初始化电机
  motor_init();
  
  Serial.println("\n[系统] 初始化完成! 进入空闲状态，等待唤醒词...\n");
  change_state(STATE_IDLE);
}

void loop() {
  // 状态机处理
  switch (robotState) {
    case STATE_IDLE:
      handle_idle();
      break;
      
    case STATE_WAKE_DETECTED:
      handle_wake_detected();
      break;
      
    case STATE_LISTENING:
      handle_listening();
      break;
      
    case STATE_PROCESSING:
      handle_processing();
      break;
      
    case STATE_SPEAKING:
      handle_speaking();
      break;
      
    case STATE_MOVING:
      handle_moving();
      break;
      
    case STATE_ERROR:
      handle_error();
      break;
  }
  
  // 打印系统状态
  print_status();
  
  // 小延迟，防止看门狗复位
  delay(10);
}
