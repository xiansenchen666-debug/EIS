"""Exercise NTC2 exclusion through actual temperature latches and MOS judges."""
from pathlib import Path
import re
import unittest

import test_balance_policy as balance_tests
from test_shutdown import function

ROOT = Path(__file__).resolve().parents[1]


class Ntc2MosTests(unittest.TestCase):
    def test_ntc2_excluded_and_other_protections_retained(self):
        dc = (ROOT / 'CubeCommon/data_center.c').read_text(encoding='utf-8-sig')
        header = (ROOT / 'CubeCommon/data_center.h').read_text(encoding='utf-8-sig')
        protect = (ROOT / 'CubeCommon/L3_SSP/SSP_PROTECT.c').read_text(encoding='utf-8-sig')
        mos = (ROOT / 'CubeCommon/L3_SSP/SSP_MOS.c').read_text(encoding='utf-8-sig')
        test_faults = re.search(r'typedef enum\s*\{[^{}]*DC_SAFETY_FAULT_CELL_INVALID[^{}]*\}\s*tDC_SafetyFault_t;', header).group()
        body = r'''
#include <assert.h>
#include <stddef.h>
#include <string.h>
#include "SSP_PROTECT.h"
#include "SSP_DR19_CONFIG.h"
'''+test_faults+r'''
#define eSSP_DIAGNOSE_MAX 11
typedef struct { uint8_t active; uint32_t set_count_ms, release_count_ms; } tProtectLatch_t;
typedef struct {
    uint8_t Prt_Number, ReleaseEnable;
    struct { void (*Hook)(void); } Warning, Release;
} tDiagnoseList_t;
static tProtectLatch_t sLatch[11];
static uint32_t sFlags;
static bool sChargeAllowed, sDischargeAllowed;
tSSPProtectCudConfig_t gSSP_PROTECT_CudConfig;
int32_t gSSP_PROTECT_ChargeCurrentMa = 1000;
int32_t gSSP_PROTECT_DischargeCurrentMa = 1000;
int32_t gSSP_PROTECT_AbsoluteCurrentMa;
static struct {
    struct { int t_max, t_min, t_mos; } FeatTemp;
    struct { unsigned flt; } FeatDiag;
} gDataCenter;
static uint32_t tick;
static uint32_t sNtc1SampleTick, sNtc2SampleTick;
static bool sNtc1Valid = true, sNtc2Valid = true, sBqCurrentValid = true;
static bool sBqCellTempValid = true, sBqFaultSampleValid = true;
static bool cell_valid = true, bq_fresh = true;
static int bq_temp = 25;
static uint32_t sys_gettick(void) { return tick; }
static bool DataCenter_IsCellSampleValid(void) { return cell_valid; }
static bool DataCenter_IsCellSampleFresh(void) { return cell_valid; }
static bool DataCenter_IsCurrentSampleFreshValid(void) { return sBqCurrentValid; }
static bool DataCenter_IsBqCellTempSampleFreshValid(void) { return bq_fresh; }
static bool DataCenter_IsBqFaultSampleFresh(void) { return sBqFaultSampleValid; }
static int32_t DataCenter_GetBqCellTempC(void) { return bq_temp; }
static bool SSP_EIS_IsBqReady(void) { return true; }
static void Protect_SetBit(uint8_t bit, bool active) {
    if (active) sFlags |= 1u << bit; else sFlags &= ~(1u << bit);
}
'''
        for name in ('DataCenter_IsFresh', 'DataCenter_IsNtc1SampleFreshValid',
                     'DataCenter_GetSafetyFaultFlags',
                     'DataCenter_AreSafetyInputsValid', 'DataCenter_AreMosSafetyInputsValid'):
            body += '\n' + function(dc, name)
        body += '\n' + re.search(r'^uint8_t DataCenter_GetFreshNtcMask\(void\)\n\{.*?^\}',
                                 dc, re.M | re.S).group()
        for name in ('Protect_UpdateByItem', 'Protect_UpdatePermissions',
                     'SSP_PROTECT_IsChargeAllowed', 'SSP_PROTECT_IsDischargeAllowed'):
            body += '\n' + function(protect, name)
        for name in ('SSP_MOS_SafetyInterlocksHealthy', 'SSP_MOS_ChargeJudge', 'SSP_MOS_DischargeJudge'):
            body += '\n' + function(mos, name)
        body += r'''
int main(void) {
    unsigned bit, i;
    const unsigned temp_bits[] = {DR19_PROTECT_BIT_CHG_HT1, DR19_PROTECT_BIT_DSG_HT1,
        DR19_PROTECT_BIT_CHG_LT1, DR19_PROTECT_BIT_DSG_LT1};
    assert(DataCenter_GetFreshNtcMask() == 3);
    tick = DR19_LOCAL_ADC_SAMPLE_MAX_AGE_MS + 1u;
    sNtc1SampleTick = tick;
    assert(DataCenter_GetFreshNtcMask() == 1);
    assert(DataCenter_GetSafetyFaultFlags() == 0); /* Stale NTC2 is diagnostic only. */
    sNtc2Valid = false;
    assert(DataCenter_GetSafetyFaultFlags() == 0);
    Protect_UpdatePermissions();
    assert(SSP_MOS_ChargeJudge() && SSP_MOS_DischargeJudge());

    sNtc1SampleTick = 0;
    assert(DataCenter_GetSafetyFaultFlags() == DC_SAFETY_FAULT_LOCAL_ADC_STALE);
    Protect_UpdatePermissions();
    assert(!SSP_MOS_ChargeJudge() && !SSP_MOS_DischargeJudge());
    sNtc1SampleTick = tick;
    sNtc1Valid = false;
    assert(DataCenter_GetSafetyFaultFlags() ==
           (DC_SAFETY_FAULT_NTC1_RAIL | DC_SAFETY_FAULT_LOCAL_ADC_STALE));
    sNtc1Valid = true;
    cell_valid = false;
    assert(DataCenter_GetSafetyFaultFlags() == DC_SAFETY_FAULT_CELL_INVALID);
    Protect_UpdatePermissions();
    assert(!SSP_MOS_ChargeJudge() && !SSP_MOS_DischargeJudge());
    cell_valid = true;
    for (i = 0; i < 4; i++) {
        tDiagnoseList_t item = {0};
        tSSPProtectCudItem_t *config;
        bool low = i >= 2;
        bit = temp_bits[i]; item.Prt_Number = (uint8_t)bit; item.ReleaseEnable = 1;
        config = &gSSP_PROTECT_CudConfig.item[bit];
        config->unit = SSP_PROTECT_CUD_UNIT_C;
        config->flags = low ? SSP_PROTECT_CUD_FLAG_TRIGGER_LOW : 0;
        config->set_threshold = low ? 0 : 60;
        config->release_threshold = low ? 5 : 50;
        config->set_delay_ms = config->release_delay_ms = 20;
        gDataCenter.FeatTemp.t_max = 25;
        gDataCenter.FeatTemp.t_mos = 125;
        bq_temp = 25;
        assert(!Protect_UpdateByItem(&item, 25, 20));
        Protect_UpdatePermissions();
        assert(SSP_MOS_ChargeJudge() && SSP_MOS_DischargeJudge());
        /* Both local cell temperature and BQ temperature can trigger. */
        gDataCenter.FeatTemp.t_max = low ? -10 : 80;
        assert(Protect_UpdateByItem(&item, low ? -10 : 80, 20));
        Protect_UpdatePermissions();
        assert((i % 2 == 0) ? !SSP_MOS_ChargeJudge() : !SSP_MOS_DischargeJudge());
        gDataCenter.FeatTemp.t_max = 25;
        assert(!Protect_UpdateByItem(&item, 25, 20)); /* NTC2 invalid/hot permits recovery. */
        bq_temp = low ? -10 : 80;
        assert(Protect_UpdateByItem(&item, 25, 20));
        bq_temp = 25;
        bq_fresh = false;
        assert(Protect_UpdateByItem(&item, 25, 20)); /* Invalid BQ cannot release. */
        bq_fresh = true;
        assert(!Protect_UpdateByItem(&item, 25, 20));
    }
    return 0;
}
'''
        balance_tests.BalancePolicyTests('test_actual_state_machine').compile_and_run(body)


if __name__ == '__main__':
    unittest.main()
