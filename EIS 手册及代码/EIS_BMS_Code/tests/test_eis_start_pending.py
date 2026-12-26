"""Exercise the actual EIS start gate with delayed quiet samples and failures."""
from pathlib import Path
import unittest
import test_balance_policy as balance_tests

STUBS = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stddef.h>
typedef enum { SSP_EIS_BQ_READ_OK, SSP_EIS_BQ_READ_BUSY,
               SSP_EIS_BQ_READ_IO_ERROR, SSP_EIS_BQ_READ_DATA_INVALID
} tSSPEisBqReadResult_t;
#define SSP_EIS_STATE_ERROR 6
static bool sStartPending = true, sBqReady = true, config_ok = true;
static float sSingleFreqHz = 50;
static int configured, errors, aborts;
static tSSPEisBqReadResult_t voltage_result_stub = SSP_EIS_BQ_READ_BUSY;
static tSSPEisBqReadResult_t SSP_EIS_ReadVoltageInternal(void) { return voltage_result_stub; }
static void SSP_EIS_ResetMeasurementState(int state) { (void)state; sStartPending = false; }
static int SSP_EIS_RunStateCode(void) { return 0; }
static void SSP_EIS_ReportDiagnostics(const char *s, int a, float b, int c, void *d, bool e) {
    (void)s; (void)a; (void)b; (void)c; (void)d; (void)e; errors++;
}
static void DataCenter_Process(void) {}
static void SSP_EIS_ReportBmsData(const char *s) { (void)s; }
static void SSP_EIS_ReportSafetyData(const char *s) { (void)s; }
static bool SSP_EIS_ConfigDfe(void) { configured++; return config_ok; }
static void SSP_EIS_AbortMeasurement(const char *s, bool d) { (void)s; (void)d; aborts++; }
'''

CASES = r'''
int main(void) {
    int tick;
    /* Ten-ms retries throughout the 200-ms balance settling window. */
    for (tick = 0; tick < 200; tick += 10) {
        assert(SSP_EIS_StartPendingMeasurement());
        assert(sStartPending && sBqReady && configured == 0 && errors == 0);
    }
    voltage_result_stub = SSP_EIS_BQ_READ_OK;
    assert(SSP_EIS_StartPendingMeasurement());
    assert(!sStartPending && configured == 1);
    assert(!SSP_EIS_StartPendingMeasurement());
    assert(configured == 1);
    sStartPending = true;
    voltage_result_stub = SSP_EIS_BQ_READ_IO_ERROR;
    assert(!SSP_EIS_StartPendingMeasurement());
    assert(!sStartPending && errors == 1 && configured == 1);
    sStartPending = true;
    voltage_result_stub = SSP_EIS_BQ_READ_OK;
    config_ok = false;
    assert(!SSP_EIS_StartPendingMeasurement());
    assert(aborts == 1);
    puts("PASS: settling remains accepted, starts once, real failures remain failures");
    return 0;
}
'''


class EisPendingStartTests(unittest.TestCase):
    def test_balance_stop_must_precede_full_settle_delay(self):
        source = (Path(__file__).resolve().parents[1] / 'CubeCommon/L3_SSP/SSP_EIS.c').read_text(encoding='utf-8-sig')
        start = source.index('static bool SSP_EIS_StopBalanceBeforeMeasurement(void)')
        end = source.index('\nbool SSP_EIS_StartSweep(', start)
        stubs = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include "SSP_DR19_CONFIG.h"
static bool stop_ok = true;
static unsigned stops, waits, elapsed;
static bool SSP_BALANCE_Stop(void) { stops++; return stop_ok; }
static void Delay_ms(unsigned ms) {
    assert(stops == waits + 1);
    assert(ms == 200u);
    waits++;
    elapsed += ms;
}
'''
        cases = r'''
int main(void) {
    assert(SSP_EIS_StopBalanceBeforeMeasurement());
    assert(stops == 1 && waits == 1 && elapsed == 200);
    /* Even a second start while already idle gets a complete interval. */
    assert(SSP_EIS_StopBalanceBeforeMeasurement());
    assert(stops == 2 && waits == 2 && elapsed == 400);
    stop_ok = false;
    assert(!SSP_EIS_StopBalanceBeforeMeasurement());
    assert(stops == 3 && waits == 2);
    puts("PASS: stop then full 200-ms wait; failed stop rejects start");
    return 0;
}
'''
        balance_tests.BalancePolicyTests('test_actual_state_machine').compile_and_run(
            stubs + source[start:end] + cases)

    def test_pending_start(self):
        source = (Path(__file__).resolve().parents[1] / 'CubeCommon/L3_SSP/SSP_EIS.c').read_text(encoding='utf-8-sig')
        start = source.index('static bool SSP_EIS_StartPendingMeasurement(void)\n{')
        end = source.index('\nstatic void SSP_EIS_ReadResult(', start)
        balance_tests.BalancePolicyTests('test_actual_state_machine').compile_and_run(
            STUBS + source[start:end] + CASES)


if __name__ == '__main__':
    unittest.main()
