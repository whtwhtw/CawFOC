#ifndef __AS5600_H__
#define __AS5600_H__

#include <stdbool.h>
#include <stdint.h>

#include "i2c.h"

#define AS5600_RAW_ADDR 0x36
#define AS5600_ADDR (AS5600_RAW_ADDR << 1)
#define AS5600_WRITE_ADDR (AS5600_RAW_ADDR << 1)
#define AS5600_READ_ADDR ((AS5600_RAW_ADDR << 1) | 1)
#define AS5600_RAW_ANGLE_REGISTER 0x0C

#define AS5600_RESOLUTION 4096  // 12bit Resolution

typedef struct {
  I2C_HandleTypeDef *i2c_ins;           // I2C通信句柄，用于与AS5600传感器通信
  float prev_angle;                     // 上一次读取的角度值(0-360°范围内)
  unsigned long prev_angle_ts;          // 上一次读取角度的时间戳(单位:毫秒)
  float rotation_offset;                // 机械角度偏移量，用于设置电角度零点

  float vel_rotation_offset;            // 转速计算用的圈数累计值，解决跨越0°边界问题
  float vel_prev_angle;                 // 转速计算用的上一次角度值
  unsigned long vel_prev_angle_ts;      // 转速计算用的上一次时间戳

} AS5600_T;

int AS5600_Init(AS5600_T *a, I2C_HandleTypeDef *hi2c);

uint16_t AS5600_GetRawAngle(AS5600_T *a);
float AS5600_GetOnceAngle(AS5600_T *a);
float AS5600_GetAngle(AS5600_T *a);
void AS5600_Update(AS5600_T *a);
float AS5600_GetVelocity();

#endif