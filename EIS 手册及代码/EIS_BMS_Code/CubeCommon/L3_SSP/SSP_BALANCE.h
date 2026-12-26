#ifndef __SSP_BALANCE_H__
#define __SSP_BALANCE_H__

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    SSP_BALANCE_STATE_DISABLED = 0,
    SSP_BALANCE_STATE_IDLE,
    SSP_BALANCE_STATE_WAIT_START,
    SSP_BALANCE_STATE_ACTIVE,
    SSP_BALANCE_STATE_STOP_PENDING,
    SSP_BALANCE_STATE_ERROR,
} tSSPBalanceState_t;

void SSP_BALANCE_Init(void);
void SSP_BALANCE_Process(void);

/* This is also the EIS interlock. It performs no SPI access while EIS owns
 * the bus and returns false if a hardware stop cannot be completed. */
bool SSP_BALANCE_Stop(void);

tSSPBalanceState_t SSP_BALANCE_GetState(void);
uint16_t SSP_BALANCE_GetCellMask(void);
int8_t SSP_BALANCE_GetLastError(void);

/* 0xBA, little endian, version 1. Raw/quiet voltages belong to the same
 * sampling cycle; raw values are diagnostic only, never safety/SOC inputs. */
#pragma pack(push, 1)
typedef struct
{
    uint8_t version, state, sample_phase, event;
    uint16_t selected_mask, sample_mask;
    uint32_t event_sequence, event_tick_ms, sample_sequence, sample_tick_ms;
    uint32_t start_count, stop_count, pause_count, last_start_ms, last_stop_ms;
    uint8_t raw_bal_stat, pause_ctrl2, last_error, pair_valid;
    uint8_t last_stop_reason, reserved[3];
    uint16_t settle_ms, max_change_mv;
    uint16_t raw_mv[13], quiet_mv[13];
} tSSPBalanceDiagnostic_t;
#pragma pack(pop)
extern tSSPBalanceDiagnostic_t gSSP_BALANCE_Diagnostic;
void SSP_BALANCE_RefreshDiagnostic(void);
/* -1: I/O failure, 0: settling (caller must yield), 1: ready to read. */
int8_t SSP_BALANCE_PrepareVoltageSample(void);
/* Read-only deadline check for the fast, nonblocking monitor service. */
bool SSP_BALANCE_IsVoltageSampleDue(void);
void SSP_BALANCE_FinishVoltageSample(bool valid);

#endif
