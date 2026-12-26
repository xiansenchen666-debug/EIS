"""Run Shutdown/WAKE service and peripheral clock control with SDK stubs."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

from test_shutdown import function


ROOT = Path(__file__).resolve().parents[1]

STUBS = r'''
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define MSP_USED_MODULE_ADC
#define MSP_USED_MODULE_SPI
#define PS_USED_ROUTE_UART_JUDGE
#define ENABLE 1
#define DISABLE 0
#define ADC 0
#define SPI1 1
#define SPI2 2
#define TIM4 4
#define TIM4_IRQn 30
#define RCC_AHB_PERIPH_ADC 1u
#define RCC_AHB_PERIPH_DMA 2u
#define RCC_APB2_PERIPH_SPI1 1u
#define RCC_APB2_PERIPH_SPI2 2u
#define RCC_APB2_PERIPH_AFIO 4u
#define RCC_APB1_PERIPH_TIM4 1u
#define RCC_APB1_PERIPH_USART2 2u
#define TIM_INT_CC1 1
#define TIM_CNT_MODE_UP 0
#define TIM_PSC_RELOAD_MODE_IMMEDIATE 0
#define TIM_OCMODE_ACTIVE 1
#define TIM_OUTPUT_STATE_DISABLE 0
#define TIM_OC_POLARITY_HIGH 0
#define SCB_SCR_SLEEPDEEP_Msk 4u
#define SCB_SCR_SLEEPONEXIT_Msk 2u
typedef enum { eMSP_SPI_AFE, eMSP_SPI_FLASH } eMSP_SPI_ENUM;
enum { eMSP_GPIO_NTC_EN1, eMSP_GPIO_CAP_SW };
enum { eMSP_ADC_Max = 3 };
static struct { int SPIx; } cgMSPSPIList[] = {{SPI2}, {SPI1}};
typedef struct { uint32_t Period, Prescaler, ClkDiv, CntMode; } TIM_TimeBaseInitType;
typedef struct { uint32_t OcMode, OutputState, Pulse, OcPolarity; } OCInitType;
typedef struct { void (*pHookFunction)(void); uint32_t Period, TimeCount; } tSoftTimerList_t;
static tSoftTimerList_t gsAlwaysServiceSTL[] = {{NULL, 10, 0}, {NULL, 0, 0}};
static tSoftTimerList_t gsSTL[] = {{NULL, 1000, 0}, {NULL, 0, 0}};
static tSoftTimerList_t gsProcessSTL[] = {{NULL, 200, 0}, {NULL, 0, 0}};
static tSoftTimerList_t gHardTimerList[] = {{NULL, 1, 0}, {NULL, 0, 0}};
static struct { uint32_t SCR; } scb;
#define SCB (&scb)
static bool sShutdownPeripheralsSuspended, shutdown_pending, receive_wake;
static bool gADCReady = true, adc_start, gADCValueValid[eMSP_ADC_Max];
static bool spi_enabled[] = {true, true, true};
static bool spi_analog[2], tim_enabled = true, tim_irq = true, nvic_enabled = true;
static bool nvic_pending = true;
static uint32_t ahb = 3u, apb2 = 7u, apb1 = 3u, gTickMs, SystemCoreClock = 64000000u;
static uint32_t tim_cnt = 60000u, tim_compare;
static unsigned adc_stops, adc_inits, spi_inits, spi_stops, tim_stops;
static unsigned feeds, uart_passes, reply_passes, route_passes, sleeps, monitor_inits;
static uint8_t ntc_en = 1u, cap_sw = 1u;
static uint32_t sys_gettick(void) { return gTickMs; }
static void business_task(void) { assert(!shutdown_pending); }
static bool SSP_EIS_IsShutdownPending(void) { return shutdown_pending; }
static void RCC_EnableAHBPeriphClk(uint32_t mask, int on) {
    if (on) ahb |= mask; else ahb &= ~mask;
}
static void RCC_EnableAPB2PeriphClk(uint32_t mask, int on) {
    if (on) apb2 |= mask; else apb2 &= ~mask;
}
static void RCC_EnableAPB1PeriphClk(uint32_t mask, int on) {
    if (on) apb1 |= mask; else apb1 &= ~mask;
}
static void ADC_EnableSoftwareStartConv(int adc, int on) {
    (void)adc; assert(ahb & RCC_AHB_PERIPH_ADC); adc_start = (on != 0);
}
static void ADC_Enable(int adc, int on) {
    (void)adc; assert(ahb & RCC_AHB_PERIPH_ADC); assert(on == DISABLE); adc_stops++;
}
static void MSP_ADC_Init(void) {
    unsigned i;
    assert(!(ahb & RCC_AHB_PERIPH_ADC));
    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_ADC, ENABLE);
    for (i = 0; i < eMSP_ADC_Max; i++) gADCValueValid[i] = false;
    gADCReady = true; adc_inits++; gTickMs += 12u; /* Readiness/calibration time. */
}
static void SPI_Enable(int spi, int on) {
    assert(apb2 & ((spi == SPI1) ? RCC_APB2_PERIPH_SPI1 : RCC_APB2_PERIPH_SPI2));
    spi_enabled[spi] = (on != 0);
    if (on) spi_inits++; else spi_stops++;
}
static void SPI_DeInit(int spi) { assert(!spi_enabled[spi]); }
static void MSP_SPI_Init_GPIO(int resource, bool on) { spi_analog[resource] = !on; }
static void MSP_SPI_Init_Config(int resource) { (void)resource; }
static void MSP_TIM_NVIC_Config(int on) { nvic_enabled = (on != 0); }
static void NVIC_ClearPendingIRQ(int irq) { assert(irq == TIM4_IRQn); nvic_pending = false; }
static void TIM_ConfigInt(int tim, int irq, int on) {
    (void)tim; assert(apb1 & RCC_APB1_PERIPH_TIM4); assert(irq == TIM_INT_CC1); tim_irq = (on != 0);
}
static void TIM_Enable(int tim, int on) {
    (void)tim; assert(apb1 & RCC_APB1_PERIPH_TIM4); tim_enabled = (on != 0);
    if (on) {
        assert(tim_cnt == 0u && tim_compare == 1000u && !nvic_pending);
        assert(gsAlwaysServiceSTL[0].TimeCount == gTickMs);
        assert(gsSTL[0].TimeCount == gTickMs);
        assert(gsProcessSTL[0].TimeCount == gTickMs);
        assert(gHardTimerList[0].TimeCount == gTickMs);
    } else tim_stops++;
}
static void TIM_ClrIntPendingBit(int tim, int irq) { (void)tim; (void)irq; }
static void TIM_DeInit(int tim) { (void)tim; assert(apb1 & RCC_APB1_PERIPH_TIM4); tim_cnt = 0u; }
static void TIM_InitTimBaseStruct(TIM_TimeBaseInitType *p) { *p = (TIM_TimeBaseInitType){0}; }
static void TIM_InitTimeBase(int tim, TIM_TimeBaseInitType *p) { (void)tim; assert(p->Period == 65535u); }
static void TIM_ConfigPrescaler(int tim, uint32_t psc, int mode) { (void)tim; (void)mode; assert(psc == 63u); }
static void TIM_InitOcStruct(OCInitType *p) { *p = (OCInitType){0}; }
static void TIM_InitOc1(int tim, OCInitType *p) { (void)tim; tim_compare = p->Pulse; }
static void MSP_MONITOR_Init(void) { assert(tim_enabled); monitor_inits++; }
static void MSP_GPIO_Write(int gpio, uint8_t value) {
    assert(value == 0u);
    if (gpio == eMSP_GPIO_NTC_EN1) ntc_en = value;
    else { assert(gpio == eMSP_GPIO_CAP_SW); cap_sw = value; }
}
static void MSP_IWTD_Feed(void) { feeds++; }
static void MSP_UART_Process(void) { assert(ahb & RCC_AHB_PERIPH_DMA); uart_passes++; }
static void SSP_EIS_ShutdownService(void) { reply_passes++; }
static void PS_UART_JUDGE_Process(void) {
    assert(apb1 & RCC_APB1_PERIPH_USART2); assert(apb2 & RCC_APB2_PERIPH_AFIO);
    assert(!gADCReady && !tim_enabled && !spi_enabled[SPI1] && !spi_enabled[SPI2]);
    route_passes++;
    if (receive_wake) shutdown_pending = false;
}
static void __DSB(void) { assert((SCB->SCR & 6u) == 0u); }
static void __WFI(void) {
    assert(shutdown_pending && sShutdownPeripheralsSuspended);
    assert(ahb == RCC_AHB_PERIPH_DMA && apb1 == RCC_APB1_PERIPH_USART2);
    assert(apb2 == RCC_APB2_PERIPH_AFIO);
    sleeps++; gTickMs++; /* SysTick remains available while the core sleeps. */
}
'''

HARNESS = r'''
int main(void) {
    unsigned i, round;
    gsAlwaysServiceSTL[0].pHookFunction = business_task;
    gsSTL[0].pHookFunction = business_task;
    gsProcessSTL[0].pHookFunction = business_task;
    gHardTimerList[0].pHookFunction = business_task;
    for (round = 0u; round < 3u; round++) {
        unsigned old_sleeps = sleeps, old_feeds = feeds;
        tim_cnt = 60000u; nvic_pending = true;
        for (i = 0u; i < eMSP_ADC_Max; i++) gADCValueValid[i] = true;
        gTickMs = (round == 2u) ? UINT32_MAX - 100u : 100u;
        shutdown_pending = true; receive_wake = false;
        SCB->SCR = 0x80u | SCB_SCR_SLEEPDEEP_Msk | SCB_SCR_SLEEPONEXIT_Msk;
        Main_ProcessShutdown();
        assert(sShutdownPeripheralsSuspended && shutdown_pending);
        assert(!gADCReady && !adc_start && !tim_enabled && !tim_irq && !nvic_enabled && !nvic_pending);
        assert(spi_analog[eMSP_SPI_AFE] && spi_analog[eMSP_SPI_FLASH]);
        assert(ntc_en == 0u && cap_sw == 0u && SCB->SCR == 0x80u);
        for (i = 0u; i < eMSP_ADC_Max; i++) assert(!gADCValueValid[i]);
        Main_ProcessShutdown(); /* Repeated service must not deinit gated devices. */
        assert(adc_stops == round + 1u && tim_stops == round + 1u);
        assert(spi_stops == 2u * (round + 1u));
        assert(sleeps == old_sleeps + 2u);
        gTickMs += (round == 1u) ? 86400000u : 2000u;
        receive_wake = true;
        Main_ProcessShutdown();
        assert(!shutdown_pending && !sShutdownPeripheralsSuspended);
        assert(gADCReady && tim_enabled && tim_irq && nvic_enabled && !nvic_pending);
        assert(spi_enabled[SPI1] && spi_enabled[SPI2]);
        assert(!spi_analog[eMSP_SPI_AFE] && !spi_analog[eMSP_SPI_FLASH]);
        assert(ahb == 3u && apb1 == 3u && apb2 == 7u);
        assert(adc_inits == round + 1u && monitor_inits == round + 1u);
        assert(spi_inits == 2u * (round + 1u));
        assert(sleeps == old_sleeps + 2u); /* No sleep after accepting WAKE. */
        assert(feeds == old_feeds + 3u && feeds == uart_passes);
        assert(feeds == reply_passes && feeds == route_passes);
        for (i = 0u; i < eMSP_ADC_Max; i++) assert(!gADCValueValid[i]);
        Main_ResumeShutdownPeripherals(); /* Restore is also idempotent. */
        assert(adc_inits == round + 1u && monitor_inits == round + 1u);
    }
    return 0;
}
'''


class ShutdownPeripheralTests(unittest.TestCase):
    def test_suspend_restore_and_service_with_actual_c(self):
        body = STUBS
        for path, names in (
            ("N32L406/code/L1_MSP/MSP_ADC.c", ("MSP_ADC_DeInit",)),
            ("N32L406/code/L1_MSP/MSP_SPI.c", ("MSP_SPI_Init_RCC", "MSP_SPI_Init", "MSP_SPI_DeInit")),
            ("N32L406/code/L1_MSP/MSP_TIM.c", ("MSP_TIM_Init", "MSP_TIM_DeInit")),
            ("N32L406/code/user/main.c", ("Main_ResetTimerBaseline", "Main_SuspendShutdownPeripherals",
                                          "Main_ResumeShutdownPeripherals", "Main_ProcessShutdown")),
        ):
            source = (ROOT / path).read_text(encoding="utf-8-sig")
            body += "\n".join(function(source, name) for name in names)
        body += HARNESS
        installer = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
        installation = subprocess.check_output([str(installer), "-latest", "-products", "*",
            "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip()
        msvc = sorted((Path(installation) / "VC/Tools/MSVC").iterdir())[-1]
        kits = Path(os.environ["ProgramFiles(x86)"]) / "Windows Kits/10"
        sdk = sorted(p for p in (kits / "Include").iterdir() if (kits / "Lib" / p.name / "ucrt/x64").exists())[-1]
        with tempfile.TemporaryDirectory(prefix="shutdown_peripherals_") as folder:
            folder = Path(folder)
            source_path = folder / "peripherals.c"
            source_path.write_text(body, encoding="utf-8")
            command = [str(msvc / "bin/Hostx64/x64/cl.exe"), "/nologo", "/utf-8", "/W4", "/WX",
                f"/I{msvc / 'include'}", f"/I{sdk / 'ucrt'}", str(source_path),
                f"/Fo{folder / 'peripherals.obj'}", f"/Fe{folder / 'peripherals.exe'}", "/link",
                f"/LIBPATH:{msvc / 'lib/x64'}", f"/LIBPATH:{kits / 'Lib' / sdk.name / 'ucrt/x64'}",
                f"/LIBPATH:{kits / 'Lib' / sdk.name / 'um/x64'}"]
            result = subprocess.run(command, capture_output=True, text=True,
                                    encoding="utf-8", errors="replace")
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertEqual(subprocess.run([str(folder / 'peripherals.exe')]).returncode, 0)


if __name__ == "__main__":
    unittest.main()
