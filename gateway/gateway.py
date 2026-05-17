#!/usr/bin/env python3
"""
Hermes Agent 中转网关
运行在局域网电脑上，ESP32 通过 HTTP 调用此网关，网关再调用 Hermes Agent

使用方法:
  1. 确保 Hermes Agent 正在运行
  2. 修改 HERMES_ENDPOINT 为你的 Hermes API 地址
  3. 运行: python gateway.py
  4. 在 ESP32 的 config.json 中设置 hermes_api_url 为 http://你的IP:8080/hermes
"""

from flask import Flask, request, jsonify
import requests
import logging

app = Flask(__name__)
logging.basicConfig(level=logging.INFO)

# ==================== 配置 ====================

# Hermes Agent 的 API 地址 (根据实际情况修改)
# 如果是本地运行的 Hermes Agent CLI，通常是 http://localhost:端口
HERMES_ENDPOINT = "http://localhost:5000/chat"  # 修改为实际地址

# 网关监听地址
GATEWAY_HOST = "0.0.0.0"
GATEWAY_PORT = 8080

# ==================== 路由 ====================

@app.route('/hermes', methods=['POST'])
def hermes_proxy():
    """
    ESP32 发送消息到 /hermes
    请求体: {"message": "用户消息", "history": "...", "user_id": "..."}
    响应: {"reply": "助手回复"}
    """
    try:
        data = request.json
        message = data.get('message', '')
        history = data.get('history', '')
        user_id = data.get('user_id', 'esp32')
        
        logging.info(f"[网关] 收到消息: {message}")
        
        # 构建发送给 Hermes 的请求
        # 这里需要根据 Hermes Agent 的实际 API 格式调整
        hermes_payload = {
            "message": message,
            "user_id": user_id,
            "context": history
        }
        
        # 调用 Hermes Agent
        # 注意: 这里需要根据实际的 Hermes API 调整
        try:
            resp = requests.post(HERMES_ENDPOINT, json=hermes_payload, timeout=15)
            resp.raise_for_status()
            hermes_data = resp.json()
            
            # 提取回复 (根据实际API响应格式调整)
            reply = hermes_data.get('reply') or hermes_data.get('response') or hermes_data.get('message', '')
            
        except requests.exceptions.RequestException as e:
            logging.error(f"[网关] 调用 Hermes 失败: {e}")
            # 返回本地回复作为备用
            reply = fallback_reply(message)
        
        logging.info(f"[网关] 回复: {reply}")
        
        return jsonify({"reply": reply})
        
    except Exception as e:
        logging.error(f"[网关] 错误: {e}")
        return jsonify({"reply": "抱歉，处理出错了。"}), 500


def fallback_reply(message):
    """简单的本地回复备用"""
    msg = message.lower()
    
    if '你好' in msg or 'hello' in msg:
        return '你好！我是语音助手。'
    elif '名字' in msg or '叫什么' in msg:
        return '我叫小E，是你的桌面机器人！'
    elif '前进' in msg or '走' in msg:
        return '好的，我向前走！'
    elif '后退' in msg:
        return '好的，我向后退！'
    elif '停止' in msg:
        return '好的，我停下来了！'
    else:
        return f'你说的是: {message}。我还在学习中！'


@app.route('/health', methods=['GET'])
def health_check():
    """健康检查"""
    return jsonify({"status": "ok", "service": "hermes-gateway"})


if __name__ == '__main__':
    print("=" * 50)
    print("  Hermes Agent 中转网关")
    print(f"  监听: {GATEWAY_HOST}:{GATEWAY_PORT}")
    print(f"  Hermes地址: {HERMES_ENDPOINT}")
    print("=" * 50)
    print(f"\n请在 ESP32 配置中设置:")
    print(f"  hermes_api_url: http://<你的IP>:{GATEWAY_PORT}/hermes\n")
    
    app.run(host=GATEWAY_HOST, port=GATEWAY_PORT, debug=False)
