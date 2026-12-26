/************************************** (C) Copyright 2022-2024 De.Power,China. *************************************
 *                                                DE.POWER Co., Ltd                                                 *
 *                                              Product R & D department                                            *
 *                                                Software Department                                               *
 *                                                All Rights Reserved.                                              */
/********************************************************************************************************************
 * @file            MSP_HARDFAULT.c
 * @brief           Cortex-M4 HardFault handler storing crash info to magic RAM address for J-Link inspection.
 ********************************************************************************************************************/
#include <stdint.h>
#include "n32l40x.h"

/* Crash info stored at a fixed address near the top of SRAM.
   N32L406 has 24KB RAM (0x20000000-0x20006000). We use the last 64 bytes,
   outside the linker-managed RW/ZI/heap/stack region. */
#define FAULT_RECORD_ADDR  ((volatile uint32_t *)0x20005FC0)
#define FAULT_RECORD_MAGIC ((uint32_t)0xDEADBEEF)
#define FAULT_RECORD_V2    ((uint32_t)0x48460200) /* "HF", layout version 2 */

void HardFault_Handler_C(uint32_t *raw_frame, uint32_t exc_return)
    __attribute__((noinline, noreturn));

/* Capture MSP/PSP before the compiler can create a handler stack frame. */
__attribute__((naked, noreturn)) void HardFault_Handler(void)
{
    __asm volatile (
        "tst lr, #4       \n\t"
        "ite eq           \n\t"
        "mrseq r0, msp    \n\t"
        "mrsne r0, psp    \n\t"
        "mov r1, lr       \n\t"
        "b HardFault_Handler_C \n\t"
    );
}

void HardFault_Handler_C(uint32_t *raw_frame, uint32_t exc_return)
{
    volatile uint32_t *rec = FAULT_RECORD_ADDR;
    uint32_t *frame = raw_frame;

    /* EXC_RETURN bit 4 is clear when an extended FP frame is present.  The
       basic register frame then starts after S0-S15, FPSCR and one reserved
       word (18 words total). */
    if ((exc_return & (1UL << 4)) == 0U)
    {
        frame += 18;
    }

    rec[0]  = FAULT_RECORD_MAGIC;
    rec[1]  = FAULT_RECORD_V2;
    rec[2]  = *(volatile uint32_t *)0xE000ED28; /* CFSR */
    rec[3]  = *(volatile uint32_t *)0xE000ED2C; /* HFSR */
    rec[4]  = *(volatile uint32_t *)0xE000ED34; /* MMFAR */
    rec[5]  = *(volatile uint32_t *)0xE000ED38; /* BFAR */
    rec[6]  = exc_return;
    rec[7]  = (uint32_t)raw_frame;
    rec[8]  = frame[0]; /* R0 */
    rec[9]  = frame[1]; /* R1 */
    rec[10] = frame[2]; /* R2 */
    rec[11] = frame[3]; /* R3 */
    rec[12] = frame[4]; /* R12 */
    rec[13] = frame[5]; /* LR */
    rec[14] = frame[6]; /* PC */
    rec[15] = frame[7]; /* xPSR */

    __DSB();
    __ISB();

    if ((CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0U)
    {
        /* Hold the failing context only while a debugger is attached. */
        DBG->CTRL |= (DBG_CTRL_IWDG_STOP | DBG_CTRL_SLEEP |
                      DBG_CTRL_STOP | DBG_CTRL_STDBY);
        __DSB();
        __BKPT(0);
        while (1)
        {
            __NOP();
        }
    }

    /* Keep the core awake so even a four-wire SWD probe (without NRST) can
       halt it.  IWDG, when already running, still performs the recovery reset
       after its normal timeout. */
    while (1)
    {
        __NOP();
    }
}
