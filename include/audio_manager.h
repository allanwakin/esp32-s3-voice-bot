#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <Arduino.h>
#include <driver/i2s.h>

// 外部变量
extern i2s_chan_handle_t i2s_tx_chan;
extern i2s_chan_handle_t i2s_rx_chan;
extern int16_t audioBuffer[];

// I2S 初始化
bool i2s_init();

// 播放函数
void audio_play(const int16_t* data, size_t sampleCount);
void audio_play_tone(uint16_t frequency, uint16_t duration_ms);
void audio_play_wake_sound();
void audio_play_listen_sound();
void audio_play_error_sound();
void audio_stop();

// 录音函数
size_t audio_record(int16_t* buffer, size_t maxSamples);
size_t audio_record_duration(int16_t* buffer, size_t bufferSize, uint16_t duration_ms);
bool audio_detect_sound(int16_t threshold = 5000);

// 工具函数
float audio_calculate_rms(int16_t* buffer, size_t sampleCount);

// 资源释放
void i2s_deinit();

#endif // AUDIO_MANAGER_H
