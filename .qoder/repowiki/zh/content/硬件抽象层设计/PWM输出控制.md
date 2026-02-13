# PWM输出控制

<cite>
**本文引用的文件**
- [Core/Src/tim.c](file://Core/Src/tim.c)
- [Core/Inc/tim.h](file://Core/Inc/tim.h)
- [Core/Inc/main.h](file://Core/Inc/main.h)
- [Core/Src/main.c](file://Core/Src/main.c)
- [Core/Src/freertos.c](file://Core/Src/freertos.c)
- [CAW-PACKAGES/ControlSystem/FOC/foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h)
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c)
- [Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h)
- [Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c)
- [Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c)
- [Drivers/CMSIS/DSP/Include/arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h)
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
本文件围绕FOC（磁场定向控制）系统中的PWM输出控制进行深入技术说明，重点覆盖以下方面：
- TIM定时器在FOC中的应用与配置
- PWM生成原理、中心对齐模式与载波频率
- 三相PWM输出的实现机制与互补PWM信号生成
- 占空比计算与电压空间矢量调制（Clarke/Park逆变换）
- 死区控制的作用与实现方法，防止上下桥臂直通
- PWM频率选择的权衡与性能影响
- 寄存器级配置要点与代码实现细节
- PWM输出精度与噪声抑制技术

## 项目结构
本项目采用分层模块化组织，涉及硬件抽象层（HAL）、底层驱动（LL）、控制算法（FOC）与实时调度（FreeRTOS）。与PWM输出直接相关的关键路径如下：
- 系统入口与PWM启动：main.c
- 定时器初始化与GPIO复用：Core/Src/tim.c、Core/Inc/tim.h
- PWM参数宏定义：Core/Inc/main.h
- FOC控制与PWM输出写入：CAW-PACKAGES/ControlSystem/FOC/foc.c、foc.h
- HAL与LL驱动：Drivers/STM32F4xx_HAL_Driver/*、Drivers/STM32F4xx_LL_Driver/*

```mermaid
graph TB
A["系统入口<br/>Core/Src/main.c"] --> B["定时器初始化<br/>Core/Src/tim.c"]
B --> C["HAL PWM启动<br/>Core/Src/main.c"]
C --> D["FOC控制循环<br/>Core/Src/freertos.c"]
D --> E["FOC计算与PWM写入<br/>CAW-PACKAGES/ControlSystem/FOC/foc.c"]
E --> F["HAL寄存器操作<br/>Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c"]
B --> G["LL时钟/死区/模式常量<br/>Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h"]
```

**图表来源**
- [Core/Src/main.c](file://Core/Src/main.c#L96-L107)
- [Core/Src/tim.c](file://Core/Src/tim.c#L31-L185)
- [Core/Src/freertos.c](file://Core/Src/freertos.c#L138-L177)
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L83)
- [Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1450-L1467)
- [Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h#L562-L582)

**章节来源**
- [Core/Src/main.c](file://Core/Src/main.c#L96-L107)
- [Core/Src/tim.c](file://Core/Src/tim.c#L31-L185)
- [Core/Inc/tim.h](file://Core/Inc/tim.h#L35-L46)
- [Core/Inc/main.h](file://Core/Inc/main.h#L60-L74)

## 核心组件
- 定时器与PWM生成
  - 使用TIM1与TIM8两套高级定时器，分别驱动A/B两路三相桥臂
  - 采用中心对齐（Center-Aligned）模式，形成三角波计数，一个完整周期需上行与下行两个半周期
  - 预分频与周期寄存器共同决定载波频率与分辨率
- FOC控制与PWM写入
  - 通过Park与Clark逆变换将dq坐标下的电压指令转换为三相瞬时电压
  - 将三相电压归一化为占空比后写入TIM比较寄存器，实现PWM输出
- 死区与保护
  - 当前配置中未启用死区时间（DeadTime），断电状态与空闲态策略按默认配置
  - 可通过扩展配置启用死区与刹车功能，以防止上下桥臂直通

**章节来源**
- [Core/Src/tim.c](file://Core/Src/tim.c#L46-L51)
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h#L562-L582)

## 架构总览
下图展示从系统启动到FOC控制与PWM输出的端到端流程。

```mermaid
sequenceDiagram
participant SYS as "系统入口<br/>main.c"
participant TIM as "定时器初始化<br/>tim.c"
participant HAL as "HAL PWM启动<br/>main.c"
participant RTOS as "任务调度<br/>freertos.c"
participant FOC as "FOC控制<br/>foc.c"
participant DRV as "HAL寄存器写入<br/>stm32f4xx_hal_tim.c"
SYS->>TIM : 调用MX_TIM1_Init/MX_TIM8_Init
TIM-->>SYS : 定时器与PWM通道配置完成
SYS->>HAL : 启动TIM通道PWM输出
HAL-->>SYS : PWM输出使能
RTOS->>FOC : 计算dq电压并转为三相电压
FOC->>DRV : 写入TIM比较寄存器占空比
DRV-->>FOC : PWM占空比生效
```

**图表来源**
- [Core/Src/main.c](file://Core/Src/main.c#L96-L107)
- [Core/Src/tim.c](file://Core/Src/tim.c#L31-L185)
- [Core/Src/freertos.c](file://Core/Src/freertos.c#L138-L177)
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L83)
- [Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1450-L1467)

## 详细组件分析

### TIM定时器与PWM生成
- 中心对齐模式与周期计数
  - 计数模式为中心对齐，周期由ARR决定，一个完整周期需上行与下行两个半周期
  - 周期与频率关系：周期 = CKTIM / (2 × PWM频率 × (PWM_PRSC + 1)）
- 预分频与周期
  - 预分频PWM_PRSC为0，实际分频系数为1；目标PWM频率15kHz
  - PWM_PERIOD = CKTIM / (2 × PWM_FREQ × (PWM_PRSC + 1))
- PWM通道与互补输出
  - 配置TIM1与TIM8的CH1/CH2/CH3，HAL库默认支持互补输出（CHxN）
  - GPIO复用映射至TIM1/8对应引脚，确保CHx与CHxN正确输出互补PWM

```mermaid
flowchart TD
Start(["进入MX_TIMx_Init"]) --> SetPRSC["设置预分频<br/>PWM_PRSC"]
SetPRSC --> SetMode["设置计数模式<br/>中心对齐"]
SetMode --> SetPeriod["设置周期<br/>PWM_PERIOD"]
SetPeriod --> SetClockDiv["设置时钟分频<br/>DIV2"]
SetClockDiv --> InitBase["HAL_TIM_Base_Init"]
InitBase --> PWMInit["HAL_TIM_PWM_Init"]
PWMInit --> ConfigCh["配置CH1/CH2/CH3<br/>PWM1模式"]
ConfigCh --> ConfigBDT["配置死区/刹车<br/>当前为禁用"]
ConfigBDT --> PostInit["HAL_TIM_MspPostInit<br/>GPIO复用"]
PostInit --> End(["完成"])
```

**图表来源**
- [Core/Src/tim.c](file://Core/Src/tim.c#L31-L185)
- [Core/Inc/main.h](file://Core/Inc/main.h#L71-L74)

**章节来源**
- [Core/Src/tim.c](file://Core/Src/tim.c#L46-L51)
- [Core/Inc/main.h](file://Core/Inc/main.h#L60-L74)

### 三相PWM输出与互补信号
- 互补PWM
  - TIM1/8的CHx与CHxN构成互补输出，可直接驱动半桥电路
  - HAL库默认开启互补输出，GPIO复用AF1(AF3)映射至PE9/11/13与PC6/7/8
- 输出使能
  - 系统启动阶段通过HAL_TIM_PWM_Start分别使能CH1/CH2/CH3
- 三相电压到占空比
  - FOC计算得到三相瞬时电压Ua/Ub/Uc，经限幅与归一化得到占空比dc_a/b/c
  - 通过__HAL_TIM_SET_COMPARE写入TIM比较寄存器，实现三相PWM输出

```mermaid
sequenceDiagram
participant FOC as "FOC计算<br/>foc.c"
participant TIM as "TIM比较寄存器"
participant OUT as "PWM输出引脚"
FOC->>FOC : 计算Ua/Ub/Uc
FOC->>FOC : 归一化为占空比dc_a/dc_b/dc_c
FOC->>TIM : 写入CH1比较值=dc_a×PWM_PERIOD
FOC->>TIM : 写入CH2比较值=dc_b×PWM_PERIOD
FOC->>TIM : 写入CH3比较值=dc_c×PWM_PERIOD
TIM-->>OUT : CH1/CH2/CH3互补PWM输出
```

**图表来源**
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)
- [Core/Src/main.c](file://Core/Src/main.c#L101-L107)

**章节来源**
- [Core/Src/tim.c](file://Core/Src/tim.c#L217-L261)
- [Core/Src/main.c](file://Core/Src/main.c#L101-L107)
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)

### 占空比计算与电压空间矢量调制
- 占空比计算
  - 占空比dc = max(0, min(U_phase / Udc, 1.0))
  - 通过__HAL_TIM_SET_COMPARE将dc×PWM_PERIOD写入TIM比较寄存器
- 电压空间矢量调制（FOC）
  - Park逆变换：将dq旋转坐标系下的电压Uq转换为两相静止坐标系下的Uα/Uβ
  - Clark逆变换：将三相瞬时电压Ua/Ub/Uc表达为与Uα/Uβ等价的形式，并叠加中点电压Udc/2
  - 该过程确保在任意电角度下，三相电压与期望磁链/转矩一致

```mermaid
flowchart TD
Uq_in["输入dq电压指令"] --> Normalize["限幅与归一化"]
Normalize --> Park["Park逆变换<br/>计算Uα/Uβ"]
Park --> Clark["Clark逆变换<br/>计算Ua/Ub/Uc"]
Clark --> DC["计算占空比dc=U/Udc"]
DC --> CMP["写入TIM比较寄存器"]
```

**图表来源**
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [Drivers/CMSIS/DSP/Include/arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L5135-L5156)

**章节来源**
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [Drivers/CMSIS/DSP/Include/arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4934-L4948)

### 死区控制与保护机制
- 死区作用
  - 在上下桥臂切换过程中插入死区时间，避免同一桥臂上下管同时导通导致直通短路
- 当前实现
  - 死区时间DeadTime设置为0，刹车与自动输出功能均处于禁用状态
- 扩展建议
  - 通过HAL_TIMEx_ConfigBreakDeadTime配置死区时间与刹车策略
  - 结合锁区（Lock Level）与OSSR/OSSI策略，确保安全停机与上电状态可控

```mermaid
flowchart TD
Start(["切换时刻"]) --> PreDead["上桥臂关断延时"]
PreDead --> DeadZone["死区时间<br/>DeadTime"]
DeadZone --> PostDead["下桥臂导通延时"]
PostDead --> End(["完成切换"])
```

**图表来源**
- [Core/Src/tim.c](file://Core/Src/tim.c#L91-L98)
- [Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c#L2012-L2042)

**章节来源**
- [Core/Src/tim.c](file://Core/Src/tim.c#L91-L98)
- [Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c#L2012-L2042)

### PWM频率选择与性能影响
- 频率与分辨率权衡
  - PWM频率越高，电流纹波越小，但开关损耗增大；同时需要更高的处理带宽
  - 中心对齐模式下，有效分辨率与周期成正比；提高频率需同步提升主频或降低预分频
- 参数关系
  - PWM_PERIOD = CKTIM / (2 × PWM频率 × (PWM_PRSC + 1))
  - 在固定CKTIM与PWM_PRSC条件下，频率越高，周期越小，可能影响定时器计数精度与中断/DMA负载

**章节来源**
- [Core/Inc/main.h](file://Core/Inc/main.h#L60-L74)
- [Core/Src/tim.c](file://Core/Src/tim.c#L46-L51)

### 寄存器配置要点与代码实现细节
- 关键寄存器与模式
  - 计数模式：中心对齐（CMS）
  - 时钟分频：DIV2
  - PWM模式：PWM1（上升沿触发）
  - 捕获/比较寄存器：CCR1/2/3用于占空比控制
- HAL接口
  - HAL_TIM_PWM_Start：使能通道输出
  - HAL_TIM_PWM_ConfigChannel：配置PWM模式与极性
  - __HAL_TIM_SET_COMPARE：写入比较值
- LL驱动
  - LL层提供计数模式、时钟分频、死区采样周期等常量与计算宏

**章节来源**
- [Core/Src/tim.c](file://Core/Src/tim.c#L72-L79)
- [Core/Src/main.c](file://Core/Src/main.c#L101-L107)
- [Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h#L562-L582)
- [Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1450-L1467)

### PWM精度与噪声抑制
- 精度控制
  - 提高PWM_PERIOD可提升分辨率；在不改变频率的前提下，可通过降低预分频或提高CKTIM实现
  - 使用中心对齐模式可改善低速段电流连续性
- 噪声抑制
  - 合理选择载波频率，平衡纹波与开关损耗
  - 采用死区与刹车策略，减少开通/关断过冲与振荡
  - 外围布局与滤波设计配合，降低电磁干扰

**章节来源**
- [Core/Inc/main.h](file://Core/Inc/main.h#L60-L74)
- [Core/Src/tim.c](file://Core/Src/tim.c#L91-L98)

## 依赖关系分析
- 组件耦合
  - main.c依赖tim.c进行定时器初始化与PWM启动
  - freertos.c通过foc.c调用FOC控制，间接依赖tim.c的PWM输出能力
  - foc.c依赖FOC头文件与数学库实现Park/Clark逆变换
- 外部依赖
  - HAL与LL驱动提供底层寄存器访问与模式常量
  - FreeRTOS提供任务调度与实时性保障

```mermaid
graph LR
main_c["Core/Src/main.c"] --> tim_c["Core/Src/tim.c"]
freertos_c["Core/Src/freertos.c"] --> foc_c["CAW-PACKAGES/ControlSystem/FOC/foc.c"]
foc_c --> hal_tim_c["Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c"]
tim_c --> ll_tim_h["Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h"]
foc_c --> arm_math_h["Drivers/CMSIS/DSP/Include/arm_math.h"]
```

**图表来源**
- [Core/Src/main.c](file://Core/Src/main.c#L96-L107)
- [Core/Src/tim.c](file://Core/Src/tim.c#L31-L185)
- [Core/Src/freertos.c](file://Core/Src/freertos.c#L138-L177)
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L83)
- [Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1450-L1467)
- [Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h#L562-L582)
- [Drivers/CMSIS/DSP/Include/arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4934-L4948)

**章节来源**
- [Core/Src/main.c](file://Core/Src/main.c#L96-L107)
- [Core/Src/tim.c](file://Core/Src/tim.c#L31-L185)
- [Core/Src/freertos.c](file://Core/Src/freertos.c#L138-L177)
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L83)

## 性能考量
- 载波频率与处理开销
  - 更高的PWM频率带来更小的电流纹波，但增加CPU与驱动电路的处理负担
- 分辨率与精度
  - 增大PWM_PERIOD可提升分辨率，但需综合考虑频率与外设资源
- 实时性
  - FOC控制循环与PWM更新需满足实时性要求，避免在高频中断中执行耗时操作

## 故障排查指南
- PWM无输出
  - 检查是否调用HAL_TIM_PWM_Start使能通道
  - 确认GPIO复用与端口已正确初始化
- 输出异常或抖动
  - 检查占空比是否超出范围（0~1.0），确认限幅逻辑
  - 核对FOC计算结果与电压限制设置
- 直通短路风险
  - 若计划启用死区，请使用HAL_TIMEx_ConfigBreakDeadTime配置DeadTime与刹车
  - 确保上下桥臂切换时序满足最小死区要求

**章节来源**
- [Core/Src/main.c](file://Core/Src/main.c#L101-L107)
- [Core/Src/tim.c](file://Core/Src/tim.c#L217-L261)
- [CAW-PACKAGES/ControlSystem/FOC/foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)
- [Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c#L2012-L2042)

## 结论
本项目基于STM32F4系列的TIM1/8高级定时器实现了FOC所需的三相PWM输出，采用中心对齐模式与可配置的载波频率，结合FOC控制算法与Park/Clark逆变换，将dq电压指令转换为三相占空比并写入TIM比较寄存器。当前配置未启用死区时间，具备进一步扩展以增强系统安全性与抗扰性的空间。通过合理选择载波频率与周期，可在电流纹波、开关损耗与实时性之间取得平衡。

## 附录
- 关键宏与参数
  - CKTIM：定时器时钟频率
  - PWM_PRSC：预分频值
  - PWM_FREQ：目标PWM频率
  - PWM_PERIOD：周期计数（由上述参数计算）

**章节来源**
- [Core/Inc/main.h](file://Core/Inc/main.h#L60-L74)