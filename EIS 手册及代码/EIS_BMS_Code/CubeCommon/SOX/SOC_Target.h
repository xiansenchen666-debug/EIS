#ifndef SOC_TARGET_H
#define SOC_TARGET_H

#include <stdbool.h>
#include <stdint.h>

#include "SOC_Interface.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SOC_TARGET_TASK_PERIOD_MS 10U

/* Call once after DataCenter/SSP initialization, then call Task10ms every 10 ms. */
void SOC_Target_Init(void);
void SOC_Target_Task10ms(void);

bool SOC_Target_IsReady(void);
bool SOC_Target_AreSamplesReady(void);
uint32_t SOC_Target_GetRelaxTimeSeconds(void);

/* Optional service/diagnostic override of the built-in debounced detector. */
void SOC_Target_SetFullFlags(bool full_charge, bool full_discharge);

/* Init treats NVM as invalid. A storage owner may load a complete record
 * after Init and before the initial wake calculation becomes ready. */
bool SOC_Target_LoadNvm(const tSOC_NvmData_t *data, bool valid);
void SOC_Target_ExportNvm(tSOC_NvmData_t *data);
bool SOC_Target_IsNvmSaveRequested(void);
void SOC_Target_AcknowledgeNvmSaved(void);

#ifdef __cplusplus
}
#endif

#endif
