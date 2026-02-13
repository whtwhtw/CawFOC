# PID控制器

<cite>
**本文引用的文件列表**
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c)
- [foc_test.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.h)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c)
- [foc.h](file://CAW-PACKAGES/ControlSystem/FOC/foc.h)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c)
- [foc_hal.h](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.h)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c)
- [freertos.c](file://Core/Src/freertos.c)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c)
- [main.c](file://Core/Src/main.c)
- [README.md](file://README.md)
</cite>

## 目录
1. [简介](#简介)
2. [项目结构](#项目结构)
3. [核心组件](#核心组件)
4. [架构总览](#架构总览)
5. [详细组件分析](#详细组件分析)
6. [依赖关系分析](#依赖关系分析)
7. [性能考量](#性能考量)
8. [故障排查指南](#故障排查指南)
9. [结论](#结论)
10. [附录](#附录)

## 简介
本文件围绕仓库中的PID控制器实现进行系统化技术文档整理，重点覆盖：
- 比例(P)、积分(I)、微分(D)三环的数学原理与物理意义
- PID结构体设计、参数配置、状态变量与时间戳管理
- 初始化函数PID_Init的参数设置与默认值选择
- 动态参数调节PID_Set的应用场景与注意事项
- 实时计算函数PID_Calc的实现细节：误差计算、积分累积、微分运算、输出限幅与抗饱和策略
- 抗饱和处理、微分突变抑制与参数整定的实用技巧
- 在FOC闭环速度/位置控制中的典型参数调节案例与性能优化建议

## 项目结构
本项目采用模块化组织，PID算法位于Algorithm层，FOC控制逻辑位于ControlSystem层，HAL层负责传感器绑定与硬件抽象，FreeRTOS任务调度控制执行节奏。

```mermaid
graph TB
subgraph "算法层"
PID["pid.h/.c"]
LPF["lowpass_filter.h/.c"]
end
subgraph "控制层"
FOC["foc.h/.c"]
FOC_TEST["foc_test.h/.c"]
FOC_HAL["foc_hal.h/.c"]
end
subgraph "系统层"
RTOS["freertos.c"]
MAIN["main.c"]
AS5600["as5600.h"]
end
RTOS --> FOC_TEST
FOC_TEST --> PID
FOC_TEST --> LPF
FOC_TEST --> FOC
FOC --> FOC_HAL
FOC_HAL --> AS5600
MAIN --> RTOS
```

图表来源
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L1-L70)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L1-L46)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L1-L177)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L1-L42)
- [freertos.c](file://Core/Src/freertos.c#L1-L203)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L1-L37)

章节来源
- [README.md](file://README.md#L1-L96)
- [freertos.c](file://Core/Src/freertos.c#L133-L162)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)

## 核心组件
- PID结构体PID_T：封装比例、积分、微分增益，输出斜率限制、输出限幅，以及历史误差、输出、积分值与时间戳等状态变量。
- PID_Init：完成参数赋值与初始状态清零，时间戳初始化为HAL_GetTick()。
- PID_Calc：实时计算，包含Tustin积分、误差变化率微分、输出限幅、输出斜率限制、抗饱和与历史状态更新。
- PID_Set：动态调节P、I、D与输出斜率限制，不改变限幅与历史状态，适合在线调参或模式切换。
- 低通滤波器LOWPASS_FILTER：用于速度信号平滑，减少噪声对微分项的影响，提升稳定性。
- FOC闭环控制：通过传感器反馈速度/角度，结合PID实现闭环控制，最终驱动FOC输出电压给电机。

章节来源
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L14-L24)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L65-L70)
- [lowpass_filter.h](file://CAW-PACKAGES/Algorithm/lowpass_filter.h#L11-L15)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L10-L14)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)

## 架构总览
PID在系统中的位置与交互如下：

```mermaid
sequenceDiagram
participant Task as "FreeRTOS任务"
participant Test as "foc_test.c"
participant PID as "pid.c"
participant FOC as "foc.c"
participant HAL as "foc_hal.c"
participant Sensor as "AS5600"
Task->>Test : 调用闭环速度/位置测试函数
Test->>HAL : 绑定传感器回调
HAL->>Sensor : 读取角度/速度
Test->>PID : 计算误差并调用PID_Calc
PID-->>Test : 返回控制输出
Test->>FOC : 设置力矩/电角度
FOC-->>Task : PWM输出已更新
```

图表来源
- [freertos.c](file://Core/Src/freertos.c#L133-L162)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L17-L27)

## 详细组件分析

### PID结构体与初始化
- 结构体字段
  - 增益：p、i、d
  - 输出特性：output_ramp（输出变化率上限）、limit（输出幅值上限）
  - 历史状态：prev_error、prev_output、prev_integral
  - 时间戳：prev_timestamp（毫秒级）
- 初始化行为
  - 赋值增益与输出参数
  - 清零历史状态
  - prev_timestamp初始化为HAL_GetTick()

章节来源
- [pid.h](file://CAW-PACKAGES/Algorithm/pid.h#L11-L22)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L14-L24)

### PID_Calc实时计算流程
- 时间步长ts计算与异常处理：从当前时间戳减去上次时间戳，转换为秒；若ts<=0或大于阈值，则回退到默认步长，避免积分漂移与数值不稳定。
- 比例项：proportional = p * error
- 积分项：采用Tustin（双线性）离散积分，累积历史误差，先进行限幅再累加，防止积分饱和。
- 微分项：derivative = d * (error - prev_error) / ts，利用误差变化率预测趋势。
- 输出合成：output = proportional + integral + derivative
- 输出限幅：对output进行幅值限制，防止过冲与饱和。
- 输出斜率限制（Ramp限制）：若output_ramp>0，计算输出变化率并限制其幅度，抑制微分突变导致的冲击。
- 历史状态更新：更新prev_integral、prev_output、prev_error、prev_timestamp，供下次迭代使用。

```mermaid
flowchart TD
Start(["进入PID_Calc"]) --> T["获取当前时间戳<br/>计算ts=Δt(秒)"]
T --> ClampTs{"ts是否有效?"}
ClampTs --> |否| UseDefault["使用默认步长时间"]
ClampTs --> |是| Proceed["继续计算"]
UseDefault --> Proceed
Proceed --> Proportional["比例项=p*error"]
Proceed --> Integral["积分项=Tustin累积<br/>并限幅"]
Proceed --> Derivative["微分项=d*(Δerror)/ts"]
Proportional --> Sum["输出=output=比例+积分+微分"]
Integral --> Sum
Derivative --> Sum
Sum --> LimitOut["输出限幅"]
LimitOut --> Ramp{"启用输出斜率限制?"}
Ramp --> |是| RateLimit["按输出变化率限幅"]
Ramp --> |否| SkipRate["跳过"]
RateLimit --> Update["更新历史状态<br/>prev_*与prev_timestamp"]
SkipRate --> Update
Update --> End(["返回output"])
```

图表来源
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)

章节来源
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)

### PID_Set动态参数调节
- 功能：在运行时修改P、I、D与输出斜率限制，不改变limit与历史状态。
- 应用场景：
  - 在不同工况下切换控制策略（如启动阶段增大P，稳态阶段减小I）
  - 在线参数整定（如逐步增加I观察积分饱和趋势，再降低I）
  - 多模式控制（如位置/速度模式间切换）

章节来源
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L65-L70)

### 抗饱和与微分突变抑制
- 抗饱和（积分限幅）：在积分项累加前进行幅值限制，避免积分项过大导致超调与振荡。
- 微分突变抑制：通过输出斜率限制（output_ramp）限制输出变化率，避免微分项在瞬态时产生过大冲击。
- 低通滤波：在速度反馈中引入低通滤波，抑制高频噪声对微分项的影响，提高鲁棒性。

章节来源
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L37-L38)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L47-L55)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L24-L56)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L27-L28)

### 在FOC闭环控制中的应用
- 速度控制：以目标速度与传感器测得速度之差作为误差，经PID后作为FOC的Uq参考，再通过FOC变换输出三相电压。
- 位置控制：以目标角度与传感器角度之差作为误差，经PID后作为FOC的Uq参考。
- 传感器绑定：通过HAL层将AS5600的更新/角度/速度回调绑定至FOC结构体，形成闭环链路。

```mermaid
sequenceDiagram
participant RTOS as "RTOS任务"
participant Test as "foc_test.c"
participant LPF as "lowpass_filter.c"
participant PID as "pid.c"
participant FOC as "foc.c"
participant HAL as "foc_hal.c"
participant AS as "AS5600"
RTOS->>Test : 循环调用闭环速度测试
Test->>HAL : 读取速度
HAL->>AS : 读取原始角度/速度
Test->>LPF : 对速度进行滤波
LPF-->>Test : 滤波后速度
Test->>PID : 计算误差并调用PID_Calc
PID-->>Test : 返回控制输出
Test->>FOC : 设置Uq与电角度
FOC-->>RTOS : PWM输出更新
```

图表来源
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L33)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L24-L56)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L26-L63)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L17-L27)

章节来源
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L46)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L66-L83)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L27-L41)
- [as5600.h](file://CAW-PACKAGES/Drivers/AS5600/as5600.h#L17-L27)

## 依赖关系分析
- pid.c依赖HAL时间源（HAL_GetTick）与内部_constrain宏。
- foc_test.c依赖pid.h、lowpass_filter.h与foc.h，形成闭环控制链路。
- foc_hal.c依赖AS5600驱动，提供角度/速度/更新回调。
- freertos.c创建两个FOC任务，分别初始化两套FOC/PID/滤波器，实现双通道控制。

```mermaid
graph LR
pid_c["pid.c"] --> pid_h["pid.h"]
pid_c --> hal["HAL_GetTick()"]
foc_test_c["foc_test.c"] --> pid_h
foc_test_c --> lowpass_h["lowpass_filter.h"]
foc_test_c --> foc_h["foc.h"]
foc_hal_c["foc_hal.c"] --> as5600_h["as5600.h"]
freertos_c["freertos.c"] --> foc_test_c
freertos_c --> foc_hal_c
```

图表来源
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L8-L12)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L8-L12)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L12-L15)
- [freertos.c](file://Core/Src/freertos.c#L29-L36)

章节来源
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L8-L12)
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L8-L12)
- [foc_hal.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_hal.c#L12-L15)
- [freertos.c](file://Core/Src/freertos.c#L29-L36)

## 性能考量
- 时间步长稳定性：PID基于毫秒级时间戳计算ts，异常ts会被钳制，避免积分漂移与数值不稳定。
- 积分抗饱和：在积分累加前进行限幅，可显著降低超调与振荡风险。
- 输出斜率限制：抑制微分突变带来的冲击，改善功率器件与机械负载的动态响应。
- 低通滤波：在速度反馈中引入滤波，降低噪声对微分项的影响，提升鲁棒性。
- 采样周期：RTOS任务中osDelay(1)保证约1ms的控制周期，需根据系统带宽与延迟进行权衡。

章节来源
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L28-L31)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L37-L38)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L47-L55)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L24-L56)
- [freertos.c](file://Core/Src/freertos.c#L152-L160)

## 故障排查指南
- 控制输出无响应或异常抖动
  - 检查PID_Init的limit与output_ramp是否合理，确认输出限幅未过度收紧。
  - 检查PID_Calc的ts是否异常（如系统卡顿导致ts过大），必要时放宽ts阈值或优化任务调度。
- 积分饱和导致超调
  - 提高limit或降低i增益；检查积分限幅是否生效。
- 微分突变引起冲击
  - 启用并适当提高output_ramp；检查微分项是否过大。
- 速度反馈噪声大
  - 增大低通滤波时间常数或提高滤波器采样频率；确保传感器更新回调稳定。
- 传感器零位校准
  - 使用FOC_AlignmentSensor进行零位校准，避免电角度偏差导致控制误差。

章节来源
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L37-L38)
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L47-L55)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L24-L56)
- [foc.c](file://CAW-PACKAGES/ControlSystem/FOC/foc.c#L122-L130)

## 结论
该PID实现以简洁高效为目标，结合Tustin积分、输出限幅与斜率限制，具备良好的抗饱和与抗突变能力。在FOC闭环控制中，配合低通滤波与传感器回调，能够实现稳定的转速/位置控制。参数整定建议遵循“先比例、再积分、最后微分”的顺序，并结合系统带宽与负载特性进行折中。

## 附录

### 参数整定与典型案例
- 闭环速度控制
  - 误差定义：(目标速度 - 传感器速度) × 比例缩放因子
  - 滤波：对速度进行低通滤波，时间常数根据噪声水平调整
  - 初始参数：P较大以快速响应，I较小避免积分饱和，D为0或较小
  - 在线调节：逐步增加I观察积分饱和趋势，再降低I；适度加入D以抑制震荡
- 闭环位置控制
  - 误差定义：(目标角度 - 传感器角度) × 比例缩放因子
  - 初始参数：P适中，I为0，D为0
  - 在线调节：根据超调与稳态误差调整P；必要时引入I消除静差

章节来源
- [foc_test.c](file://CAW-PACKAGES/ControlSystem/FOC/foc_test.c#L23-L46)
- [lowpass_filter.c](file://CAW-PACKAGES/Algorithm/lowpass_filter.c#L10-L14)

### 数学原理与物理意义
- 比例(P)：即时误差响应，决定系统响应速度与稳态误差大小
- 积分(I)：累积历史误差，消除稳态误差，但易引发超调与振荡
- 微分(D)：误差变化率，预测趋势，抑制超调与改善稳定性

章节来源
- [pid.c](file://CAW-PACKAGES/Algorithm/pid.c#L33-L40)