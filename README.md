# ESP32-S3 语音聊天机器人

基于 ESP32-S3-N16R8 的小型桌面语音聊天机器人，支持离线唤醒词 + 在线对话。

## 硬件配置

| 模块 | 型号 | 接口 |
|------|------|------|
| 主控 | ESP32-S3-N16R8 | - |
| 麦克风 | ICS43434 | I2S |
| 音频输出 | MAX98357 | I2S |
| 电机驱动 | L298N | GPIO |
| 行走方式 | 两轮差速 | - |
| 连接 | WiFi + 蓝牙 | - |

## 引脚定义

### I2S 音频 (麦克风 + 扬声器)
| 信号 | ESP32-S3 引脚 | 备注 |
|------|--------------|------|
| I2S_SCK (BCLK) | GPIO 14 | 位时钟 |
| I2S_WS (LRCLK) | GPIO 15 | 字选择 |
| I2S_SD_OUT (DOUT) | GPIO 16 | 扬声器数据输出 |
| I2S_SD_IN (DIN) | GPIO 17 | 麦克风数据输入 |

### L298N 电机驱动
| 功能 | ESP32-S3 引脚 | 备注 |
|------|--------------|------|
| 左电机 IN1 | GPIO 18 | 方向控制 |
| 左电机 IN2 | GPIO 19 | 方向控制 |
| 左电机 ENA | GPIO 20 | PWM 速度 |
| 右电机 IN3 | GPIO 21 | 方向控制 |
| 右电机 IN4 | GPIO 22 | 方向控制 |
| 右电机 ENB | GPIO 23 | PWM 速度 |

### 其他
| 功能 | ESP32-S3 引脚 | 备注 |
|------|--------------|------|
| 板载 LED | GPIO 2 | 状态指示 |
| 唤醒指示 | GPIO 3 | LED 或蜂鸣器 |

## 功能特性

- 🎙️ **离线唤醒词检测** - 使用 Wake Word Engine（如 "Hi ESP"）
- 🌐 **在线语音识别** - 百度/讯飞 ASR
- 🤖 **Hermes Agent 对话** - 智能聊天
- 🔊 **TTS 语音合成** - 百度/讯飞 TTS
- 🚗 **两轮差速行走** - 前进/后退/转向
- 📶 **WiFi + 蓝牙** - 双模连接

## 项目结构

```
esp32_voice_robot/
├── src/
│   ├── main.cpp                 # 主程序
│   ├── audio_manager.cpp/h      # I2S 音频采集/播放
│   ├── wake_word.cpp/h          # 离线唤醒词检测
│   ├── asr_tts.cpp/h            # 在线 ASR/TTS
│   ├── hermes_api.cpp/h         # Hermes Agent 对话接口
│   ├── motor_driver.cpp/h       # L298N 电机驱动
│   └── wifi_ble.cpp/h           # WiFi/蓝牙连接
├── include/
│   └── config.h                 # 全局配置
├── lib/                         # 第三方库
├── data/                        # 配置文件 (SPIFFS/LittleFS)
│   └── config.json              # WiFi/API密钥配置
└── platformio.ini               # PlatformIO 配置
```

## 快速开始

### 1. 安装 PlatformIO
```bash
pip install platformio
```

### 2. 配置 WiFi 和 API 密钥
编辑 `data/config.json`：
```json
{
  "wifi_ssid": "你的WiFi名称",
  "wifi_password": "你的WiFi密码",
  "asr_api_key": "百度/讯飞ASR密钥",
  "tts_api_key": "百度/讯飞TTS密钥",
  "hermes_api_key": "Hermes Agent API密钥"
}
```

### 3. 上传文件系统镜像
```bash
pio run --target uploadfs
```

### 4. 编译并上传
```bash
pio run --target upload
```

## 使用说明

1. 上电后，设备自动连接 WiFi
2. 说出唤醒词（默认 "Hi ESP"）
3. 听到提示音后，开始说话
4. 机器人识别语音 → 调用 Hermes 对话 → 语音回复
5. 可语音控制行走："前进"、"后退"、"左转"、"右转"、"停止"

## 依赖库

- ESP32AudioI2S
- WiFi (内置)
- HTTPClient (内置)
- ArduinoJson
- WakeWordEngine (可选)

## 许可证

MIT License
