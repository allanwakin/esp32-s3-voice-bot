#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "audio_manager.h"

// ==================== 简单唤醒词检测 (基于能量+过零率) ====================
// 这是一个轻量级实现，适合快速原型
// 生产环境建议使用 TensorFlow Lite Micro + 训练好的唤醒词模型

// 检测缓冲区
#define WAKE_DETECT_BUFFER_SIZE  1024
int16_t wakeBuffer[WAKE_DETECT_BUFFER_SIZE];
bool wakeWordEnabled = true;

// 能量阈值 (可调整)
#define WAKE_ENERGY_THRESHOLD   8000
#define WAKE_ZCR_THRESHOLD      150   // 过零率阈值

// ==================== 能量检测 ====================

// 计算音频能量 (RMS)
float wake_calculate_energy(int16_t* buffer, size_t sampleCount) {
  if (sampleCount == 0) return 0;
  
  float sum = 0;
  for (size_t i = 0; i < sampleCount; i++) {
    sum += (float)buffer[i] * buffer[i];
  }
  return sqrt(sum / sampleCount);
}

// 计算过零率 (Zero Crossing Rate) - 用于检测清音/浊音
float wake_calculate_zcr(int16_t* buffer, size_t sampleCount) {
  if (sampleCount <= 1) return 0;
  
  int crossings = 0;
  for (size_t i = 1; i < sampleCount; i++) {
    if ((buffer[i-1] >= 0 && buffer[i] < 0) || 
        (buffer[i-1] < 0 && buffer[i] >= 0)) {
      crossings++;
    }
  }
  
  return (float)crossings / sampleCount * 1000;  // 归一化
}

// ==================== 简单唤醒检测 ====================

// 基于能量和过零率的简单唤醒检测
// 检测到连续的声音能量超过阈值，认为是唤醒
bool wake_word_detect_simple() {
  if (!wakeWordEnabled) return false;
  
  size_t samples = audio_record(wakeBuffer, 512);
  if (samples == 0) return false;
  
  float energy = wake_calculate_energy(wakeBuffer, samples);
  float zcr = wake_calculate_zcr(wakeBuffer, samples);
  
  // 调试输出 (可选)
  // Serial.printf("[唤醒] 能量: %.1f, ZCR: %.1f\n", energy, zcr);
  
  // 能量超过阈值且过零率在合理范围内 → 可能是人声
  if (energy > WAKE_ENERGY_THRESHOLD && zcr > 50 && zcr < WAKE_ZCR_THRESHOLD) {
    // 再次确认: 连续检测到几次
    int confirmCount = 0;
    for (int i = 0; i < 3; i++) {
      delay(50);
      samples = audio_record(wakeBuffer, 512);
      if (samples > 0) {
        energy = wake_calculate_energy(wakeBuffer, samples);
        if (energy > WAKE_ENERGY_THRESHOLD * 0.8) {
          confirmCount++;
        }
      }
    }
    
    return confirmCount >= 2;  // 至少2次确认
  }
  
  return false;
}

// ==================== TensorFlow Lite Micro 唤醒词检测 ====================
// 预留接口，用于集成真正的唤醒词模型 (如 "Hi ESP")

#ifdef USE_TFLITE_WAKE_WORD

#include <TensorFlowLite.h>
#include <tensorflow/lite/micro/all_ops_resolver.h>
#include <tensorflow/lite/micro/micro_error_reporter.h>
#include <tensorflow/lite/micro/micro_interpreter.h>

// TFLite 模型 (需要预先训练并转换为 C 数组)
// extern const unsigned char wake_word_model[];
// extern const int wake_word_model_len;

tflite::MicroErrorReporter micro_error_reporter;
tflite::AllOpsResolver resolver;
tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* input_tensor = nullptr;

bool wake_init_tflite() {
  // 初始化 TFLite Micro 解释器
  // 这里需要加载预训练的唤醒词模型
  // 参考: https://www.tensorflow.org/lite/microcontrollers
  
  Serial.println("[唤醒] TFLite Micro 初始化...");
  // TODO: 实现 TFLite 模型加载
  return false;
}

bool wake_word_detect_tflite() {
  // TODO: 使用 TFLite 模型进行唤醒词检测
  return false;
}

#endif  // USE_TFLITE_WAKE_WORD

// ==================== 唤醒词状态机 ====================

enum WakeState {
  WAKE_IDLE,
  WAKE_DETECTING,
  WAKE_DETECTED
};

WakeState wakeState = WAKE_IDLE;
unsigned long lastWakeCheck = 0;
const unsigned long WAKE_CHECK_INTERVAL = 100;  // 每100ms检查一次

// 主循环调用的唤醒检测函数
bool wake_word_check() {
  if (!wakeWordEnabled) return false;
  
  unsigned long now = millis();
  if (now - lastWakeCheck < WAKE_CHECK_INTERVAL) {
    return false;
  }
  lastWakeCheck = now;
  
  // 使用简单检测 (或 TFLite 检测)
  bool detected = wake_word_detect_simple();
  
  #ifdef USE_TFLITE_WAKE_WORD
  if (!detected) {
    detected = wake_word_detect_tflite();
  }
  #endif
  
  if (detected) {
    Serial.println("[唤醒] ✓ 唤醒词检测到!");
    return true;
  }
  
  return false;
}

// ==================== 唤醒词控制 ====================

void wake_word_enable() {
  wakeWordEnabled = true;
  Serial.println("[唤醒] 唤醒词检测已启用");
}

void wake_word_disable() {
  wakeWordEnabled = false;
  Serial.println("[唤醒] 唤醒词检测已禁用");
}

bool wake_word_is_enabled() {
  return wakeWordEnabled;
}

// ==================== 初始化 ====================

bool wake_word_init() {
  Serial.println("[唤醒] 初始化唤醒词检测...");
  Serial.printf("      能量阈值: %d\n", WAKE_ENERGY_THRESHOLD);
  Serial.printf("      过零率阈值: %d\n", WAKE_ZCR_THRESHOLD);
  
  // 预热: 丢弃前几帧音频
  for (int i = 0; i < 5; i++) {
    audio_record(wakeBuffer, 512);
    delay(10);
  }
  
  Serial.println("[唤醒] 初始化完成，等待唤醒词...");
  return true;
}

// ==================== 实用函数 ====================

// 作为按钮/串口命令的替代唤醒方式
bool wake_trigger_manual() {
  Serial.println("[唤醒] 手动触发唤醒");
  return true;
}

// 监听串口唤醒命令 (调试用)
void wake_check_serial() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "wake") {
      // 手动触发唤醒
      robotState = STATE_WAKE_DETECTED;
    }
  }
}
