#ifndef __SSP_DR19_CONFIG_H__
#define __SSP_DR19_CONFIG_H__

#include <stdint.h>

/* BQ 使用 13 节电芯；MCU NTC1 测电芯温度，NTC2 测 MOS 温度。 */
#define DR19_CELL_COUNT                         (13u)
#define DR19_CELL_TEMP_COUNT                    (1u)
/* Reference PRO product rating exposed to CUD/RBK. The SOC cell model keeps
 * its measured 25 C capacity (2443 mAh x 4) for internal calculations. */
#define DR19_DESIGN_CAPACITY_MAH                (10000u)

/* Manual screening uses the existing SYSU normal-cell baseline selected by
 * the operator, current SOC/SOH and a captured BQ GPIO19 temperature.
 * Selection does not establish physical cell equivalence or SOH calibration.
 * Baseline temperature/SOC/SOH coverage checks remain in the algorithm. */
#define DR19_LP_BASELINE_CELL_MATCH             (1u)
/* Reserved for a future automatic-measurement policy; manual scans do not
 * enforce these rest conditions. */
#define DR19_LP_REST_MS                        (1800000u)
#define DR19_LP_REST_CURRENT_MA                (30.0f)

/* Passive cell balancing. The feature is enabled, but the state machine only
 * starts after every safety input is fresh and the start conditions remain
 * stable. Charging and idle are allowed without a separate temperature
 * window; shared protection interlocks still apply. All eligible cells are
 * selected and the AFE automatically alternates odd/even channels. One BQ
 * timer round is intentionally short so conditions are re-evaluated frequently. */
#define DR19_BALANCE_ENABLE                     (1u)
#define DR19_BALANCE_PROCESS_PERIOD_MS          (200u)
#define DR19_BALANCE_START_DELAY_MS             (5000u)
#define DR19_BALANCE_START_DELTA_MV             (30)
#define DR19_BALANCE_STOP_DELTA_MV              (5)
#define DR19_BALANCE_MIN_CELL_MV                (3900)
#define DR19_BALANCE_IDLE_CURRENT_MA            (100)
#define DR19_BALANCE_ROUND_TIME_SEC             (30u)
/* Nonblocking quiet window. A 1 ms deadline service avoids quantizing this
 * wait to a second 200 ms monitor tick. VC LPF is disabled in normal mode. */
#define DR19_BALANCE_SAMPLE_SETTLE_MS           (200u)

#if (DR19_BALANCE_STOP_DELTA_MV >= DR19_BALANCE_START_DELTA_MV)
#error "Balance stop delta must be lower than start delta"
#endif

#define DR19_ADC_REF_MV                         (3300u)
#define DR19_ADC_FULL_SCALE                     (4095u)
/* ADC 靠近上下电源轨时按开路、短路或饱和处理，而不是继续换算温度。 */
#define DR19_ADC_RAIL_GUARD_COUNTS               (32u)

/* PB1 / ADC_IN10 reads the current-sense amplifier output I_S.
 * Board calibrated conversion:
 * Zero-current calibration captured on the actual MCU ADC:
 *   ADC raw = 2531, V_PB1 = 2039.634 mV
 *   I(A)  = (V_PB1(mV) - 2039.634) / 20
 *   I(mA) = (V_PB1(uV) - 2039634) / 20
 * This independent diagnostic channel is not used by protection/MOS control. */
#define DR19_PB1_CURRENT_ZERO_UV                  (2039634L)
#define DR19_PB1_CURRENT_UV_PER_MA                (20L)
#define DR19_PB1_CURRENT_SAMPLE_COUNT             (8u)

/* DR19 current polarity is fixed: charging positive, discharging negative. */
#define DR19_BQ_CURRENT_RAIL_GUARD_COUNTS       (32)

/* CURRENT1 分成两路：
 * 1. 保护电流不经过 MCU IIR，保证过流和方向判断快速响应；
 * 2. Sample.current/上位机显示使用连续 IIR，alpha = 1/4。
 * BQ ADC_CTRL5 另外启用 5 Hz 一阶硬件低通。 */
#define DR19_BQ_CURRENT_DISPLAY_FILTER_SHIFT      (2u)
/* 温度保护先按 BQ 电流方向分类：充电 >= +100 mA，放电 <= -100 mA；
 * -100..+100 mA 为静置/零漂区，不启动新的充放电温度保护计时。 */
#define DR19_TEMP_DIRECTION_CURRENT_MA             (100)

/* 自动低功耗和旧 SLEEP 命令开关；手动 SHUTDOWN(13) 不受此开关限制。
 * 当前按“只加入代码、先不执行”的要求保持为 0：
 * - CUD SLEEP 命令只返回 DISABLED，不会向 BQ 写 GOTO_SLEEP；
 * - 静置计时和严重欠压计时不会触发任何硬件动作。
 * 完成台架验证后再改为 1。 */
#define DR19_LOW_POWER_ENABLE                      (0u)

/* 静置休眠：保护电流绝对值不超过 100 mA 且持续 10 min。
 * 电流样本无效、BQ/EIS 忙或收到新命令时重新开始计时。 */
#define DR19_IDLE_SLEEP_CURRENT_MA                 (100)
#define DR19_IDLE_SLEEP_DELAY_MS                   (600000u)

/* 严重欠压关机：任一有效单体不高于 2.50 V 且持续 60 s。
 * 该阈值必须低于普通欠压阈值，避免普通 UV 直接进入不可监控的 SHUTDOWN。 */
#define DR19_SEVERE_UV_SHUTDOWN_MV                 (2500)
#define DR19_SEVERE_UV_SHUTDOWN_DELAY_MS           (60000u)

/* 数据 freshness 上限：超过该时间未刷新，即使 RAM 中仍有旧值也禁止 MOS。 */
#define DR19_PROTECT_PROCESS_PERIOD_MS          (20u)
#define DR19_CELL_SAMPLE_MAX_AGE_MS              (1500u)
#define DR19_BQ_FAULT_SAMPLE_MAX_AGE_MS          (1500u)
#define DR19_BQ_CURRENT_SAMPLE_MAX_AGE_MS        (1500u)
#define DR19_BQ_TEMP_SAMPLE_MAX_AGE_MS           (1500u)
#define DR19_LOCAL_ADC_SAMPLE_MAX_AGE_MS         (200u)

/* Both local NTC dividers use a 10 kOhm pull-up, but the sensors have
 * different manufacturer R-T curves.  data_center.c therefore converts
 * NTC1 and NTC2 with separate nominal-resistance lookup tables.
 *
 * NTC1 / cell: CWF1 10KF3435-B2 (Kemit), manual range -40..125 C.
 * NTC2 / MOS : TSM1A103F34D1RZ (Thinking), operating range -40..125 C.
 */
#define DR19_NTC_SETTLE_US                      (3000u)
#define DR19_NTC_PULLUP_OHM                     (10000u)

/* 单体过压：4.22 V/2 s 触发；4.10 V/2 s 或放电电流达到 100 mA 恢复。 */
#define DR19_SW_OV_SET_MV                       (4220)
#define DR19_SW_OV_RELEASE_MV                   (4100)
#define DR19_SW_OV_DELAY_MS                     (2000u)
#define DR19_SW_OV_RELEASE_DELAY_MS             (2000u)
#define DR19_SW_OV_CURRENT_RELEASE_MA           (100)

/* 单体欠压：2.77 V/5 s 触发；3.30 V/3 s 或充电电流达到 100 mA 恢复。 */
#define DR19_SW_UV_SET_MV                       (2770)
#define DR19_SW_UV_RELEASE_MV                   (3300)
#define DR19_SW_UV_DELAY_MS                     (5000u)
#define DR19_SW_UV_RELEASE_DELAY_MS             (3000u)
#define DR19_SW_UV_CURRENT_RELEASE_MA           (100)

#if (DR19_SEVERE_UV_SHUTDOWN_MV >= DR19_SW_UV_SET_MV)
#error "Severe-UV shutdown threshold must be lower than normal UV threshold"
#endif

/* 充电一级过流，电流来源为 BQ CURRENT1 经 2 mΩ 分流电阻换算。 */
#define DR19_CHG_OC1_SET_MA                     (4500)
#define DR19_CHG_OC1_RELEASE_MA                 (100)
#define DR19_CHG_OC1_DELAY_MS                   (10000u)
#define DR19_CHG_OC1_RELEASE_DELAY_MS           (30000u)

/* 放电一级过流：按放电方向的绝对电流判断，达到 33 A 持续 10 s 后关闭放电 MOS。 */
#define DR19_DSG_OC1_SET_MA                     (33000)
#define DR19_DSG_OC1_RELEASE_MA                 (100)
#define DR19_DSG_OC1_DELAY_MS                   (10000u)
#define DR19_DSG_OC1_RELEASE_DELAY_MS           (10000u)

/* 放电二级过流：35 A/1 s 触发，回落到 100 mA/10 s 后恢复。 */
#define DR19_DSG_OC2_SET_MA                     (35000)
#define DR19_DSG_OC2_RELEASE_MA                 (100)
#define DR19_DSG_OC2_DELAY_MS                   (1000u)
#define DR19_DSG_OC2_RELEASE_DELAY_MS           (10000u)

/* PB2/SHORT_OC：高电平正常，低电平立即触发并关闭充、放电 MOS；
 * 高电平稳定 1 s 后恢复，MOS 按保护前 desired 状态自动重新打开。 */
#define DR19_SHORT_DELAY_MS                     (0u)
#define DR19_SHORT_RELEASE_DELAY_MS             (1000u)

/* 充/放电高温分别使用不同阈值；温度必须同时通过本地 NTC 和 BQ NTC freshness。 */
#define DR19_CHG_HIGH_TEMP1_SET_C               (45)
#define DR19_CHG_HIGH_TEMP1_RELEASE_C           (40)
#define DR19_CHG_HIGH_TEMP1_DELAY_MS            (3000u)
#define DR19_CHG_HIGH_TEMP1_RELEASE_DELAY_MS    (5000u)

#define DR19_DSG_HIGH_TEMP1_SET_C               (65)
#define DR19_DSG_HIGH_TEMP1_RELEASE_C           (60)
#define DR19_DSG_HIGH_TEMP1_DELAY_MS            (5000u)
#define DR19_DSG_HIGH_TEMP1_RELEASE_DELAY_MS    (5000u)

/* PB8/OVC2_M：高电平立即触发硬件过温，低电平稳定 1 s 后恢复。 */
#define DR19_HW_OT2_SET_DELAY_MS                (0u)
#define DR19_HW_OT2_RELEASE_DELAY_MS            (1000u)

/* 低温保护只使用 NTC1 电芯温度；NTC2 是 MOS 温度，不参与低温判定。 */
#define DR19_CHG_LOW_TEMP1_SET_C                (2)
#define DR19_CHG_LOW_TEMP1_RELEASE_C            (5)
#define DR19_CHG_LOW_TEMP1_DELAY_MS             (3000u)
#define DR19_CHG_LOW_TEMP1_RELEASE_DELAY_MS     (5000u)

#define DR19_DSG_LOW_TEMP1_SET_C                (-18)
#define DR19_DSG_LOW_TEMP1_RELEASE_C            (-15)
#define DR19_DSG_LOW_TEMP1_DELAY_MS             (5000u)
#define DR19_DSG_LOW_TEMP1_RELEASE_DELAY_MS     (5000u)

typedef enum
{
    // bit 顺序必须与 gSSP_DIAGNOSE_PL[] 表项顺序一致。
    DR19_PROTECT_BIT_CELL_OV = 0,
    DR19_PROTECT_BIT_CELL_UV,
    DR19_PROTECT_BIT_CHG_OC1,
    DR19_PROTECT_BIT_DSG_OC1,
    DR19_PROTECT_BIT_DSG_OC2,
    DR19_PROTECT_BIT_SHORT,
    DR19_PROTECT_BIT_CHG_HT1,
    DR19_PROTECT_BIT_CHG_LT1,
    DR19_PROTECT_BIT_DSG_HT1,
    DR19_PROTECT_BIT_HW_OT2,
    DR19_PROTECT_BIT_DSG_LT1,
} tDR19ProtectBit_t;

#endif
