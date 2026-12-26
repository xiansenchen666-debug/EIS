#ifndef __DATA_CENTER_H__
#define __DATA_CENTER_H__

#include <stdint.h>
#include <stdbool.h>

/* 配置参数 (根据实际硬件修改) */
#define DC_MAX_CELL_NUM 16  // 默认最大支持16节单体
#define DC_MAX_TEMP_NUM 6   // 默认最大支持6个电芯温度传感器

#pragma pack(push, 1) // 强制1字节对齐，匹配通信协议栈

/* =================================================================================
 * 1. 时间区 0x60~0x6F
 * =================================================================================*/
typedef struct {
    uint8_t sec;        // 0x00 秒
    uint8_t min;        // 0x01 分
    uint8_t hour;       // 0x02 时
    uint8_t day;        // 0x03 日
    uint8_t month;      // 0x04 月
    uint8_t year;       // 0x05 年
} tDC_Time_t;

/* =================================================================================
 * 2. 版本区 0x70~0x7F
 * =================================================================================*/
typedef struct {
    char sw_ver[4];        // 0x70.00 软件版本
    char hw_ver[4];        // 0x70.01 硬件版本
    char prot_ver[4];      // 0x70.02 通讯协议版本
    char int_ver[32];   // 0x70.03 内部版本
    char     sn[32];        // 0x70.04 产品 SN
    char     mfg_code[8];   // 0x70.05 厂家代码
    char     prod_model[16];// 0x70.06 产品型号
    char     cust_code[8];  // 0x70.07 客户代码
    char     pcba_time[16]; // 0x70.08 PCBA 生产时间
    char     pack_time[16]; // 0x70.09 PACK 生产时间
    uint16_t uuid;          // 0x70.0A UUID
    uint8_t  cal_flag;      // 0x70.0B 电池校准标志位
    uint32_t boot_crc;      // 0x70.0C Boot CRC
    uint32_t app_crc;       // 0x70.0D APP CRC
} tDC_Version_t;

/* =================================================================================
 * 3. 采集区 0x80~0x8F
 * =================================================================================*/
typedef struct {
    uint16_t cell_volt[DC_MAX_CELL_NUM]; // 0x80.xx 单体电压 (mV)
    int8_t   cell_temp[DC_MAX_TEMP_NUM]; // 0x81.xx 电芯温度 (℃)
    int32_t  current;                    // 0x82.00 当前电流 (mA)
} tDC_Sample_t;

/* =================================================================================
 * 4. 特征区 0x90~0x9F
 * =================================================================================*/
typedef struct {
    uint8_t  sys_stat;  // 0x90.00 系统状态
    uint8_t  cur_stat;  // 0x90.01 电流状态
    uint8_t  full_stat; // 0x90.02 满充状态
    uint8_t  chg_stat;  // 0x90.03 充电器状态
    uint16_t bal_stat;  // 0x90.04 均衡状态
    uint8_t  wire_stat; // 0x90.05 断线状态
    uint8_t  out_stat;  // 0x90.06 输出状态
    uint8_t  in_stat;   // 0x90.07 输入状态
} tDC_Feat_Total_t;

typedef struct {
    int16_t  volt_max;          // 0x91.00 最大值
    uint8_t  v_max_ch;          // 0x91.01 最大通道
    int16_t  volt_min;          // 0x91.02 最小值
    uint8_t  v_min_ch;          // 0x91.03 最小通道
    int16_t  v_diff_max;        // 0x91.04 最大压差
    int16_t  v_avg;             // 0x91.05 平均电压
    int32_t  v_sum;             // 0x91.06 电压累计和
    int16_t  v_adj_diff_max;    // 0x91.07 最大相邻压差
    uint8_t  v_adj_diff_max_ch; // 0x91.08 最大相邻压差通道
    uint16_t v_chg_max;         // 0x91.09 最大允许充电电压
} tDC_Feat_Volt_t;

typedef struct {
    uint16_t i_chg_max; // 0x92.00 最大允许充电电流
    uint16_t i_dsg_max; // 0x92.01 最大允许放电电流
} tDC_Feat_Curr_t;

typedef struct {
    int8_t t_avg;       // 0x93.00 平均温度
    int8_t t_min;       // 0x93.01 最低温度
    int8_t t_max;       // 0x93.02 最高温度
    uint8_t t_min_ch;   // 0x93.03 最低温度通道
    uint8_t t_max_ch;   // 0x93.04 最高温度通道
    int8_t t_bal;       // 0x93.05 均衡电阻温度
    int8_t t_mos;       // 0x93.06 MOS 温度
    int8_t t_lim;       // 0x93.07 限流电阻温度
    int8_t t_dcdc;      // 0x93.08 DC-DC 温度
    int8_t t_env;       // 0x93.09 环境温度
} tDC_Feat_Temp_t;

typedef struct {
    uint8_t  soc;           // 0x94.00 SOC
    uint8_t  soh;           // 0x94.01 SOH
    uint16_t cycle;         // 0x94.02 循环次数
    uint32_t cap_design;    // 0x94.03 设计容量
    uint32_t cap_fcc;       // 0x94.04 最新满充容量
    uint32_t cap_rm;        // 0x94.05 剩余容量
    uint8_t  soe;           // 0x94.06 SOE
    uint16_t time_rem;      // 0x94.07 实时剩余时间
    uint16_t time_avg_rem;  // 0x94.08 平均剩余时间
    uint16_t time_avg_full; // 0x94.09 平均充满时间
    uint16_t time_to_empty; // 0x94.0A 预测放空剩余时间
    uint16_t time_to_full;  // 0x94.0B 预测充满剩余时间
    uint8_t  reserved;      // Reserved wire byte; SOC is reported as a value only.
} tDC_Feat_SOC_t;

typedef struct {
    uint16_t prt_A;     // 0x95.00 保护A
    uint16_t prt_B;     // 0x95.01 保护B
    uint32_t flt;       // 0x95.02 故障
    uint32_t perm_flt;  // 0x95.03 永久故障
    uint32_t wrn;       // 0x95.04 告警
} tDC_Feat_Diag_t;

typedef struct {
    uint16_t chg_cnt;   // 0x96.00 充电次数
    uint16_t uv_cnt;    // 0x96.01 欠压次数
} tDC_Feat_Stat_t;

/* =================================================================================
 * 5. SOX算法区 0xA0~0xAF
 * =================================================================================*/
typedef struct {
    uint8_t  Vsx_rcvSCU_fail;   // 0xA1.00
    uint16_t Vxx_cell_voltMin;  // 0xA1.01
    uint16_t Vxx_cell_voltMax;  // 0xA1.02
    int16_t  Vsx_temMin;        // 0xA1.03
    int16_t  Vsx_pack_current;  // 0xA1.04
    uint8_t  Vxx_FullBat_Flg;   // 0xA1.05
    uint8_t  Vxx_EmptyBat_Flg;  // 0xA1.06
    uint32_t Vxx_RlxTime;       // 0xA1.07
    uint8_t  Vbx_Chging;        // 0xA1.08
    uint8_t  Vxx_NVMChk_fail;   // 0xA1.09
    uint16_t Vxx_BOL_soh_FCC;   // 0xA1.0A
    uint8_t  Vxx_CorrectSOC_cmd;// 0xA1.0B
} tDC_SOX_In_t;

typedef struct {
    uint16_t Vxx_SOC;                   // 0xA2.00
    int16_t  Vxx_passedCap;             // 0xA2.01
    int16_t  Vxx_dSocSum;               // 0xA2.02
    uint16_t Vxx_cycNum;                // 0xA2.03
    uint8_t  Vxx_saveFlg;               // 0xA2.04
    int32_t  Vxx_Fcc;                   // 0xA2.05
    int32_t  Vxx_qMax;                  // 0xA2.06
    uint16_t Vxx_pack_soh_disp;         // 0xA2.07
    uint16_t Sxx_soh_FCC;               // 0xA2.08
    uint8_t  Sxx_soh_FCC_Coefficient;   // 0xA2.09
    uint32_t Sxx_CycNum_FCC;            // 0xA2.0A
} tDC_SOX_Out_t;

typedef struct {
    uint16_t U16_remSoc;    // 0xA3.00
    uint8_t  Vxx_batSteady; // 0xA3.01
    uint16_t DODpass;       // 0xA3.02
    uint16_t DCR_table;     // 0xA3.03
    uint16_t DCR_coms;      // 0xA3.04
} tDC_SOX_Mid_t;

typedef struct {
    int16_t  Vsx_pack_current_wkup; // 0xA4.00
    int16_t  Vxx_SOC_wkup;          // 0xA4.01
    uint16_t Vxx_DOD_wkup;          // 0xA4.02
    uint16_t cell_voltMax_wkup;     // 0xA4.03
    uint16_t cell_voltMin_wkup;     // 0xA4.04
} tDC_SOX_Init_t;

typedef struct {
    uint16_t Mxx_SOC;                   // 0xA5.00
    int16_t  Mxx_dSocSum;               // 0xA5.01
    uint16_t Mxx_cycNum;                // 0xA5.02
    int32_t  Mxx_Fcc;                   // 0xA5.03
    int32_t  Mxx_qMax;                  // 0xA5.04
    uint16_t Mxx_soh_FCC;               // 0xA5.05
    uint32_t Mxx_CycNum_FCC;            // 0xA5.06
    uint8_t  Mxx_soh_FCC_Coefficient;   // 0xA5.07
} tDC_SOX_Store_t;

/* =================================================================================
 * 总数据中心结构体
 * =================================================================================*/
typedef struct {
    tDC_Time_t          Time;       // 0x60 时间区
    tDC_Version_t       Version;    // 0x70 版本区
    tDC_Sample_t        Sample;        // 0x80 采集区
    tDC_Feat_Total_t    FeatTotal;  // 0x90 总特征
    tDC_Feat_Volt_t     FeatVolt;   // 0x91 电压特征
    tDC_Feat_Curr_t     FeatCurr;   // 0x92 电流特征
    tDC_Feat_Temp_t     FeatTemp;   // 0x93 温度特征
    tDC_Feat_SOC_t      FeatSOC;    // 0x94 SOC特征
    tDC_Feat_Diag_t     FeatDiag;   // 0x95 诊断信息
    tDC_Feat_Stat_t     FeatStat;   // 0x96 统计信息
    tDC_SOX_In_t        SoxIn;      // 0xA1 SOC输入
    tDC_SOX_Out_t       SoxOut;     // 0xA2 SOC输出
    tDC_SOX_Mid_t       SoxMid;     // 0xA3 SOC中间变量
    tDC_SOX_Init_t      SoxInit;    // 0xA4 SOC初始值
    tDC_SOX_Store_t     SoxStore;   // 0xA5 SOC存储值
} tDataCenter_t;

#pragma pack(pop)

/* 全局单例声明 */
extern tDataCenter_t gDataCenter;

/* BQ/温度安全数据状态位，通过 FeatDiag.prt_B 上报。
 * 这些位描述“数据是否可信”，与 SSP_PROTECT 的阈值保护位 prt_A 分开。 */
typedef enum
{
    DC_SAFETY_FAULT_CELL_INVALID       = (1u << 0),
    DC_SAFETY_FAULT_CELL_STALE         = (1u << 1),
    DC_SAFETY_FAULT_NTC1_RAIL          = (1u << 2),
    DC_SAFETY_FAULT_NTC2_RAIL          = (1u << 3), /* 旧固件协议位，新固件不置位。 */
    DC_SAFETY_FAULT_BQ_CURRENT_INVALID = (1u << 4),
    DC_SAFETY_FAULT_LOCAL_ADC_STALE    = (1u << 5),
    DC_SAFETY_FAULT_BQ_FAULT_INVALID   = (1u << 6),
    DC_SAFETY_FAULT_BQ_FAULT_STALE     = (1u << 7),
    DC_SAFETY_FAULT_BQ_FAULT_ACTIVE    = (1u << 8),
    DC_SAFETY_FAULT_BQ_CURRENT_STALE   = (1u << 9),
    DC_SAFETY_FAULT_BQ_TEMP_INVALID    = (1u << 10),
    DC_SAFETY_FAULT_BQ_TEMP_STALE      = (1u << 11),
} tDC_SafetyFault_t;

/* 周期性执行函数 */
void DataCenter_Process(void);

/* BQ 读取者必须先写完全部 cell_volt[]，再一次性提交有效样本。
 * 半帧、通信失败、BQ 睡眠或链路失效时必须撤销样本。 */
bool DataCenter_MarkCellSampleValid(uint8_t cell_count);
void DataCenter_InvalidateCellSample(void);
bool DataCenter_IsCellSampleValid(void);
bool DataCenter_IsCellSampleFresh(void);

/* BQ 故障寄存器拥有独立的有效性和 freshness，不能用电压更新替代。 */
void DataCenter_UpdateBqFaultSample(uint32_t fault_flags);
void DataCenter_InvalidateBqFaultSample(void);
bool DataCenter_IsBqFaultSampleFresh(void);

/* BQ CURRENT1 是系统电流唯一来源。接近 24 位正负满量程的码值会被拒绝。
 * DataCenter_GetBqProtectionCurrentMa() 返回不经过 MCU IIR 的快速保护电流；
 * DataCenter_GetBqCurrentMa()/Sample.current 返回连续 IIR 后的显示电流。 */
bool DataCenter_UpdateBqCurrentSample(uint32_t raw24, float cs_voltage_mv);
void DataCenter_InvalidateBqCurrentSample(void);
bool DataCenter_IsCurrentSampleFreshValid(void);
int32_t DataCenter_GetBqCurrentMa(void);
int32_t DataCenter_GetBqProtectionCurrentMa(void);

/* BQ GPIO19 电芯 NTC：使用 0.1 C 提交，保护层读取四舍五入后的整摄氏度。
 * 该样本拥有独立有效位和时间戳，不能用其他 BQ 数据的刷新代替。 */
bool DataCenter_UpdateBqCellTempSample(int16_t temperature_deci_c);
void DataCenter_InvalidateBqCellTempSample(void);
bool DataCenter_IsBqCellTempSampleFreshValid(void);
int16_t DataCenter_GetBqCellTempDeciC(void);
int32_t DataCenter_GetBqCellTempC(void);

/* 电芯 NTC1 用于门禁；MOS NTC2 仅用于遥测。 */
bool DataCenter_IsNtc1SampleFreshValid(void);
uint8_t DataCenter_GetFreshNtcMask(void); /* 遥测：bit 0 电芯 NTC1，bit 1 MOS NTC2 */

/* PB1 / ADC_IN10 is the independent 1 mOhm, gain-22 current monitor.
 * It is reported for diagnostics only and does not participate in MOS control. */
bool DataCenter_IsPb1CurrentSampleFreshValid(void);
uint16_t DataCenter_GetPb1CurrentRaw(void);
int32_t DataCenter_GetPb1CurrentVoltageUv(void);
int32_t DataCenter_GetPb1CurrentMa(void);

uint16_t DataCenter_GetSafetyFaultFlags(void);
bool DataCenter_AreSafetyInputsValid(void);
/* MOS permissions exclude NTC2; NTC1 and all BQ safety inputs are required. */
bool DataCenter_AreMosSafetyInputsValid(void);

/* 直接写数据接口：外部变量直接写入数据中心 */
void DataCenter_Write(void* dc_ptr, void* src_ptr, uint16_t size);

#endif /* __DATA_CENTER_H__ */
