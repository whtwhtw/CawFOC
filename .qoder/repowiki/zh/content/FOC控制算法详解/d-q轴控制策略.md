# d-q轴控制策略

<cite>
**本文引用的文件**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c)
- [freertos.c](file://Core/Src/freertos.c)
- [README.md](file://README.md)
</cite>

## 目录
1. [引言](#引言)
2. [项目结构](#项目结构)
3. [核心组件](#核心组件)
4. [架构总览](#架构总览)
5. [详细组件分析](#详细组件分析)
6. [依赖关系分析](#依赖关系分析)
7. [性能考量](#性能考量)
8. [故障排查指南](#故障排查指南)
9. [结论](#结论)
10. [附录](#附录)

## 引言
本文件围绕d-q轴控制策略进行系统化技术说明，重点解释：
- d轴与q轴电流的物理意义与控制目标
- 转矩控制与磁通控制的实现原理
- Uq与Ud参考电压的计算与调节策略
- FOC_SetTorque函数的实现逻辑与参数配置
- PI控制器设计与参数整定方法
- 磁场削弱与弱磁控制策略
- 最大转矩每安培控制（MTPA）的实现思路
- 控制参数设置示例与调试方法

本项目采用FOC框架，结合Park/Clark逆变换、闭环电角度获取、PID速度/位置控制以及低通滤波等模块，形成从传感器到PWM输出的完整闭环控制链路。

## 项目结构
FOC控制相关代码位于CAW-PACKAGES/ControlSystem/FOC目录，算法库位于CAW-PACKAGES/Algorithm，实时任务位于Core/Src/freertos.c。整体结构如下：

```mermaid
graph TB
subgraph "FOC控制层"
FOC["foc.c/.h<br/>FOC主控与变换"]
HAL["foc_hal.c/.h<br/>传感器绑定与初始化"]
TEST["foc_test.c/.h<br/>测试与控制示例"]
end
subgraph "算法库"
PID["pid.c/.h<br/>PID控制器"]
LPF["lowpass_filter.c/.h<br/>一阶低通滤波"]
end
subgraph "应用层"
RTOS["freertos.c<br/>任务与参数初始化"]
end
HAL --> FOC
TEST --> FOC
TEST --> PID
TEST --> LPF
RTOS --> TEST
RTOS --> HAL
```

图表来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L1-L51)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h#L1-L16)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h#L1-L18)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L1-L70)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L1-L28)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L1-L56)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L1-L20)
- [freertos.c](file://Core/Src/freertos.c#L143-L202)

章节来源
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
- [freertos.c](file://Core/Src/freertos.c#L143-L202)

## 核心组件
- FOC主控与变换：负责电角度获取、Park/Clark逆变换、PWM输出设置与电压限制。
- 传感器抽象：通过函数指针绑定外部传感器（如AS5600），支持更新、单圈角度、累计角度与速度读取。
- PID控制器：提供P/I/D计算、输出斜坡限制与积分限幅，适配速度/位置控制。
- 低通滤波器：对传感器速度进行平滑，抑制高频噪声。
- 测试与示例：提供开环/闭环速度控制、闭环位置/力矩控制的调用示例。

章节来源
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L38)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L55-L83)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L17-L41)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L24-L56)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h#L14-L17)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L13-L46)

## 架构总览
FOC闭环控制流程概览如下：

```mermaid
sequenceDiagram
participant App as "应用任务"
participant Test as "测试接口"
participant FOC as "FOC主控"
participant HAL as "传感器HAL"
participant PID as "PID控制器"
participant LPF as "低通滤波"
participant PWM as "PWM输出"
App->>Test : "设置目标速度/角度"
Test->>HAL : "读取速度/角度/单圈角"
HAL-->>Test : "返回传感器数据"
Test->>LPF : "滤波速度信号"
LPF-->>Test : "返回平滑速度"
Test->>PID : "计算误差并输出Uq"
PID-->>Test : "返回控制量"
Test->>FOC : "FOC_SetTorque(Uq, angle_el)"
FOC->>FOC : "Park逆变换(Uq, angle_el)->Ualpha,Ubeta"
FOC->>FOC : "Clark逆变换(Ualpha,Ubeta)->Ua,Ub,Uc"
FOC->>PWM : "设置占空比并输出PWM"
```

图表来源
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L24-L33)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L17-L25)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L24-L56)

## 详细组件分析

### d-q轴电流与参考电压的物理意义
- d轴（直轴/磁链轴）：与转子磁链对齐，主要影响磁通与磁链大小。在恒磁通控制中通常使Id保持给定值；在弱磁控制中可引入负的d轴电流以削弱磁链。
- q轴（交轴/转矩轴）：与磁链正交，主要产生电磁转矩。转矩与dq电流关系近似为T ∝ Ke·Id + 2·(psip·Iq)（忽略常数项），在恒磁通条件下，转矩近似与Iq成正比。
- 参考电压Ud/Uq：在dq旋转坐标系中，Ud与Uq分别对应d/q轴参考电压。实际三相电压通过Park逆变换与Clark逆变换映射到三相空间，再经占空比转换为PWM输出。

章节来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)

### 转矩控制与磁通控制实现原理
- 转矩控制：在闭环场景下，速度或位置环输出作为内层电流环的参考，即给出Uq参考值，Id参考通常设为0（恒磁通）。通过Park逆变换将dq参考转换为αβ，再经Clark逆变换得到三相参考电压，最终驱动PWM。
- 磁通控制：通过控制Id维持磁通水平。在某些应用中，Id可能不为0，此时需同时考虑Id对磁通与转矩的耦合影响。

章节来源
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L24-L33)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)

### Uq与Ud参考电压的计算与调节策略
- Uq计算：速度/位置环PID输出作为Uq参考，经限幅后送入FOC_SetTorque。
- Ud策略：在本实现中，Ud被设定为0，以简化控制并实现恒磁通；若需要弱磁控制，可在更高层引入Id参考，从而计算对应的Ud。
- 电压限制：FOC_SetTorque与FOC_SetVoltageLimit共同保证输出电压不超过电源电压的一半与设定上限。

章节来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L109-L115)

### FOC_SetTorque函数实现逻辑与参数配置
- 输入参数
  - Uq：q轴参考电压（由外环PID输出）
  - angle_el：电角度（FOC_CloseloopElectricalAngle返回）
- 处理流程
  - 对Uq进行限幅，防止过压
  - angle_el归一化至[0, 2π)
  - Park逆变换：将Uq与angle_el映射到αβ参考电压
  - Clark逆变换：将αβ转换为三相参考电压Ua/Ub/Uc
  - 占空比计算与PWM输出设置，受电压限制保护
- 参数配置要点
  - 电源电压与电压限制：通过FOC_Closeloop_Init与FOC_SetVoltageLimit设置
  - 极对数pp与方向dir：影响电角度计算
  - PWM周期：由定时器周期决定占空比

```mermaid
flowchart TD
Start(["进入 FOC_SetTorque"]) --> ClampUq["限幅 Uq 到 [-Vs/2, Vs/2]"]
ClampUq --> SetUd["设置 Ud=0恒磁通"]
SetUd --> Normalize["angle_el 归一化到 [0,2π)"]
Normalize --> ParkInv["Park逆变换：计算 Ualpha,Ubeta"]
ParkInv --> ClarkInv["Clark逆变换：计算 Ua,Ub,Uc"]
ClarkInv --> Vlim["按电源电压限幅三相电压"]
Vlim --> Duty["计算占空比并限幅到 [0,1]"]
Duty --> PWM["写入PWM比较寄存器"]
PWM --> End(["结束"])
```

图表来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)

章节来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L38)

### PI控制器设计与参数整定
- 结构与特性
  - Tustin离散积分，防止积分饱和
  - 输出斜坡限制，抑制加速度突变
  - 时间步长自适应（异常时回退为1ms）
- 设计步骤
  - 先确定带宽与稳定裕度，选择P增益
  - 逐步引入I增益消除静差，注意积分限幅与斜坡限制
  - D项按需启用，一般速度控制以P+I为主
- 参数示例
  - 速度环：P=2，I=0（示例中为演示目的，实际应根据系统响应调整）
  - 位置环：P=0.1（示例中为演示目的）

```mermaid
classDiagram
class PID_T {
+p : float
+i : float
+d : float
+output_ramp : float
+limit : float
-prev_error : float
-prev_output : float
-prev_integral : float
-prev_timestamp : unsigned long
+PID_Init(P,I,D,ramp,limit)
+PID_Set(P,I,D,ramp)
+PID_Calc(error) float
}
```

图表来源
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L14-L63)

章节来源
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)
- [freertos.c](file://Core/Src/freertos.c#L143-L144)

### 磁场削弱与弱磁控制策略
- 基本思想：在高转速区域，为避免逆变器直流侧电压裕度不足，通过在d轴注入负电流（Id<0）来降低气隙磁链，从而允许更高的q轴电流（Iq）以维持转矩。
- 在本实现中，Ud默认为0，未直接体现Id的主动调节。若需实现弱磁，可在外环增加Id参考生成逻辑，并将Id与Ud耦合计算后送入FOC主控。

章节来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)

### 最大转矩每安培控制（MTPA）实现原理
- MTPA目标：在给定电流幅值下最大化电磁转矩，优化效率与电流利用率。
- 实现思路
  - 在恒磁通控制基础上，引入Id与Iq的耦合关系，使Id在一定范围内非零，以补偿磁阻转矩
  - 通过查表或解析模型预先计算最优Id/Iq比值，或在线迭代求解
  - 将MTPA参考与速度/位置环输出组合，形成复合参考
- 注意事项：MTPA通常与弱磁协同工作，需综合考虑磁链限制与电压空间矢量约束。

（本节为概念性说明，不直接分析具体源码文件）

### 控制参数设置示例与调试方法
- 示例设置（来自任务初始化）
  - FOC初始化：定时器句柄、PWM周期、电源电压、方向、极对数
  - 电压限制：设置为低于电源电压的安全值
  - PID初始化：速度环与位置环参数（示例中P较大，I为0，用于演示）
  - 低通滤波：时间常数设置
- 调试步骤
  - 零位校准：先执行传感器零位对齐，确保电角度基准正确
  - 速度环调试：先以P控制验证系统响应，再逐步加入I消除静差
  - 位置环调试：观察超调与稳态误差，适当减小P或引入微分
  - 电压限制：逐步提高至接近电源电压的一半，观察是否出现过压保护
  - 弱磁/磁链：若需高转速强转矩，评估是否需要引入Id参考与Ud耦合

章节来源
- [freertos.c](file://Core/Src/freertos.c#L171-L195)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L24-L33)
- [README.md](file://README.md#L57-L96)

## 依赖关系分析
- FOC主控依赖传感器抽象（函数指针）、定时器PWM输出与电源电压信息
- 测试层依赖PID与低通滤波器，形成速度/位置控制闭环
- HAL层封装传感器访问，便于替换不同传感器

```mermaid
graph LR
HAL["foc_hal.c"] --> FOC["foc.c"]
TEST["foc_test.c"] --> FOC
TEST --> PID["pid.c"]
TEST --> LPF["lowpass_filter.c"]
RTOS["freertos.c"] --> TEST
RTOS --> HAL
```

图表来源
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L107)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L24-L33)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L14-L24)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L10-L14)
- [freertos.c](file://Core/Src/freertos.c#L171-L195)

章节来源
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L34-L37)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L24-L33)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L14-L24)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L10-L14)
- [freertos.c](file://Core/Src/freertos.c#L171-L195)

## 性能考量
- 采样与调度：控制循环周期建议与传感器更新频率匹配，避免过采样或欠采样
- 数值稳定性：PID积分项采用Tustin公式并限幅，防止积分饱和；输出斜坡限制抑制突变
- 电压利用率：合理设置电压限制，避免过压导致死区或开关损耗增大
- 传感器噪声：使用低通滤波平滑速度信号，提升速度环鲁棒性

（本节为通用指导，不直接分析具体源码文件）

## 故障排查指南
- 无法启动或无PWM输出
  - 检查FOC初始化参数（定时器、PWM周期、电源电压、方向、极对数）
  - 确认HAL绑定的传感器函数指针已正确设置
- 电角度异常或零位不准
  - 执行传感器零位对齐流程，确认零电角度计算与写入
- 速度/位置环不稳定
  - 降低P或增大I，检查积分限幅与输出斜坡限制
  - 检查滤波器时间常数与采样周期
- 过压/欠压告警
  - 提高电压限制至安全范围，或降低目标转矩/速度

章节来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L95-L107)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L37-L55)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L32-L40)

## 结论
本项目提供了清晰的d-q轴控制框架：通过FOC主控完成Park/Clark逆变换与PWM输出，配合PID与低通滤波实现闭环速度/位置控制。在恒磁通策略下，Ud默认为0，Uq由外环PID生成；若需弱磁与MTPA，可在现有框架上扩展Id参考与耦合控制，以兼顾高转速与高效率。

（本节为总结性内容，不直接分析具体源码文件）

## 附录
- 参考资料链接（见README）
  - Park变换：https://zhuanlan.zhihu.com/p/614244367
  - Clark变换：https://zhuanlan.zhihu.com/p/613996592
  - DengFoc：http://dengfoc.com/#/
  - SimpleFOC中文：http://simplefoc.cn/#/

章节来源
- [README.md](file://README.md#L87-L96)