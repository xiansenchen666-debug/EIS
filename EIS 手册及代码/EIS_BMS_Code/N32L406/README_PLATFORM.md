# N32L406 EIS BMS Platform

This project runs the DR19 BMS application and the BQ7982x C0 EIS flow on the
N32L406CB. It keeps MCU resources in `N32L406/code`, board drivers in
`CubeCommon/L2_BSP`, and system services in `CubeCommon/L3_SSP`.

## Runtime Architecture

- `N32L406/code/L1_MSP`: GPIO, SPI, UART, ADC, timer, interrupt, watchdog, and
  monitor services.
- `CubeCommon/L2_BSP/BSP_BQ7982X*`: BQ7982x frame transport, C0 register map,
  monitor reads, EIS configuration, result decoding, and digital sync.
- `CubeCommon/L3_SSP/SSP_EIS`: BQ stack ownership, wake/sleep, single
  frequency and 25-point sweep state machines, command handling, timeout
  recovery, diagnostics, and result retention.
- `CubeCommon/L3_SSP/SSP_BQ7982X_MONITOR`: normal BQ voltage, current, GPIO,
  balance, and fault polling.
- `CubeCommon/L3_SSP/SSP_PROTECT`: DR19 software protection and MOS output
  control.
- `CubeCommon/data_center`: common BMS samples and derived values.
- `CubeCommon/ProtocolStack`: CUD transport sharing USART2 with the EIS ASCII
  command interface.

`SSP_EIS` is the sole owner of the BQ SPI path during wake and measurement.
The regular BQ monitor is suspended in that interval. ADC sampling,
DataCenter, software protection, UART service, CUD routing, and watchdog feed
continue to run.

## Hardware Baseline

- MCU: N32L406CB, Cortex-M4F, 64 MHz from the 8 MHz HSE through PLL.
- BQ interface: SPI2 on PB12/PB13/PB14/PB15. PB12/PB13/PB15 are temporarily
  switched to GPIO for BQ wake pulses.
- Host interface: USART2 PB4/PB5 at 115200 baud.
- EIS enable/capacitor control: PA9.
- AFE TSON: PA0, active low.
- Build configuration: one BQ board, 13 compiled channels, runtime selection
  from 6 through 13 active cells.

Microsecond delays use the core cycle counter with a SysTick/fixed-cycle
fallback and derive their timing from `SystemCoreClock`.

## EIS Commands

Commands are ASCII and may end with CR, LF, or CRLF. Unrecognized input remains
available to the normal CUD router.

```text
WAKE_STACK | WAKE
BQ_SLEEP | SLEEP_BQ | SLEEP
START_EIS
START_SINGLE
STOP_EIS
SET_FREQ:<hz> | FREQ:<hz>
SET_EIS_CONFIG:<hz>,<dft_length>,<hpf_hz>,<dsr>
SET_CELLS:<6..13> | SET_CELL_COUNT:<6..13>
GET_STATUS
GET_VI | GET_MONITOR
GET_VOLTAGE
GET_CURRENT
```

Important output records are `EIS_STATUS`, `VCELL`, `CURRENT_SENSE_MV`,
`EIS_DATA`, `EIS_DIAG`, `EIS_DONE`, `ACK_*`, and `ERR_*`. `EIS_DATA` contains
frequency, test number, logical channel, real/imaginary impedance, magnitude,
phase, voltage magnitude, current magnitude, active-cell count, run state, and
digital-sync state.

The sweep uses 25 validated points from 0.04 Hz through 2087.29 Hz. Completed
points remain available through `SSP_EIS_GetSweepResult()` until a new sweep
starts.

## Build

Run from `N32L406/project`:

```bat
build.bat rebuild
```

The log is written to `N32L406/project/build_log.txt`. A valid build must end
with `0 Error(s), 0 Warning(s)`. The application binary is
`N32L406/project/BMSCube_N32L406.bin`.

## Integration Rules

- Keep `MSP_TIM_Init()` as the final hardware-initialization call because it
  starts timer interrupts immediately.
- Do not access BQ SPI from another service while
  `SSP_EIS_IsMeasuringExclusive()` is true.
- Every EIS stop, completion, timeout, and read/configuration error must pass
  through `EIS_Stop()` so PWM, ADC, and DFE excitation are disabled.
- Preserve the BQ7982x C0 register layout. In particular, DSR is in
  `EIS_COM_CTRL20` at `0x0523`, and Smart Freeze uses the C0 control/status
  addresses.
- Hardware validation is still required for wake timing, EIS amplitude and
  phase, MOS protection behavior, and all 25 sweep points.
