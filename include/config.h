#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==================== 引脚定义 ====================

// I2S 音频接口 (ICS43434 麦克风 + MAX98357 扬声器)
#define I2S_SCK_PIN     14   // BCLK - 位时钟
#define I2S_WS_PIN      15   // LRCLK - 字选择
#define I2S_DOUT_PIN    16   // MAX98357 数据输出 (扬声器)
#define I2S_DIN_PIN     17   // ICS43434 数据输入 (麦克风)

// L298N 电机驱动引脚
#define MOTOR_LEFT_IN1  18   // 左电机方向1
#define MOTOR_LEFT_IN2  19   // 左电机方向2
#define MOTOR_LEFT_ENA  20   // 左电机PWM (使能A)

#define MOTOR_RIGHT_IN3 21   // 右电机方向3
#define MOTOR_RIGHT_IN4 22   // 右电机方向4
#define MOTOR_RIGHT_ENB 23   // 右电机PWM (使能B)

// 状态指示
#define LED_BUILTIN     2    // 板载LED
#define WAKE_LED_PIN    3    // 唤醒指示LED

// ==================== 音频配置 ====================

#define AUDIO_SAMPLE_RATE   16000   // 采样率 16kHz (适合语音)
#define AUDIO_BITS          16      // 位深度
#define AUDIO_CHANNELS      1       // 单声道
#define AUDIO_BUFFER_SIZE   1024    // I2S缓冲区大小

// 唤醒词配置
#define WAKE_WORD          "Hi ESP"  // 唤醒词
#define WAKE_WORD_THRESHOLD  0.85    // 检测阈值 (0.0-1.0)

// ==================== 网络配置 ====================

#define WIFI_CONNECT_TIMEOUT  10000  // WiFi连接超时 (ms)
#define HTTP_TIMEOUT          15000  // HTTP请求超时 (ms)

// ==================== 电机配置 ====================

#define MOTOR_PWM_FREQ      1000    // PWM频率 (Hz)
#define MOTOR_PWM_RES       8       // PWM分辨率 (位)
#define MOTOR_PWM_MAX       255     // 最大PWM值
#define MOTOR_PWM_MIN       80      // 最小PWM值 (防止堵转)

// 行走速度预设
#define SPEED_SLOW          120
#define SPEED_NORMAL        180
#define SPEED_FAST          230

// ==================== 对话状态 ====================

enum RobotState {
  STATE_IDLE,           // 空闲，等待唤醒
  STATE_WAKE_DETECTED,  // 检测到唤醒词
  STATE_LISTENING,      // 正在听用户说话
  STATE_PROCESSING,     // 处理中 (ASR -> Hermes -> TTS)
  STATE_SPEAKING,       // 正在播放回复
  STATE_MOVING,         // 正在行走
  STATE_ERROR           // 错误状态
};

// ==================== API配置 ====================

// 在 data/config.json 中配置，运行时加载
struct AppConfig {
  String wifi_ssid;
  String wifi_password;
  String asr_api_key;
  String tts_api_key;
  String hermes_api_key;
  String hermes_api_url;
};

// ==================== 全局变量声明 ====================

extern RobotState robotState;
extern AppConfig appConfig;

#endif // CONFIG_H
