/*
 * @Author: Rick rick@guaik.io
 * @Date: 2023-06-28 22:57:48
 * @LastEditors: Rick
 * @LastEditTime: 2023-06-29 14:39:32
 * @Description:
 */
#include "lowpass_filter.h"

void LOWPASS_FILTER_Init(LOWPASS_FILTER_T *f, float time_const) {
  f->tf = time_const;
  f->prev_y = 0.0f;
  f->prev_timestamp = HAL_GetTick();
}

/**
 * @brief   低通滤波器计算函数
 * @param   f: 滤波器结构体指针，包含滤波器的配置和状态信息
 * @param   x: 当前输入信号值
 * @return  经过低通滤波后的输出信号值
 * @note    实现一阶低通滤波算法，公式为：y(n) = α*y(n-1) + (1-α)*x(n)
 *          其中α = tf/(tf+Δt)，tf为时间常数，Δt为采样时间间隔
 */
float LOWPASS_FILTER_Calc(LOWPASS_FILTER_T *f, float x) {
  // 获取当前系统时间戳（单位：毫秒）
  unsigned long timestamp = HAL_GetTick();
  
  // 计算与上一次计算的时间差（单位：秒）
  float delta = (timestamp - f->prev_timestamp) * 1e-3f;
  
  // 时间差异常处理：如果时间差为负（可能是定时器溢出），设置默认值1ms
  if (delta < 0.0f)
    delta = 1e-3f;
  // 时间差过大处理：如果时间差超过300ms，认为滤波器状态已失效
  // 直接将当前输入作为输出，并重置滤波器状态
  else if (delta > 0.3f) {
    f->prev_y = x;                // 更新上一次输出值为当前输入
    f->prev_timestamp = timestamp; // 更新时间戳
    return x;                     // 返回当前输入作为输出
  }

  // 计算滤波系数α：时间常数越大，α越接近1，平滑效果越好
  float alpha = f->tf / (f->tf + delta);
  
  // 应用一阶低通滤波公式计算当前输出
  // alpha*f->prev_y: 上一次输出的加权值
  // (1.0f - alpha)*x: 当前输入的加权值
  float y = alpha * f->prev_y + (1.0f - alpha) * x;
  
  // 更新滤波器状态
  f->prev_y = y;                // 保存当前输出作为下一次计算的历史值
  f->prev_timestamp = timestamp; // 更新时间戳
  
  // 返回经过滤波后的输出值
  return y;
}