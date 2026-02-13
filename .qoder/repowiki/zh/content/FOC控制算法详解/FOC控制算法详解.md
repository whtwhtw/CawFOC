# FOC控制算法详解

<cite>
**本文引用的文件**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c)
- [main.c](file://Core/Src/main.c)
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
本文件面向希望深入理解并应用磁场定向控制（Field Oriented Control, FOC）的工程师与研究者，系统梳理仓库中FOC算法的实现与使用方式。内容涵盖FOC基本原理、Park/Clark变换、电角度计算、dq轴控制与PWM输出、核心数据结构与参数配置、典型控制流程（开环/闭环速度、位置控制）、性能优化建议以及常见问题排查。文中所有技术细节均基于仓库源码进行解析，并提供可追溯的“章节来源”与“图示来源”。

## 项目结构
本项目采用模块化组织，FOC相关逻辑集中在CAW-PACKAGES/ControlSystem/FOC目录，配合独立的算法模块（PID、低通滤波）与传感器驱动（AS5600磁编码器）。顶层README提供了使用示例与参考链接。

```mermaid
graph TB
subgraph "FOC控制层"
FOC["foc.c/.h<br/>FOC算法与接口"]
HAL["foc_hal.c/.h<br/>传感器绑定与初始化"]
TEST["foc_test.c/.h<br/>测试用例速度/位置"]
end
subgraph "算法库"
PID["pid.c/.h<br/>PID控制器"]
LPF["lowpass_filter.c/.h<br/>一阶低通滤波"]
end
subgraph "传感器驱动"
AS5600["as5600.c/.h<br/>AS5600磁编码器"]
end
subgraph "硬件抽象"
TIM["STM32定时器PWM输出"]
end
FOC --> HAL
HAL --> AS5600
TEST --> FOC
TEST --> PID
TEST --> LPF
FOC --> TIM
```

**图示来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L1-L70)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L1-L56)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L1-L116)

**章节来源**
- [README.md](file://README.md#L1-L96)

## 核心组件
- FOC控制核心（foc.c/.h）
  - 提供FOC初始化、电角度计算、力矩指令下发、传感器校准、函数指针绑定等接口
  - 内部实现Park逆变换与Clark逆变换，将dq轴电压映射到三相电压并驱动PWM输出
- HAL层（foc_hal.c/.h）
  - 将FOC与具体传感器（AS5600）对接，提供两路传感器初始化与数据绑定
- 测试用例（foc_test.c/.h）
  - 提供开环速度控制、闭环速度控制（带低通滤波与PID）、闭环位置控制（带PID）示例
- 算法库（pid.c/.h、lowpass_filter.c/.h）
  - PID控制器（含输出斜率限制、积分抗饱和）
  - 一阶低通滤波器（自适应时间步长处理）
- 传感器驱动（as5600.c/.h）
  - AS5600磁编码器读数、单圈角度、累计角度、速度计算与360°环绕处理

**章节来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L1-L51)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h#L1-L16)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h#L1-L18)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L1-L28)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L1-L70)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L1-L20)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L1-L56)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L1-L37)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L1-L116)

## 架构总览
FOC控制的执行流从测试用例发起，经由FOC核心完成电角度计算与dq轴电压到三相电压的变换，再通过HAL层将PWM占空比写入定时器通道，最终驱动电机。

```mermaid
sequenceDiagram
participant Test as "测试用例"
participant FOC as "FOC核心"
participant HAL as "FOC HAL层"
participant ENC as "AS5600编码器"
participant TIM as "定时器PWM"
Test->>FOC : "初始化/设置参数"
Test->>HAL : "绑定传感器函数指针"
HAL->>ENC : "初始化I2C与读取角度"
Test->>Test : "调用闭环/开环控制函数"
Test->>FOC : "设置力矩(Uq)与电角度"
FOC->>FOC : "Park逆变换(dq->αβ)"
FOC->>FOC : "Clark逆变换(αβ->ABC)"
FOC->>TIM : "设置PWM比较值"
ENC-->>FOC : "反馈角度/速度"
```

**图示来源**
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L81-L116)

## 详细组件分析

### FOC核心数据结构与接口
- 关键字段
  - 定时器句柄与PWM周期：用于设置PWM占空比
  - 电源电压与电压限制：用于占空比归一化与限幅
  - 电角度与零位电角度：闭环电角度计算与传感器校准
  - dq轴电压与三相电压：Park/Clark变换中间态
  - 极对数与方向：影响电角度与速度方向
  - 传感器函数指针：封装角度、速度、更新等接口
- 主要接口
  - 初始化：设置定时器、PWM周期、电源电压、方向、极对数
  - 电角度计算：闭环电角度归一化
  - 力矩设置：根据Uq与电角度执行Park/Clark逆变换并输出PWM
  - 传感器校准：零位电角度标定
  - 函数指针绑定：将HAL层的传感器函数绑定到FOC句柄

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
```

**图示来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L38)

**章节来源**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L1-L51)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L107)

### 电角度计算与传感器校准
- 闭环电角度
  - 通过方向与极对数缩放单圈角度，并减去零位电角度，最后归一化到[0, 2π)
- 传感器校准
  - 施加固定Uq与特定电角度，延时后读取当前电角度作为零位基准，随后释放力矩

```mermaid
flowchart TD
Start(["进入校准"]) --> Apply["施加固定力矩Uq与目标电角度"]
Apply --> Delay["等待一段时间"]
Delay --> Measure["读取当前电角度作为零位基准"]
Measure --> Release["释放力矩"]
Release --> End(["完成"])
```

**图示来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L29-L34)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)

### Park逆变换与Clark逆变换
- Park逆变换（dq→αβ）
  - 输入：Uq、电角度
  - 输出：Uα、Uβ
- Clark逆变换（αβ→三相）
  - 输入：Uα、Uβ与中点电压（电源电压的一半）
  - 输出：三相电压Ua、Ub、Uc
- PWM输出
  - 对三相电压进行限幅与归一化，得到占空比并写入定时器通道

```mermaid
flowchart TD
Enter(["进入FOC_SetTorque"]) --> ClampUq["限幅Uq"]
ClampUq --> NormalizeAngle["归一化电角度"]
NormalizeAngle --> ParkInv["Park逆变换(dq->αβ)"]
ParkInv --> ClarkInv["Clark逆变换(αβ->ABC)"]
ClarkInv --> ClampVolt["限幅三相电压"]
ClampVolt --> NormalizeDuty["归一化占空比"]
NormalizeDuty --> SetPWM["写入定时器比较寄存器"]
SetPWM --> Exit(["返回"])
```

**图示来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)

### 闭环速度控制流程
- 读取传感器速度并经低通滤波
- PID计算产生力矩指令Uq
- 以当前闭环电角度作为dq轴电压角度
- 调用FOC_SetTorque输出PWM

```mermaid
sequenceDiagram
participant Loop as "控制循环"
participant FOC as "FOC核心"
participant ENC as "AS5600"
participant LPF as "低通滤波"
participant PID as "PID控制器"
Loop->>ENC : "读取速度"
ENC-->>LPF : "速度信号"
LPF-->>PID : "滤波后速度"
PID-->>Loop : "计算误差并输出Uq"
Loop->>FOC : "设置力矩Uq与电角度"
FOC-->>Loop : "PWM已更新"
```

**图示来源**
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L24-L56)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)

**章节来源**
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L1-L56)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L1-L70)

### 闭环位置控制流程
- 读取传感器累计角度
- PID计算产生力矩指令Uq
- 以当前闭环电角度作为dq轴电压角度
- 调用FOC_SetTorque输出PWM

```mermaid
sequenceDiagram
participant Loop as "控制循环"
participant FOC as "FOC核心"
participant ENC as "AS5600"
participant PID as "PID控制器"
Loop->>ENC : "读取角度"
ENC-->>Loop : "角度信号"
Loop->>PID : "计算误差"
PID-->>Loop : "输出Uq"
Loop->>FOC : "设置力矩Uq与电角度"
FOC-->>Loop : "PWM已更新"
```

**图示来源**
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L35-L46)

**章节来源**
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L35-L46)

### 开环速度控制流程
- 基于目标速度与时间步长更新机械角度
- 计算电角度=机械角度×极对数
- 设置最大力矩（或按比例）并输出PWM

```mermaid
flowchart TD
StartOL(["进入开环控制"]) --> CalcTs["计算时间步长"]
CalcTs --> UpdateShaft["更新机械角度"]
UpdateShaft --> CalcEle["计算电角度=极对数×机械角度"]
CalcEle --> SetTorque["设置最大力矩并输出PWM"]
SetTorque --> EndOL(["返回"])
```

**图示来源**
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L12-L21)

**章节来源**
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L12-L21)

### 传感器驱动（AS5600）
- 角度读取
  - 单圈角度：原始12位寄存器转换为弧度
  - 累计角度：结合旋转偏移量与上次角度，处理360°环绕
- 速度计算
  - 基于累计角度差与时间差计算角速度
- 更新函数
  - 检测角度跳变并修正旋转偏移，保证连续性

```mermaid
flowchart TD
ReadRaw["读取原始角度寄存器"] --> Convert["转换为弧度(单圈)"]
Convert --> UpdateState["更新上次角度与时间戳"]
UpdateState --> WrapCheck{"是否发生360°环绕?"}
WrapCheck --> |是| AdjustOffset["调整旋转偏移量"]
WrapCheck --> |否| KeepOffset["保持偏移量不变"]
AdjustOffset --> UpdateAccum["更新累计角度"]
KeepOffset --> UpdateAccum
UpdateAccum --> ComputeVel["计算速度(累计角度差/时间差)"]
ComputeVel --> Done(["完成"])
```

**图示来源**
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L81-L116)

**章节来源**
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L17-L27)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L64-L72)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L105-L116)

### HAL层绑定与初始化
- 提供两路传感器初始化（A/B）
- 将传感器的更新、单圈角度、累计角度、速度函数指针绑定至FOC句柄
- 通过I2C与AS5600通信

```mermaid
sequenceDiagram
participant App as "应用层"
participant HAL as "FOC HAL层"
participant AS as "AS5600"
participant FOC as "FOC核心"
App->>HAL : "FOC_HAL_InitA/B(...)"
HAL->>AS : "初始化I2C与设备"
HAL->>FOC : "绑定更新/角度/速度函数指针"
FOC-->>App : "可直接调用闭环电角度与力矩设置"
```

**图示来源**
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L23-L34)

**章节来源**
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h#L1-L16)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)

## 依赖关系分析
- FOC核心依赖
  - HAL层：定时器PWM输出
  - 传感器：角度/速度/更新函数指针
- HAL层依赖
  - AS5600驱动：I2C通信与角度/速度计算
- 测试用例依赖
  - PID控制器：速度/位置控制回路
  - 低通滤波：速度信号平滑

```mermaid
graph LR
FOC["foc.c"] --> HAL["foc_hal.c"]
HAL --> AS["as5600.c"]
TEST["foc_test.c"] --> FOC
TEST --> PID["pid.c"]
TEST --> LPF["lowpass_filter.c"]
FOC --> TIM["定时器PWM"]
```

**图示来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L1-L70)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L1-L56)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L1-L116)

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L1-L70)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L1-L56)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L1-L116)

## 性能考虑
- 采样与时间步长
  - PID与低通滤波内部均采用毫秒级时间戳计算Δt，并对异常Δt进行保护（默认1ms或直接重置状态）
- 输出斜率限制
  - PID支持输出变化率限制，避免控制量突变导致电流冲击
- 积分抗饱和
  - PID积分项限幅，防止积分风up
- 电压/占空比限幅
  - FOC在输出三相电压与占空比前进行限幅，避免过调制
- 传感器更新频率
  - 建议在控制循环中定期调用传感器更新函数，确保角度/速度最新

**章节来源**
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L24-L56)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)

## 故障排查指南
- 无法启动或无PWM输出
  - 检查定时器PWM通道是否正确开启，以及FOC初始化时的定时器句柄与周期参数
- 电机不转或转速异常
  - 确认传感器函数指针已绑定且传感器更新函数被周期调用
  - 校准零位电角度后再尝试闭环控制
- 速度波动大
  - 增大低通滤波时间常数或提高滤波采样频率
  - 调整PID参数，降低比例/积分增益
- 位置控制超调或振荡
  - 减小比例增益，必要时引入微分项；检查角度传感器的分辨率与安装间隙
- 360°环绕导致角度跳变
  - 确保AS5600更新函数被调用；检查阈值与偏移量逻辑是否生效

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.c](file://CAW-PACKAGES/Drivers/AS5600/as5600.c#L81-L116)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L46)

## 结论
本仓库提供了简洁而完整的FOC实现：清晰的FOC核心、可插拔的HAL层与传感器驱动、配套的PID与低通滤波算法，以及覆盖开环/闭环的速度与位置控制测试用例。通过合理配置参数（电源电压、极对数、方向、电压限制、PID与滤波参数）与正确的传感器校准流程，可在实际硬件上稳定运行FOC控制。建议在工程实践中持续优化采样与滤波策略，谨慎调节PID参数，并确保传感器更新的实时性与可靠性。

## 附录

### 参数配置清单与建议
- FOC初始化参数
  - 定时器句柄与PWM周期：确保与硬件一致
  - 电源电压：用于占空比归一化
  - 电压限制：防止过调制与过流
  - 方向与极对数：影响电角度与速度方向
- PID参数
  - 比例/积分/微分增益：先从P开始，逐步引入I/D
  - 输出斜率限制：避免电流突变
  - 输出限幅：与电源电压匹配
- 低通滤波
  - 时间常数：根据噪声与带宽需求选择
- 传感器校准
  - 在静止状态下施加固定力矩，记录零位电角度

**章节来源**
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L107)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L14-L24)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L10-L14)

### 使用示例（基于仓库示例）
- 初始化与校准
  - 初始化FOC、设置电压限制、绑定HAL与传感器、执行传感器校准
- 控制循环
  - 闭环速度/位置控制：读取传感器、滤波、PID计算、设置力矩、更新传感器
  - 开环速度控制：按目标速度与时间步长更新角度、计算电角度、设置力矩

**章节来源**
- [README.md](file://README.md#L57-L85)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L12-L46)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L107)