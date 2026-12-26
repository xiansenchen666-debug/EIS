/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            main.c
 * @brief           N32L406 V3最小平台入口 + CUD UART闭环测试.
 * @details         gHardTimerList由TIM4 1ms中断驱动, gsSTL/gsProcessSTL由主循环驱动.
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-07-03
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#include "main.h"
#include "ProjectConfig.h"
#include "PS_DEF.h"
#include "MSP_TIM.h"
#include "MSP_MONITOR.h"
#include "MSP_IWTD.h"
#include "MSP_UART.h"
#include "MSP_GPIO.h"
#include "MSP_ADC.h"
#include "MSP_INT.h"
#include "MSP_SPI.h"
#include "fsmkernel.h"
#include "data_center.h"
#include "SSP_DR19_CONFIG.h"
#include "SSP_BQ7982X_MONITOR.h"
#include "SSP_EIS.h"
#include "SSP_LITHIUM_PLATING_SERVICE.h"
#include "SSP_PROTECT.h"
#include "SSP_MOS.h"
#include "SSP_BALANCE.h"
#include "SOC_Target.h"

/*
 * BQ 调用链在主程序中的入口
 * ==========================
 * Hardware_Init 只初始化 BQ 软件状态，默认保持 AFE/BQ 休眠和 MOS 关闭。
 * 上位机通过 CUD 0xB0 写入 WAKE 后，SSP_EIS_Process 才执行真实唤醒与配置。
 *
 * 调度关系：
 *  1 ms：UART 接收、CUD 路由和 EIS 命令寄存器服务；
 * 10 ms：BQ 唤醒/EIS 主状态机；
 * 20 ms：保护计算后紧接 MOS 输出；
 * 50 ms：DataCenter 更新有效性和特征；
 * 200 ms：BQ 电压/电流/GPIO/均衡/故障分步轮询；
 *  1 s：BQ/EIS 遥测。
 */

#ifdef PS_USED_ROUTE_UART_JUDGE
#include "PS_UART_JUDGE.h"
#endif

#ifdef PS_USED_PROTOCOL_CUD
extern void PS_CUD_Test_Tick(void);
#endif

//#define DBG_SECTION_NAME "MAIN"
//#define DBG_LEVEL        DBG_LOG
//#include <rtdbg.h>
#define LOG_I(...)

static tSoftTimerList_t gsProcessSTL[];
static tSoftTimerList_t gsAlwaysServiceSTL[];
static bool sShutdownPeripheralsSuspended;

const char gEIS_HardwareVersion[EIS_VERSION_TEXT_LENGTH] = EIS_HARDWARE_VERSION;
const char gEIS_SoftwareVersion[EIS_VERSION_TEXT_LENGTH] = EIS_SOFTWARE_VERSION;

const volatile sAPPInfo_t gAppInfo __attribute__((section(".ARM.__at_0X08006000"), aligned(4))) __attribute__((used))  =
{
    .app_binlen = ((uint32_t)&Load$$LR$$LR_IROM1$$Length),
    .inner_version = "H0001S0002D0001P0002B0002-------",
    .productmodel = "Depower",
    .MCUType = eMCUChip_N32L406,
    .app_binstartaddr = ((uint32_t)&Load$$LR$$LR_IROM1$$Base),
    .rev = EIS_SOFTWARE_VERSION,
};

/** 主循环普通软件定时表；NULL 哨兵必须保持在最后。 */
static tSoftTimerList_t gsSTL[] =
{
#ifdef PS_USED_PROTOCOL_CUD
    {PS_CUD_Test_Tick, 1000, 0},
#endif
    {NULL, 0, 0},
};

/** TIM4 中断驱动的硬定时表；只能注册短小、非阻塞且 ISR 安全的函数。 */
tSoftTimerList_t gHardTimerList[] =
{
    {NULL, 0, 0},
};

/** 初始化系统硬件和 BQ 上层软件状态；定时器最后启动，避免依赖项未就绪。 */
void Hardware_Init(void)
{
    /* Keep SWD usable while the core is halted or sleeping.  In particular,
       stop IWDG while a debugger has halted the core so a fault/reset loop
       cannot make the next programming session lose the target. */
    DBG->CTRL |= (DBG_CTRL_SLEEP | DBG_CTRL_STOP | DBG_CTRL_STDBY |
                  DBG_CTRL_IWDG_STOP);

    /* The imported SOC model uses packed runtime objects and therefore emits
       legal Cortex-M4 unaligned SRAM accesses.  A preceding ROM bootloader may
       leave UNALIGN_TRP set, so restore the application ABI explicitly. */
    SCB->CCR &= ~SCB_CCR_UNALIGN_TRP_Msk;
    __DSB();
    __ISB();

    SystemCoreClockUpdate();
    SysTick_Config(SystemCoreClock / 1000);

    // 在任何通信和中断启动前先关闭充/放电 MOS，建立 fail-closed 初态。
    SSP_MOS_Init();

    /* The upper-PC port follows EIS_n32l406_4: USART2 on PB4/PB5. */
    RCC_EnableAPB2PeriphClk(
        RCC_APB2_PERIPH_GPIOB | RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_USART2, ENABLE);

#ifdef MSP_USED_MODULE_UART
#ifndef PS_USED_ROUTE_UART_JUDGE
    /* Without the router, the EIS ASCII service owns the COMM UART. */
    MSP_UART_Init(eMSP_UART_COMM);
#endif
#endif

#ifdef PS_USED_ROUTE_UART_JUDGE
    PS_UART_JUDGE_Init();
#endif

    MSP_IWTD_Init(26000);
    fsm_Init();
#ifdef MSP_USED_MODULE_GPIO
    MSP_GPIO_Init(eMSP_GPIO_AFE_TSON);
    MSP_GPIO_Init(eMSP_GPIO_NTC_EN1);
    MSP_GPIO_Init(eMSP_GPIO_CAP_SW);
    MSP_GPIO_Init(eMSP_GPIO_ACT);
    MSP_GPIO_Init(eMSP_GPIO_KEY_DET);
    MSP_GPIO_Init(eMSP_GPIO_SPI_FLASH_WP);
#endif
#ifdef MSP_USED_MODULE_SPI
    MSP_SPI_Init(eMSP_SPI_FLASH);
#endif
#ifdef MSP_USED_MODULE_INT
    MSP_INT_Init(eMSP_INT_ACT);
    MSP_INT_Init(eMSP_INT_KEY_DET);
#endif
#ifdef MSP_USED_MODULE_ADC
    MSP_ADC_Init();
#endif
    // 建立 BQ 设备镜像和后台监控状态，但此处不唤醒真实 BQ。
    SSP_EIS_Init();
    SSP_BALANCE_Init();
    SSP_BQ7982X_MONITOR_Init();
    // MCU 上电后 BQ/AFE 保持休眠，必须由上位机向 CUD 0xB0 写入 WAKE(1)。
    SSP_PROTECT_Init();
    SOC_Target_Init();
    MSP_MONITOR_Init();
    MSP_TIM_Init();
}

static void Main_ResetTimerBaseline(tSoftTimerList_t* list)
{
    uint32_t now = sys_gettick();
    uint8_t i;
    for (i = 0u; list[i].pHookFunction != NULL; i++)
    {
        list[i].TimeCount = now;
    }
}

static void Main_SuspendShutdownPeripherals(void)
{
    if (sShutdownPeripheralsSuspended)
    {
        return;
    }

    /* Called only after the BQ Shutdown write succeeds and MOS are off.
     * Keep AFE_TSON and MOS outputs unchanged. UART RX needs DMA, GPIO/AFIO
     * and SysTick, so those clocks and all external interrupts stay enabled. */
    MSP_GPIO_Write(eMSP_GPIO_NTC_EN1, 0u);
    MSP_GPIO_Write(eMSP_GPIO_CAP_SW, 0u);
#ifdef MSP_USED_MODULE_ADC
    MSP_ADC_DeInit();
#endif
#ifdef MSP_USED_MODULE_SPI
    MSP_SPI_DeInit(eMSP_SPI_AFE);
    MSP_SPI_DeInit(eMSP_SPI_FLASH);
#endif
    MSP_TIM_DeInit();
    sShutdownPeripheralsSuspended = true;
}

static void Main_ResumeShutdownPeripherals(void)
{
    if (!sShutdownPeripheralsSuspended)
    {
        return;
    }

    /* Restore hardware before the queued WAKE or any business callback runs.
     * ADC Init discards old samples and repeats readiness/calibration checks. */
#ifdef MSP_USED_MODULE_SPI
    MSP_SPI_Init(eMSP_SPI_FLASH);
    MSP_SPI_Init(eMSP_SPI_AFE);
#endif
#ifdef MSP_USED_MODULE_ADC
    MSP_ADC_Init();
#endif
    /* Do not replay timers accumulated during a long Shutdown. Reset the
     * ISR table before restarting TIM4, then restart monitor timestamps. */
    Main_ResetTimerBaseline(gsAlwaysServiceSTL);
    Main_ResetTimerBaseline(gsSTL);
    Main_ResetTimerBaseline(gsProcessSTL);
    Main_ResetTimerBaseline(gHardTimerList);
    MSP_TIM_Init();
    MSP_MONITOR_Init();
    sShutdownPeripheralsSuspended = false;
}

static void Main_ProcessShutdown(void)
{
    Main_SuspendShutdownPeripherals();
    MSP_IWTD_Feed();
    MSP_UART_Process();
    SSP_EIS_ShutdownService();
#ifdef PS_USED_ROUTE_UART_JUDGE
    PS_UART_JUDGE_Process();
#endif
    if (!SSP_EIS_IsShutdownPending())
    {
        Main_ResumeShutdownPeripherals();
    }
    else
    {
        /* Normal SLEEP leaves USART2/DMA running at the existing baud rate.
         * SysTick wakes at least every 1 ms for UART timeouts and feeding IWDG;
         * UART/EXTI interrupts can also wake the core. Do not enter STOP. */
        SCB->SCR &= ~(SCB_SCR_SLEEPDEEP_Msk | SCB_SCR_SLEEPONEXIT_Msk);
        __DSB();
        __WFI();
    }
}

int main(void)
{
    Hardware_Init();

    LOG_I("DR19 BMS APP ready. USART2 PB4/PB5 @115200.");

    while (1)
    {
        if (SSP_EIS_IsShutdownPending())
        {
            Main_ProcessShutdown();
            continue;
        }
        // EIS 独占时只运行“始终服务表”，暂停可能争用 BQ SPI 的普通任务。
        SoftTimer_Polling(gsAlwaysServiceSTL);
        if (SSP_EIS_IsShutdownPending())
        {
            continue;
        }
        if (!SSP_EIS_IsMeasuringExclusive())
        {
            SoftTimer_Polling(gsSTL);
            SoftTimer_Polling(gsProcessSTL);
        }

        MSP_MONITOR_Process();
    }
}

/** EIS 测量期间仍必须运行的任务。除 SSP_EIS_Process 外均不得访问 BQ SPI。 */
static tSoftTimerList_t gsAlwaysServiceSTL[] =
{
    {MSP_IWTD_Feed, 1000, 0},
#ifdef MSP_USED_MODULE_UART
    {MSP_UART_Process, 1, 0},
#ifdef PS_USED_ROUTE_UART_JUDGE
    {PS_UART_JUDGE_Process, 1, 0}, // 先把 0x90 CUD 帧写入集中寄存器表。
#endif
    {SSP_EIS_CUD_CommandProcess, 1, 0}, // 再识别 0xB0 中排队的 EIS 命令。
#endif
    {SSP_EIS_Process, 10, 0}, // 推进 BQ 唤醒、同步、DFE/DFT 和结果读取。
    {SSP_LP_Process, 10, 0}, // MCU-only screening; bounded fit slices, no BQ SPI.
    {SOC_Target_Task10ms, SOC_TARGET_TASK_PERIOD_MS, 0},
#ifdef MSP_USED_MODULE_ADC
    {MSP_ADC_Process, 1, 0},
#endif
    {DataCenter_Process, 50, 0}, // 更新 BQ 样本 freshness、特征和安全故障。
    {SSP_EIS_TelemetryProcess, 100, 0}, // 只刷新 CUD 快照，不再主动发 ASCII。
    {SSP_PROTECT_Process, DR19_PROTECT_PROCESS_PERIOD_MS, 0}, // 先计算保护许可。
    {SSP_MOS_Process, DR19_PROTECT_PROCESS_PERIOD_MS, 0},     // 再把许可应用到 MOS。
    {NULL, 0, 0},
};

/** 普通任务表；EIS 独占期间暂停，尤其禁止后台 BQ 监控与测量状态机争用 SPI。 */
static tSoftTimerList_t gsProcessSTL[] =
{
    {fsm_Process, FSM_TIMER_INTERVAL, 0},
    {SSP_BQ7982X_MONITOR_Process, 200, 0}, // 每次轮询一种 BQ 监控数据。
    {SSP_BALANCE_Process, DR19_BALANCE_PROCESS_PERIOD_MS, 0},
    {SSP_BQ7982X_MONITOR_QuietSampleProcess, 1, 0}, // 暂停满 200 ms 后及时采样并恢复均衡。
    {NULL, 0, 0},
};
