/*
 * @Author: Rick rick@guaik.io
 * @Date: 2023-06-28 22:58:39
 * @LastEditors: Rick
 * @LastEditTime: 2023-06-29 12:48:51
 * @Description:
 */
#include "pid.h"

// 这是一个数值限幅宏，用于将任意数值约束在指定区间 [low, high] 内。
#define _constrain(amt, low, high) \
  ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))

void PID_Init(PID_T *pid, float P, float I, float D, float ramp, float limit) {
  pid->p = P;
  pid->i = I;
  pid->d = D;
  pid->output_ramp = ramp;
  pid->limit = limit;
  pid->prev_error = 0.0f;
  pid->prev_output = 0.0f;
  pid->prev_integral = 0.0f;
  pid->prev_timestamp = HAL_GetTick();  // 获取毫秒时间
}

float PID_Calc(PID_T *pid, float error) {
  // 获取当前时间戳
  unsigned long timestamp_now = HAL_GetTick();
  // 计算时间间隔（秒），避免异常值
  float ts = (timestamp_now - pid->prev_timestamp) * 1e-3f;
  if (ts <= 0 || ts > 0.5f) ts = 1e-3f;

  // 比例项：即时误差响应
  float proportional = pid->p * error;
  // 积分项：Tustin离散积分，累积历史误差。(前一次的积分值与当前误差和上次误差的平均值乘以积分系数和时间步长相加，得到新的积分项输出)
  float integral = pid->prev_integral + pid->i * ts * 0.5f * (error + pid->prev_error);
  // 限幅防止积分饱和
  integral = _constrain(integral, -pid->limit, pid->limit);
  // 微分项：误差变化率，预测未来趋势
  float derivative = pid->d * (error - pid->prev_error) / ts;

  // PID三项叠加
  float output = proportional + integral + derivative;
  // 输出限幅
  output = _constrain(output, -pid->limit, pid->limit);

  // 输出斜率限制，防止突变
  if (pid->output_ramp > 0) {
    float output_rate = (output - pid->prev_output) / ts;
    // 限制输出变化率，防止过大的加速度
    if (output_rate > pid->output_ramp)
      output = pid->prev_output + pid->output_ramp * ts;
    else if (output_rate < -pid->output_ramp)
      output = pid->prev_output - pid->output_ramp * ts;
  }

  // 更新历史数据，为下次计算做准备
  pid->prev_integral = integral;
  pid->prev_output = output;
  pid->prev_error = error;
  pid->prev_timestamp = timestamp_now;
  return output;
}

void PID_Set(PID_T *pid, float P, float I, float D, float ramp) {
  pid->p = P;
  pid->i = I;
  pid->d = D;
  pid->output_ramp = ramp;
}