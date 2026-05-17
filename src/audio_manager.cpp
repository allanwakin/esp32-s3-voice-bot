#include <driver/i2s.h>
#include <Arduino.h>
#include "config.h"

// I2S 句柄
i2s_chan_handle_t i2s_tx_chan = NULL;  // 发送 (扬声器)
i2s_chan_handle_t i2s_rx_chan = NULL;  // 接收 (麦克风)

// 音频缓冲区
int16_t audioBuffer[AUDIO_BUFFER_SIZE];
uint8_t i2sReadBuffer[AUDIO_BUFFER_SIZE * 2];  // 16bit = 2 bytes

// ==================== I2S 初始化 ====================

bool i2s_init() {
  Serial.println("[音频] 初始化 I2S...");
  
  // -------- 配置 I2S 发送 (MAX98357 扬声器) --------
  i2s_chan_config_t tx_chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  tx_chan_cfg.auto_clear = true;  // 自动清除 DMA 缓冲区
  
  esp_err_t err = i2s_new_channel(&tx_chan_cfg, &i2s_tx_chan, NULL);
  if (err != ESP_OK) {
    Serial.printf("[音频] 发送通道创建失败: %d\n", err);
    return false;
  }
  
  i2s_std_config_t tx_std_cfg = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE),
    .slot_cfg = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
    .gpio_cfg = {
      .mclk = I2S_GPIO_UNUSED,
      .bclk = (gpio_num_t)I2S_SCK_PIN,
      .ws   = (gpio_num_t)I2S_WS_PIN,
      .dout = (gpio_num_t)I2S_DOUT_PIN,
      .din  = I2S_GPIO_UNUSED,
    },
  };
  
  err = i2s_channel_init_std_mode(i2s_tx_chan, &tx_std_cfg);
  if (err != ESP_OK) {
    Serial.printf("[音频] 发送通道初始化失败: %d\n", err);
    return false;
  }
  
  // -------- 配置 I2S 接收 (ICS43434 麦克风) --------
  i2s_chan_config_t rx_chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
  
  err = i2s_new_channel(&rx_chan_cfg, NULL, &i2s_rx_chan);
  if (err != ESP_OK) {
    Serial.printf("[音频] 接收通道创建失败: %d\n", err);
    return false;
  }
  
  i2s_std_config_t rx_std_cfg = {
    .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE),
    .slot_cfg = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
    .gpio_cfg = {
      .mclk = I2S_GPIO_UNUSED,
      .bclk = (gpio_num_t)I2S_SCK_PIN,
      .ws   = (gpio_num_t)I2S_WS_PIN,
      .dout = I2S_GPIO_UNUSED,
      .din  = (gpio_num_t)I2S_DIN_PIN,
    },
  };
  
  err = i2s_channel_init_std_mode(i2s_rx_chan, &rx_std_cfg);
  if (err != ESP_OK) {
    Serial.printf("[音频] 接收通道初始化失败: %d\n", err);
    return false;
  }
  
  // 启动 I2S 通道
  i2s_channel_enable(i2s_tx_chan);
  i2s_channel_enable(i2s_rx_chan);
  
  Serial.println("[音频] I2S 初始化完成!");
  Serial.printf("      采样率: %d Hz\n", AUDIO_SAMPLE_RATE);
  Serial.printf("      位深度: %d bit\n", AUDIO_BITS);
  Serial.printf("      声道: 单声道\n");
  
  return true;
}

// ==================== 音频播放 (扬声器) ====================

// 播放音频数据 (PCM 16bit)
void audio_play(const int16_t* data, size_t sampleCount) {
  size_t bytesWritten = 0;
  i2s_channel_write(i2s_tx_chan, data, sampleCount * sizeof(int16_t), &bytesWritten, portMAX_DELAY);
}

// 播放提示音 (简单的蜂鸣声)
void audio_play_tone(uint16_t frequency, uint16_t duration_ms) {
  const int samplesPerCycle = AUDIO_SAMPLE_RATE / frequency;
  const int totalSamples = (AUDIO_SAMPLE_RATE * duration_ms) / 1000;
  
  for (int i = 0; i < totalSamples; i++) {
    int16_t sample = 5000 * sin(2 * PI * i / samplesPerCycle);
    audio_play(&sample, 1);
  }
}

// 播放唤醒提示音 (短促双音)
void audio_play_wake_sound() {
  audio_play_tone(1000, 100);
  delay(50);
  audio_play_tone(1500, 150);
}

// 播放聆听提示音
void audio_play_listen_sound() {
  audio_play_tone(800, 200);
}

// 播放错误提示音
void audio_play_error_sound() {
  for (int i = 0; i < 3; i++) {
    audio_play_tone(400, 100);
    delay(100);
  }
}

// 停止播放
void audio_stop() {
  i2s_channel_disable(i2s_tx_chan);
  delay(10);
  i2s_channel_enable(i2s_tx_chan);
}

// ==================== 音频采集 (麦克风) ====================

// 读取麦克风音频数据 (返回采样数)
size_t audio_record(int16_t* buffer, size_t maxSamples) {
  size_t bytesRead = 0;
  esp_err_t err = i2s_channel_read(i2s_rx_chan, i2sReadBuffer, maxSamples * sizeof(int16_t), &bytesRead, pdMS_TO_TICKS(100));
  
  if (err != ESP_OK || bytesRead == 0) {
    return 0;
  }
  
  // 转换为 int16 数组
  size_t sampleCount = bytesRead / sizeof(int16_t);
  memcpy(buffer, i2sReadBuffer, bytesRead);
  
  return sampleCount;
}

// 录音指定时长 (返回实际采样数)
size_t audio_record_duration(int16_t* buffer, size_t bufferSize, uint16_t duration_ms) {
  size_t totalSamples = 0;
  size_t samplesPerMs = AUDIO_SAMPLE_RATE / 1000;
  size_t targetSamples = duration_ms * samplesPerMs;
  
  while (totalSamples < targetSamples && totalSamples < bufferSize) {
    size_t toRead = min((size_t)1024, bufferSize - totalSamples);
    size_t read = audio_record(buffer + totalSamples, toRead);
    if (read == 0) break;
    totalSamples += read;
  }
  
  return totalSamples;
}

// 检测是否有声音 (简单音量检测)
bool audio_detect_sound(int16_t threshold = 5000) {
  int16_t tempBuffer[256];
  size_t samples = audio_record(tempBuffer, 256);
  
  if (samples == 0) return false;
  
  // 计算最大振幅
  int16_t maxAmp = 0;
  for (size_t i = 0; i < samples; i++) {
    int16_t absVal = abs(tempBuffer[i]);
    if (absVal > maxAmp) maxAmp = absVal;
  }
  
  return maxAmp > threshold;
}

// ==================== 音频工具函数 ====================

// 计算音频RMS (均方根) - 用于音量检测
float audio_calculate_rms(int16_t* buffer, size_t sampleCount) {
  if (sampleCount == 0) return 0;
  
  float sum = 0;
  for (size_t i = 0; i < sampleCount; i++) {
    sum += (float)(buffer[i] * buffer[i]);
  }
  
  return sqrt(sum / sampleCount);
}

// 将音频数据编码为base64 (用于上传到ASR)
// 注意: 需要引入 base64 库，这里提供接口
// String audio_encode_base64(int16_t* buffer, size_t sampleCount);

// ==================== 资源释放 ====================

void i2s_deinit() {
  if (i2s_tx_chan) {
    i2s_channel_disable(i2s_tx_chan);
    i2s_del_channel(i2s_tx_chan);
    i2s_tx_chan = NULL;
  }
  if (i2s_rx_chan) {
    i2s_channel_disable(i2s_rx_chan);
    i2s_del_channel(i2s_rx_chan);
    i2s_rx_chan = NULL;
  }
  Serial.println("[音频] I2S 已释放");
}
