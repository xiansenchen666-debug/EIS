/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            CubeVersion.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-20
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
#include <rtthread.h>
#include "ProjectConfig.h"
#include "MSP_INIT_LIST.h"

#define DBG_LEVEL DBG_INFO
#define DBG_SECTION_NAME  "CubeVersion"
#include <rtdbg.h>

extern const uint8_t gMspADC_Ver;
extern const uint8_t gMspCRC_Ver;
extern const uint8_t gMspFlash_Ver;
extern const uint8_t gMspGPIO_Ver;
extern const uint8_t gMspINT_Ver;
extern const uint8_t gMspIT_Ver;
extern const uint8_t gMspIWTD_Ver;
extern const uint8_t gMspLPUART_Ver;
extern const uint8_t gMspMI2C_Ver;
extern const uint8_t gMspPWM_Ver;
extern const uint8_t gMspRTC_Ver;
extern const uint8_t gMspSPI_Ver;
extern const uint8_t gMspSYS_Ver;
extern const uint8_t gMspTIM_Ver;
extern const uint8_t gMspUART_Ver;
#if defined(N32L40X)
extern const uint8_t gMspCAN_Ver;
#endif

extern const uint8_t gBspEXFLASH_Ver;
extern const uint8_t gBspIP5356_Ver;
extern const uint8_t gBspKEY_Ver;

extern const uint8_t gSspCUD_Ver;
extern const uint8_t gSspDiagnose_Ver;
extern const uint8_t gFSM_Ver;

void CubeVersion_Show(void)
{
#ifdef N32G031
    LOG_I("MSPVer:%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d.",
    gMspADC_Ver,gMspCRC_Ver,gMspFlash_Ver,gMspGPIO_Ver,gMspINT_Ver,gMspIT_Ver,
    gMspIWTD_Ver,gMspLPUART_Ver,gMspMI2C_Ver,gMspPWM_Ver,gMspRTC_Ver,gMspSPI_Ver,
    gMspSYS_Ver,gMspTIM_Ver,gMspUART_Ver);
#elif defined(N32L40X)
    LOG_I("MSPVer:%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d.",
    gMspADC_Ver,gMspCRC_Ver,gMspFlash_Ver,gMspGPIO_Ver,gMspINT_Ver,gMspIT_Ver,
    gMspIWTD_Ver,gMspLPUART_Ver,gMspMI2C_Ver,gMspPWM_Ver,gMspRTC_Ver,gMspSPI_Ver,
    gMspSYS_Ver,gMspTIM_Ver,gMspUART_Ver,gMspCAN_Ver);
#endif
    
    LOG_I("BSPVer:%d,%d,%d.",gBspEXFLASH_Ver,gBspIP5356_Ver,gBspKEY_Ver);
    
    LOG_I("SSPVer:%d,%d.FSMVer:%d.",gSspCUD_Ver,gSspDiagnose_Ver,gFSM_Ver);
}
