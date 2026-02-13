# FOC理论基础与数学原理

<cite>
**本文档引用的文件**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h)
- [README.md](file://README.md)
</cite>

## 目录
1. [引言](#引言)
2. [项目结构](#项目结构)
3. [核心组件](#核心组件)
4. [架构总览](#架构总览)
5. [详细组件分析](#详细组件分析)
6. [依赖关系分析](#依赖关系分析)
7. [性能考虑](#性能考虑)
8. [故障排查指南](#故障排查指南)
9. [结论](#结论)
10. [附录](#附录)

## 引言
本文件面向希望深入理解磁场定向控制（Field Oriented Control, FOC）理论与实践的读者，结合仓库中的FOC实现，系统阐述以下内容：
- FOC基本概念与控制原理
- 同步旋转坐标系（d-q坐标系）的建立过程与物理意义
- 如何通过坐标变换实现转矩与磁通的解耦控制
- FOC控制策略的优势与适用场景
- 数学模型、坐标变换原理与控制算法的理论基础
- 结合工程实践的示例与流程图，帮助读者把握FOC控制的本质

## 项目结构
该项目采用模块化组织方式，FOC控制算法位于CAW-PACKAGES/ControlSystem/FOC目录，传感器驱动位于Drivers，控制算法工具（如PID、低通滤波）位于Algorithm，测试示例位于FOC子目录。

```mermaid
graph TB
subgraph "FOC控制层"
FOC["foc.c/.h<br/>FOC主控算法"]
FOC_HAL["foc_hal.c/.h<br/>传感器绑定与初始化"]
FOC_TEST["foc_test.c/.h<br/>闭环测试与控制示例"]
end
subgraph "传感器层"
AS5600["as5600.c/.h<br/>AS5600磁编码器驱动"]
end
subgraph "控制算法库"
PID["pid.c/.h<br/>PID控制器"]
LPF["lowpass_filter.c/.h<br/>低通滤波器"]
end
subgraph "数学库"
ARM_MATH["arm_math.h<br/>Clarke/Park变换接口"]
end
FOC --> FOC_HAL
FOC_HAL --> AS5600
FOC_TEST --> FOC
FOC_TEST --> PID
FOC_TEST --> LPF
FOC --> ARM_MATH
```

图表来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L1-L116)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L1-L70)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L1-L56)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4929-L5331)

章节来源
- [README.md](file://README.md#L1-L96)

## 核心组件
- FOC主控算法：负责角度计算、电压设定、PWM输出、传感器绑定与初始化等。
- 传感器驱动：提供AS5600磁编码器的角度、速度与累计角度读取与更新。
- 控制算法工具：PID控制器与低通滤波器，用于速度/位置闭环控制。
- 数学库：提供Clarke与Park变换的浮点实现，支撑FOC坐标变换。

章节来源
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L51)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L177)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L17-L37)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L28)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L20)

## 架构总览
FOC控制的核心在于将三相静止坐标系下的电流分解为两相同步旋转坐标系（dq）上的直轴（d）与交轴（q）分量，利用d轴控制磁通、q轴控制转矩，从而实现解耦控制。本项目通过以下步骤实现：
- 传感器采集单圈与累计角度，计算电角度
- 通过Park逆变换将dq电压映射到两相静止坐标系（αβ）
- 通过Clarke逆变换将αβ电压映射到三相（ABC）
- 限幅与占空比换算后输出PWM

```mermaid
sequenceDiagram
participant Test as "测试入口"
participant FOC as "FOC主控"
participant HAL as "FOC_HAL"
participant ENC as "AS5600编码器"
participant MATH as "数学库"
Test->>FOC : 初始化FOC参数
Test->>HAL : 绑定传感器函数
HAL->>ENC : 初始化I2C与读取角度
loop 控制循环
Test->>FOC : 设置目标转矩/Uq与电角度
FOC->>ENC : 读取单圈/累计角度
FOC->>FOC : 计算电角度与归一化
FOC->>MATH : Park逆变换(αβ)
FOC->>MATH : Clarke逆变换(ABC)
FOC-->>Test : PWM输出
end
```

图表来源
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L13-L46)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L64-L116)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4929-L5331)

## 详细组件分析

### FOC主控算法（foc.c/.h）
- 角度计算
  - 开环电角度：shaft_angle与极对数直接相乘
  - 闭环电角度：方向、极对数、单圈角度与零电角度校准值共同决定
- 电压设定与坐标变换
  - 通过Park逆变换将q轴电压映射到αβ坐标
  - 通过Clarke逆变换将αβ坐标映射到三相（ABC）
- PWM输出
  - 对输出电压限幅后换算为占空比，调用HAL设置比较值

```mermaid
flowchart TD
Start(["进入FOC_SetTorque"]) --> ClampUq["限幅Uq到±(电源/2)"]
ClampUq --> NormalizeAngle["归一化电角度"]
NormalizeAngle --> ParkInv["Park逆变换: αβ = f(Uq, θe)"]
ParkInv --> ClarkeInv["Clarke逆变换: ABC = g(αβ)"]
ClarkeInv --> ConstrainVolt["对ABC电压限幅"]
ConstrainVolt --> DutyCycle["换算占空比"]
DutyCycle --> SetPWM["设置PWM比较值"]
SetPWM --> End(["返回"])
```

图表来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)

章节来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L18-L83)
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L51)

### 传感器与HAL层（foc_hal.c/.h + as5600.c/.h）
- HAL层负责将AS5600的API绑定到FOC的函数指针，包括单圈角度、累计角度、速度与更新函数
- AS5600提供原始角度读取、单圈弧度转换、累计角度与速度计算，并处理360°跳变与时间戳异常

```mermaid
classDiagram
class AS5600_T {
+I2C_HandleTypeDef* i2c_ins
+float prev_angle
+unsigned long prev_angle_ts
+float rotation_offset
+float vel_rotation_offset
+float vel_prev_angle
+unsigned long vel_prev_angle_ts
+AS5600_Init()
+AS5600_GetRawAngle()
+AS5600_GetOnceAngle()
+AS5600_GetAngle()
+AS5600_Update()
+AS5600_GetVelocity()
}
class FOC_HAL {
+FOC_HAL_InitA()
+FOC_HAL_InitB()
}
AS5600_T <.. FOC_HAL : "被绑定到FOC函数指针"
```

图表来源
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L17-L37)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L23-L116)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h#L11-L16)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)

章节来源
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L17-L41)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L64-L116)

### 测试与闭环控制（foc_test.c/.h + pid.c/.h + lowpass_filter.c/.h）
- 开环速度控制：基于时间步长累加shaft_angle，按目标速度设置Uq与电角度
- 闭环速度/位置控制：使用PID调节误差，配合低通滤波抑制噪声，再通过FOC_SetTorque输出

```mermaid
sequenceDiagram
participant App as "应用循环"
participant Test as "测试函数"
participant PID as "PID控制器"
participant FOC as "FOC主控"
participant ENC as "编码器"
App->>Test : 调用闭环速度/位置测试
Test->>ENC : 读取速度/角度
Test->>PID : 计算误差并更新PID
PID-->>Test : 输出控制量
Test->>FOC : 设置Uq与电角度
FOC-->>App : PWM输出
```

图表来源
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L13-L46)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L24-L56)

章节来源
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L13-L46)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L28)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L14-L63)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L20)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L10-L56)

### 数学模型与坐标变换（arm_math.h + 实现细节）
- Clarke变换：将三相静止坐标系（a,b,c）投影到两相静止坐标系（α,β），满足Ia+Ib+Ic=0时仅需Ia,Ib即可求解Iα,Iβ
- Park变换：将两相静止坐标系（α,β）旋转到与转子磁链对齐的同步旋转坐标系（d,q），d轴对齐磁链，q轴正交于d轴
- 逆变换：Park逆与Clarke逆用于从dq/αβ映射回三相（ABC）

```mermaid
flowchart TD
ABC["三相静止坐标系(a,b,c)"] --> CLARKE["Clarke变换: (a,b) -> (α,β)"]
CLARKE --> PARK["Park变换: (α,β) -> (d,q)"]
PARK --> dq["同步旋转坐标系(d,q)"]
dq --> INV_PARK["Park逆变换: (d,q) -> (α,β)"]
INV_PARK --> INV_CLARKE["Clarke逆变换: (α,β) -> (a,b,c)"]
INV_CLARKE --> ABC
```

图表来源
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4929-L5331)

章节来源
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4929-L5331)

## 依赖关系分析
- FOC主控依赖数学库的Clarke/Park逆变换接口
- HAL层依赖AS5600驱动，提供角度与速度
- 测试层依赖PID与低通滤波器，实现闭环控制
- 所有模块通过函数指针解耦，便于替换传感器与控制策略

```mermaid
graph LR
FOC["foc.c"] --> ARM["arm_math.h"]
FOC --> HAL["foc_hal.c"]
HAL --> AS5600["as5600.c"]
TEST["foc_test.c"] --> FOC
TEST --> PID["pid.c"]
TEST --> LPF["lowpass_filter.c"]
```

图表来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L8-L10)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L10-L12)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L1-L3)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L8-L11)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L1-L8)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L1-L8)

章节来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L8-L10)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L10-L12)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L8-L11)

## 性能考虑
- 采样与时间戳：PID与低通滤波均基于HAL时间戳计算Δt，异常时间差会触发保护逻辑
- 限幅与斜率限制：FOC输出与PID输出均有限幅与输出斜率限制，避免过冲与硬件冲击
- 传感器更新：建议在固定周期内调用传感器更新函数，保证角度与速度连续性
- PWM分辨率：占空比换算受电源电压与PWM周期影响，需根据硬件参数合理配置

## 故障排查指南
- 无法启动或无PWM输出
  - 检查FOC初始化参数（定时器、周期、电源电压、极对数、方向）
  - 确认HAL绑定的传感器函数是否正确初始化
- 速度/位置控制不稳定
  - 检查PID参数与输出限幅设置
  - 使用低通滤波器平滑速度反馈
- 角度跳变或零位不准确
  - 执行零电角度校准流程，确保传感器更新与电角度归一化
  - 关注AS5600的360°跳变处理与时间戳异常处理

章节来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L107)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L24-L33)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L81-L116)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L14-L63)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L24-L56)

## 结论
本项目以清晰的模块划分实现了FOC的核心流程：传感器角度获取、电角度计算、dq解耦控制、坐标变换与PWM输出。通过PID与低通滤波的闭环设计，可在不同工况下实现稳定的速度/位置控制。理解d-q坐标系的建立与Clarke/Park变换的数学本质，有助于进一步优化控制参数与鲁棒性。

## 附录

### 同步旋转坐标系（d-q）的建立与物理意义
- d轴：与转子磁链对齐，用于控制磁通
- q轴：与d轴正交，用于控制转矩
- 通过Park变换将三相静止坐标系下的电流/电压投影到d-q，实现解耦控制

章节来源
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L5134-L5156)

### FOC控制策略优势与适用场景
- 优势
  - 解耦性强：d-q解耦使磁通与转矩独立控制
  - 调速范围宽：适用于恒转矩区与弱磁区
  - 效率较高：在额定工况下可获得良好效率
- 适用场景
  - 高精度调速与高性能伺服
  - 需要快速动态响应的应用
  - 对效率与功率因数有要求的场合

章节来源
- [README.md](file://README.md#L23-L31)