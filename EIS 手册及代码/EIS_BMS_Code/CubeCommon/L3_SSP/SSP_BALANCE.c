#include "SSP_BALANCE.h"

#include <limits.h>
#include <string.h>

#include "BSP_BQ7982X_APP.h"
#include "ProjectConfig.h"
#include "SSP_DR19_CONFIG.h"
#include "SSP_EIS.h"
#include "SSP_PROTECT.h"
#include "data_center.h"

static tSSPBalanceState_t sState;
static uint16_t sSelectedMask;
static uint16_t sCandidateMask;
static uint32_t sCandidateStartMs;
static uint32_t sRoundStartMs;
static int8_t sLastError;
static uint8_t sSamplePhase; /* 0=running/idle, 1=settling, 2=sample complete */
static uint32_t sPauseStartMs;
static bool sRawPending;
static uint8_t sBalanceReadBuf[(MAXBYTES + 6) * TOTALBOARDS + 64u];
tSSPBalanceDiagnostic_t gSSP_BALANCE_Diagnostic;

static void SSP_BALANCE_Event(uint8_t event)
{
    gSSP_BALANCE_Diagnostic.event = event;
    gSSP_BALANCE_Diagnostic.event_sequence++;
    gSSP_BALANCE_Diagnostic.event_tick_ms = sys_gettick();
}

void SSP_BALANCE_RefreshDiagnostic(void)
{
    gSSP_BALANCE_Diagnostic.version = 1u;
    gSSP_BALANCE_Diagnostic.state = (uint8_t)sState;
    gSSP_BALANCE_Diagnostic.sample_phase = sSamplePhase;
    gSSP_BALANCE_Diagnostic.selected_mask = sSelectedMask;
    gSSP_BALANCE_Diagnostic.last_error = (uint8_t)sLastError;
}

static tSSPBalanceState_t SSP_BALANCE_IdleState(void)
{
#if (DR19_BALANCE_ENABLE != 0u)
    return SSP_BALANCE_STATE_IDLE;
#else
    return SSP_BALANCE_STATE_DISABLED;
#endif
}

static void SSP_BALANCE_ResetCandidate(void)
{
    sCandidateMask = 0u;
    sCandidateStartMs = 0u;
}

static bool SSP_BALANCE_ReadPackLimits(
    uint16_t *minimum_mv, uint16_t *maximum_mv)
{
    uint8_t cell;
    uint16_t minimum;
    uint16_t maximum;

    if ((minimum_mv == NULL) || (maximum_mv == NULL) ||
        (SSP_EIS_GetCellCount() != DR19_CELL_COUNT))
    {
        return false;
    }

    minimum = gDataCenter.Sample.cell_volt[0];
    maximum = minimum;
    for (cell = 1u; cell < DR19_CELL_COUNT; cell++)
    {
        uint16_t voltage_mv = gDataCenter.Sample.cell_volt[cell];

        if (voltage_mv < minimum)
        {
            minimum = voltage_mv;
        }
        if (voltage_mv > maximum)
        {
            maximum = voltage_mv;
        }
    }

    *minimum_mv = minimum;
    *maximum_mv = maximum;
    return true;
}

static bool SSP_BALANCE_ConditionsValid(uint16_t *delta_mv)
{
    int32_t current_ma;
    uint16_t minimum_mv;
    uint16_t maximum_mv;

    if ((delta_mv == NULL) || !SSP_EIS_IsBqReady() ||
        SSP_EIS_IsMeasuringExclusive() ||
        !DataCenter_IsCellSampleFresh() ||
        !DataCenter_IsCurrentSampleFreshValid() ||
        !DataCenter_IsBqFaultSampleFresh() ||
        !DataCenter_AreSafetyInputsValid() ||
        (SSP_PROTECT_GetFlags() != 0u) ||
        !SSP_BALANCE_ReadPackLimits(&minimum_mv, &maximum_mv))
    {
        return false;
    }

    current_ma = DataCenter_GetBqProtectionCurrentMa();
    if (current_ma == INT32_MIN)
    {
        return false;
    }

    /* Permit charging and the idle deadband; reject discharge only.
     * Temperature faults remain covered by the shared safety interlocks. */
    if (current_ma < -DR19_BALANCE_IDLE_CURRENT_MA)
    {
        return false;
    }

    if ((minimum_mv < DR19_BALANCE_MIN_CELL_MV) ||
        (maximum_mv >= DR19_SW_OV_SET_MV))
    {
        return false;
    }

    *delta_mv = (uint16_t)(maximum_mv - minimum_mv);
    return true;
}

static uint16_t SSP_BALANCE_SelectCells(uint16_t minimum_delta_mv)
{
    uint8_t cell;
    uint16_t mask = 0u;
    uint16_t minimum_mv = gDataCenter.Sample.cell_volt[0];

    for (cell = 1u; cell < DR19_CELL_COUNT; cell++)
    {
        if (gDataCenter.Sample.cell_volt[cell] < minimum_mv)
        {
            minimum_mv = gDataCenter.Sample.cell_volt[cell];
        }
    }

    /* Select every eligible cell; the AFE alternates odd/even channels. */
    for (cell = 0u; cell < DR19_CELL_COUNT; cell++)
    {
        uint16_t voltage_mv = gDataCenter.Sample.cell_volt[cell];

        if ((uint32_t)voltage_mv >= ((uint32_t)minimum_mv + minimum_delta_mv))
        {
            mask |= (uint16_t)(1u << cell);
        }
    }
    return mask;
}

static bool SSP_BALANCE_StartRound(uint16_t cell_mask, uint32_t now)
{
    bq7982x_dev_t *device = SSP_EIS_GetDevice();

    if ((device == NULL) ||
        (BQ7982X_SetCellBalancing(
             0u, device, cell_mask, DR19_BALANCE_ROUND_TIME_SEC,
             FRMWRT_SGL_W) < 0))
    {
        sLastError = -1;
        sSelectedMask = 0u;
        sState = SSP_BALANCE_STATE_ERROR;
        /* A balance-only write can fail while the monitor path is still
         * healthy.  Do not revoke the pack-online flag here; the next
         * balance cycle will retry without making all cell voltages invalid. */
        return false;
    }

    sLastError = 0;
    sSelectedMask = cell_mask;
    sRoundStartMs = now;
    sState = SSP_BALANCE_STATE_ACTIVE;
    gSSP_BALANCE_Diagnostic.start_count++;
    gSSP_BALANCE_Diagnostic.last_start_ms = now;
    SSP_BALANCE_Event(1u);
    SSP_BALANCE_ResetCandidate();
    return true;
}

void SSP_BALANCE_Init(void)
{
    sSamplePhase = 0u;
    sPauseStartMs = 0u;
    sRawPending = false;
    memset(&gSSP_BALANCE_Diagnostic, 0, sizeof(gSSP_BALANCE_Diagnostic));
    gSSP_BALANCE_Diagnostic.version = 1u;
    sState = SSP_BALANCE_IdleState();
    sSelectedMask = 0u;
    sRoundStartMs = 0u;
    sLastError = 0;
    SSP_BALANCE_ResetCandidate();
}

bool SSP_BALANCE_Stop(void)
{
    bq7982x_dev_t *device;
    bool was_active = (sSelectedMask != 0u) || (sSamplePhase != 0u) ||
                      (sState == SSP_BALANCE_STATE_ERROR) ||
                      (sState == SSP_BALANCE_STATE_STOP_PENDING);

    if (!SSP_EIS_IsBqReady() || SSP_EIS_IsMeasuringExclusive())
    {
        if ((sState == SSP_BALANCE_STATE_ACTIVE) ||
            (sState == SSP_BALANCE_STATE_STOP_PENDING))
        {
            sState = SSP_BALANCE_STATE_STOP_PENDING;
        }
        return false;
    }

    device = SSP_EIS_GetDevice();
    if ((device == NULL) ||
        (BQ7982X_StopCellBalancing(0u, device, FRMWRT_SGL_W) < 0))
    {
        sLastError = -1;
        sSelectedMask = 0u;
        sState = SSP_BALANCE_STATE_ERROR;
        /* Stopping a timer bank is best effort.  A failed balance cleanup is
         * not proof that the BQ monitor link is down. */
        return false;
    }

    if (was_active)
    {
        /* A stopped FET still needs a quiet conversion before publication. */
        sSamplePhase = 1u;
        sPauseStartMs = sys_gettick();
        gSSP_BALANCE_Diagnostic.stop_count++;
        gSSP_BALANCE_Diagnostic.last_stop_ms = sPauseStartMs;
        SSP_BALANCE_Event(2u);
        gSSP_BALANCE_Diagnostic.last_stop_reason = 1u;
    }
    sLastError = 0;
    sSelectedMask = 0u;
    sRoundStartMs = 0u;
    sState = SSP_BALANCE_IdleState();
    SSP_BALANCE_ResetCandidate();
    return true;
}

void SSP_BALANCE_Process(void)
{
    uint32_t now = sys_gettick();
    uint16_t delta_mv;
    uint16_t cell_mask;

#if (DR19_BALANCE_ENABLE == 0u)
    if ((sState == SSP_BALANCE_STATE_ACTIVE) ||
        (sState == SSP_BALANCE_STATE_STOP_PENDING))
    {
        (void)SSP_BALANCE_Stop();
    }
    sState = SSP_BALANCE_STATE_DISABLED;
    return;
#endif

    if (!SSP_EIS_IsBqReady())
    {
        if (sState == SSP_BALANCE_STATE_ACTIVE)
        {
            sState = SSP_BALANCE_STATE_STOP_PENDING;
        }
        else if (sState == SSP_BALANCE_STATE_WAIT_START)
        {
            sState = SSP_BALANCE_STATE_IDLE;
            SSP_BALANCE_ResetCandidate();
        }
        return;
    }

    if (SSP_EIS_IsMeasuringExclusive())
    {
        if (sState == SSP_BALANCE_STATE_ACTIVE)
        {
            sState = SSP_BALANCE_STATE_STOP_PENDING;
        }
        return;
    }

    if ((sState == SSP_BALANCE_STATE_STOP_PENDING) ||
        (sState == SSP_BALANCE_STATE_ERROR))
    {
        (void)SSP_BALANCE_Stop();
        return;
    }

    if (!SSP_BALANCE_ConditionsValid(&delta_mv))
    {
        if (sState == SSP_BALANCE_STATE_ACTIVE)
        {
            (void)SSP_BALANCE_Stop();
            gSSP_BALANCE_Diagnostic.last_stop_reason = 2u;
        }
        else
        {
            sState = SSP_BALANCE_STATE_IDLE;
            SSP_BALANCE_ResetCandidate();
        }
        return;
    }

    if (sState == SSP_BALANCE_STATE_ACTIVE)
    {
        if (sSamplePhase == 1u)
        {
            return; /* Never restart timers while a quiet sample is pending. */
        }
        if (delta_mv <= DR19_BALANCE_STOP_DELTA_MV)
        {
            (void)SSP_BALANCE_Stop();
            gSSP_BALANCE_Diagnostic.last_stop_reason = 3u;
            return;
        }

        if (sSamplePhase == 2u)
        {
            if (ResumeBalCtrl(0u, SSP_EIS_GetDevice(), FRMWRT_SGL_W) == 0u)
            {
                sLastError = -3;
                SSP_BALANCE_Event(6u);
                SSP_EIS_InvalidateBqCommunication();
                return;
            }
            sSamplePhase = 0u;
            SSP_BALANCE_Event(5u);
        }

        if ((uint32_t)(now - sRoundStartMs) >=
            (DR19_BALANCE_ROUND_TIME_SEC * 1000u))
        {
            cell_mask = SSP_BALANCE_SelectCells(
                DR19_BALANCE_STOP_DELTA_MV);
            if (cell_mask == 0u)
            {
                (void)SSP_BALANCE_Stop();
                gSSP_BALANCE_Diagnostic.last_stop_reason = 4u;
            }
            else
            {
                (void)SSP_BALANCE_StartRound(cell_mask, now);
            }
        }
        return;
    }

    if (sSamplePhase != 0u)
    {
        return;
    }
    if (delta_mv < DR19_BALANCE_START_DELTA_MV)
    {
        sState = SSP_BALANCE_STATE_IDLE;
        SSP_BALANCE_ResetCandidate();
        return;
    }

    cell_mask = SSP_BALANCE_SelectCells(DR19_BALANCE_START_DELTA_MV);
    if (cell_mask == 0u)
    {
        sState = SSP_BALANCE_STATE_IDLE;
        SSP_BALANCE_ResetCandidate();
        return;
    }

    if ((sState != SSP_BALANCE_STATE_WAIT_START) ||
        (cell_mask != sCandidateMask))
    {
        sCandidateMask = cell_mask;
        sCandidateStartMs = now;
        sState = SSP_BALANCE_STATE_WAIT_START;
        return;
    }

    if ((uint32_t)(now - sCandidateStartMs) >=
        DR19_BALANCE_START_DELAY_MS)
    {
        (void)SSP_BALANCE_StartRound(cell_mask, now);
    }
}

tSSPBalanceState_t SSP_BALANCE_GetState(void)
{
    return sState;
}

uint16_t SSP_BALANCE_GetCellMask(void)
{
    return sSelectedMask;
}

int8_t SSP_BALANCE_GetLastError(void)
{
    return sLastError;
}

bool SSP_BALANCE_IsVoltageSampleDue(void)
{
    return (sSamplePhase == 1u) &&
           ((uint32_t)(sys_gettick() - sPauseStartMs) >=
            DR19_BALANCE_SAMPLE_SETTLE_MS);
}

int8_t SSP_BALANCE_PrepareVoltageSample(void)
{
    bq7982x_dev_t *dev = SSP_EIS_GetDevice();
    uint8_t cell;

    if (!SSP_EIS_IsBqReady() || (dev == NULL))
    {
        return -1;
    }
    if ((sState == SSP_BALANCE_STATE_ERROR) ||
        (sState == SSP_BALANCE_STATE_STOP_PENDING))
    {
        /* Hardware balancing state is unknown after a failed write. */
        if (!SSP_BALANCE_Stop())
        {
            return -1;
        }
        sSamplePhase = 1u;
        sPauseStartMs = sys_gettick();
    }
    if ((sSamplePhase == 0u) && (sState == SSP_BALANCE_STATE_ACTIVE))
    {
        gSSP_BALANCE_Diagnostic.pair_valid = 0u;
        gSSP_BALANCE_Diagnostic.sample_mask = sSelectedMask;
        if ((GetBalSts(0u, dev, sBalanceReadBuf, FRMWRT_SGL_R) == 0u) ||
            (GetVCell(0u, dev, sBalanceReadBuf, FRMWRT_SGL_R) != 0u))
        {
            sLastError = -2;
            SSP_BALANCE_Event(6u);
            return -1;
        }
        gSSP_BALANCE_Diagnostic.raw_bal_stat = dev->BalStat.reg;
        for (cell = 0u; cell < DR19_CELL_COUNT; cell++)
        {
            gSSP_BALANCE_Diagnostic.raw_mv[cell] =
                (uint16_t)(dev->Vcellx[cell] * 1000.0f + 0.5f);
        }
        if (PauseBalCtrl(0u, dev, FRMWRT_SGL_W) == 0u)
        {
            sLastError = -2;
            SSP_BALANCE_Event(6u);
            return -1;
        }
        gSSP_BALANCE_Diagnostic.pause_ctrl2 = dev->BalCtrl2.reg;
        gSSP_BALANCE_Diagnostic.pause_count++;
        sRawPending = true;
        sSamplePhase = 1u;
        sPauseStartMs = sys_gettick();
        SSP_BALANCE_Event(3u);
        return 0;
    }
    if ((sSamplePhase == 1u) && !SSP_BALANCE_IsVoltageSampleDue())
    {
        return 0;
    }
    return 1;
}

void SSP_BALANCE_FinishVoltageSample(bool valid)
{
    uint8_t cell;
    uint16_t maximum_change = 0u;
    gSSP_BALANCE_Diagnostic.pair_valid = 0u;
    if (!valid)
    {
        sRawPending = false;
        if ((sSelectedMask == 0u) && (sSamplePhase == 0u))
        {
            return; /* An idle/EIS ADC failure is not a balancing failure. */
        }
        sLastError = -4;
        SSP_BALANCE_Event(6u);
        /* Leave paused; safety processing must stop rather than resume. */
        (void)SSP_BALANCE_Stop();
        sLastError = -4;
        gSSP_BALANCE_Diagnostic.last_stop_reason = 5u;
        return;
    }
    gSSP_BALANCE_Diagnostic.sample_sequence++;
    gSSP_BALANCE_Diagnostic.sample_tick_ms = sys_gettick();
    gSSP_BALANCE_Diagnostic.settle_ms = (sSamplePhase == 1u) ?
        (uint16_t)(sys_gettick() - sPauseStartMs) : 0u;
    for (cell = 0u; cell < DR19_CELL_COUNT; cell++)
    {
        uint16_t quiet = gDataCenter.Sample.cell_volt[cell];
        uint16_t raw = gSSP_BALANCE_Diagnostic.raw_mv[cell];
        uint16_t change = (quiet > raw) ? quiet - raw : raw - quiet;
        gSSP_BALANCE_Diagnostic.quiet_mv[cell] = quiet;
        if (change > maximum_change) maximum_change = change;
    }
    gSSP_BALANCE_Diagnostic.max_change_mv = sRawPending ? maximum_change : 0u;
    gSSP_BALANCE_Diagnostic.pair_valid = sRawPending ? 1u : 0u;
    if (!sRawPending) gSSP_BALANCE_Diagnostic.sample_mask = 0u;
    sRawPending = false;
    if (sSamplePhase != 0u)
    {
        sSamplePhase = (sState == SSP_BALANCE_STATE_ACTIVE) ? 2u : 0u;
        SSP_BALANCE_Event(4u);
        if (sSamplePhase == 2u)
        {
            /* Recheck the newly published quiet sample and resume/stop now;
             * do not add another 200 ms balance task period to the pause. */
            SSP_BALANCE_Process();
        }
    }
}
