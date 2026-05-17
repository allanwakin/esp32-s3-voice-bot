#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H

#include <Arduino.h>

// 初始化
void motor_init();

// 基础控制
void motor_left_set(int speed);
void motor_right_set(int speed);
void motor_stop();

// 运动函数
void robot_forward(int speed = SPEED_NORMAL);
void robot_backward(int speed = SPEED_NORMAL);
void robot_turn_left(int speed = SPEED_SLOW);
void robot_turn_right(int speed = SPEED_SLOW);
void robot_curve_left(int speed = SPEED_NORMAL);
void robot_curve_right(int speed = SPEED_NORMAL);

// 差速控制
void robot_diff_drive(int leftSpeed, int rightSpeed);

// 定时运动 (非阻塞)
void robot_move_timed(void (*moveFunc)(), unsigned long durationMs, void (*onComplete)() = nullptr);
void robot_update();
bool robot_is_moving();

// 指令解析
bool robot_execute_command(const String& command);

// 测试
void motor_test();

#endif // MOTOR_DRIVER_H
