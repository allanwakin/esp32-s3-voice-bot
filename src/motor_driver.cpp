#include <Arduino.h>
#include "config.h"

// ==================== 电机初始化 ====================

void motor_init() {
  Serial.println("[电机] 初始化L298N驱动...");
  
  // 设置引脚模式
  pinMode(MOTOR_LEFT_IN1, OUTPUT);
  pinMode(MOTOR_LEFT_IN2, OUTPUT);
  pinMode(MOTOR_LEFT_ENA, OUTPUT);
  
  pinMode(MOTOR_RIGHT_IN3, OUTPUT);
  pinMode(MOTOR_RIGHT_IN4, OUTPUT);
  pinMode(MOTOR_RIGHT_ENB, OUTPUT);
  
  // 先停止所有电机
  motor_stop();
  
  // 配置PWM (使用LEDC)
  ledcSetup(0, MOTOR_PWM_FREQ, MOTOR_PWM_RES);  // 通道0 - 左电机
  ledcSetup(1, MOTOR_PWM_FREQ, MOTOR_PWM_RES);  // 通道1 - 右电机
  
  ledcAttachPin(MOTOR_LEFT_ENA, 0);
  ledcAttachPin(MOTOR_RIGHT_ENB, 1);
  
  Serial.println("[电机] 初始化完成");
}

// ==================== 基础运动控制 ====================

// 左电机控制
// speed: -255 ~ 255, 负值表示反转
void motor_left_set(int speed) {
  speed = constrain(speed, -MOTOR_PWM_MAX, MOTOR_PWM_MAX);
  
  if (speed > 0) {
    digitalWrite(MOTOR_LEFT_IN1, HIGH);
    digitalWrite(MOTOR_LEFT_IN2, LOW);
    ledcWrite(0, speed);
  } else if (speed < 0) {
    digitalWrite(MOTOR_LEFT_IN1, LOW);
    digitalWrite(MOTOR_LEFT_IN2, HIGH);
    ledcWrite(0, -speed);
  } else {
    // 停止 (刹车)
    digitalWrite(MOTOR_LEFT_IN1, LOW);
    digitalWrite(MOTOR_LEFT_IN2, LOW);
    ledcWrite(0, 0);
  }
}

// 右电机控制
void motor_right_set(int speed) {
  speed = constrain(speed, -MOTOR_PWM_MAX, MOTOR_PWM_MAX);
  
  if (speed > 0) {
    digitalWrite(MOTOR_RIGHT_IN3, HIGH);
    digitalWrite(MOTOR_RIGHT_IN4, LOW);
    ledcWrite(1, speed);
  } else if (speed < 0) {
    digitalWrite(MOTOR_RIGHT_IN3, LOW);
    digitalWrite(MOTOR_RIGHT_IN4, HIGH);
    ledcWrite(1, -speed);
  } else {
    digitalWrite(MOTOR_RIGHT_IN3, LOW);
    digitalWrite(MOTOR_RIGHT_IN4, LOW);
    ledcWrite(1, 0);
  }
}

// 停止所有电机
void motor_stop() {
  motor_left_set(0);
  motor_right_set(0);
  Serial.println("[电机] 停止");
}

// ==================== 高级运动控制 ====================

// 前进
void robot_forward(int speed = SPEED_NORMAL) {
  speed = constrain(speed, MOTOR_PWM_MIN, MOTOR_PWM_MAX);
  motor_left_set(speed);
  motor_right_set(speed);
  Serial.printf("[电机] 前进 (速度: %d)\n", speed);
}

// 后退
void robot_backward(int speed = SPEED_NORMAL) {
  speed = constrain(speed, MOTOR_PWM_MIN, MOTOR_PWM_MAX);
  motor_left_set(-speed);
  motor_right_set(-speed);
  Serial.printf("[电机] 后退 (速度: %d)\n", speed);
}

// 左转 (原地)
void robot_turn_left(int speed = SPEED_SLOW) {
  speed = constrain(speed, MOTOR_PWM_MIN, MOTOR_PWM_MAX);
  motor_left_set(-speed);
  motor_right_set(speed);
  Serial.printf("[电机] 左转 (速度: %d)\n", speed);
}

// 右转 (原地)
void robot_turn_right(int speed = SPEED_SLOW) {
  speed = constrain(speed, MOTOR_PWM_MIN, MOTOR_PWM_MAX);
  motor_left_set(speed);
  motor_right_set(-speed);
  Serial.printf("[电机] 右转 (速度: %d)\n", speed);
}

// 左转 (向前弧线)
void robot_curve_left(int speed = SPEED_NORMAL) {
  int leftSpeed = speed * 0.5;
  int rightSpeed = speed;
  motor_left_set(leftSpeed);
  motor_right_set(rightSpeed);
  Serial.printf("[电机] 左弧线 (左:%d, 右:%d)\n", leftSpeed, rightSpeed);
}

// 右转 (向前弧线)
void robot_curve_right(int speed = SPEED_NORMAL) {
  int leftSpeed = speed;
  int rightSpeed = speed * 0.5;
  motor_left_set(leftSpeed);
  motor_right_set(rightSpeed);
  Serial.printf("[电机] 右弧线 (左:%d, 右:%d)\n", leftSpeed, rightSpeed);
}

// ==================== 差速控制 (用于精确控制) ====================

// 设置左右轮差速
// leftSpeed, rightSpeed: -255 ~ 255
void robot_diff_drive(int leftSpeed, int rightSpeed) {
  motor_left_set(leftSpeed);
  motor_right_set(rightSpeed);
}

// ==================== 定时运动 (非阻塞) ====================

unsigned long moveStartTime = 0;
unsigned long moveDuration = 0;
bool isMoving = false;
void (*moveCallback)() = nullptr;  // 运动完成回调

// 开始定时运动
void robot_move_timed(void (*moveFunc)(), unsigned long durationMs, void (*onComplete)() = nullptr) {
  moveFunc();  // 开始运动
  moveStartTime = millis();
  moveDuration = durationMs;
  isMoving = true;
  moveCallback = onComplete;
  Serial.printf("[电机] 定时运动: %lu ms\n", durationMs);
}

// 在loop中调用的更新函数
void robot_update() {
  if (isMoving && (millis() - moveStartTime >= moveDuration)) {
    motor_stop();
    isMoving = false;
    Serial.println("[电机] 定时运动完成");
    
    if (moveCallback) {
      moveCallback();
      moveCallback = nullptr;
    }
  }
}

bool robot_is_moving() {
  return isMoving;
}

// ==================== 指令解析 ====================

// 根据命令字符串执行动作
// 返回 true 表示识别到并执行了动作
bool robot_execute_command(const String& command) {
  String cmd = command;
  cmd.toLowerCase();
  
  if (cmd == "forward" || cmd == "前进") {
    robot_forward();
    return true;
  } else if (cmd == "backward" || cmd == "后退") {
    robot_backward();
    return true;
  } else if (cmd == "left" || cmd == "左转") {
    robot_turn_left();
    return true;
  } else if (cmd == "right" || cmd == "右转") {
    robot_turn_right();
    return true;
  } else if (cmd == "stop" || cmd == "停止") {
    motor_stop();
    return true;
  } else if (cmd == "curve_left" || cmd == "左弧线") {
    robot_curve_left();
    return true;
  } else if (cmd == "curve_right" || cmd == "右弧线") {
    robot_curve_right();
    return true;
  }
  
  return false;
}

// ==================== 测试函数 ====================

void motor_test() {
  Serial.println("[电机] 开始测试...");
  
  Serial.println("  左转 500ms");
  robot_turn_left(SPEED_SLOW);
  delay(500);
  motor_stop();
  delay(500);
  
  Serial.println("  右转 500ms");
  robot_turn_right(SPEED_SLOW);
  delay(500);
  motor_stop();
  delay(500);
  
  Serial.println("  前进 500ms");
  robot_forward(SPEED_SLOW);
  delay(500);
  motor_stop();
  delay(500);
  
  Serial.println("  后退 500ms");
  robot_backward(SPEED_SLOW);
  delay(500);
  motor_stop();
  
  Serial.println("[电机] 测试完成!");
}
