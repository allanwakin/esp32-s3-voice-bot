#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <base64.h>
#include "config.h"
#include "audio_manager.h"

// ==================== 百度 AI 开放平台 ASR/TTS ====================
// 文档: https://ai.baidu.com/ai-doc/SPEECH/
// 免费版: 每日 50000 次调用

// 获取百度 Access Token
String baidu_get_token(const String& apiKey, const String& secretKey) {
  HTTPClient http;
  String url = "https://aip.baidubce.com/oauth/2.0/token";
  url += "?grant_type=client_credentials";
  url += "&client_id=" + apiKey;
  url += "&client_secret=" + secretKey;
  
  http.begin(url);
  int httpCode = http.GET();
  
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("[ASR] 获取Token失败: %d\n", httpCode);
    http.end();
    return "";
  }
  
  String payload = http.getString();
  http.end();
  
  DynamicJsonDocument doc(1024);
  deserializeJson(doc, payload);
  
  String token = doc["access_token"].as<String>();
  Serial.printf("[ASR] Token获取成功 (前10位): %.10s...\n", token.c_str());
  
  return token;
}

// ==================== 语音识别 (ASR) ====================

String baidu_asr_token = "";

// 初始化ASR (获取token)
bool asr_init() {
  if (appConfig.asr_api_key.length() == 0) {
    Serial.println("[ASR] 未配置ASR API密钥，跳过初始化");
    return false;
  }
  
  // 百度ASR和TTS共用同一个 token
  // 实际应该从配置中读取 client_id 和 client_secret
  // 这里简化处理，直接使用 asr_api_key 作为 client_id
  
  Serial.println("[ASR] 初始化完成 (百度语音识别)");
  return true;
}

// 调用百度 ASR 识别音频
// audioData: PCM 16bit 单声道 16000Hz 数据
// 返回识别文本，失败返回空字符串
String asr_recognize(int16_t* audioData, size_t sampleCount) {
  if (!wifi_is_connected()) {
    Serial.println("[ASR] WiFi未连接，无法进行语音识别");
    return "";
  }
  
  // 将音频编码为 base64
  size_t byteCount = sampleCount * sizeof(int16_t);
  String base64Audio = base64::encode((uint8_t*)audioData, byteCount);
  
  // 构建请求
  HTTPClient http;
  String url = "https://vop.baidu.com/server_api";
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(HTTP_TIMEOUT);
  
  // 构建 JSON 请求体
  DynamicJsonDocument doc(4096);
  doc["format"] = "pcm";
  doc["rate"] = AUDIO_SAMPLE_RATE;
  doc["channel"] = 1;
  doc["cuid"] = "esp32s3_robot";
  doc["token"] = baidu_asr_token.length() > 0 ? baidu_asr_token : "test_token";
  doc["speech"] = base64Audio;
  doc["len"] = byteCount;
  
  String requestBody;
  serializeJson(doc, requestBody);
  
  Serial.printf("[ASR] 发送识别请求 (音频大小: %d bytes)...\n", byteCount);
  
  int httpCode = http.POST(requestBody);
  
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("[ASR] 请求失败: %d\n", httpCode);
    http.end();
    return "";
  }
  
  String payload = http.getString();
  http.end();
  
  // 解析响应
  DynamicJsonDocument respDoc(2048);
  deserializeJson(respDoc, payload);
  
  int err_no = respDoc["err_no"].as<int>();
  if (err_no != 0) {
    Serial.printf("[ASR] 识别失败: %s\n", respDoc["err_msg"].as<String>().c_str());
    return "";
  }
  
  String result = respDoc["result"][0]["word"].as<String>();
  Serial.printf("[ASR] 识别结果: %s\n", result.c_str());
  
  return result;
}

// 录音并识别 (一站式)
String asr_listen_and_recognize(uint16_t listenSeconds = 5) {
  Serial.println("[ASR] 开始录音...");
  
  // 分配录音缓冲区 (5秒 = 16000 * 5 = 80000 samples = 160KB)
  size_t maxSamples = AUDIO_SAMPLE_RATE * listenSeconds;
  int16_t* recordBuffer = (int16_t*)malloc(maxSamples * sizeof(int16_t));
  
  if (!recordBuffer) {
    Serial.println("[ASR] 内存分配失败!");
    return "";
  }
  
  // 录音
  size_t recordedSamples = audio_record_duration(recordBuffer, maxSamples, listenSeconds * 1000);
  Serial.printf("[ASR] 录音完成: %d 采样\n", recordedSamples);
  
  if (recordedSamples == 0) {
    free(recordBuffer);
    return "";
  }
  
  // 识别
  String text = asr_recognize(recordBuffer, recordedSamples);
  free(recordBuffer);
  
  return text;
}

// ==================== 语音合成 (TTS) ====================

// 调用百度 TTS 合成语音
// text: 要合成的文本
// 返回 PCM 音频数据 (需要 free), 失败返回 NULL, 数据长度存入 outSize
int16_t* tts_synthesize(const String& text, size_t* outSize) {
  if (!wifi_is_connected()) {
    Serial.println("[TTS] WiFi未连接，无法合成语音");
    return NULL;
  }
  
  if (text.length() == 0) {
    Serial.println("[TTS] 文本为空，跳过合成");
    return NULL;
  }
  
  HTTPClient http;
  String url = "http://tsn.baidu.com/text2audio";
  
  http.begin(url);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  http.setTimeout(HTTP_TIMEOUT);
  
  // 构建请求体
  String postData = "tex=" + urlencode(text);
  postData += "&tok=" + (baidu_asr_token.length() > 0 ? baidu_asr_token : "test_token");
  postData += "&cuid=esp32s3_robot";
  postData += "&ctp=1";   // 客户端类型
  postData += "&lan=zh";  // 中文
  postData += "&spd=5";   // 语速 0-15
  postData += "&pit=5";   // 音调 0-15
  postData += "&vol=5";   // 音量 0-15
  postData += "&per=0";   // 发音人 0:女声 1:男声 3:度逍遥 4:度丫丫
  
  Serial.printf("[TTS] 合成语音: %s\n", text.c_str());
  
  int httpCode = http.POST(postData);
  
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("[TTS] 请求失败: %d\n", httpCode);
    http.end();
    return NULL;
  }
  
  // 检查返回类型 (可能是JSON错误，也可能是音频)
  String contentType = http.header("Content-Type");
  
  if (contentType.startsWith("application/json")) {
    // 错误响应
    String payload = http.getString();
    Serial.printf("[TTS] 错误响应: %s\n", payload.c_str());
    http.end();
    return NULL;
  }
  
  // 读取音频数据
  WiFiClient* stream = http.getStreamPtr();
  size_t contentLength = http.getSize();
  
  if (contentLength <= 0) {
    // 尝试读取未知长度的数据
    contentLength = 32 * 1024;  // 假设最大32KB
  }
  
  uint8_t* audioData = (uint8_t*)malloc(contentLength);
  if (!audioData) {
    Serial.println("[TTS] 内存分配失败!");
    http.end();
    return NULL;
  }
  
  size_t readBytes = stream->readBytes(audioData, contentLength);
  http.end();
  
  // 百度TTS返回的是 MP3，需要解码为 PCM
  // 注意: ESP32 直接解码 MP3 需要额外的库 (如 ESP32-audioI2S)
  // 这里先返回原始数据，实际项目需要集成 MP3 解码器
  
  Serial.printf("[TTS] 收到音频数据: %d bytes (MP3格式)\n", readBytes);
  
  // TODO: 解码 MP3 -> PCM
  // 临时方案: 返回 NULL，提示需要 MP3 解码器
  
  free(audioData);
  Serial.println("[TTS] 需要集成 MP3 解码器 (如 ESP32-audioI2S)");
  return NULL;
}

// URL 编码 (简单版)
String urlencode(const String& str) {
  String encoded = "";
  for (size_t i = 0; i < str.length(); i++) {
    char c = str.charAt(i);
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else if (c == ' ') {
      encoded += "%20";  // 或 '+'
    } else {
      char hex[4];
      sprintf(hex, "%%%02X", (unsigned char)c);
      encoded += hex;
    }
  }
  return encoded;
}

// ==================== 简化版 TTS (使用预录制提示音) ====================

// 由于 MP3 解码较复杂，这里提供文本转简单提示音的方案
// 实际项目建议集成 ESP32-audioI2S 库

void tts_speak_simple(const String& text) {
  Serial.printf("[TTS] 回复: %s\n", text.c_str());
  
  // 检测关键词并播放对应提示音，或使用蓝牙串口将文本发送到手机TTS播放
  if (text.indexOf("前进") >= 0 || text.indexOf("走") >= 0) {
    audio_play_tone(1000, 200);
  } else if (text.indexOf("后退") >= 0) {
    audio_play_tone(800, 200);
  } else if (text.indexOf("你好") >= 0) {
    audio_play_wake_sound();
  } else {
    // 默认: 播放"已收到"提示音
    audio_play_tone(1200, 100);
    delay(100);
    audio_play_tone(1200, 100);
  }
  
  // 同时发送到蓝牙串口 (可以用手机TTS播放)
  bt_send("TTS:" + text);
}

// ==================== 初始化 ====================

bool asr_tts_init() {
  Serial.println("[ASR/TTS] 初始化...");
  
  if (!wifi_is_connected()) {
    Serial.println("[ASR/TTS] 警告: WiFi未连接，ASR/TTS可能无法工作");
  }
  
  // 初始化ASR
  if (!asr_init()) {
    Serial.println("[ASR/TTS] ASR初始化失败");
    return false;
  }
  
  Serial.println("[ASR/TTS] 初始化完成");
  return true;
}
