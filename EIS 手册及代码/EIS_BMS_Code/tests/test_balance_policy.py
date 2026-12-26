"""Exercise the actual balance state machine with host-side hardware stubs."""

import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
SSP = ROOT / "CubeCommon/L3_SSP"
BSP = ROOT / "CubeCommon/L2_BSP"

STUBS = r"""
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "SSP_BALANCE.h"
#include "SSP_DR19_CONFIG.h"
#define FRMWRT_SGL_W 0
#define FRMWRT_SGL_R 1
#define MAXBYTES 128
#define TOTALBOARDS 1
typedef struct { struct { uint8_t reg; } BalStat, BalCtrl2; float Vcellx[13]; } bq7982x_dev_t;
static bq7982x_dev_t test_device;
static struct { struct { uint16_t cell_volt[13]; } Sample; } gDataCenter;
static uint32_t tick, protect_flags;
static int32_t current;
static uint8_t cell_count = 13;
static bool ready = true, exclusive, fresh = true, safety = true;
static unsigned starts, stops;
static unsigned pauses, resumes;
static bool pause_fail, resume_fail, raw_fail;
static uint16_t last_mask;
static uint32_t sys_gettick(void) { return tick; }
static bool SSP_EIS_IsBqReady(void) { return ready; }
static bool SSP_EIS_IsMeasuringExclusive(void) { return exclusive; }
static uint8_t SSP_EIS_GetCellCount(void) { return cell_count; }
static bq7982x_dev_t *SSP_EIS_GetDevice(void) { return &test_device; }
static void SSP_EIS_InvalidateBqCommunication(void) { ready = false; }
static int GetBalSts(int id, bq7982x_dev_t *d, uint8_t *b, int t) {
    (void)id; (void)b; (void)t; d->BalStat.reg = 8; return 1;
}
static int GetVCell(int id, bq7982x_dev_t *d, uint8_t *b, int t) {
    unsigned i; (void)id; (void)b; (void)t;
    for (i = 0; i < 13; i++) d->Vcellx[i] = (i == 4) ? 2.401f : 4.848f;
    return raw_fail ? 1 : 0;
}
static int PauseBalCtrl(int id, bq7982x_dev_t *d, int t) {
    (void)id; (void)t; pauses++; d->BalCtrl2.reg = 0x1A; return !pause_fail;
}
static int ResumeBalCtrl(int id, bq7982x_dev_t *d, int t) {
    (void)id; (void)d; (void)t; resumes++; return !resume_fail;
}
static bool DataCenter_IsCellSampleFresh(void) { return fresh; }
static bool DataCenter_IsCurrentSampleFreshValid(void) { return fresh; }
static bool DataCenter_IsBqFaultSampleFresh(void) { return fresh; }
static bool DataCenter_AreSafetyInputsValid(void) { return safety; }
static uint32_t SSP_PROTECT_GetFlags(void) { return protect_flags; }
static int32_t DataCenter_GetBqProtectionCurrentMa(void) { return current; }
static int BQ7982X_SetCellBalancing(uint8_t id, bq7982x_dev_t *dev,
                                  uint16_t mask, unsigned duration, int type) {
    (void)id; (void)dev; (void)type;
    assert(duration == 30u);
    last_mask = mask;
    starts++;
    return 0;
}
static int BQ7982X_StopCellBalancing(uint8_t id, bq7982x_dev_t *dev, int type) {
    (void)id; (void)dev; (void)type;
    stops++;
    return 0;
}
"""

CASES = r"""
static void start_at(int32_t current_ma) {
    unsigned before = starts;
    current = current_ma;
    SSP_BALANCE_Init();
    SSP_BALANCE_Process();
    assert(SSP_BALANCE_GetState() == SSP_BALANCE_STATE_WAIT_START);
    tick += 4999u;
    SSP_BALANCE_Process();
    assert(starts == before);
    tick++;
    SSP_BALANCE_Process();
    assert(SSP_BALANCE_GetState() == SSP_BALANCE_STATE_ACTIVE);
    assert(starts == before + 1u);
}
int main(void) {
    unsigned i;
    uint16_t delta;
    int32_t charge = 2000;
    int32_t discharge = -101;
    for (i = 0; i < 13; i++) gDataCenter.Sample.cell_volt[i] = 3900;
    gDataCenter.Sample.cell_volt[0] = 3940;
    gDataCenter.Sample.cell_volt[1] = 3939;
    gDataCenter.Sample.cell_volt[2] = 3935;
    start_at(0);
    start_at(100);
    start_at(-100);
    start_at(charge);
    assert(last_mask == 0x0007u);
    current = discharge;
    SSP_BALANCE_Process();
    assert(SSP_BALANCE_GetState() == SSP_BALANCE_STATE_IDLE);
    assert(stops == 1u);
    current = charge;
    gDataCenter.Sample.cell_volt[12] = 3899;
    assert(!SSP_BALANCE_ConditionsValid(&delta));
    gDataCenter.Sample.cell_volt[12] = 3900;
    cell_count = 12;
    assert(!SSP_BALANCE_ConditionsValid(&delta));
    cell_count = 13;
    fresh = false;
    assert(!SSP_BALANCE_ConditionsValid(&delta));
    fresh = true;
    safety = false;
    assert(!SSP_BALANCE_ConditionsValid(&delta));
    safety = true;
    protect_flags = 1u << DR19_PROTECT_BIT_CHG_HT1;
    assert(!SSP_BALANCE_ConditionsValid(&delta));
    protect_flags = 0;
    ready = false;
    assert(!SSP_BALANCE_ConditionsValid(&delta));
    ready = true;
    exclusive = true;
    assert(!SSP_BALANCE_ConditionsValid(&delta));
    exclusive = false;
    current = INT32_MIN;
    assert(!SSP_BALANCE_ConditionsValid(&delta));
    start_at(charge);
    for (i = 0; i < 13; i++) gDataCenter.Sample.cell_volt[i] = 3900;
    gDataCenter.Sample.cell_volt[0] = 3910;
    SSP_BALANCE_Process();
    assert(SSP_BALANCE_GetState() == SSP_BALANCE_STATE_ACTIVE);
    gDataCenter.Sample.cell_volt[0] = 3906;
    SSP_BALANCE_Process();
    assert(SSP_BALANCE_GetState() == SSP_BALANCE_STATE_ACTIVE);
    gDataCenter.Sample.cell_volt[0] = 3905;
    SSP_BALANCE_Process();
    assert(SSP_BALANCE_GetState() == SSP_BALANCE_STATE_IDLE);
    gDataCenter.Sample.cell_volt[0] = 3929;
    SSP_BALANCE_Process();
    assert(SSP_BALANCE_GetState() == SSP_BALANCE_STATE_IDLE);

    /* Every eligible cell, including adjacent cells and cell 13, is selected. */
    gDataCenter.Sample.cell_volt[0] = 3900;
    for (i = 1; i < 13; i++) gDataCenter.Sample.cell_volt[i] = 3930;
    start_at(0);
    assert(last_mask == 0x1FFEu);
    assert(SSP_BALANCE_GetCellMask() == last_mask);
    gDataCenter.Sample.cell_volt[1] = 3900;
    tick += 30000u;
    SSP_BALANCE_Process();
    assert(last_mask == 0x1FFCu);

    /* MCU protection stops an already running multi-cell round. */
    protect_flags = 1u << DR19_PROTECT_BIT_CHG_HT1;
    i = stops;
    SSP_BALANCE_Process();
    assert(stops == i + 1u);
    assert(SSP_BALANCE_GetCellMask() == 0u);
    protect_flags = 0u;
    start_at(charge);
    /* The EIS entry point must complete this stop before taking the bus. */
    assert(SSP_BALANCE_Stop());
    exclusive = true;
    i = starts;
    tick += 60000u;
    SSP_BALANCE_Process();
    assert(starts == i);
    assert(SSP_BALANCE_GetCellMask() == 0u);
    exclusive = false;
    for (i = 0; i < 13; i++) gDataCenter.Sample.cell_volt[i] = 3900;
    assert(SSP_BALANCE_SelectCells(DR19_BALANCE_START_DELTA_MV) == 0u);
    puts("PASS: all eligible cells, round refresh, charge/idle, protection and EIS interlocks");
    /* Reproduce the logged 2.4/4.8 V disturbance. Raw diagnostic values
       must never replace the quiet pack sample or restart balance timers. */
    for (i = 0; i < 13; i++) gDataCenter.Sample.cell_volt[i] = 4040;
    gDataCenter.Sample.cell_volt[4] = 4080;
    start_at(0);
    assert(sizeof(gSSP_BALANCE_Diagnostic) == 108);
    assert(SSP_BALANCE_PrepareVoltageSample() == 0);
    assert(pauses == 1 && resumes == 0);
    assert(gDataCenter.Sample.cell_volt[4] == 4080);
    assert(gSSP_BALANCE_Diagnostic.raw_mv[4] == 2401);
    i = starts;
    tick += 199;
    SSP_BALANCE_Process();
    assert(starts == i && resumes == 0);
    assert(SSP_BALANCE_PrepareVoltageSample() == 0);
    tick++;
    assert(SSP_BALANCE_PrepareVoltageSample() == 1);
    SSP_BALANCE_FinishVoltageSample(true);
    assert(gSSP_BALANCE_Diagnostic.pair_valid == 1);
    assert(gSSP_BALANCE_Diagnostic.max_change_mv == 1679);
    assert(gSSP_BALANCE_Diagnostic.settle_ms == 200);
    assert(resumes == 1);
    SSP_BALANCE_Process();
    assert(resumes == 1 && SSP_BALANCE_GetState() == SSP_BALANCE_STATE_ACTIVE);

    /* True quiet overvoltage must stop balance, not be hidden or resumed. */
    assert(SSP_BALANCE_PrepareVoltageSample() == 0);
    tick += 200;
    assert(SSP_BALANCE_PrepareVoltageSample() == 1);
    gDataCenter.Sample.cell_volt[4] = 4848;
    SSP_BALANCE_FinishVoltageSample(true);
    SSP_BALANCE_Process();
    assert(resumes == 1 && SSP_BALANCE_GetCellMask() == 0);
    assert(gDataCenter.Sample.cell_volt[4] == 4848);
    assert(SSP_BALANCE_PrepareVoltageSample() == 0);
    tick += 200;
    assert(SSP_BALANCE_PrepareVoltageSample() == 1);
    SSP_BALANCE_FinishVoltageSample(true);

    gDataCenter.Sample.cell_volt[4] = 4080;
    start_at(0);
    pause_fail = true;
    assert(SSP_BALANCE_PrepareVoltageSample() == -1);
    pause_fail = false;
    assert(SSP_BALANCE_PrepareVoltageSample() == 0);
    tick += 200;
    SSP_BALANCE_FinishVoltageSample(false);
    assert(SSP_BALANCE_GetCellMask() == 0 && resumes == 1);
    start_at(0);
    assert(SSP_BALANCE_PrepareVoltageSample() == 0);
    tick += 200;
    resume_fail = true;
    SSP_BALANCE_FinishVoltageSample(true);
    SSP_BALANCE_Process();
    assert(!ready);
    puts("PASS: quiet sampling, raw/quiet diagnostics, overvoltage and failure interlocks");
    return 0;
}
"""


DRIVER_STUBS = r"""
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "BSP_BQ7982X_REGS.h"
/* Rename an unrelated OTP field that MSVC treats as a keyword. */
#define _try bq_otp_try
#include "BSP_BQ7982X_REGS_TYPES.h"
#undef _try
#define TOTALBOARDS 1
#define FRMWRT_SGL_W 0x18
#define FRMWRT_SGL_R 0x00
#define FRMWRT_STK_W 0xFF
#define FRMWRT_ALL_W 0x08
typedef struct {
    cb_cellx_ctrl_t CbCellxCtrl;
    bal_ctrl1_t BalCtrl1;
    bal_ctrl2_t BalCtrl2;
} bq7982x_dev_t;
static uint8_t registers[0x800], active_count = 13;
static unsigned write_count, fail_at, go_count;
static uint8_t last_go;
static int ReadReg(uint8_t id, uint16_t address, uint8_t *buf,
                   uint8_t length, uint8_t timeout, uint8_t type) {
    (void)id; (void)length; (void)timeout; (void)type;
    buf[4] = registers[address]; return 7;
}
static int BQ7982X_ValidateReadFrames(const uint8_t *buf, uint8_t id,
                                    uint16_t addr, uint8_t len, uint8_t type, int n) {
    (void)buf; (void)id; (void)addr; (void)len; (void)type; return n == 7 ? 0 : -1;
}
static uint8_t BQ7982X_GetActiveCellCount(void) { return active_count; }
static int WriteReg(uint8_t id, uint16_t address, uint64_t data,
                    uint8_t length, uint8_t type) {
    assert(id == 0 && length == 1 && type == FRMWRT_SGL_W);
    assert(address < sizeof(registers));
    write_count++;
    if (fail_at != 0u && write_count == fail_at) return -1;
    if (address >= BQ7982X_CB_CELL26_CTRL_OFFSET &&
        address <= BQ7982X_CB_CELL26_CTRL_OFFSET + 25u) {
        assert(registers[BQ7982X_BAL_CTRL2_OFFSET] & BQ7982X_BAL_CTRL2_CB_PAUSE_MSK);
    }
    registers[address] = (uint8_t)data;
    if (address == BQ7982X_BAL_CTRL2_OFFSET && (data & BQ7982X_BAL_CTRL2_BAL_GO_MSK)) {
        last_go = (uint8_t)data;
        go_count++;
        registers[address] &= (uint8_t)(0xFFu ^ BQ7982X_BAL_CTRL2_BAL_GO_MSK);
    }
    return 0;
}
"""

DRIVER_CASES = r"""
static void assert_channels(uint16_t mask) {
    unsigned cell;
    for (cell = 1u; cell <= 13u; cell++) {
        uint16_t address = (uint16_t)(BQ7982X_CB_CELL26_CTRL_OFFSET + 26u - cell);
        assert(registers[address] == ((mask & (1u << (cell - 1u))) ? 1u : 0u));
    }
}
int main(void) {
    bq7982x_dev_t device = {0};
    unsigned before, failure, start_writes;
    assert(BQ7982X_SetCellBalancing(0, &device, 0x1FFEu, 30, FRMWRT_SGL_W) == 0);
    start_writes = write_count;
    assert_channels(0x1FFEu);
    assert(last_go == 0x0Bu && go_count == 1u);
    assert(registers[BQ7982X_BAL_CTRL1_OFFSET] == 0x3Fu);
    assert(device.BalCtrl2.reg == 0x0Au);

    assert(PauseBalCtrl(0, &device, FRMWRT_SGL_W));
    assert(registers[BQ7982X_BAL_CTRL2_OFFSET] == 0x1Au);
    assert(ResumeBalCtrl(0, &device, FRMWRT_SGL_W));
    assert(registers[BQ7982X_BAL_CTRL2_OFFSET] == 0x0Au);
    assert(go_count == 1u);

    /* A new round clears stale timers before latching its new candidates. */
    assert(BQ7982X_SetCellBalancing(0, &device, 0x0003u, 30, FRMWRT_SGL_W) == 0);
    assert_channels(0x0003u);
    assert(BQ7982X_StopCellBalancing(0, &device, FRMWRT_SGL_W) == 0);
    assert_channels(0u);
    assert(sBQ7982XBalanceTimerCell[0] == 0u);

    before = write_count;
    assert(BQ7982X_SetCellBalancing(0, &device, 0u, 30, FRMWRT_SGL_W) < 0);
    assert(BQ7982X_SetCellBalancing(0, &device, 0x2000u, 30, FRMWRT_SGL_W) < 0);
    active_count = 12u;
    assert(BQ7982X_SetCellBalancing(0, &device, 0x1000u, 30, FRMWRT_SGL_W) < 0);
    active_count = 13u;
    assert(BQ7982X_SetCellBalancing(0, &device, 1u, 0, FRMWRT_SGL_W) < 0);
    assert(write_count == before);

    /* No partial timer configuration may start after a failed write. */
    for (failure = 2u; failure <= start_writes; failure++) {
        write_count = go_count = 0u;
        fail_at = failure;
        assert(BQ7982X_SetCellBalancing(0, &device, 0x1FFEu, 30, FRMWRT_SGL_W) < 0);
        assert(go_count == 0u);
        assert(registers[BQ7982X_BAL_CTRL2_OFFSET] & BQ7982X_BAL_CTRL2_CB_PAUSE_MSK);
    }
    fail_at = 0u;
    assert(BQ7982X_StopCellBalancing(0, &device, FRMWRT_SGL_W) == 0);
    assert_channels(0u);
    puts("PASS: AFE AUTO_BAL, adjacent masks, pause/resume, stop, invalid masks and write failures");
    return 0;
}
"""


class BalancePolicyTests(unittest.TestCase):
    def test_actual_state_machine(self):
        source = (SSP / "SSP_BALANCE.c").read_text(encoding="utf-8-sig")
        source = re.sub(r'^#include[^\r\n]*', '', source, flags=re.M)
        self.compile_and_run(STUBS + source + CASES)

    def test_actual_afe_balance_driver(self):
        source = (BSP / "BSP_BQ7982X_APP.c").read_text(encoding="utf-8-sig")
        start = source.index("#define BQ7982X_BALANCE_CELL_COUNT")
        end = source.index("uint8_t GetBalSts(", start)
        self.compile_and_run(DRIVER_STUBS + source[start:end] + DRIVER_CASES)

    def compile_and_run(self, source):
        installer = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
        installation = subprocess.check_output(
            [str(installer), "-latest", "-products", "*", "-requires",
             "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
            text=True,
        ).strip()
        self.assertTrue(installation, "MSVC Build Tools are required")
        msvc = sorted((Path(installation) / "VC/Tools/MSVC").iterdir())[-1]
        kits = Path(os.environ["ProgramFiles(x86)"]) / "Windows Kits/10"
        sdk = sorted(path for path in (kits / "Include").iterdir()
                     if (kits / "Lib" / path.name / "ucrt/x64").exists())[-1]
        compiler = msvc / "bin/Hostx64/x64/cl.exe"
        env = dict(os.environ)
        env["PATH"] = str(compiler.parent) + os.pathsep + env["PATH"]
        with tempfile.TemporaryDirectory(prefix="balance_policy_") as folder:
            folder = Path(folder)
            test_source = folder / "balance.c"
            test_source.write_text(source, encoding="utf-8")
            executable = folder / "balance.exe"
            command = [str(compiler), "/nologo", "/utf-8", "/W4", "/WX", f"/I{SSP}", f"/I{BSP}",
                       f"/I{msvc / 'include'}", f"/I{sdk / 'ucrt'}", str(test_source),
                       f"/Fo{folder / 'balance.obj'}", f"/Fe{executable}", "/link",
                       f"/LIBPATH:{msvc / 'lib/x64'}",
                       f"/LIBPATH:{kits / 'Lib' / sdk.name / 'ucrt/x64'}",
                       f"/LIBPATH:{kits / 'Lib' / sdk.name / 'um/x64'}"]
            compiled = subprocess.run(command, env=env, capture_output=True,
                                      text=True, encoding="utf-8", errors="replace")
            self.assertEqual(compiled.returncode, 0, compiled.stdout + compiled.stderr)
            tested = subprocess.run([str(executable)], capture_output=True,
                                    text=True, encoding="utf-8", errors="replace")
            self.assertEqual(tested.returncode, 0, tested.stdout + tested.stderr)
            print(tested.stdout.strip())


if __name__ == "__main__":
    unittest.main()
