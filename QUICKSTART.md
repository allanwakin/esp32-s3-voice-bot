# 快速开始指南

## 1. 硬件连接

### ESP32-S3-N16R8 引脚连接

#### ICS43434 数字麦克风 (I2S)
| ICS43434 | ESP32-S3 |
|----------|-----------|
| VDD      | 3.3V      |
| GND      | GND       |
| SCK      | GPIO 14   |
| WS       | GPIO 15   |
| SD       | GPIO 17   |

#### MAX98357 I2S 功放 + 扬声器
| MAX98357 | ESP32-S3 |
|-----------|-----------|
| VIN      | 3.3V/5V  |
| GND      | GND       |
| SCK      | GPIO 14   |
| WS       | GPIO 15   |
| DIN      | GPIO 16   |
| LRC      | 不接      |
| GAIN     | 不接 (默认9dB) |

#### L298N 电机驱动
| L298N    | ESP32-S3 | 电机         |
|----------|-----------|--------------|
| IN1      | GPIO 18  | 左电机+      |
| IN2      | GPIO 19  | 左电机-      |
| ENA      | GPIO 20  | (PWM)        |
| IN3      | GPIO 21  | 右电机+      |
| IN4      | GPIO 22  | 右电机-      |
| ENB      | GPIO 23  | (PWM)        |
| VCC      | 5V/外接电源 |            |
| GND      | GND       |              |
| 12V      | 外接电池/电源 |           |

## 2. 安装 PlatformIO

```bash
# 安装 PlatformIO CLI
pip install platformio

# 或者使用 VSCode + PlatformIO 插件 (推荐)
```

## 3. 配置项目

### 3.1 修改 `data/config.json`

```json
{
  "wifi_ssid": "你的WiFi名称",
  "wifi_password": "你的WiFi密码",
  "asr_api_key": "百度语音识别API Key",
  "tts_api_key": "百度语音合成API Key",
  "hermes_api_url": "http://你的电脑IP:8080/hermes"
}
```

### 3.2 获取百度语音 API Key

1. 访问 https://ai.baidu.com/
2. 注册并创建应用
3. 获取 API Key 和 Secret Key

## 4. 编译和上传

```bash
cd esp32_voice_robot

# 上传文件系统 (config.json 等)
pio run --target uploadfs

# 编译并上传程序
pio run --target upload

# 监视串口输出
pio device monitor
```

## 5. 运行网关 (可选，用于完整对话)

```bash
cd gateway
pip install flask requests

# 修改 gateway.py 中的 HERMES_ENDPOINT
python gateway.py
```

## 6. 使用方式

### 方式一: 语音唤醒
1. 上电，等待连接 WiFi
2. 对着麦克风说 "Hi ESP" (或触发能量检测)
3. 听到提示音后，说话
4. 机器人回复并可能执行动作

### 方式二: 串口命令 (调试)
打开串口监视器，发送:
- `wake` - 手动触发唤醒
- `forward` - 前进
- `backward` - 后退
- `left` - 左转
- `right` - 右转
- `stop` - 停止
- `test` - 电机测试

### 方式三: 蓝牙控制
1. 手机连接 "ESP32_VoiceBot" 蓝牙
2. 发送控制命令

## 7. 故障排除

### WiFi 连接失败
- 检查 `data/config.json` 中的 WiFi 名称和密码
- 确保 WiFi 是 2.4GHz (ESP32 不支持 5GHz)

### 没有声音
- 检查 ICS43434 和 MAX98357 的接线
- 用 `test` 命令测试扬声器

### 电机不转
- 检查 L298N 电源 (需要外接电源给电机)
- 检查接线是否正确
- 用万用表测量 GPIO 输出

### 语音识别失败
- 确保在安静环境下测试
- 检查百度 API Key 是否正确
- 查看串口输出的错误信息

## 8. 进阶功能

### 使用 TensorFlow Lite 唤醒词
1. 训练唤醒词模型 (参考 TensorFlow Lite Micro 文档)
2. 在 `platformio.ini` 中取消注释 `USE_TFLITE_WAKE_WORD=1`
3. 将模型文件放入 `data/` 目录

### 集成 MP3 解码器
1. 安装 `ESP32-audioI2S` 库
2. 修改 `asr_tts.cpp` 中的 `tts_synthesize()` 函数
3. 使用 `Audio` 库播放 MP3

## 9. 项目结构

```
esp32_voice_robot/
├── src/
│   ├── main.cpp              # 主程序
│   ├── audio_manager.cpp/h   # I2S 音频
│   ├── wake_word.cpp/h       # 唤醒词检测
│   ├── asr_tts.cpp/h        # 语音识别/合成
│   ├── hermes_api.cpp/h      # Hermes 对话
│   ├── motor_driver.cpp/h    # 电机驱动
│   └── wifi_ble.cpp/h        # WiFi/蓝牙
├── include/
│   └── config.h              # 全局配置
├── data/
│   └── config.json           # 配置文件
├── gateway/
│   └── gateway.py            # 中转网关
├── platformio.ini            # PlatformIO 配置
├── partitions.csv            # 分区表
└── README.md                # 项目说明
```

## 10. 联系和支持

- 问题反馈: 联系开发者
- 改进建议: 欢迎提交 PR

祝你的机器人项目顺利! 🤖
