/*
 * Copyright (c) 2025, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef BQ78706_APP_H_
#define BQ78706_APP_H_

#include "bsp_bq7982x.h"
#include "bsp_bq7982x_regs.h"

/*
 * BQ7982X 功能层接口。
 * SSP_EIS 使用这里的初始化、同步和 EIS 接口；SSP_BQ7982X_MONITOR 使用
 * 电压、电流、GPIO、均衡和故障接口。函数内部最终通过 ReadReg/WriteReg
 * 进入 BQ 专用通信层。
 */

// BQ 软件镜像初始化与设备唤醒/自动寻址。
void WakeStackDevice(void);
void BQParamInit(bq7982x_dev_t *pBQDev, bq7982x_syssta_t *pBQSta);
/**
 * @brief 地址分配和唤醒后配置接口。
 *
 */
int8_t AutoAddress(uint8_t *AddResponse, uint8_t *ReadBuf);
int8_t NVM_Register_Configuration(uint8_t BQID, bq7982x_dev_t *pBQDev);
/**
 * @brief 电芯均衡状态和暂停/恢复接口。
 *
 */
/* Automatic odd/even balancing for logical cells 1..13. Bit 0 selects cell 1;
 * adjacent cells may be selected together and the AFE alternates every 5 s.
 * The BQ timer value is rounded up to the next supported duration. */
int8_t BQ7982X_SetCellBalancing(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint16_t cell_mask,
    uint32_t balance_time_sec, uint8_t Writetype);
int8_t BQ7982X_StopCellBalancing(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
uint8_t PauseBalCtrl(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
uint8_t ResumeBalCtrl(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
uint8_t GetBalSts(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
int16_t GetBalRemainTime(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);

// /**
//  * @brief ADC, GPIO function group
//  *
//  */
// uint8_t AdcCtrlInit(uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t Writetype);
// uint8_t GpioConfInit(uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t Writetype);
// uint8_t AdcConversion(uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t Writetype);
// uint8_t GetADCStatus(
//     uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
// uint8_t GetADCDiagStatus(
//     uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
// uint8_t ADCReadyCheck(uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t *ReadBuf,
//     uint8_t Readtype);  //yan
uint8_t GetVCell(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
uint8_t GetCurrent(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
int8_t BQ7982X_StartMonitorAdc(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
uint8_t SetGpio20Output(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t high, uint8_t Writetype);
uint8_t GetVGpio(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
uint8_t BQ7982X_ReadGpio19NtcResultOnly(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf,
    bool invalidate_on_invalid);
int8_t DLPF_freeze(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
int8_t DLPF_Defreeze(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
int8_t TMUX_GPIO(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Writetype);
int8_t BQ7982X_SetGpio20High(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
int8_t BQ7982X_GotoSleep(uint8_t BQID, uint8_t Writetype);
int8_t BQ7982X_GotoShutdown(uint8_t BQID, uint8_t Writetype);

/* 监控数据单位：GetVCell 输出 V；GetCurrent 输出 CS 电压 mV；
 * DataCenter 再使用 2 mΩ 分流电阻将 CS 电压换算成系统电流 mA。 */
// /**
//  * @brief Diagnostic function group
//  *
//  */
// uint8_t GetAllFaults(
//     uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
uint8_t ResetAllFaults(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Writetype);
uint8_t MaskAllFaults(
    uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Writetype);
// uint8_t GpioOpnWrUpdate(
//     uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
// uint8_t CellOpnWrUpdate(
//     uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
// uint8_t AcompDiag(
//     uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
// uint8_t OTP(
//     uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Writetype);
// uint8_t CbfetDiag(
//     uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Writetype);
// /**
//  * @brief Added function group
//  *
//  */
// uint8_t OTUTInit(uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t Writetype);
int8_t DisableTimeout(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
int8_t VcOpnWrUpdate(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf,
    float MaxVol, float MinVol, uint8_t Readtype);
// uint8_t BusbarInit(uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t Writetype);
// uint8_t GetVBusbar(
//     uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
// uint8_t BusbarVCInit(uint8_t BQID, bq78706_dev_t *pBQDev, uint8_t Writetype);
// void TMP61(bq78706_dev_t *pBQDev);
// /**
//  * @brief EIS function group
//  *
//  */
void PWM_CRYSTAL(bq7982x_dev_t *pBQDev, uint8_t *ReadBuf);
uint8_t CheckSyncStatus(bq7982x_dev_t *pBQDev);
uint8_t AFE_Check_AllStable(bq7982x_dev_t *pBQDev);
uint8_t BQ7982X_NormalizeCellCount(uint8_t cell_count);
uint8_t BQ7982X_SetActiveCellCount(uint8_t cell_count);
uint8_t BQ7982X_GetActiveCellCount(void);
int8_t BQ7982X_ApplyActiveCellCount(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
int8_t BQ7982X_ReadActiveCellCount(uint8_t BQID, uint8_t *ReadBuf, uint8_t *cell_count);
int8_t BQ7982X_VerifyActiveCellCount(uint8_t BQID, uint8_t *ReadBuf);

// EIS 同步、测量、结果读取、复阻抗计算和异常诊断接口。

typedef struct {
    uint8_t eis_stat;
    uint8_t smart_freeze_stat1;
    uint8_t smart_freeze_stat2;
    uint8_t slot_count;
    uint8_t dfe_ctrl26;
    uint8_t dsr_reg;
    uint16_t dsr_offset;
} bq7982x_eis_diag_t;

int8_t BQ7982x_Manual_Sync_Proc(uint8_t BQID, bq7982x_dev_t *pBQDev);
int8_t Digital_Sync_counter(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
int8_t PLL_Sync(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
int8_t EIS_SMART_FREEZE(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
int8_t Read_EIS_CV(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
int8_t Read_EIS_CV_I(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
int8_t Read_EIS_CC(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
int8_t EIS_Z_Cal(
    bq7982x_dev_t *pBQDev, float* out_P, float* out_M,
    float* out_MV, float* out_MI);
int8_t EISCompleteCheck(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);
int8_t EIS_Config(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Writetype);
int8_t EIS_PWM(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
int8_t EIS_Stop(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t Writetype);
int8_t EIS_ReadDiagnostics(uint8_t BQID, bq7982x_dev_t *pBQDev,
                           uint8_t *ReadBuf, bq7982x_eis_diag_t *diag);
void EIS_Para_Calculation(uint8_t BQID, bq7982x_dev_t *pBQDev, float eis_frequency);
int8_t DigitalSyncEvery10ms(uint8_t BQID, bq7982x_dev_t *pBQDev, uint8_t *ReadBuf, uint8_t Readtype);


/**
 * @brief BQ Task Flag
 */
#define BQTaskStatus_IDLE 0x00
#define BQTaskStatus_AcompDiag_WaitDelay 0x01
#define BQTaskStatus_VcOpn_WaitDelay 0x02
#define BQTaskStatus_GpioOpn_WaitDelay 0x03
#define BQTaskStatus_CbfetDiag_WaitDelay 0x04
#define BQTaskStatus_OTP_WaitDelay 0x05

/**
 * @brief Delay time = 20us * DelayTime
 */
#define BQTask_GpioOpn_DelayTime 50      // 50*20us = 1ms
#define BQTask_AcompDiag_DelayTime0 424  // 424*20us = 8.48ms
#define BQTask_AcompDiag_DelayTime1 730  // 730*20us = 14.6ms
#define BQTask_OTP_DelayTime 10000       // 10000*20us = 200ms
#define BQTask_CbfetDiag_DelayTime 1000  // 1000*20us = 20ms
#define BQTask_1MS_DelayTime 50          // 50*20us = 1ms
#define BQTask_VcOpn_DelayTime 5000      // 5000*20us = 100ms

extern uint8_t BQDev_TaskStatus;
extern volatile uint8_t BQDev_TaskDelayReady;

#endif
