"""Exercise the real balance deadline and fast monitor completion service."""
from pathlib import Path
import re
import unittest
import test_balance_policy as balance_tests

ROOT = Path(__file__).resolve().parents[1]


def function(source, name):
    start = re.search(r'^void ' + name + r'\(', source, re.M).start()
    opening = source.index('{', start)
    depth, end = 1, opening + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]


MONITOR_STUBS = r'''
typedef enum { SSP_EIS_BQ_READ_OK, SSP_EIS_BQ_READ_BUSY,
               SSP_EIS_BQ_READ_IO_ERROR, SSP_EIS_BQ_READ_DATA_INVALID
} tSSPEisBqReadResult_t;
typedef enum { BQMON_STEP_VCELL, BQMON_STEP_GPIO, BQMON_STEP_BALANCE,
               BQMON_STEP_FAULT, BQMON_STEP_MAX } tBQMonitorStep_t;
static tBQMonitorStep_t sStep;
static tSSPEisBqReadResult_t read_result = SSP_EIS_BQ_READ_OK;
static unsigned sample_reads;
static uint16_t quiet_max = 4080;
static tSSPEisBqReadResult_t SSP_EIS_ReadBqSample(void) {
    unsigned i;
    int8_t prepared;
    sample_reads++;
    prepared = SSP_BALANCE_PrepareVoltageSample();
    if (prepared == 0) return SSP_EIS_BQ_READ_BUSY;
    if (prepared < 0) return SSP_EIS_BQ_READ_IO_ERROR;
    if (read_result == SSP_EIS_BQ_READ_OK) {
        for (i=0; i<13; i++) gDataCenter.Sample.cell_volt[i] = 4040;
        gDataCenter.Sample.cell_volt[4] = quiet_max;
        SSP_BALANCE_FinishVoltageSample(true);
    } else {
        SSP_BALANCE_FinishVoltageSample(false);
    }
    return read_result;
}
'''

CASES = r'''
static void start_pause(void) {
    unsigned i;
    ready = true;
    exclusive = false;
    read_result = SSP_EIS_BQ_READ_OK;
    quiet_max = 4080;
    for (i=0; i<13; i++) gDataCenter.Sample.cell_volt[i] = 4040;
    gDataCenter.Sample.cell_volt[4] = 4080;
    SSP_BALANCE_Init();
    SSP_BALANCE_Process();
    tick += 5000;
    SSP_BALANCE_Process();
    assert(SSP_BALANCE_GetState() == SSP_BALANCE_STATE_ACTIVE);
    assert(SSP_BALANCE_PrepareVoltageSample() == 0);
    assert(!SSP_BALANCE_IsVoltageSampleDue());
}
int main(void) {
    uint32_t paused_at, now;
    unsigned reads_before, resumes_before;
    /* Pause/readback takes 1 ms after a coarse monitor tick. At the next
       coarse tick only 199 ms have elapsed: reproduce the old 399 ms wait. */
    tick = 1;
    sStep = BQMON_STEP_VCELL;
    start_pause();
    paused_at = tick;
    reads_before = sample_reads;
    resumes_before = resumes;
    for (now=paused_at; now<paused_at+200; now++) {
        tick = now;
        SSP_BQ7982X_MONITOR_QuietSampleProcess();
    }
    assert(sample_reads == reads_before && resumes == resumes_before);
    assert(sStep == BQMON_STEP_VCELL);
    tick = paused_at + 200;
    SSP_BQ7982X_MONITOR_QuietSampleProcess();
    assert(sample_reads == reads_before+1 && resumes == resumes_before+1);
    assert(gSSP_BALANCE_Diagnostic.settle_ms == 200);
    assert(gSSP_BALANCE_Diagnostic.pair_valid == 1);
    assert(sStep == BQMON_STEP_GPIO && !SSP_BALANCE_IsVoltageSampleDue());
    tick++;
    SSP_BQ7982X_MONITOR_QuietSampleProcess();
    assert(sample_reads == reads_before+1 && resumes == resumes_before+1);

    /* An immediate command can pause while fault monitoring is next. Keep
       that rotation step; never drop the pending GPIO/fault read. */
    sStep = BQMON_STEP_FAULT;
    start_pause();
    tick += 200;
    reads_before = sample_reads;
    exclusive = true;
    SSP_BQ7982X_MONITOR_QuietSampleProcess();
    assert(sample_reads == reads_before);
    exclusive = false;
    ready = false;
    SSP_BQ7982X_MONITOR_QuietSampleProcess();
    assert(sample_reads == reads_before);
    ready = true;
    SSP_BQ7982X_MONITOR_QuietSampleProcess();
    assert(sample_reads == reads_before+1 && sStep == BQMON_STEP_FAULT);

    start_pause();
    quiet_max = 4848;
    tick += 200;
    resumes_before = resumes;
    SSP_BQ7982X_MONITOR_QuietSampleProcess();
    assert(resumes == resumes_before && SSP_BALANCE_GetCellMask() == 0);

    start_pause();
    tick += 200;
    sStep = BQMON_STEP_VCELL;
    read_result = SSP_EIS_BQ_READ_DATA_INVALID;
    resumes_before = resumes;
    SSP_BQ7982X_MONITOR_QuietSampleProcess();
    assert(resumes == resumes_before && sStep == BQMON_STEP_GPIO);
    start_pause();
    tick += 200;
    sStep = BQMON_STEP_FAULT;
    read_result = SSP_EIS_BQ_READ_IO_ERROR;
    SSP_BQ7982X_MONITOR_QuietSampleProcess();
    assert(!ready && sStep == BQMON_STEP_VCELL);

    /* unsigned elapsed-time arithmetic also works across SysTick wrap. */
    tick = UINT32_MAX-100;
    SSP_BALANCE_Init();
    sSamplePhase = 1;
    sPauseStartMs = tick;
    tick += 199;
    assert(!SSP_BALANCE_IsVoltageSampleDue());
    tick++;
    assert(SSP_BALANCE_IsVoltageSampleDue());
    puts("PASS: sample and resume at 200 ms, no early SPI/duplicate reads, EIS/offline/failure interlocks and tick wrap");
    return 0;
}
'''


class QuietSampleTimingTests(unittest.TestCase):
    def test_actual_deadline_and_monitor_service(self):
        balance = (ROOT / 'CubeCommon/L3_SSP/SSP_BALANCE.c').read_text(encoding='utf-8-sig')
        balance = re.sub(r'^#include[^\n]*\n', '', balance, flags=re.M)
        monitor = (ROOT / 'CubeCommon/L3_SSP/SSP_BQ7982X_MONITOR.c').read_text(encoding='utf-8-sig')
        compiler = balance_tests.BalancePolicyTests('test_actual_state_machine')
        compiler.compile_and_run(balance_tests.STUBS + balance + MONITOR_STUBS +
                                 function(monitor, 'SSP_BQ7982X_MONITOR_QuietSampleProcess') + CASES)


if __name__ == '__main__':
    unittest.main()
