# FOC算法API接口参考

<cite>
**本文档引用的文件**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h)
- [main.c](file://Core/Src/main.c)
- [freertos.c](file://Core/Src/freertos.c)
- [tim.h](file://Core/Inc/tim.h)
- [tim.c](file://Core/Src/tim.c)
</cite>

## 目录
1. [简介](#简介)
2. [项目结构](#项目结构)
3. [核心组件](#核心组件)
4. [架构概览](#架构概览)
5. [详细组件分析](#详细组件分析)
6. [依赖关系分析](#依赖关系分析)
7. [性能考虑](#性能考虑)
8. [故障排除指南](#故障排除指南)
9. [结论](#结论)
10. [附录](#附录)

## 简介
本文件为FOC（Field Oriented Control，磁场定向控制）算法API接口的完整参考文档。内容涵盖所有公共函数的接口规范、参数说明、返回值定义、使用示例以及错误处理策略。特别地，文档详细解释了FOC_Closeloop_Init初始化函数的参数配置与初始化流程，FOC_SetTorque扭矩设置函数的调用方法与注意事项，传感器绑定函数的使用方法与回调机制，以及FOC_T结构体的字段说明与配置方法。同时提供了函数之间的调用关系、执行顺序、边界条件检查、完整的API使用示例与最佳实践。

## 项目结构
FOC算法位于CAW-PACKAGES/ControlSystem/FOC目录下，采用模块化设计：
- 算法核心：foc.h/foc.c 提供FOC控制算法与API
- HAL适配层：foc_hal.h/foc_hal.c 提供传感器与硬件抽象层集成
- 测试与示例：foc_test.h/foc_test.c 提供开环/闭环测试示例
- 传感器驱动：AS5600驱动提供角度/速度/更新函数
- 控制算法：PID与低通滤波器作为闭环控制辅助

```mermaid
graph TB
subgraph "FOC控制核心"
FOC_API["FOC API<br/>foc.h/foc.c"]
FOC_HAL["HAL适配层<br/>foc_hal.h/foc_hal.c"]
FOC_TEST["测试示例<br/>foc_test.h/foc_test.c"]
end
subgraph "传感器与驱动"
AS5600["AS5600驱动<br/>as5600.h"]
PID["PID控制器<br/>pid.h"]
LPF["低通滤波器<br/>lowpass_filter.h"]
end
subgraph "硬件平台"
TIM["定时器配置<br/>tim.h/tim.c"]
MAIN["主程序入口<br/>main.c"]
FREERTOS["FreeRTOS任务<br/>freertos.c"]
end
FOC_HAL --> AS5600
FOC_API --> FOC_HAL
FOC_TEST --> FOC_API
FOC_TEST --> PID
FOC_TEST --> LPF
MAIN --> FREERTOS
FREERTOS --> FOC_API
TIM --> FOC_API
```

**图表来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L1-L51)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h#L1-L16)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h#L1-L18)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L1-L37)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L1-L28)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L1-L20)
- [tim.h](file://Core/Inc/tim.h#L1-L58)
- [tim.c](file://Core/Src/tim.c#L45-L86)
- [main.c](file://Core/Src/main.c#L69-L129)
- [freertos.c](file://Core/Src/freertos.c#L89-L162)

**章节来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L1-L51)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h#L1-L16)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h#L1-L18)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L1-L37)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L1-L28)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L1-L20)
- [tim.h](file://Core/Inc/tim.h#L1-L58)
- [tim.c](file://Core/Src/tim.c#L45-L86)
- [main.c](file://Core/Src/main.c#L69-L129)
- [freertos.c](file://Core/Src/freertos.c#L89-L162)

## 核心组件
本节概述FOC算法API的核心组件及其职责：
- FOC_T结构体：封装FOC控制所需的所有状态与配置，包括定时器句柄、PWM周期、电源电压、电压限制、方向、极对数、角度与占空比等。
- 传感器绑定函数族：通过函数指针绑定外部传感器的更新、角度、速度等回调，实现与具体传感器硬件的解耦。
- 控制算法函数：提供初始化、扭矩设置、电角度计算、传感器校准等功能。

**章节来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L38)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L107)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L138-L170)

## 架构概览
FOC系统采用分层架构：
- 应用层：FreeRTOS任务负责调用FOC API进行闭环控制
- 控制层：FOC API提供控制算法与传感器绑定
- HAL层：FOC_HAL适配AS5600传感器，提供统一的传感器回调
- 硬件层：定时器生成PWM信号，I2C与AS5600通信

```mermaid
sequenceDiagram
participant App as "应用层(FreeRTOS任务)"
participant FOC as "FOC API"
participant HAL as "FOC HAL"
participant Sensor as "AS5600传感器"
participant TIM as "定时器PWM"
App->>FOC : 初始化FOC_Closeloop_Init(...)
App->>HAL : 初始化HAL(绑定传感器回调)
HAL->>Sensor : 初始化AS5600
HAL->>FOC : 绑定更新/角度/速度回调
loop 控制循环
App->>FOC : 设置扭矩FOC_SetTorque(Uq, angle_el)
FOC->>HAL : 调用传感器回调获取角度/速度
HAL->>Sensor : 读取角度/速度
Sensor-->>HAL : 返回角度/速度
HAL-->>FOC : 回传角度/速度
FOC->>TIM : 设置PWM占空比
end
```

**图表来源**
- [freertos.c](file://Core/Src/freertos.c#L133-L161)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L29-L35)

**章节来源**
- [freertos.c](file://Core/Src/freertos.c#L133-L161)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L29-L35)

## 详细组件分析

### FOC_T结构体详解
FOC_T是FOC控制的核心数据结构，包含以下字段：
- 定时器相关：TIM_HandleTypeDef* tim、float pwm_period
- 电源与限制：float voltage_power_supply、float voltage_limit
- 角度与开环：float shaft_angle、float open_loop_timestamp
- 电角度与零位：float zero_electric_angle
- 三相电压与占空比：float u_alpha、u_beta、u_a、u_b、u_c、dc_a、dc_b、dc_c
- 机械参数：int dir（方向）、int pp（极对数）
- 传感器回调：FUNC_SENSOR_UPDATE、FUNC_SENSOR_GET_ONCE_ANGLE、FUNC_SENSOR_GET_ANGLE、FUNC_SENSOR_GET_VELOCITY

配置方法与注意事项：
- 初始化时必须设置tim、pwm_period、voltage_power_supply、voltage_limit、dir、pp
- 通过FOC_HAL_InitA/B自动绑定传感器回调，或手动调用绑定函数
- zero_electric_angle需在FOC_AlignmentSensor后设置

**章节来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L38)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L107)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)

### FOC_Closeloop_Init初始化函数
功能：完成FOC句柄的初始化，设置定时器、PWM周期、电源电压、电压限制、方向与极对数等基础参数。

参数说明：
- FOC_T* hfoc：FOC控制句柄指针
- TIM_HandleTypeDef* tim：PWM定时器句柄
- float pwm_period：PWM重装载值（决定PWM频率与分辨率）
- float voltage：电源电压（用于占空比换算）
- int dir：旋转方向（1或-1）
- int pp：极对数（影响电角度计算）

初始化流程：
1. 将FOC_T结构体清零
2. 设置tim与pwm_period
3. 设置voltage_power_supply与voltage_limit
4. 设置dir与pp

边界条件与错误处理：
- 参数有效性由调用方保证；内部不对NULL指针进行检查
- 建议在调用前确保tim已正确初始化且PWM通道已启动

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L107)
- [tim.c](file://Core/Src/tim.c#L45-L86)

### FOC_SetTorque扭矩设置函数
功能：根据目标转矩Uq与电角度angle_el，计算Park/Clark逆变换并设置PWM输出。

参数说明：
- FOC_T* hfoc：FOC控制句柄
- float Uq：目标转矩（实际为dq坐标系下的q轴电压）
- float angle_el：电角度（弧度）

处理逻辑：
1. 对Uq进行限幅，范围不超过±(voltage_power_supply/2)
2. 规范化angle_el至[0, 2π)
3. 执行Park逆变换：计算uα、uβ
4. 执行Clark逆变换：计算Ua、Ub、Uc
5. 限幅并换算为占空比，调用_setPwm设置PWM

注意事项：
- Uq应根据负载与电源电压合理设置，避免过流
- angle_el通常来自FOC_CloseloopElectricalAngle或开环计算
- 该函数会直接操作定时器寄存器，需确保定时器已启动

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)

### 传感器绑定函数族
功能：通过函数指针绑定外部传感器的回调，实现与具体传感器硬件的解耦。

函数列表与用途：
- FOC_Bind_SensorUpdate：绑定传感器更新回调（如I2C读取）
- FOC_Bind_SensorGetOnceAngle：绑定获取单圈角度回调（0~2π）
- FOC_Bind_SensorGetAngle：绑定获取累计角度回调（可跨越0°边界）
- FOC_Bind_SensorGetVelocity：绑定获取速度回调

回调机制：
- HAL层提供FOC_HAL_InitA/B，自动绑定AS5600的对应函数
- 用户也可自定义回调函数，需满足函数签名要求

使用示例（基于FreeRTOS任务）：
- 在任务中先调用FOC_Closeloop_Init，再调用FOC_HAL_InitA/B绑定传感器
- 在控制循环中调用FOC_SensorUpdate更新传感器数据，然后调用FOC_SetTorque

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L138-L170)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L29-L35)

### FOC_AlignmentSensor传感器校准函数
功能：对齐传感器零位，设置zero_electric_angle以消除安装偏差。

执行流程：
1. 检查是否已绑定Sensor_GetAngle与Sensor_GetOnceAngle
2. 施加固定电压（例如3V）于q轴，保持一段时间
3. 读取当前电角度作为zero_electric_angle
4. 停止施加电压

注意事项：
- 必须先绑定角度相关回调
- 电机应静止，避免机械振动影响校准精度
- 校准完成后建议重新启动控制循环

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)

### FOC_SensorUpdate与FOC_CloseloopElectricalAngle
- FOC_SensorUpdate：调用绑定的Sensor_Update回调，刷新传感器数据
- FOC_CloseloopElectricalAngle：计算闭环电角度，公式为dir×pp×单圈角度−zero_electric_angle，并规范化至[0, 2π)

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L177-L177)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L30-L34)

### HAL适配层（FOC_HAL_InitA/B）
功能：初始化AS5600传感器并绑定相应回调，支持双通道（A/B）。

关键点：
- FOC_HAL_InitA：绑定A通道的Update/OnceAngle/Angle/Velocity回调
- FOC_HAL_InitB：绑定B通道的Update/OnceAngle/Angle/Velocity回调
- 内部维护两个AS5600_T实例，分别对应A/B通道

**章节来源**
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h#L13-L14)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L17-L27)

### 测试与示例（foc_test）
提供三种典型控制模式的示例：
- 开环速度控制：Foc_TestOpenloopVelocity
- 闭环速度控制：Foc_TestCloseloopVelocity（结合PID与低通滤波器）
- 闭环位置控制：Foc_TestCloseloopAngle（结合PID）

这些示例展示了如何在FreeRTOS任务中组织控制循环，调用FOC API与算法模块。

**章节来源**
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h#L14-L17)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L13-L46)

## 依赖关系分析
FOC API的依赖关系如下：

```mermaid
graph TB
FOC["foc.c/.h"] --> HAL["foc_hal.c/.h"]
HAL --> AS5600["as5600.h"]
FOC --> PID["pid.h"]
FOC --> LPF["lowpass_filter.h"]
FOC --> TIM["tim.h/.c"]
FOC --> MAIN["main.c"]
FOC --> FREERTOS["freertos.c"]
```

**图表来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L1-L37)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L1-L28)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L1-L20)
- [tim.h](file://Core/Inc/tim.h#L1-L58)
- [tim.c](file://Core/Src/tim.c#L45-L86)
- [main.c](file://Core/Src/main.c#L69-L129)
- [freertos.c](file://Core/Src/freertos.c#L89-L162)

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L1-L37)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L1-L28)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L1-L20)
- [tim.h](file://Core/Inc/tim.h#L1-L58)
- [tim.c](file://Core/Src/tim.c#L45-L86)
- [main.c](file://Core/Src/main.c#L69-L129)
- [freertos.c](file://Core/Src/freertos.c#L89-L162)

## 性能考虑
- PWM频率与分辨率：pwm_period决定PWM频率与分辨率，需根据电机与功率器件特性选择合适值
- 控制循环频率：建议在FreeRTOS任务中以固定周期调用FOC_SetTorque与FOC_SensorUpdate
- 传感器采样：传感器回调应在控制周期内及时更新，避免数据陈旧导致控制不稳定
- 限幅策略：FOC_SetTorque内部对Uq与输出占空比进行限幅，防止过压损坏功率器件
- 电角度计算：FOC_CloseloopElectricalAngle对角度进行规范化，减少累积误差

[本节为通用性能指导，不直接分析具体文件]

## 故障排除指南
常见问题与排查步骤：
- 无PWM输出：确认定时器已初始化并启动PWM通道
  - 参考：[tim.c](file://Core/Src/tim.c#L45-L86)
- 电机不转动：检查FOC_SetTorque输入参数Uq是否过大或过小
  - 参考：[foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- 传感器数据异常：确认传感器回调已正确绑定且AS5600初始化成功
  - 参考：[foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)，[as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L29-L35)
- 电角度不连续：检查zero_electric_angle是否已校准
  - 参考：[foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)
- 控制不稳定：检查PID参数与低通滤波器设置，适当降低比例增益
  - 参考：[foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)，[pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)，[lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)

**章节来源**
- [tim.c](file://Core/Src/tim.c#L45-L86)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L29-L35)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)

## 结论
本文档全面梳理了FOC算法API的接口规范与使用方法，重点阐述了初始化、扭矩设置、传感器绑定与校准等核心流程。通过HAL适配层与FreeRTOS任务的配合，实现了与具体传感器硬件的解耦与高效控制。遵循本文档的最佳实践与故障排除指南，可有效提升FOC系统的稳定性与可靠性。

[本节为总结性内容，不直接分析具体文件]

## 附录

### API函数接口规范总览
- FOC_Closeloop_Init(FOC_T*, TIM_HandleTypeDef*, float, float, int, int)
  - 功能：初始化FOC控制句柄
  - 参数：句柄、定时器、PWM周期、电源电压、方向、极对数
  - 返回：无
- FOC_SetTorque(FOC_T*, float, float)
  - 功能：设置目标转矩并输出PWM
  - 参数：句柄、目标转矩、电角度
  - 返回：无
- FOC_AlignmentSensor(FOC_T*)
  - 功能：传感器零位校准
  - 参数：句柄
  - 返回：无
- FOC_SetVoltageLimit(FOC_T*, float)
  - 功能：设置电压限制
  - 参数：句柄、电压值
  - 返回：无
- FOC_CloseloopElectricalAngle(FOC_T*)
  - 功能：计算闭环电角度
  - 参数：句柄
  - 返回：电角度（弧度）
- FOC_SensorUpdate(FOC_T*)
  - 功能：触发传感器数据更新
  - 参数：句柄
  - 返回：无
- FOC_Bind_SensorUpdate/GetOnceAngle/GetAngle/GetVelocity(FOC_T*, 回调函数指针)
  - 功能：绑定传感器回调
  - 参数：句柄、回调函数指针
  - 返回：无

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L40-L57)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L115-L170)

### 完整API使用示例（FreeRTOS任务）
- 初始化：调用FOC_Closeloop_Init与FOC_HAL_InitA/B
- 校准：调用FOC_AlignmentSensor
- 控制循环：调用Foc_TestCloseloopVelocity/Foc_TestCloseloopAngle与FOC_SensorUpdate
- 参考路径：
  - [freertos.c](file://Core/Src/freertos.c#L133-L161)
  - [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L46)

**章节来源**
- [freertos.c](file://Core/Src/freertos.c#L133-L161)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L46)

### 函数调用关系与执行顺序
```mermaid
flowchart TD
Start(["任务开始"]) --> Init["初始化FOC_Closeloop_Init"]
Init --> HALBind["初始化FOC_HAL_InitA/B<br/>绑定传感器回调"]
HALBind --> Align["FOC_AlignmentSensor<br/>校准零位"]
Align --> Loop{"控制循环"}
Loop --> Update["FOC_SensorUpdate<br/>更新传感器数据"]
Update --> Calc["计算电角度/速度<br/>FOC_CloseloopElectricalAngle"]
Calc --> Torque["FOC_SetTorque<br/>设置目标转矩"]
Torque --> PWM["设置PWM占空比"]
PWM --> Loop
```

**图表来源**
- [freertos.c](file://Core/Src/freertos.c#L133-L161)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L177-L177)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)