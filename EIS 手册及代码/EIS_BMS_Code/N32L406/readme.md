# 工程设计框架

本文面向bms cube工程，描述当前固件的整体分层、模块职责、设计理念，以及 MCU 上电后的运行流程。平台工程采用“平台私有代码 + CubeCommon 公共能力”的组织方式：芯片相关的 MSP/SDK/CMSIS 放在本工程内，板级器件、系统服务、协议栈和工具组件从 `software/CubeCommon` 共享。

## 1. 总体架构

```mermaid
flowchart TB
    subgraph APP["Application / Project"]
        MAIN["user/main.c<br/>启动入口、软定时调度、版本信息"]
        FSM["fsm/<br/>产品状态机"]
        CFG["list/*_DEF.h<br/>工程配置开关"]
        TABLE["list/*_INIT_LIST.c<br/>声明式资源表"]
    end

    subgraph DC["Data Center"]
        DATA["CubeCommon/data_center<br/>内部统一数据语义"]
    end

    subgraph PS["ProtocolStack"]
        ROUTER["PS_UART_JUDGE<br/>物理链路路由"]
        CUD["PS_CUD<br/>Depower UART 协议"]
        CID["PS_CID<br/>Depower I2C 从机协议"]
        RBK["PS_RBK<br/>客户/扩展协议预留"]
    end

    subgraph L3["L3 SSP"]
        SSP["系统服务<br/>FlashZone / Diagnose / 其他公共服务"]
    end

    subgraph L2["L2 BSP"]
        AFE["EIS AFE 驱动<br/>BQ7982X"]
        KEY["板级器件<br/>KEY / EXFLASH / IP5356"]
    end

    subgraph L1["L1 MSP"]
        UART["MSP_UART"]
        I2C["MSP_MI2C / MSP_SI2C"]
        TIM["MSP_TIM"]
        ADC["MSP_ADC"]
        GPIO["MSP_GPIO"]
        FLASH["MSP_FLASH"]
        MON["MSP_MONITOR / MSP_IWTD"]
    end

    subgraph L0["L0 SDK + CMSIS"]
        SDK["N32G033 Vendor SDK<br/>RCC / GPIO / UART / I2C / TIM / ADC / FLASH"]
        CMSIS["CMSIS / startup / system_n32g033"]
    end

    HW["N32G033 MCU<br/>外设寄存器与板级硬件"]

    MAIN --> FSM
    MAIN --> TABLE
    CFG --> TABLE
    FSM --> DATA
    ROUTER --> CUD
    ROUTER --> CID
    ROUTER --> RBK
    CUD --> DATA
    CID --> DATA
    RBK --> DATA
    DATA --> L2
    SSP --> L1
    L2 --> L1
    PS --> L1
    APP --> L1
    L1 --> SDK
    SDK --> CMSIS
    CMSIS --> HW
```

## 2. 分层职责

| 分层 | 主要路径 | 作用 |
|---|---|---|
| Application / Project | `software/N32G033/code/user/`, `software/N32G033/code/fsm/` | 产品入口、状态机、主循环调度、版本信息和项目级业务逻辑。 |
| Declarative List | `software/N32G033/code/list/` | 用 `*_DEF.h` 控制模块启停，用 `*_INIT_LIST.c` 声明 GPIO/UART/I2C/Flash/FSM 等资源。 |
| DataCenter | `software/CubeCommon/data_center.c/.h` | 把驱动私有数据整理为统一内部语义，供协议层和业务层消费。 |
| ProtocolStack | `software/CubeCommon/ProtocolStack/` | 线协议层，负责 UART/I2C 等外部协议解析、路由和寄存器映射。 |
| L3 SSP | `software/CubeCommon/L3_SSP/` | 系统服务层，保留 FlashZone、诊断等跨项目公共服务。 |
| L2 BSP | `software/CubeCommon/L2_BSP/` | 外部器件驱动层，例如 BMS 前端芯片、按键、电源管理、外部 Flash。 |
| L1 MSP | `software/N32G033/code/L1_MSP/` | MCU 外设抽象层，封装 UART、I2C、GPIO、ADC、TIM、Flash、看门狗、监控等片上资源。 |
| L0 SDK / CMSIS | `software/N32G033/code/L0_SDK/`, `software/N32G033/code/CMSIS/` | 厂商 HAL、CMSIS 启动文件、系统时钟和底层寄存器访问。 |

## 3. 模块设计理念

### 3.1 表驱动资源配置

N32G033 工程尽量避免在业务流程里散落硬件资源配置。GPIO、UART、I2C、Flash 分区、FSM 定时事件等都集中放在 `code/list/` 中，通过枚举名把各层连接起来。

```mermaid
flowchart LR
    DEF["*_DEF.h<br/>启停宏和参数"] --> LIST["*_INIT_LIST.c<br/>资源表"]
    LIST --> MSP["MSP 初始化"]
    LIST --> BSP["BSP 轮询表"]
    LIST --> FSM["FSM 状态/事件表"]
    MSP --> APP["main.c / Process 调度"]
    BSP --> APP
    FSM --> APP
```

这种设计让工程更容易移植：换板或换项目时，优先改配置表；只有硬件能力变化时才下沉修改 MSP/BSP 驱动。

### 3.2 三定时器并行调度框架

N32G033 工程的运行框架不是单一 `while (1)` 顺序执行所有任务，而是由三套定时器表共同构成调度模型：

| 定时器表 | 驱动上下文 | 设计定位 | 典型任务 |
|---|---|---|---|
| `gsSTL` | 主循环软件定时器 | 用户业务逻辑 Process | 产品策略、业务动作、低实时性应用逻辑。 |
| `gsProcessSTL` | 主循环软件定时器 | 常规模块 Process | FSM、DataCenter、MSP、BSP、ProtocolStack 等模块周期处理。 |
| `gHardTimerList` | TIM 中断硬件定时器 | 高实时性任务 | 快速计数、标志置位、GPIO 快速翻转、严格周期触发。 |

两套软件定时器都由主循环调用，因此它们共享同一个非中断上下文，可以执行普通模块 Process，但仍应保持短小、非阻塞。硬件定时器由 TIM 中断驱动，是独立于主循环的高实时路径，只能放置非常短的 ISR 安全任务。

```mermaid
flowchart TD
    subgraph MAIN_LOOP["主循环上下文"]
        LOOP["while (1)"] --> USER_ST["SoftTimer_Polling(gsSTL)<br/>用户业务逻辑软件定时器"]
        USER_ST --> USER_TASK["用户业务 Process<br/>产品策略 / 业务动作 / 低实时任务"]
        USER_TASK --> MODULE_ST["SoftTimer_Polling(gsProcessSTL)<br/>常规模块软件定时器"]
        MODULE_ST --> FSM_P["fsm_Process<br/>状态机框架"]
        MODULE_ST --> DC_P["DataCenter_Process<br/>数据中心同步"]
        MODULE_ST --> MSP_P["MSP Process<br/>UART / I2C / ADC / IWDT"]
        MODULE_ST --> BSP_P["BSP Process<br/>AFE / KEY / 外部器件"]
        MODULE_ST --> PS_P["ProtocolStack Process<br/>协议路由和协议处理"]
        PS_P --> MON["MSP_MONITOR_Process"]
        MON --> LOOP
    end

    subgraph IRQ_PATH["TIM 中断上下文"]
        TIM_IRQ["TIM IRQ 1ms"] --> HARD_ST["SoftTimer_Polling(gHardTimerList)<br/>硬件定时器任务表"]
        HARD_ST --> HARD_TASK["高实时性任务<br/>短回调 / 不阻塞 / 不做通信长事务"]
    end

    TIM_IRQ -. "可抢占主循环" .-> LOOP
```

这个模型中，FSM 不是独立线程，也不是硬件定时任务；它通过 `fsm_Process` 挂在 `gsProcessSTL` 下运行。DataCenter 同样通过 `DataCenter_Process` 挂在 `gsProcessSTL` 下完成同步和投影刷新。

### 3.3 MSP 只关心 MCU 资源

`L1_MSP` 层负责把 N32G033 的片上外设封装成稳定接口。上层只通过枚举和 MSP API 使用资源，不直接依赖寄存器细节。当前工程重点包含：

- `MSP_UART`：UART DMA 接收、TX ring buffer、收包和发送状态轮询。
- `MSP_MI2C`：I2C 主机通信，供 AFE/DFE 等外部芯片使用。
- `MSP_SI2C`：I2C 从机链路，供 CID 协议使用。
- `MSP_TIM`：1ms 硬件定时器和短周期时间基准。
- `MSP_IWTD`：独立看门狗喂狗。
- `MSP_MONITOR`：主循环阻塞监控。
- `MSP_FLASH`：内部 Flash 分区访问。

### 3.4 BSP 只关心板级器件

`L2_BSP` 层负责外部芯片或板级器件，不把协议格式和产品业务塞进驱动。BMS 前端芯片驱动采用非阻塞初始化和轮询表：初始化一步只做一次 I2C 操作，运行阶段每次 `Process` 只处理一个到期寄存器项。

```mermaid
flowchart TD
    PROC["BSP_<CHIP>_Process 每 1ms 调用"] --> INIT{"初始化完成?"}
    INIT -- "否" --> STEP["init_step 执行一个初始化步骤"]
    STEP --> RETRY{"I2C 成功?"}
    RETRY -- "是" --> NEXT["推进下一步"]
    RETRY -- "否" --> HOLD["保持当前步骤等待重试"]
    INIT -- "是" --> POLL["轮询表查找到期项"]
    POLL --> OP["执行一个 Read/Write"]
    OP --> AFTER["after 回调做校准/事件处理"]
    AFTER --> END["本轮返回"]
```

### 3.5 ProtocolStack 独立承载线协议

当前 N32G033 工程把外部通信协议从 SSP 中拆出，统一放到 `ProtocolStack`。Router 只判断“这个包像哪个协议”，协议栈内部负责完整性、CRC、读写语义和应答。

```mermaid
flowchart LR
    UART["MSP_UART_GetPack"] --> ROUTER["PS_UART_JUDGE"]
    ROUTER --> CUD["PS_CUD"]
    ROUTER --> RBK["PS_RBK"]
    SI2C["MSP_SI2C"] --> CID["PS_CID"]
    CUD --> MAP1["RegRegister<br/>协议点位映射"]
    RBK --> MAP2["RegRegister<br/>协议点位映射"]
    CID --> MAP3["寄存器访问回调"]
    MAP1 --> DATA["DataCenter"]
    MAP2 --> DATA
    MAP3 --> DATA
```

### 3.6 FSM 管理产品状态

FSM 由 `CubeCommon/TOOL/fsmkernel` 提供内核，N32G033 工程在 `FSM_LIST.c/.h` 注册状态、事件和定时触发项。FSM 框架通过 `fsm_Process` 注册到 `gsProcessSTL`，属于常规模块软件定时器的一部分；它负责产品状态切换，但不承担硬实时任务。

```mermaid
stateDiagram-v2
    [*] --> PowerOn
    PowerOn --> PowerOn: Event_Delay_1s
    PowerOn --> PowerOn: Event_Timer_10s
    PowerOn --> FutureState: 后续业务事件扩展
```

### 3.7 DataCenter 统一内部语义

DataCenter 不等同于对外协议表。它的定位是“内部统一数据层”：BSP 驱动可以保留自己的原始结构，DataCenter 负责对上提供更稳定、更适合协议和业务消费的数据视图。DataCenter 同步通过 `DataCenter_Process` 注册到 `gsProcessSTL`，在常规模块软件定时器下周期刷新；不同协议可以把同一份内部语义映射成不同外部寄存器格式。

## 4. MCU 上电运行流程

```mermaid
flowchart TD
    PWR["MCU 上电 / 复位"] --> STARTUP["startup_n32g033.s<br/>设置栈、向量表、初始化 C 运行环境"]
    STARTUP --> SYS["SystemInit / SystemCoreClockUpdate<br/>配置系统时钟"]
    SYS --> MAIN["进入 main()"]
    MAIN --> HW["Hardware_Init()"]

    HW --> SYSTICK["SysTick_Config<br/>建立 1ms Delay 时间基准"]
    SYSTICK --> MI2C["MSP_MI2C_Init<br/>初始化 I2C 主机通道"]
    MI2C --> ADC{"MSP_USED_MODULE_ADC?"}
    ADC -- "是" --> ADC_INIT["MSP_ADC_Init"]
    ADC -- "否" --> KEY
    ADC_INIT --> KEY
    KEY{"BSP_USED_MODULE_KEY?"}
    KEY -- "是" --> KEY_INIT["BSP_KEY_Init"]
    KEY -- "否" --> UART_ROUTER
    KEY_INIT --> UART_ROUTER
    UART_ROUTER{"PS_USED_ROUTE_UART_JUDGE?"}
    UART_ROUTER -- "是" --> ROUTER_INIT["PS_UART_JUDGE_Init"]
    UART_ROUTER -- "否" --> CID_AUTO
    ROUTER_INIT --> CID_AUTO
    CID_AUTO{"PS_CID_AUTO_INIT?"}
    CID_AUTO -- "是" --> CID_INIT["PS_CID_Init"]
    CID_AUTO -- "否" --> IWDT
    CID_INIT --> IWDT
    IWDT["MSP_IWTD_Init<br/>启动独立看门狗"] --> FSM_INIT["fsm_Init<br/>进入初始状态 PowerOn"]
    FSM_INIT --> MON_INIT["MSP_MONITOR_Init<br/>主循环阻塞监控"]
    MON_INIT --> TIM_INIT["MSP_TIM_Init<br/>最后启动 1ms 硬件定时器"]
    TIM_INIT --> LOOP["while (1) 主循环"]

    subgraph SOFT_TIMER["软件定时器路径：主循环上下文"]
        LOOP --> USER_TIMER["SoftTimer_Polling(gsSTL)<br/>用户业务逻辑 Process"]
        USER_TIMER --> MODULE_TIMER["SoftTimer_Polling(gsProcessSTL)<br/>常规模块 Process"]
        MODULE_TIMER --> FSM_PROC["fsm_Process<br/>FSM 框架"]
        MODULE_TIMER --> DC_PROC["DataCenter_Process<br/>数据中心同步"]
        MODULE_TIMER --> MOD_PROC["MSP / BSP / ProtocolStack<br/>周期 Process"]
        MOD_PROC --> MON_PROC["MSP_MONITOR_Process"]
        MON_PROC --> LOOP
    end

    subgraph HARD_TIMER["硬件定时器路径：TIM ISR 上下文"]
        TIM_INIT -. "定时中断启动后独立触发" .-> ISR["TIM IRQ"]
        ISR --> HT["SoftTimer_Polling(gHardTimerList)<br/>高实时任务表"]
        HT --> FAST["快速、非阻塞、ISR 安全回调"]
    end

    ISR -. "可抢占主循环" .-> LOOP
```

## 5. 三定时器使用边界

- `gsSTL` 是用户业务逻辑软件定时器。它面向产品策略和应用动作，适合放低实时性、可被主循环调度的业务 Process。
- `gsProcessSTL` 是常规模块软件定时器。FSM 框架、DataCenter 同步、MSP/BSP/ProtocolStack 的周期处理都应归入这一类。
- `gHardTimerList` 是硬件定时器任务表，运行在 TIM ISR 上下文。它专门服务高实时性需求，只能放快速、非阻塞、ISR 安全的回调。
- 三套定时器不是三个线程：`gsSTL` 和 `gsProcessSTL` 串行运行在主循环中，`gHardTimerList` 由硬件中断异步触发并可能抢占主循环。
- `MSP_TIM_Init()` 必须放在 `Hardware_Init()` 最后，因为 TIM 启动后硬件定时器回调会立即进入中断上下文，前置依赖必须已经初始化完成。
- BMS AFE/DFE 驱动应通过轮询表和 `Process` 状态机推进，避免在初始化或采样过程中阻塞主循环。
- 新增协议优先放入 `ProtocolStack`，新增系统服务放入 `L3_SSP`，新增板级器件放入 `L2_BSP`，新增 MCU 外设能力放入 `L1_MSP`。

## 6. 构建与产物

- Keil 工程：`software/N32G033/project/N32G033.uvprojx`
- 构建脚本：`software/N32G033/project/build.bat`
- 构建日志：`software/N32G033/project/build_log.txt`
- 应用二进制：`software/N32G033/project/BMSCube_N32G033.bin`
- 固件版本信息：`main.c` 中的 `gAppInfo` 固定放置在 `0x08006000`，供后构建工具补丁版本和校验信息。

常用构建命令：

```bat
cmd /c "software\N32G033\project\build.bat"
```
