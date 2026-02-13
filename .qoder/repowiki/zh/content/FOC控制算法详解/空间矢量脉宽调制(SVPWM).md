# 空间矢量脉宽调制(SVPWM)

<cite>
**本文引用的文件**
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c)
- [tim.h](file://Core/Inc/tim.h)
- [tim.c](file://Core/Src/tim.c)
- [main.c](file://Core/Src/main.c)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h)
- [stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c)
- [stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h)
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
本技术文档围绕空间矢量脉宽调制（Space Vector Pulse Width Modulation, SVPWM）在FOC（Field Oriented Control，磁场定向控制）系统中的应用展开。当前仓库中FOC实现采用基于Park/Clarke变换的两相旋转坐标系控制，并通过PWM定时器输出三相占空比，从而间接实现空间矢量合成。虽然未直接实现六边形空间矢量的精确SVPWM算法（如扇区划分、作用时间和死区补偿），但其控制流程与占空比计算与SVPWM的核心思想一致：将目标电压矢量投影到两相静止坐标系，再转换为三相占空比并驱动功率器件。

本文件将：
- 解释SVPWM基本原理与优势（相较传统SPWM）；
- 描述六边形空间矢量形成与占空比计算思路；
- 解释扇区判断与开关序列选择的算法实现要点；
- 文档化电压限制与死区时间补偿的处理方法；
- 提供可复用的SVPWM算法实现路径与参数配置建议；
- 结合仓库现有代码，给出几何解释与数学推导的对应关系；
- 总结SVPWM对电机性能的影响与优化效果；
- 提供调试与验证SVPWM实现的方法。

## 项目结构
该工程采用分层组织方式：
- 应用入口与硬件初始化位于Core目录；
- 控制算法封装于CAW-PACKAGES/ControlSystem/FOC；
- 算法工具（滤波、PID）位于CAW-PACKAGES/Algorithm；
- HAL驱动位于Drivers/STM32F4xx_HAL_Driver；
- DSP数学函数位于Drivers/CMSIS/DSP。

下图展示与SVPWM相关的关键模块及其交互：

```mermaid
graph TB
subgraph "应用层"
MAIN["main.c<br/>系统初始化与PWM启动"]
end
subgraph "控制层"
FOC["foc.c/.h<br/>FOC控制与PWM输出"]
TEST["foc_test.c/.h<br/>开/闭环测试接口"]
HAL["foc_hal.c/.h<br/>传感器绑定与HAL桥接"]
end
subgraph "算法工具"
PID["pid.h<br/>PID控制器"]
LPF["lowpass_filter.h<br/>低通滤波器"]
end
subgraph "硬件抽象层"
TIM["tim.c/.h<br/>PWM定时器配置"]
HAL_TIM["stm32f4xx_hal_tim.c<br/>HAL PWM接口"]
LL_TIM["stm32f4xx_ll_tim.h<br/>死区时间计算宏"]
end
MAIN --> FOC
MAIN --> TIM
FOC --> HAL
TEST --> FOC
TEST --> PID
TEST --> LPF
FOC --> HAL_TIM
TIM --> HAL_TIM
HAL_TIM --> LL_TIM
```

图表来源
- [main.c](file://Core/Src/main.c#L96-L107)
- [tim.c](file://Core/Src/tim.c#L31-L107)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L13-L33)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)
- [stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1539-L1618)
- [stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h#L1014-L1032)

章节来源
- [main.c](file://Core/Src/main.c#L96-L107)
- [tim.c](file://Core/Src/tim.c#L31-L107)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L13-L33)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)
- [stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1539-L1618)
- [stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h#L1014-L1032)

## 核心组件
- FOC控制核心：负责将目标转矩映射为dq轴电流参考，经Park逆变换得到αβ电压，再经Clarke逆变换得到三相电压，最后计算占空比并写入PWM比较寄存器。
- PWM定时器：配置中心对齐模式、周期、预分频等参数，HAL提供PWM启停与比较值设置接口。
- 传感器与HAL桥接：通过函数指针绑定外部传感器（如AS5600），提供单圈/累计角度与速度。
- 测试与控制工具：开/闭环测试接口、低通滤波器、PID控制器。

章节来源
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L38)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [tim.h](file://Core/Inc/tim.h#L35-L37)
- [tim.c](file://Core/Src/tim.c#L47-L51)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L13-L33)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)

## 架构总览
下图展示从FOC到PWM输出的完整时序流程，体现SVPWM思想在本项目中的落地方式（通过两相电压合成三相占空比）：

```mermaid
sequenceDiagram
participant APP as "应用层(main.c)"
participant FOC as "FOC控制(foc.c)"
participant HAL as "HAL PWM(stm32f4xx_hal_tim.c)"
participant TIM as "定时器(tim.c)"
APP->>TIM : 初始化PWM定时器
APP->>APP : 启动PWM通道
loop 控制循环
FOC->>FOC : 计算dq->αβ->三相电压
FOC->>FOC : 电压限制与归一化
FOC->>HAL : 设置比较值(占空比)
HAL->>TIM : 写入ARR与捕获比较寄存器
end
```

图表来源
- [main.c](file://Core/Src/main.c#L96-L107)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1539-L1618)
- [tim.c](file://Core/Src/tim.c#L47-L51)

## 详细组件分析

### FOC控制与SVPWM思想映射
- 两相旋转坐标系：FOC通过Park逆变换将dq轴参考转换为αβ电压，这与SVPWM中将目标电压矢量投影到两相静止坐标系的思想一致。
- 三相电压合成：FOC进一步通过Clarke逆变换得到三相瞬时电压，再换算为占空比，这与SVPWM中“两个非零矢量+零矢量”的合成思想一致。
- 占空比计算：FOC将三相电压按母线电压归一化为占空比，再乘以PWM周期写入比较寄存器，这与SVPWM中根据作用时间计算占空比的思路一致。

```mermaid
flowchart TD
Start(["进入FOC_SetTorque"]) --> ClampUq["限制Uq范围"]
ClampUq --> NormalizeAngle["角度归一化"]
NormalizeAngle --> ParkInv["Park逆变换: dq->αβ"]
ParkInv --> ClarkInv["Clarke逆变换: αβ->三相电压"]
ClarkInv --> VoltageLimit["电压限制"]
VoltageLimit --> DutyCycle["占空比=相电压/母线电压"]
DutyCycle --> WriteCompare["写入PWM比较寄存器"]
WriteCompare --> End(["结束"])
```

图表来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)

章节来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h#L18-L38)

### PWM定时器与死区时间
- 定时器配置：中心对齐、周期与预分频决定载波频率；HAL提供PWM通道配置与启停。
- 死区时间：通过断路与死区配置寄存器设置死区时间，LL层提供死区时间计算宏，便于根据系统时钟与需求计算DTG参数。

```mermaid
classDiagram
class TIM_Config {
+预分频
+周期
+中心对齐
+PWM模式
+死区配置
}
class HAL_PWM {
+PWM启停
+设置比较值
}
class LL_TIM {
+死区时间计算宏
}
TIM_Config --> HAL_PWM : "配置后由HAL使用"
HAL_PWM --> LL_TIM : "计算死区参数"
```

图表来源
- [tim.c](file://Core/Src/tim.c#L47-L51)
- [tim.c](file://Core/Src/tim.c#L91-L98)
- [stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h#L1014-L1032)
- [stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1539-L1618)

章节来源
- [tim.c](file://Core/Src/tim.c#L47-L51)
- [tim.c](file://Core/Src/tim.c#L91-L98)
- [stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h#L1014-L1032)
- [stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1539-L1618)

### 传感器与闭环测试
- 传感器绑定：通过函数指针将AS5600读数接入FOC，支持单圈角度、累计角度与速度。
- 闭环测试：提供速度与位置控制测试接口，结合PID与低通滤波器实现闭环调节。

```mermaid
sequenceDiagram
participant HAL as "foc_hal.c"
participant FOC as "foc.c"
participant TEST as "foc_test.c"
participant PID as "pid.h"
participant LPF as "lowpass_filter.h"
HAL->>FOC : 绑定传感器函数指针
TEST->>FOC : 请求电角度
FOC-->>TEST : 返回电角度
TEST->>PID : 计算控制量
PID-->>TEST : 输出控制信号
TEST->>FOC : 设置力矩(Uq, 角度)
FOC-->>TEST : PWM已更新
```

图表来源
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L55-L57)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)

章节来源
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)

## 依赖关系分析
- FOC依赖HAL PWM接口进行占空比写入；
- PWM配置依赖LL层死区计算宏；
- 闭环测试依赖PID与低通滤波器；
- 传感器通过HAL桥接接入FOC。

```mermaid
graph LR
FOC["foc.c"] --> HAL_TIM["stm32f4xx_hal_tim.c"]
HAL_TIM --> LL_TIM["stm32f4xx_ll_tim.h"]
TEST["foc_test.c"] --> PID["pid.h"]
TEST --> LPF["lowpass_filter.h"]
FOC --> HAL["foc_hal.c"]
```

图表来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1539-L1618)
- [stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h#L1014-L1032)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)

章节来源
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [stm32f4xx_hal_tim.c](file://Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c#L1539-L1618)
- [stm32f4xx_ll_tim.h](file://Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_ll_tim.h#L1014-L1032)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)

## 性能考量
- 载波频率与分辨率：通过预分频与周期设置决定PWM频率与分辨率，影响开关损耗与谐波含量。
- 死区时间：过小导致直通短路风险，过大引入电压畸变与转矩脉动；需结合母线电压与系统响应特性优化。
- 电压利用率：FOC中电压限制与占空比归一化确保不超调，提高母线电压利用效率。
- 控制带宽：闭环测试中PID参数与低通滤波器时间常数影响动态响应与稳态精度。

## 故障排查指南
- PWM无输出：检查定时器初始化与PWM通道是否启动。
- 电压饱和或占空比异常：检查电压限制与母线电压配置，确认占空比未超过1.0。
- 传感器读数异常：核对HAL桥接函数指针绑定与I2C通信状态。
- 闭环抖动或振荡：调整PID参数与低通滤波器，避免过高的比例增益。

章节来源
- [main.c](file://Core/Src/main.c#L96-L107)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L36-L48)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)

## 结论
本项目通过FOC控制实现了SVPWM思想在实际系统中的落地：以两相电压合成三相占空比，配合PWM定时器输出驱动电机。尽管未直接实现六边形空间矢量的精确SVPWM算法（扇区划分、作用时间与死区补偿），但其控制流程与占空比计算与SVPWM的核心理念一致。后续可在现有基础上扩展SVPWM算法，以获得更优的电压利用率、更低的谐波与更好的动态性能。

## 附录

### SVPWM基础原理与优势（概念性说明）
- 基本原理：将目标电压矢量投影到两相静止坐标系，通过两个非零矢量与两个零矢量的作用时间合成该矢量，从而计算各相占空比。
- 相比SPWM的优势：
  - 更高的母线电压利用率（约15.5%提升）；
  - 更低的总谐波失真；
  - 更好的直流链利用率与更宽的调制范围。

### 六边形空间矢量与占空比计算（概念性说明）
- 六边形：在两相静止坐标系中，六个非零电压矢量构成正六边形，零矢量位于原点。
- 占空比：通过计算目标电压矢量在相邻两个非零矢量上的作用时间，以及零矢量的插入时间，得到三相占空比。

### 扇区判断与开关序列选择（概念性说明）
- 扇区判断：根据目标电压矢量的角度将其映射到六个扇区之一。
- 开关序列：在每个扇区内，选择相邻的两个非零矢量与两个零矢量，按作用时间分配占空比。

### 电压限制与死区时间补偿（概念性说明）
- 电压限制：防止母线电压被超越，保证占空比不超过物理可行范围。
- 死区补偿：在上下桥臂切换时插入死区时间，避免直通短路；可通过查表或前馈补偿减少死区引起的电压降额。

### SVPWM算法实现与参数配置（概念性说明）
- 实现步骤：
  1) 将目标dq参考转换为αβ电压；
  2) 进行Park逆变换得到αβ电压；
  3) 计算扇区与作用时间；
  4) 计算占空比并加入死区补偿；
  5) 写入PWM比较寄存器。
- 参数配置：
  - PWM频率与周期；
  - 死区时间（纳秒级）；
  - 电压限制与母线电压；
  - 扇区查找表与作用时间计算表。

### 数学与几何解释（概念性说明）
- Park变换与Clarke变换在SVPWM中的意义：将dq参考系与αβ静止坐标系联系起来，便于在两相平面上进行空间矢量合成。
- 参考资料中的矢量图示有助于理解两相电流与电压空间矢量的关系。

章节来源
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L4933-L4952)
- [arm_math.h](file://Drivers/CMSIS/DSP/Include/arm_math.h#L5134-L5156)