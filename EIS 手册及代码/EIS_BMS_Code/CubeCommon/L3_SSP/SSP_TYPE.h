/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            SSP_TYPE.h
 * @brief           None.
 * @details         no details
 * @attention       no attention
 * @author          zhuyongjun@depower.com.cn
 * @version         V2.00
 * @date            2024-11-23
 * @copyright       DE.POWER
 * *****************************************************************************************************************/
 
#ifndef __SSP_TYPE_H__
#define __SSP_TYPE_H__

#include <stdint.h>
#include "MSP_INIT_LIST.h"
#include "fsmkernel.h"

#pragma pack(4)
typedef struct
{
    uint32_t    binlen;                 // bin文件大小
    uint16_t    packlen;                // 单包长度
    uint16_t    packsum;                // 总包数
    uint16_t    crc16;                  // bin文件总校验码
    uint8_t     version[4];             // 版本号
    uint8_t     request;                // 请求指令,00为升级请求
}tUpdateConfig_t;
#pragma pack()
/**
 * @enum     eSSP_FLASHZONE_MEDIUM_ENUM
 * @brief    Physical storage medium type used by SSP FlashZone partitions.
 */
typedef enum
{
    eSSP_FLASHZONE_MEDIUM_MCU_FLASH = 0,
    eSSP_FLASHZONE_MEDIUM_NORFLASH,
    eSSP_FLASHZONE_MEDIUM_MAX,
} eSSP_FLASHZONE_MEDIUM_ENUM;

/**
 * @typedef tSSP_FLASHZONE_MediumInitFunc
 * @brief   Standard storage medium init callback.
 * @return  0 on success, otherwise non-zero.
 * @note    The medium driver owns its lower-level SPI/I2C/GPIO binding through its own BSP/MSP DEF macros.
 */
typedef int32_t (*tSSP_FLASHZONE_MediumInitFunc)(void);

/**
 * @typedef tSSP_FLASHZONE_MediumReadFunc
 * @brief   Standard storage medium read callback.
 * @param   addr Medium address. MCU Flash normally uses absolute address; external devices normally use chip offset.
 * @param   data Destination buffer.
 * @param   len Byte length.
 * @return  0 on success, otherwise non-zero.
 */
typedef int32_t (*tSSP_FLASHZONE_MediumReadFunc)(uint32_t addr, uint8_t *data, uint32_t len);

/**
 * @typedef tSSP_FLASHZONE_MediumWriteFunc
 * @brief   Standard storage medium write callback.
 * @param   addr Medium address. MCU Flash normally uses absolute address; external devices normally use chip offset.
 * @param   data Source buffer.
 * @param   len Byte length.
 * @return  0 on success, otherwise non-zero.
 */
typedef int32_t (*tSSP_FLASHZONE_MediumWriteFunc)(uint32_t addr, const uint8_t *data, uint32_t len);

/**
 * @typedef tSSP_FLASHZONE_MediumEraseFunc
 * @brief   Standard storage medium erase callback.
 * @param   addr Medium address. MCU Flash normally uses absolute address; external devices normally use chip offset.
 * @param   len Byte length.
 * @return  0 on success, otherwise non-zero.
 * @note    EEPROM-like media may register a no-op erase function when erase is not required.
 */
typedef int32_t (*tSSP_FLASHZONE_MediumEraseFunc)(uint32_t addr, uint32_t len);

/**
 * @struct   tSSP_FLASHZONE_Medium_t
 * @brief    Standard storage medium registration item.
 */
typedef struct
{
    uint32_t BaseAddr;
    uint32_t TotalSize;
    uint32_t UnitSize;
    tSSP_FLASHZONE_MediumInitFunc Init;
    tSSP_FLASHZONE_MediumReadFunc Read;
    tSSP_FLASHZONE_MediumWriteFunc Write;
    tSSP_FLASHZONE_MediumEraseFunc Erase;
} tSSP_FLASHZONE_Medium_t;

/**
 * @enum     eSSP_FLASHZONE_USAGE_ENUM
 * @brief    Intended partition usage.
 */
typedef enum
{
    eSSP_FLASHZONE_USAGE_LOOP = 0,
    eSSP_FLASHZONE_USAGE_DIRECT,
} eSSP_FLASHZONE_USAGE_ENUM;

/**
 * @struct   tSSP_FLASHZONE_Partition_t
 * @brief    Unified FlashZone partition registration item.
 * @details  StartAddr is a physical address inside the selected storage medium. Size is UnitSize * UnitCount.
 */
typedef struct
{
    eSSP_FLASHZONE_MEDIUM_ENUM Medium;
    eSSP_FLASHZONE_USAGE_ENUM Usage;
    uint32_t StartAddr;
    uint32_t UnitSize;
    uint32_t UnitCount;
    void *Data;
    uint32_t Len;
} tSSP_FLASHZONE_Partition_t;

#define DEF_SSP_FLASHZONE_BIND(data)      ((void *)&(data)), ((uint32_t)sizeof(data))
#define DEF_SSP_FLASHZONE_EMPTY()         NULL, 0U

/********************************************************************************************************************************/

#ifdef SSP_USED_DIAGNOSE_Print
#define PRT_DEF(prt_name)  #prt_name,prt_name
#else
#define PRT_DEF(prt_name)  prt_name
#endif

/**
  * @enum     e_PrtComparisonType_t
  * @brief    保护功能比较类型枚举
  * @details  分为上下限比较型
  */
typedef enum
{
    CT_upwards,
    CT_under,
    CT_LowReleaseOnly,
} e_PrtComparisonType_t;

/**
  * @enum     e_DataSizeType_t
  * @brief    保护参数提取长度
  * @details  某些保护参数是只占用1bit的,可以选择BIT0~BIT15
  */
typedef enum
{
    DST_BIT0 = 0,
    DST_BIT1 = 1,
    DST_BIT2 = 2,
    DST_BIT3 = 3,
    DST_BIT4 = 4,
    DST_BIT5 = 5,
    DST_BIT6 = 6,
    DST_BIT7 = 7,
    DST_BIT8 = 8,
    DST_BIT9 = 9,
    DST_BIT10 = 10,
    DST_BIT11 = 11,
    DST_BIT12 = 12,
    DST_BIT13 = 13,
    DST_BIT14 = 14,
    DST_BIT15 = 15,

    DST_UINT8  = 0xFA,
    DST_UINT16 = 0xFB,
    DST_UINT32 = 0xFC,
    DST_INT8   = 0xFD,
    DST_INT16  = 0xFE,
    DST_INT32  = 0xFF,
} e_DataSizeType_t;

typedef union
{
    uint16_t byte;
	struct
	{
        uint16_t warning_or         : 1;
        uint16_t warning_and        : 1;
        uint16_t warning_ordelay    : 1;
        uint16_t warning_anddelay   : 1;
        uint16_t warning_th         : 1;
        uint16_t warning_delay      : 1;
        uint16_t release_or         : 1;
        uint16_t release_and        : 1;
        uint16_t release_ordelay    : 1;
        uint16_t release_anddelay   : 1;
        uint16_t release_th         : 1;
        uint16_t release_delay      : 1;
        uint16_t rev                : 4;
	};
} bConditionFlag;

#pragma pack(1)
typedef struct
{
    bool (*pAnd)(void);                     // 与条件目标函数指针
    bool (*pOr)(void);                      // 或条件目标函数指针
    bool (*pAndDelay)(void);                // 延时与条件目标函数指针
    bool (*pOrDelay)(void);                 // 延时或条件目标函数指针
    int32_t Threshold;                      // 阈值
    int32_t Time;                           // 延时时间
    uint8_t Event;                          // 触发事件
    void (*Hook)(void);                     // 触发后调用钩子函数
} tJudgeCondition_t;

/**
  * @struct     tDiagnoseList_t
  * @brief      保护功能注册列表数据结构
  * @details    None
  */
typedef struct
{
#ifdef SSP_USED_DIAGNOSE_Print
    char* Str;                                      // 保护名称
#endif
    uint8_t Prt_Number;                             // 保护枚举号
    e_PrtComparisonType_t Comparison_Type;          // 比较类型
    bool ReleaseEnable;                             // 释放使能,允许判断释放条件
    void* DataPoint;                                // 比较数据指针
    e_DataSizeType_t DataSize;                      // 比较数据长度
    
    tJudgeCondition_t Warning;                      // 保护仲裁条件
    tJudgeCondition_t Release;                      // 恢复仲裁条件
    
    bool reTrigEnable;                              // 切换状态机时是否重新触发保护事件
} tDiagnoseList_t;

/**
  * @struct     tDiagnoseLogic_t
  * @brief      保护功能逻辑判断中间变量
  * @details    None
  */
typedef struct
{
    bool flag;                              // 满足保护告警条件
    uint16_t count;                         // 保护次数计数
    
    uint32_t warning_judge_starttick;       // 首次满足保护条件时间点记录
    uint32_t release_judge_starttick;       // 首次满足释放条件时间点记录
    
    eFsmState_t last_trigstate;
} tDiagnoseLogic_t;

#pragma pack()

/********************************************************************************************************************************/
#pragma pack(1)
/**
  * @struct     tCANStackTimerList_t
  * @brief      CAN协议栈定期上报注册表结构
  * @details    None
  */

// e_CanSendType 兼容定义 (无CAN模块时提供默认类型)
#ifndef e_CanSendType_TYPEDEF
#define e_CanSendType_TYPEDEF
typedef enum
{
    e_CanSendType_STD = 0x00,
    e_CanSendType_EXT = 0x80,
    e_CanSendType_Non = 0xFF,
}e_CanSendType;
#endif

typedef struct
{
    e_CanSendType sendtype;         // 发送id类型
    uint32_t sendid;                // 目标发送id
    uint8_t* bytepointer;           // 发送数据内存指针
    uint8_t sendlen;                // 发送长度
    uint32_t timercount;            // 定时周期,单位ms
    uint32_t lasttick;              // 起始计算tick,单位ms,为了错开多个数据包
    void (*beforehook)(void);       // 延时与条件目标函数指针
} tCANStackTimerList_t;



#pragma pack()
/********************************************************************************************************************************/
/********************************************************************************************************************************/
#endif
