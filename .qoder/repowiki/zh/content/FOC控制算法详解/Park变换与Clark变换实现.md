# Park变换与Clark变换实现

<cite>
**本文档引用的文件**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h)
- [arm_sin_cos_f32.c](file://Drivers/CMSIS/DSP/Source/ControllerFunctions/arm_sin_cos_f32.c)
- [arm_sin_cos_q31.c](file://Drivers/CMSIS/DSP/Source/ControllerFunctions/arm_sin_cos_q31.c)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h)
- [README.md](file://README.md)
</cite>

## 目录
1. [引言](#引言)
2. [项目结构](#项目结构)
3. [核心组件](#核心组件)
4. [架构概览](#架构概览)
5. [详细组件分析](#详细组件分析)
6. [依赖关系分析](#依赖关系分析)
7. [性能考虑](#性能考虑)
8. [故障排除指南](#故障排除指南)
9. [结论](#结论)

## 引言
本文件面向嵌入式FOC（Field Oriented Control，磁场定向控制）系统工程师，系统性阐述三相静止坐标系(a,b,c)到两相静止坐标系(α,β)的Clark变换，以及从两相静止坐标系到同步旋转dq坐标系的Park变换的数学原理、实现细节与工程优化策略。文档基于仓库中的FOC控制框架与CMSIS-DSP库函数，提供可直接落地到STM32等MCU的实现路径，并给出数值精度与性能优化建议。

## 项目结构
该仓库采用分层组织方式：
- 控制系统层：FOC控制算法与接口定义，位于CAW-PACKAGES/ControlSystem/FOC
- 算法库层：低通滤波、PID等通用控制算法，位于CAW-PACKAGES/Algorithm
- 硬件抽象层：传感器与HAL绑定，位于CAW-PACKAGES/ControlSystem/FOC/foc_hal.c
- 数学库：使用CMSIS-DSP提供的标准变换函数，位于Drivers/CMSIS/DSP

```mermaid
graph TB
subgraph "控制系统"
FOC["FOC 控制器<br/>foc.c/h"]
TEST["测试与控制接口<br/>foc_test.c/h"]
HAL["HAL 层绑定<br/>foc_hal.c/h"]
end
subgraph "算法库"
LPF["低通滤波<br/>lowpass_filter.h"]
PID["PID 控制<br/>pid.h"]
end
subgraph "硬件抽象"
SENSOR["AS5600 传感器<br/>I2C 接口"]
end
subgraph "数学库"
CLARKE["Clark 变换<br/>arm_clarke_*"]
PARK["Park 变换<br/>arm_park_* / arm_inv_park_*"]
TRIG["三角函数<br/>arm_sin_cos_*"]
end
TEST --> FOC
FOC --> HAL
HAL --> SENSOR
FOC --> CLARKE
FOC --> PARK
FOC --> TRIG
TEST --> LPF
TEST --> PID
```

**图表来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4960-L5351)

**章节来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L1-L51)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h#L1-L18)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h#L1-L16)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4929-L5351)

## 核心组件
- FOC控制器：负责电角度计算、电压限制、PWM输出设置与闭环/开环控制流程
- HAL层：封装传感器读取与更新接口，支持多传感器配置
- 控制算法：低通滤波与PID控制，用于速度/位置闭环
- 数学库：Clark/Park变换及三角函数查找表实现

**章节来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L38)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L177)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)

## 架构概览
FOC控制主循环通过传感器获取角度/速度，计算电角度，生成dq参考电压，再经由Park逆变换与Clark逆变换映射到三相占空比，最终驱动PWM输出。变换过程涉及：
- 三相电流/电压到两相静止坐标系的Clark逆变换
- 两相静止坐标系到dq旋转坐标系的Park逆变换
- 三角函数查表或定点运算支撑旋转角度变换

```mermaid
sequenceDiagram
participant Test as "测试/控制接口"
participant FOC as "FOC 控制器"
participant HAL as "HAL 层"
participant Math as "数学库"
participant PWM as "PWM 输出"
Test->>FOC : 设置目标转速/角度
FOC->>HAL : 读取传感器角度/速度
HAL-->>FOC : 返回电角度
FOC->>Math : 计算 sin/cos(电角度)
Math-->>FOC : 返回三角函数值
FOC->>Math : 执行 Park逆变换(dq->αβ)
Math-->>FOC : 返回 α, β
FOC->>Math : 执行 Clark逆变换(α,β->三相)
Math-->>FOC : 返回 Ua, Ub, Uc
FOC->>PWM : 设置占空比并输出
```

**图表来源**
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L5288-L5301)

**章节来源**
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L13-L33)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L29-L83)

## 详细组件分析

### 数学变换原理与公式

#### Clark变换（三相→两相静止）
- 目标：将三相瞬时量(Ia,Ib,Ic)或(Va,Vb,Vc)映射到两相静止坐标系(α,β)，满足平均值约束条件时可仅用两相变量表示
- 公式要点（浮点版本）：
  - α = Ia
  - β = Ia·(1/√3) + Ib·(2/√3)
- 逆变换（浮点版本）：
  - Ia = α
  - Ib = -0.5·α + (√3/2)·β
- 在本仓库中，逆变换用于将Park逆变换得到的α,β映射回三相电压以驱动PWM

**章节来源**
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4960-L5014)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L5058-L5076)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L76-L82)

#### Park变换（两相静止→同步旋转）
- 目标：将两相静止坐标系(α,β)按电角度θ旋转到dq同步旋转坐标系(d,q)
- 正变换（浮点版本）：
  - Id = α·cosθ + β·sinθ
  - Iq = -α·sinθ + β·cosθ
- 逆变换（浮点版本）：
  - α = Id·cosθ - Iq·sinθ
  - β = Id·sinθ + Iq·cosθ
- 本仓库在FOC_SetTorque中使用Park逆变换将dq参考电压映射到α,β，再用Clark逆变换映射到三相

**章节来源**
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L5134-L5188)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L5288-L5301)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L72-L74)

### 代码实现与调用链

#### FOC_SetTorque：从dq到三相的完整路径
- 输入：Uq（dq参考电压）、电角度angle_el
- 处理步骤：
  1) 角度归一化与限幅
  2) Park逆变换：计算α, β
  3) Clark逆变换：计算Ua, Ub, Uc
  4) 占空比约束与PWM设置
- 关键实现位置：
  - Park逆变换：[foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L72-L74)
  - Clark逆变换：[foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L76-L82)
  - PWM设置：[foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)

```mermaid
flowchart TD
Start(["进入 FOC_SetTorque"]) --> Normalize["角度归一化"]
Normalize --> ParkInv["Park逆变换<br/>Id/Iq->α,β"]
ParkInv --> ClarkInv["Clark逆变换<br/>α,β->Ua,Ub,Uc"]
ClarkInv --> Constrain["占空比限幅"]
Constrain --> PWMSet["设置PWM比较值"]
PWMSet --> End(["返回"])
```

**图表来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)

#### 电角度计算与传感器绑定
- 闭环电角度：angle_el = dir·pp·θ_sensor - zero_electric_angle
- 传感器接口通过HAL层绑定，支持多传感器实例
- 关键实现位置：
  - 电角度计算：[foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L29-L34)
  - HAL绑定：[foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L29-L34)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)

#### 三角函数实现与精度
- 浮点版本：arm_sin_cos_f32，基于查表+线性插值，范围外输入会做额外调整
- 定点版本：arm_sin_cos_q31，输入为缩放整型，映射[-180°,180°]
- 在Park/Clark变换中作为cosθ与sinθ使用

**章节来源**
- [arm_sin_cos_f32.c](file://Drivers/CMSIS/DSP/Source/ControllerFunctions/arm_sin_cos_f32.c#L36-L64)
- [arm_sin_cos_q31.c](file://Drivers/CMSIS/DSP/Source/ControllerFunctions/arm_sin_cos_q31.c#L41-L74)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L5134-L5188)

### 类与接口关系

```mermaid
classDiagram
class FOC_T {
+TIM_HandleTypeDef* tim
+float pwm_period
+float voltage_power_supply
+float voltage_limit
+float shaft_angle
+float open_loop_timestamp
+float zero_electric_angle
+float u_alpha
+float u_beta
+float u_a
+float u_b
+float u_c
+float dc_a
+float dc_b
+float dc_c
+int dir
+int pp
+Sensor_Update()
+Sensor_GetOnceAngle()
+Sensor_GetAngle()
+Sensor_GetVelocity()
}
class FOC_API {
+FOC_Closeloop_Init()
+FOC_AlignmentSensor()
+FOC_SetVoltageLimit()
+FOC_CloseloopElectricalAngle()
+FOC_SetTorque()
+FOC_SensorUpdate()
+FOC_Bind_SensorUpdate()
+FOC_Bind_SensorGetOnceAngle()
+FOC_Bind_SensorGetAngle()
+FOC_Bind_SensorGetVelocity()
}
class HAL_API {
+FOC_HAL_InitA()
+FOC_HAL_InitB()
}
FOC_API --> FOC_T : "管理"
HAL_API --> FOC_T : "绑定传感器接口"
```

**图表来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L38)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L177)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h#L13-L14)

**章节来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L38)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L177)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h#L13-L14)

## 依赖关系分析
- FOC控制层依赖HAL层提供的传感器接口，HAL层依赖AS5600驱动
- 控制层在闭环场景下依赖三角函数库进行角度变换
- 控制层在测试场景下依赖低通滤波与PID算法

```mermaid
graph LR
FOC["foc.c/h"] --> HAL["foc_hal.c/h"]
HAL --> AS5600["AS5600 驱动"]
FOC --> ARM_MATH["arm_math.h"]
FOC --> LPF["lowpass_filter.h"]
FOC --> PID["pid.h"]
```

**图表来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4929-L5351)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4929-L5351)

## 性能考虑
- 三角函数查表与线性插值
  - 浮点版本arm_sin_cos_f32在范围外输入时会额外处理，建议在上层控制逻辑中先做角度归一化，减少查表开销
  - 定点版本arm_sin_cos_q31适合资源受限环境，注意输入缩放与饱和处理
- Park/Clark变换
  - 浮点实现简单直观；若需更高性能，可结合定点实现与查表cos/sin
  - 注意中间乘积累加的溢出与饱和行为，必要时引入临时变量或使用库提供的Q31版本
- PWM更新频率
  - 通过FOC_SetVoltageLimit与占空比约束避免过冲，提高系统稳定性
- 传感器更新
  - HAL层统一管理传感器更新，确保FOC主循环读取最新角度/速度

**章节来源**
- [arm_sin_cos_f32.c](file://Drivers/CMSIS/DSP/Source/ControllerFunctions/arm_sin_cos_f32.c#L36-L64)
- [arm_sin_cos_q31.c](file://Drivers/CMSIS/DSP/Source/ControllerFunctions/arm_sin_cos_q31.c#L41-L74)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L5134-L5188)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)

## 故障排除指南
- 电角度异常
  - 现象：FOC_CloseloopElectricalAngle输出跳变或不连续
  - 排查：确认传感器接口是否正确绑定，角度归一化函数是否被调用
  - 参考：[foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L19-L34)
- PWM占空比异常
  - 现象：三相输出不对称或死区异常
  - 排查：检查FOC_SetVoltageLimit与占空比约束逻辑，确认PWM周期参数
  - 参考：[foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)
- 闭环控制抖动
  - 现象：速度/位置控制不稳定
  - 排查：检查低通滤波器时间常数与PID参数，确认传感器噪声抑制
  - 参考：[foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33), [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15), [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- 变换数值问题
  - 现象：Park/Clark逆变换后出现数值溢出或精度不足
  - 排查：优先使用arm_park_q31/arm_clarke_q31，或在浮点实现中检查中间结果范围
  - 参考：[arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L5191-L5235), [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4982-L5014)

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L19-L48)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4982-L5235)

## 结论
本项目在FOC控制框架中完整实现了从dq到三相的逆变换链路，结合CMSIS-DSP的标准变换与三角函数库，提供了高可移植性的嵌入式实现。通过HAL层抽象传感器接口，配合低通滤波与PID控制，可在STM32等平台上稳定运行。工程实践中应重视角度归一化、三角函数查表与定点运算的溢出处理，以及PWM占空比的实时约束，以获得更优的动态响应与鲁棒性。