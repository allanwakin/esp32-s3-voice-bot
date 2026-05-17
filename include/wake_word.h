#ifndef WAKE_WORD_H
#define WAKE_WORD_H

#include <Arduino.h>

// 唤醒词检测状态
enum WakeState {
  WAKE_IDLE,
  WAKE_DETECTING,
  WAKE_DETECTED
};

// 初始化
bool wake_word_init();

// 检测函数 (在主循环中调用)
bool wake_word_check();

// 控制函数
void wake_word_enable();
void wake_word_disable();
bool wake_word_is_enabled();

// 手动触发 (调试用)
bool wake_trigger_manual();
void wake_check_serial();

// 工具函数
float wake_calculate_energy(int16_t* buffer, size_t sampleCount);
float wake_calculate_zcr(int16_t* buffer, size_t sampleCount);

#endif // WAKE_WORD_H
