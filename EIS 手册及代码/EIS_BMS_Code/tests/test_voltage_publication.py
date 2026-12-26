"""Ensure every control-voltage publisher obeys the balance quiet gate."""
from pathlib import Path
import unittest
import test_balance_policy as balance_tests

ROOT = Path(__file__).resolve().parents[1]

STUBS = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <stdio.h>
#define DR19_CELL_SAMPLE_MAX_AGE_MS 1500u
#define ACTIVECHANNELS 13
#define DC_MAX_CELL_NUM 16
#define SSP_EIS_MAX_CELL_MV 6000.0f
#define FRMWRT_SGL_R 0
typedef float float32_t;
typedef enum { SSP_EIS_BQ_READ_OK, SSP_EIS_BQ_READ_BUSY,
               SSP_EIS_BQ_READ_IO_ERROR, SSP_EIS_BQ_READ_DATA_INVALID
} tSSPEisBqReadResult_t;
static struct { float Vcellx[13]; } sBQDev[1];
static struct { struct { uint16_t cell_volt[16]; } Sample; } gDataCenter;
static struct { uint8_t version, cell_count; uint16_t valid_mask, seen_mask, sampled_mask;
uint32_t sample_tick_ms, age_ms; uint16_t cell_mv[13]; } gSSP_EIS_CellDisplay;
static uint32_t tick;
static uint32_t sys_gettick(void) { return tick; }
static bool sBqReady = true, finish_valid;
static uint8_t sCellCount = 13, sBQRxBuffer[64];
static int8_t gate_result;
static int reads, finished, marked, invalidated, comm_invalidated, read_error;
static float voltage = 4.071f;
static int bad_cell = -1;
static int8_t SSP_BALANCE_PrepareVoltageSample(void) { return gate_result; }
static void SSP_BALANCE_FinishVoltageSample(bool valid) {
    finished++; finish_valid = valid;
}
static int GetVCell(int id, void *dev, void *buf, int type) {
    unsigned i; (void)id; (void)dev; (void)buf; (void)type;
    reads++;
    for (i=0; i<13; i++) sBQDev[0].Vcellx[i] = voltage;
    if (bad_cell >= 0) {
        sBQDev[0].Vcellx[bad_cell] = 6.48f;
        sBQDev[0].Vcellx[bad_cell+1] = 0.0f;
    }
    return read_error;
}
static void DataCenter_InvalidateCellSample(void) { invalidated++; }
static void SSP_EIS_InvalidateBqCommunication(void) { comm_invalidated++; }
static bool DataCenter_MarkCellSampleValid(uint8_t count) {
    assert(count == 13); marked++; return true;
}
'''

CASES = r'''
int main(void) {
    gDataCenter.Sample.cell_volt[0] = 4040;
    assert(SSP_EIS_ReadVoltageWithPolicy(true) == SSP_EIS_BQ_READ_BUSY);
    assert(SSP_EIS_ReadVoltageWithPolicy(false) == SSP_EIS_BQ_READ_BUSY);
    assert(reads == 0 && marked == 0 && finished == 0);
    assert(gDataCenter.Sample.cell_volt[0] == 4040);
    gate_result = -1;
    assert(SSP_EIS_ReadVoltageWithPolicy(true) == SSP_EIS_BQ_READ_IO_ERROR);
    assert(invalidated == 1 && comm_invalidated == 1 && reads == 0);
    assert(SSP_EIS_ReadVoltageWithPolicy(false) == SSP_EIS_BQ_READ_IO_ERROR);
    assert(invalidated == 1 && comm_invalidated == 1 && reads == 0);
    gate_result = 1;
    assert(SSP_EIS_ReadVoltageWithPolicy(true) == SSP_EIS_BQ_READ_OK);
    assert(reads == 1 && marked == 1 && finished == 1 && finish_valid);
    assert(gDataCenter.Sample.cell_volt[0] == 4071);
    /* A genuine quiet overvoltage remains visible for the SOC/protection
       range checks; do not replace it with the previous healthy value. */
    voltage = 4.848f;
    assert(SSP_EIS_ReadVoltageWithPolicy(true) == SSP_EIS_BQ_READ_OK);
    assert(gDataCenter.Sample.cell_volt[0] == 4848);
    read_error = 1;
    assert(SSP_EIS_ReadVoltageWithPolicy(true) == SSP_EIS_BQ_READ_IO_ERROR);
    assert(finished == 3 && !finish_valid);
    read_error = 0;
    voltage = 0;
    assert(SSP_EIS_ReadVoltageWithPolicy(true) == SSP_EIS_BQ_READ_DATA_INVALID);
    assert(finished == 4 && !finish_valid);
    assert(gDataCenter.Sample.cell_volt[0] == 4848);
    voltage = 4.1f;
    tick = 100;
    assert(SSP_EIS_ReadVoltageWithPolicy(true) == SSP_EIS_BQ_READ_OK);
    bad_cell = 4;
    voltage = 4.2f;
    tick = 200;
    assert(SSP_EIS_ReadVoltageWithPolicy(true) == SSP_EIS_BQ_READ_DATA_INVALID);
    assert(gSSP_EIS_CellDisplay.cell_mv[0] == 4200);
    assert(gSSP_EIS_CellDisplay.cell_mv[4] == 6480);
    assert(gSSP_EIS_CellDisplay.valid_mask == 0x1FCFu);
    assert(gSSP_EIS_CellDisplay.cell_mv[5] == 0 && gSSP_EIS_CellDisplay.sampled_mask == 0x1FFF);
    assert(gDataCenter.Sample.cell_volt[0] == 4100); /* protection never receives partial frame */
    tick = 1701;
    SSP_EIS_RefreshCellDisplay();
    assert(gSSP_EIS_CellDisplay.valid_mask == 0);
    bad_cell = -1;
    assert(SSP_EIS_ReadVoltageWithPolicy(true) == SSP_EIS_BQ_READ_OK);
    assert(gSSP_EIS_CellDisplay.valid_mask == 0x1FFF);
    read_error = 1;
    assert(SSP_EIS_ReadVoltageWithPolicy(false) == SSP_EIS_BQ_READ_IO_ERROR);
    assert(gSSP_EIS_CellDisplay.valid_mask == 0);
    puts("PASS: all voltage publishers yield while balancing settles; errors and real overvoltage remain visible");
    return 0;
}
'''


class VoltagePublicationTests(unittest.TestCase):
    def test_actual_shared_voltage_publisher(self):
        text = (ROOT / 'CubeCommon/L3_SSP/SSP_EIS.c').read_text(encoding='utf-8-sig')
        start = text.index('void SSP_EIS_RefreshCellDisplay(void)')
        fnstart = text.index('static tSSPEisBqReadResult_t SSP_EIS_ReadVoltageWithPolicy(')
        opening = text.index('{', fnstart)
        depth, end = 1, opening + 1
        while depth:
            depth += (text[end] == '{') - (text[end] == '}')
            end += 1
        compiler = balance_tests.BalancePolicyTests('test_actual_state_machine')
        compiler.compile_and_run(STUBS + text[start:end] + CASES)


if __name__ == '__main__':
    unittest.main()
