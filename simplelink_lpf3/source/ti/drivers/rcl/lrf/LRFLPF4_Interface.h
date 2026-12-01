/*
 * Copyright (c) 2025-2026 Texas Instruments Incorporated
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
#ifndef ti_drivers_rcl_lrf_LRFLPF4_Interface__include
#define ti_drivers_rcl_lrf_LRFLPF4_Interface__include

#include <ti/devices/DeviceFamily.h>
#if (DeviceFamily_PARENT != DeviceFamily_PARENT_CC283X)
    #error "This LRFLPF4_Interface.h header file is only for CC283X devices!"
#endif

#include <stdint.h>

#include DeviceFamily_constructPath(inc/hw_memmap.h)
#include DeviceFamily_constructPath(inc/hw_types.h)
#include DeviceFamily_constructPath(inc/hw_lrfddbell.h)
#include DeviceFamily_constructPath(inc/dbell_common_fw_regs.h)
#include DeviceFamily_constructPath(inc/dbell_common_ram_regs.h)

#include <ti/drivers/rcl/lrf/LRFLPF4_Access.h>

/* Macros */
/*! @brief Command completed successfully. */
#define LRF_INTERFACE_ENDCAUSE_STAT_ENDOK         (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_ENDOK)
/*! @brief Operation ended due to RX timeout. */
#define LRF_INTERFACE_ENDCAUSE_STAT_RXTIMEOUT     (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_RXTIMEOUT)
/*! @brief No sync word detected during RX. */
#define LRF_INTERFACE_ENDCAUSE_STAT_NOSYNC        (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_NOSYNC)
/*! @brief RX ended with FW defined error. */
#define LRF_INTERFACE_ENDCAUSE_STAT_RXERR         (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_RXERR)
/*! @brief Connection established. */
#define LRF_INTERFACE_ENDCAUSE_STAT_CONNECT       (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_CONNECT)
/*! @brief Maximum retransmit/NAK count reached. */
#define LRF_INTERFACE_ENDCAUSE_STAT_MAXNAK        (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_MAXNAK)
/*! @brief Scan response received. */
#define LRF_INTERFACE_ENDCAUSE_STAT_SCANRSP       (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_SCANRSP)
/*! @brief Command graceful stopped */
#define LRF_INTERFACE_ENDCAUSE_STAT_EOPSTOP       (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_EOPSTOP)
/*! @brief RX FIFO error. */
#define LRF_INTERFACE_ENDCAUSE_STAT_ERR_RXF       (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_ERR_RXF)
/*! @brief TX FIFO error. */
#define LRF_INTERFACE_ENDCAUSE_STAT_ERR_TXF       (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_ERR_TXF)
/*! @brief Frequency synthesizer error. */
#define LRF_INTERFACE_ENDCAUSE_STAT_ERR_SYNTH     (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_ERR_SYNTH)
/*! @brief Command stopped due to FW defined error . */
#define LRF_INTERFACE_ENDCAUSE_STAT_ERR_STOP      (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_ERR_STOP)
/*! @brief Invalid command parameter error. */
#define LRF_INTERFACE_ENDCAUSE_STAT_ERR_PAR       (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_ERR_PAR)
/*! @brief Unsupported/invalid opcode error. */
#define LRF_INTERFACE_ENDCAUSE_STAT_ERR_BADOP     (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_ERR_BADOP)
/*! @brief Internal FW error. */
#define LRF_INTERFACE_ENDCAUSE_STAT_ERR_INTERNAL  (uint16_t)(DBELL_COMMON_FW_CMDSTA_STAT_ERR_INTERNAL)

/* Inline APIs */
/*! @brief Send an opcode to the LRF command API. */
static inline void LRF_Interface_sendOp(uint16_t op)
{
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_CMDAPI) = op;
}

/*! @brief Program primary sync word register (SW0). */
static inline void LRF_Interface_programSyncWordA(uint32_t syncWord)
{
    LRF_accessLock();
    {
        /* Use 32-bit access to write through both LSB and MSB  */
        HWREG(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_SW0L) = syncWord;
    }
    LRF_accessUnlock();
}

/*! @brief Program secondary sync word register (SW1). */
static inline void LRF_Interface_programSyncWordB(uint32_t syncWord)
{
    LRF_accessLock();
    {
        /* Use 32-bit access to write through both LSB and MSB  */
        HWREG(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_SW1L) = syncWord;
    }
    LRF_accessUnlock();
}

/*! @brief Clear primary sync word register (SW0). */
static inline void LRF_Interface_clearSyncWordA(void)
{
    LRF_accessLock();
    {
        /* Use 32-bit access to write through both LSB and MSB  */
        HWREG(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_SW0L) = 0U;
    }
    LRF_accessUnlock();
}

/*! @brief Clear secondary sync word register (SW1). */
static inline void LRF_Interface_clearSyncWordB(void)
{
    LRF_accessLock();
    {
        /* Use 32-bit access to write through both LSB and MSB  */
        HWREG(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_SW1L) = 0U;
    }
    LRF_accessUnlock();
}

/*! @brief Read command end-cause status from FW state register. */
static inline uint16_t LRF_Interface_getCmdEndCause(void)
{
    return HWREGH(LRFDDBELL_BASE + DBELL_COMMON_FW_O_CMDSTA);
}

#endif /* ti_drivers_rcl_lrf_LRFLPF4_Interface__include */
