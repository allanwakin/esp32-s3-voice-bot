#ifndef ASR_TTS_H
#define ASR_TTS_H

#include <Arduino.h>
#include <WiFi.h>

// 初始化
bool asr_tts_init();

// ASR 函数
String asr_recognize(int16_t* audioData, size_t sampleCount);
String asr_listen_and_recognize(uint16_t listenSeconds = 5);

// TTS 函数
int16_t* tts_synthesize(const String& text, size_t* outSize);
void tts_speak_simple(const String& text);

// 工具函数
String urlencode(const String& str);

#endif // ASR_TTS_H
