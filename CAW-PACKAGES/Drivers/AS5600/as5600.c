#include "as5600.h"

#include "../../Utils/Log/log.h"

#define abs(x) ((x) > 0 ? (x) : -(x))
#define _2PI 6.283185307179586f
#define _PI 3.141592653589793f

HAL_StatusTypeDef _WriteData(I2C_HandleTypeDef *hi2c, uint16_t dev_addr,
                             uint8_t *data, uint16_t size) {
  HAL_StatusTypeDef sta = HAL_ERROR;
  sta = HAL_I2C_Master_Transmit(hi2c, dev_addr, data, size, -1);
  return sta;
}

HAL_StatusTypeDef _ReadData(I2C_HandleTypeDef *hi2c, uint16_t dev_addr,
                            uint8_t *data, uint16_t size) {
  HAL_StatusTypeDef sta = HAL_ERROR;
  sta = HAL_I2C_Master_Receive(hi2c, (dev_addr | 1), data, size, -1);
  return sta;
}

int AS5600_Init(AS5600_T *a, I2C_HandleTypeDef *hi2c) {
  uint16_t angle = AS5600_GetRawAngle(a);
  a->i2c_ins = hi2c;
  a->prev_angle = angle;
  a->prev_angle_ts = 0;
  a->rotation_offset = 0;

  a->vel_rotation_offset = 0;
  a->vel_prev_angle = angle;
  a->vel_prev_angle_ts = 0;
  return 0;
}

/**
 * @brief   读取AS5600磁编码器的原始角度值
 * @param   a: AS5600设备结构体指针，包含I2C实例等设备信息
 * @return  原始角度值（12位精度，范围0-4095）
 * @note    AS5600是12位磁编码器，原始角度寄存器(0x0C-0x0D)存储16位数据，
 *          其中高12位为有效角度值，低4位为无效数据
 */
uint16_t AS5600_GetRawAngle(AS5600_T *a) {
  uint16_t raw_angle;   // 存储原始角度值的变量
  uint8_t buffer[2];    // I2C读取数据的缓冲区（2字节）
  uint8_t raw_angle_register = AS5600_RAW_ANGLE_REGISTER;  // 原始角度寄存器地址(0x0C)

  // 通过I2C向AS5600写入要读取的寄存器地址
  _WriteData(a->i2c_ins, AS5600_ADDR, &raw_angle_register, 1);
  
  // 从AS5600读取2字节数据到buffer
  _ReadData(a->i2c_ins, AS5600_ADDR, buffer, 2);
  
  // 将读取到的2字节数据组合成16位原始角度值
  // buffer[0]是高字节，buffer[1]是低字节
  raw_angle = ((uint16_t)buffer[0] << 8) | (uint16_t)buffer[1];
  
  // 返回原始角度值（实际有效位为12位，范围0-4095）
  return raw_angle;
}


// 获得单圈弧度值
float AS5600_GetOnceAngle(AS5600_T *a) {
  return AS5600_GetRawAngle(a) * (360.0 / AS5600_RESOLUTION) * _PI / 180.0;
}

// 获得累计圈数
float AS5600_GetAngle(AS5600_T *a) {
  return (a->rotation_offset +
          (a->prev_angle / (float)AS5600_RESOLUTION) * _2PI);
}

/**
 * @brief   更新AS5600磁编码器的角度数据并处理360度环绕
 * @param   a: AS5600设备结构体指针，包含设备状态和配置信息
 * @note    该函数处理角度的360度环绕问题，当编码器从最大值跳变到最小值
 *          或从最小值跳变到最大值时，通过旋转偏移量进行补偿，确保角度
 *          计算的连续性
 */
void AS5600_Update(AS5600_T *a) {
  // 获取当前原始角度数据（12位，0-4095）
  float angle_data = AS5600_GetRawAngle(a);
  
  // 计算当前角度与上一次角度的差值
  float delta = angle_data - a->prev_angle;
  
  // 更新当前角度的时间戳
  a->prev_angle_ts = HAL_GetTick();
  
  // 处理360度环绕问题：当角度变化超过分辨率的80%时
  // 认为发生了环绕（如从4095跳变到0或从0跳变到4095）
  if (abs(delta) > (0.8 * AS5600_RESOLUTION)) {
    // 如果delta为正，说明从4095跳变到0，需要减去2π
    // 如果delta为负，说明从0跳变到4095，需要加上2π
    a->rotation_offset += (delta > 0 ? -_2PI : _2PI);
  }
  
  // 更新上一次角度值，用于下一次计算
  a->prev_angle = angle_data;
}


// 计算速度
float AS5600_GetVelocity(AS5600_T *a) {
  float ts = (a->prev_angle_ts - a->vel_prev_angle_ts) * 1e-3;
  if (ts <= 0) ts = 1e-3f;
  float vel =
      ((a->rotation_offset - a->vel_rotation_offset) +
       (a->prev_angle - a->vel_prev_angle) / (float)AS5600_RESOLUTION * _2PI) /
      ts;
  a->vel_prev_angle = a->prev_angle;
  a->vel_rotation_offset = a->rotation_offset;
  a->vel_prev_angle_ts = a->prev_angle_ts;
  return vel;
}