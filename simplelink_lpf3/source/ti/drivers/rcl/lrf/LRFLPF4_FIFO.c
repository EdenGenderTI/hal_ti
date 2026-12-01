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
/*
 *  ======== LRFLPF4_FIFO.c ========
 */

#include <stdbool.h>
#include <stdint.h>
#include <assert.h>

#include <ti/log/Log.h>

#include <ti/devices/DeviceFamily.h>
#include DeviceFamily_constructPath(inc/hw_memmap.h)
#include DeviceFamily_constructPath(inc/hw_types.h)
#include DeviceFamily_constructPath(inc/dbell_common_ram_regs.h)

#include <ti/drivers/rcl/RCL_Debug.h>
#include <ti/drivers/rcl/lrf/LRFLPF4_Access.h>
#include <ti/drivers/rcl/lrf/LRFLPF4_FIFO.h>

/* Type definitions and macros */

/**
 * TODO: FIFO start/end addresses should come from radio settings.
 * For now, hardcode them here to get things working. Tx and Rx each
 * get roughly 2KB in the doorbell RAM.
 */
#define LRF_FIFO_TX_START_ADDR (uint16_t)((0x418U) >> 1U)
#define LRF_FIFO_TX_END_ADDR   (uint16_t)(((LRFD_DBRAM_SIZE - 1U) >> 1U) & 0xFFFFU)
#define LRF_FIFO_RX_START_ADDR (uint16_t)((0x562U) >> 1U)
#define LRF_FIFO_RX_END_ADDR   (uint16_t)(((LRFD_DBRAM_SIZE - 1U) >> 1U) & 0xFFFFU)

/* Global variables */

/* Weak definition of FIFO metadata to allow overriding in tests */
__attribute__((weak))
LRF_FIFO_hwMetadata *lrfTxFifoHwMetadata = (LRF_FIFO_hwMetadata *)(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_TXFIFOSTART);

__attribute__((weak))
LRF_FIFO_hwMetadata *lrfRxFifoHwMetadata = (LRF_FIFO_hwMetadata *)(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_RXFIFOSTART);


/* Internal APIs */

/* Weak definition of reading Rx FIFO start address to allow overriding in tests */
__attribute__((weak)) uint16_t LRF_FIFO_getRxFifoStartAddr(void)
{
    return (LRF_FIFO_RX_START_ADDR);
}

/* Weak definition of reading Rx FIFO end address to allow overriding in tests */
__attribute__((weak)) uint16_t LRF_FIFO_getRxFifoEndAddr(void)
{
    return (LRF_FIFO_RX_END_ADDR);
}

/* Weak definition of reading Tx FIFO start address to allow overriding in tests */
__attribute__((weak)) uint16_t LRF_FIFO_getTxFifoStartAddr(void)
{
    return (LRF_FIFO_TX_START_ADDR);
}

/* Weak definition of reading Tx FIFO end address to allow overriding in tests */
__attribute__((weak)) uint16_t LRF_FIFO_getTxFifoEndAddr(void)
{
    return (LRF_FIFO_TX_END_ADDR);
}

/* Weak definition of reading a 32-bit word from the FIFO to allow overriding in tests */
__attribute__((weak)) uint32_t LRF_FIFO_readWord32(uint32_t addrByteOffset)
{
    uint32_t fifoWord;
    /** NOTE: [DBRAM_ACCESS] */
    LRF_accessLock();
    {
        fifoWord = HWREG((uintptr_t)(LRFD_DBRAM_BASE + addrByteOffset));
    }
    LRF_accessUnlock();
    return fifoWord;
}

/* Weak definition of reading a 16-bit word from the FIFO to allow overriding in tests */
__attribute__((weak)) uint16_t LRF_FIFO_readWord16(uint32_t addrByteOffset)
{
    uint16_t word;
    /** NOTE: [DBRAM_ACCESS] */
    LRF_accessLock();
    {
        word = HWREGH((uintptr_t)(LRFD_DBRAM_BASE + addrByteOffset));
    }
    LRF_accessUnlock();
    return word;
}

/* Weak definition of writing a 32-bit word to the FIFO to allow overriding in tests */
__attribute__((weak)) void LRF_FIFO_writeWord32(uint32_t addrByteOffset, uint32_t word)
{
    /** NOTE: [DBRAM_ACCESS] */
    LRF_accessLock();
    {
        HWREG((uintptr_t)(LRFD_DBRAM_BASE + addrByteOffset)) = word;
    }
    LRF_accessUnlock();
}

/* Weak definition of writing a 16-bit word to the FIFO to allow overriding in tests */
__attribute__((weak)) void LRF_FIFO_writeWord16(uint32_t addrByteOffset, uint16_t word)
{
    /** NOTE: [DBRAM_ACCESS] */
    LRF_accessLock();
    {
        HWREGH((uintptr_t)(LRFD_DBRAM_BASE + addrByteOffset)) = word;
    }
    LRF_accessUnlock();
}

/* Weak definition of getting raw pointer to Tx FIFO to allow overriding in tests */
__attribute__((weak)) uint8_t* LRF_FIFO_getTxFifoRawPtr(uint32_t addrByteOffset)
{
    /** NOTE: [DBRAM_ACCESS] */
    return (uint8_t *)(uintptr_t)(LRFD_DBRAM_BASE + addrByteOffset);
}

#ifdef __RCL_DEBUG_FIFO__
void debugPrintHwMetadata(const LRF_FIFO_hwMetadata* hwMetadata)
{
    Log_printf(LogModule_RCL, Log_DEBUG, "[FIFO_DBG]: startAddr = 0x%04x", hwMetadata->startAddr);
    Log_printf(LogModule_RCL, Log_DEBUG, "[FIFO_DBG]: endAddr = 0x%04x", hwMetadata->endAddr);
    Log_printf(LogModule_RCL, Log_DEBUG, "[FIFO_DBG]: writePtr = 0x%04x", hwMetadata->writePtr);
    Log_printf(LogModule_RCL, Log_DEBUG, "[FIFO_DBG]: readPtr = 0x%04x", hwMetadata->readPtr);
    Log_printf(LogModule_RCL, Log_DEBUG, "[FIFO_DBG]: startWritePtr = 0x%04x", hwMetadata->startWritePtr);
    Log_printf(LogModule_RCL, Log_DEBUG, "[FIFO_DBG]: startReadPtr = 0x%04x", hwMetadata->startReadPtr);
}
#endif

/* Public APIs */

/*
 * ======== LRF_prepareRxFifo ========
 */
uint32_t LRF_prepareRxFifo(void)
{
    uint16_t rxStart = LRF_FIFO_getRxFifoStartAddr();
    uint16_t rxEnd = LRF_FIFO_getRxFifoEndAddr();

    RCL_Debug_assert(rxStart < rxEnd);

    /** NOTE: [DBRAM_ACCESS] */
    /* Initialize the FIFO pointers with the start address, access the doorbell
     * RAM in one go. The FIFO initialization is done while the LRF has not been
     * turned on, so it is safe here to hold the semaphore.
     */
    LRF_accessLock();
    {
        /** TODO: Remove the initialization of start and end addresses */
        lrfRxFifoHwMetadata->startAddr = rxStart;
        lrfRxFifoHwMetadata->endAddr = rxEnd;
        lrfRxFifoHwMetadata->writePtr = rxStart;
        lrfRxFifoHwMetadata->readPtr = rxStart;
        lrfRxFifoHwMetadata->startWritePtr = rxStart;
        /** NOTE: Initialize FIFO in blocked state (startReadPtr = rxStart + 1) to prevent
         *        hardware writes before proper size configuration. LRF_setRxFifoEffSz() must
         *        be called to set the effective size and unblock FIFO writes.
         */
        lrfRxFifoHwMetadata->startReadPtr = rxStart + 1U;
    }
    LRF_accessUnlock();

    /* Return usable space with one word reserved instead of the physical capacity */
    return ((rxEnd - rxStart) << 1U);
}

/*
 * ======== LRF_peekRxFifo ========
 */
uint32_t LRF_peekRxFifo(int32_t offset)
{
    RCL_Debug_assert(offset >= 0); /* Only support peek forward from RP */

    /* Get the current read pointer and boundaries from the Rx FIFO metadata */
    uint16_t rxRp;
    uint16_t rxEnd;
    uint16_t rxStart;
    /** NOTE: [DBRAM_ACCESS] */
    LRF_accessLock();
    {
        rxEnd = lrfRxFifoHwMetadata->endAddr;
        rxRp = lrfRxFifoHwMetadata->readPtr;
        rxStart = lrfRxFifoHwMetadata->startAddr;
    }
    LRF_accessUnlock();

    /* Convert 32-bit word offset to LRF word offset */
    uint16_t offsetLrf = (uint16_t)(offset * 2);
    uint16_t peekAddr = rxRp + offsetLrf;

    uint32_t peekWord;
    if (peekAddr == rxEnd)
    {
        /* If peek address is exactly at the end, then the word consists of:
         * - the first half-word at the end address
         * - the second half-word at the start address (wrap-around)
         */
        uint16_t lowerHalf = LRF_FIFO_readWord16((uint32_t)peekAddr << 1U);
        uint16_t upperHalf = LRF_FIFO_readWord16((uint32_t)rxStart << 1U);
        peekWord = ((uint32_t)upperHalf << 16U) | lowerHalf;
    }
    else if (peekAddr > rxEnd)
    {
        /* Calculate how many LRF words that peek address went past the end */
        uint16_t wrapOffset = peekAddr - rxEnd - 1U;
        peekAddr = rxStart + wrapOffset;
        peekWord = LRF_FIFO_readWord32((uint32_t)peekAddr << 1U);
    }
    else
    {
        peekWord = LRF_FIFO_readWord32((uint32_t)peekAddr << 1U);
    }

    return peekWord;
}

/*
 * ======== LRF_discardRxFifoWords ========
 */
void LRF_discardRxFifoWords(uint32_t wordLength)
{
    /* Get the current read pointer from the Rx FIFO metadata */
    uint16_t rxRp;
    uint16_t rxEnd;
    uint16_t rxStart;
    LRF_accessLock();
    {
        rxStart = lrfRxFifoHwMetadata->startAddr;
        rxEnd = lrfRxFifoHwMetadata->endAddr;
        rxRp = lrfRxFifoHwMetadata->readPtr;
    }
    LRF_accessUnlock();

    /* Convert 32-bit word length to LRF word length (16-bit) */
    uint16_t offsetLrf = (uint16_t)wordLength * 2U;
    uint16_t newRxRp = rxRp + offsetLrf;
    if (newRxRp > rxEnd)
    {
        /* Calculate how many LRF words that new read pointer went past the end */
        uint16_t wrapOffset = newRxRp - rxEnd - 1U;
        newRxRp = rxStart + wrapOffset;
    }

    /* Update the read pointer and start read pointer in the Rx FIFO metadata */
    LRF_accessLock();
    {
        lrfRxFifoHwMetadata->readPtr = (uint16_t)newRxRp;
        lrfRxFifoHwMetadata->startReadPtr = (uint16_t)newRxRp;
    }
    LRF_accessUnlock();
}

/*
 * ======== LRF_readRxFifoWords ========
 */
void LRF_readRxFifoWords(uint32_t *data32, uint32_t wordLength)
{
    RCL_Debug_assert(data32 != NULL);

    if (wordLength == 0U)
    {
        return;
    }

    /* Get the current read pointer from the Rx FIFO metadata */
    uint16_t nextRp;
    uint16_t rxEnd;
    uint16_t rxStart;
    LRF_accessLock();
    {
        nextRp = lrfRxFifoHwMetadata->readPtr;
        rxEnd = lrfRxFifoHwMetadata->endAddr;
        rxStart = lrfRxFifoHwMetadata->startAddr;
    }
    LRF_accessUnlock();

    uint16_t capacity = rxEnd - rxStart + 1U;
    for (uint32_t i = 0; i < wordLength; i++)
    {
        if (nextRp == rxEnd)
        {
            /* If next read pointer is exactly at the end, then the word consists of:
             * - the first half-word at the end address
             * - the second half-word at the start address (wrap-around)
             */
            uint16_t lowerHalf = LRF_FIFO_readWord16((uint32_t)nextRp << 1U);
            uint16_t upperHalf = LRF_FIFO_readWord16((uint32_t)rxStart << 1U);
            data32[i] = ((uint32_t)upperHalf << 16U) | lowerHalf;
        }
        else
        {
            data32[i] = LRF_FIFO_readWord32((uint32_t)nextRp << 1U);
        }

        /* Advance read pointer by 2 LRF words and wrap if necessary */
        nextRp += 2U;
        if (nextRp > rxEnd)
        {
            nextRp -= capacity;
        }
    }

    /* Update the read pointer in the Rx FIFO metadata */
    LRF_accessLock();
    {
        lrfRxFifoHwMetadata->readPtr = nextRp;
    }
    LRF_accessUnlock();
}

/*
 * ======== LRF_setRxFifoEffSz ========
 */
void LRF_setRxFifoEffSz(uint32_t maxEffSzBytes)
{
    uint16_t rxRp;
    uint16_t rxStart;
    uint16_t rxEnd;
    LRF_accessLock();
    {
        rxStart = lrfRxFifoHwMetadata->startAddr;
        rxEnd = lrfRxFifoHwMetadata->endAddr;
        rxRp = lrfRxFifoHwMetadata->readPtr;
    }
    LRF_accessUnlock();

    /* Convert byte size to LRF word size */
    uint32_t maxEffSz = maxEffSzBytes >> 1U;
    uint32_t capacity = (rxEnd - rxStart + 1U);
    if (maxEffSz > capacity)
    {
        /* Try to deallocate the Rx FIFO to get additional spaces */
        LRF_accessLock();
        {
            /* Move the startReadPtr to the current readPtr to deallocate the read data */
            lrfRxFifoHwMetadata->startReadPtr = rxRp;
        }
        LRF_accessUnlock();
    }
    else
    {
        /* Callers pass maxEffSzBytes == 0 to mark the Rx FIFO FULL, which would set
         * srp = rp + 0 = rp, and in the initial empty state (rp == wp == start)
         * the LRF would see the entire FIFO as writable.
         * Bump to 1 word so srp = rp + 1 = wp + 1, which is the encoding for FULL.
         */
        if (maxEffSz == 0U)
        {
            maxEffSz = 1U;
        }
        uint16_t newRxSrp = rxRp + maxEffSz;
        if (newRxSrp > rxEnd)
        {
            /* Calculate how many LRF words that new start read pointer went past the end */
            uint16_t wrapOffset = newRxSrp - rxEnd - 1U;
            newRxSrp = rxStart + wrapOffset;
        }
        LRF_accessLock();
        {
            lrfRxFifoHwMetadata->startReadPtr = (uint16_t)newRxSrp;
        }
        LRF_accessUnlock();
    }
}

/*
 * ======== LRF_hasRxWordToRead ========
 */
bool LRF_hasRxWordToRead(void)
{
    uint16_t rxRp;
    uint16_t rxSwp;
    uint16_t rxStart;
    uint16_t rxEnd;
    LRF_accessLock();
    {
        rxStart = lrfRxFifoHwMetadata->startAddr;
        rxEnd = lrfRxFifoHwMetadata->endAddr;
        rxRp = lrfRxFifoHwMetadata->readPtr;
        rxSwp = lrfRxFifoHwMetadata->startWritePtr;
    }
    LRF_accessUnlock();

    uint16_t readableWords;
    if (rxSwp >= rxRp)
    {
        /* No wraparound: distance is simply SWP - RP */
        readableWords = rxSwp - rxRp;
    }
    else
    {
        /* Wraparound: distance = (end - RP + 1) + (SWP - start) */
        readableWords = (rxEnd - rxRp + 1U) + (rxSwp - rxStart);
    }

    /* 2 LRF words correspond to 1 32-bit word */
    return (readableWords >= 2U);
}

/*
 * ======== LRF_peekRxFifoWords ========
 */
void LRF_peekRxFifoWords(uint32_t *data32, uint32_t wordLength, uint32_t savedRp)
{
    RCL_Debug_assert(data32 != NULL);

    if (wordLength == 0U)
    {
        return;
    }

    /* Get the start and end addresses of the Rx FIFO */
    uint16_t rxEnd;
    uint16_t rxStart;
    LRF_accessLock();
    {
        rxEnd = lrfRxFifoHwMetadata->endAddr;
        rxStart = lrfRxFifoHwMetadata->startAddr;
    }
    LRF_accessUnlock();

    uint16_t capacity = rxEnd - rxStart + 1U;
    /* Saved read pointer is given in byte offset - convert it to LRF words */
    uint16_t nextRp = (uint16_t)(savedRp >> 1U);
    for (uint32_t i = 0; i < wordLength; i++)
    {
        if (nextRp == rxEnd)
        {
            /* If next read pointer is exactly at the end, then the word consists of:
             * - the first half-word at the end address
             * - the second half-word at the start address (wrap-around)
             */
            uint16_t lowerHalf = LRF_FIFO_readWord16((uint32_t)nextRp << 1U);
            uint16_t upperHalf = LRF_FIFO_readWord16((uint32_t)rxStart << 1U);
            data32[i] = ((uint32_t)upperHalf << 16U) | lowerHalf;
        }
        else
        {
            data32[i] = LRF_FIFO_readWord32((uint32_t)nextRp << 1U);
        }
        /* Advance read pointer by 2 LRF words and wrap if necessary */
        nextRp += 2U;
        if (nextRp > rxEnd)
        {
            nextRp -= capacity;
        }
    }
}

/*
 * ======== LRF_resetRxFifo ========
 */
void LRF_resetRxFifo(void)
{
    /** Workaround:
     * FIFO start address will be part of the radio settings, which is programmed
     * directly to the FIFO metadata registers in the doorbell RAM. Once this is
     * ready, the start address should be read directly from the FIFO metadata
     * registers, and it needs to be moved to the LRF_accessLock protected
     * section.
     */
    uint16_t rxStart = LRF_FIFO_getRxFifoStartAddr();
    LRF_accessLock();
    {
        lrfRxFifoHwMetadata->writePtr = rxStart;
        lrfRxFifoHwMetadata->readPtr = rxStart;
        lrfRxFifoHwMetadata->startWritePtr = rxStart;
        lrfRxFifoHwMetadata->startReadPtr = rxStart;
    }
    LRF_accessUnlock();
}

/*
 * ======== LRF_prepareTxFifo ========
 */
uint32_t LRF_prepareTxFifo(void)
{
    uint16_t txStart = LRF_FIFO_getTxFifoStartAddr();
    uint16_t txEnd = LRF_FIFO_getTxFifoEndAddr();

    RCL_Debug_assert(txStart < txEnd);

    /* Initialize the FIFO pointers with the start address, access the doorbell
     * RAM in one go The FIFO initialization is done while the LRF has not been
     * turned on, so it is safe here to hold the semaphore.
     */
    LRF_accessLock();
    {
        /** TODO: Remove the initialization of start and end addresses */
        lrfTxFifoHwMetadata->startAddr = txStart;
        lrfTxFifoHwMetadata->endAddr = txEnd;
        lrfTxFifoHwMetadata->writePtr = txStart;
        lrfTxFifoHwMetadata->readPtr = txStart;
        lrfTxFifoHwMetadata->startWritePtr = txStart;
        lrfTxFifoHwMetadata->startReadPtr = txStart;
    }
    LRF_accessUnlock();

    /* Return usable space with one word reserved instead of the physical capacity */
    return ((txEnd - txStart) << 1U);
}

/*
 * ======== LRF_peekTxFifo ========
 */
uint32_t LRF_peekTxFifo(int32_t offset)
{
    RCL_Debug_assert(offset >= 0); /* Only support peek forward after RP */

    /* Get the current read pointer and boundaries from the Tx FIFO metadata */
    uint16_t txRp;
    uint16_t txEnd;
    uint16_t txStart;
    LRF_accessLock();
    {
        txEnd = lrfTxFifoHwMetadata->endAddr;
        txRp = lrfTxFifoHwMetadata->readPtr;
        txStart = lrfTxFifoHwMetadata->startAddr;
    }
    LRF_accessUnlock();

    /* Convert 32-bit word offset to LRF word offset */
    uint16_t offsetLrf = (uint16_t)(offset * 2);
    uint16_t peekAddr = txRp + offsetLrf;

    uint32_t peekWord;
    if (peekAddr == txEnd)
    {
        /* If peek address is exactly at the end, then the word consists of:
         * - the first half-word at the end address
         * - the second half-word at the start address (wrap-around)
         */
        uint16_t lowerHalf = LRF_FIFO_readWord16((uint32_t)peekAddr << 1U);
        uint16_t upperHalf = LRF_FIFO_readWord16((uint32_t)txStart << 1U);
        peekWord = ((uint32_t)upperHalf << 16U) | lowerHalf;
    }
    else if (peekAddr > txEnd)
    {
        /* Calculate how many LRF words that peek address went past the end */
        uint16_t wrapOffset = peekAddr - txEnd - 1U;
        peekAddr = txStart + wrapOffset;
        peekWord = LRF_FIFO_readWord32((uint32_t)peekAddr << 1U);
    }
    else
    {
        peekWord = LRF_FIFO_readWord32((uint32_t)peekAddr << 1U);
    }

    return peekWord;
}

/*
 * ======== LRF_getTxFifoWrAddr ========
 */
uint8_t *LRF_getTxFifoWrAddr(int32_t byteOffset)
{
    /* Only support non-negative byte offset from WP */
    RCL_Debug_assert(byteOffset >= 0);

    uint16_t txWp;
    uint16_t txStart;
    uint16_t txEnd;
    LRF_accessLock();
    {
        txStart = lrfTxFifoHwMetadata->startAddr;
        txEnd = lrfTxFifoHwMetadata->endAddr;
        txWp = lrfTxFifoHwMetadata->writePtr;
    }
    LRF_accessUnlock();

    /* Convert LRF word offset to byte offset */
    uint32_t capacityInBytes = (txEnd - txStart + 1U) << 1U;
    uint32_t wpOffsetInBytes = (txWp - txStart) << 1U;
    uint32_t targetOffset = wpOffsetInBytes + (uint32_t)byteOffset;

    /* Byte offset is guaranteed to be small, this guard simplifies the wrap-around calculation */
    RCL_Debug_assert(byteOffset < capacityInBytes);
    if (targetOffset >= capacityInBytes)
    {
        targetOffset -= capacityInBytes;
    }

    return LRF_FIFO_getTxFifoRawPtr(((uint32_t)txStart << 1U) + targetOffset);
}

/*
 * ======== LRF_skipTxFifoWords ========
 */
void LRF_skipTxFifoWords(uint32_t wordLength)
{
    if (wordLength == 0U)
    {
        return;
    }

    uint16_t txRp;
    uint16_t txStart;
    uint16_t txEnd;
    LRF_accessLock();
    {
        txStart = lrfTxFifoHwMetadata->startAddr;
        txEnd = lrfTxFifoHwMetadata->endAddr;
        txRp = lrfTxFifoHwMetadata->readPtr;
    }
    LRF_accessUnlock();

    /* Convert 32-bit word length to LRF word length (16-bit each) */
    uint16_t offsetLrf = (uint16_t)wordLength * 2U;
    uint16_t newTxRp = txRp + offsetLrf;
    if (newTxRp > txEnd)
    {
        /* Calculate how many LRF words that new read pointer went past the end */
        uint16_t wrapOffset = newTxRp - txEnd - 1U;
        newTxRp = txStart + wrapOffset;
    }

    /* Update the read pointer to the new address (offset from start) */
    LRF_accessLock();
    {
        lrfTxFifoHwMetadata->readPtr = newTxRp;
    }
    LRF_accessUnlock();
}

/*
 * ======== LRF_retryTxFifo ========
 */
void LRF_retryTxFifo(void)
{
    LRF_accessLock();
    {
        uint16_t txSrp = lrfTxFifoHwMetadata->startReadPtr;
        lrfTxFifoHwMetadata->readPtr = txSrp;
    }
    LRF_accessUnlock();
}

/*
 * ======== LRF_getTxFifoWritable ========
 */
uint32_t LRF_getTxFifoWritable(void)
{
    uint16_t txWp;
    uint16_t txSrp;
    uint16_t txStart;
    uint16_t txEnd;
    LRF_accessLock();
    {
        txStart = lrfTxFifoHwMetadata->startAddr;
        txEnd = lrfTxFifoHwMetadata->endAddr;
        txWp = lrfTxFifoHwMetadata->writePtr;
        txSrp = lrfTxFifoHwMetadata->startReadPtr;
    }
    LRF_accessUnlock();

    uint32_t writableWords;
    /* Check if Tx FIFO is full already: txWp + 1 == txSrp */
    uint16_t nextTxWp = (txWp == txEnd) ? txStart : (txWp + 1U);
    if (nextTxWp == txSrp)
    {
        writableWords = 0U;
    }
    else if (txSrp > txWp)
    {
        /* txWp is behind txSrp, so the writable region is between them
         * Subtract 1 to reserve one 16-bit word for full vs empty conditions
         */
        writableWords = txSrp - txWp - 1U;
    }
    else
    {
        /* txWp ahead of or equal to txSrp: writable space wraps around
         * calculation formula is: (capacity - 1) - (wpOffset - srpOffset)
         *                      => (txEnd - txStart + 1 - 1) - (txWp - txSrp)
         *                      => (txEnd - txWp) + (txSrp - txStart)
         */
        writableWords = (txEnd - txWp) + (txSrp - txStart);
    }

    /* Writable words (16-bit each) are converted to bytes */
    return (writableWords << 1U);
}

/*
 * ======== LRF_getUncommittedFifoStatus ========
 */
uint32_t LRF_getUncommittedFifoStatus(uint32_t *currentRp)
{
    /* Pointer provided to save the current read pointer should never be NULL */
    RCL_Debug_assert(currentRp != NULL);

    uint16_t rxRp;
    uint16_t rxWp;
    uint16_t rxStart;
    uint16_t rxEnd;
    LRF_accessLock();
    {
        rxStart = lrfRxFifoHwMetadata->startAddr;
        rxEnd = lrfRxFifoHwMetadata->endAddr;
        rxRp = lrfRxFifoHwMetadata->readPtr;
        rxWp = lrfRxFifoHwMetadata->writePtr;
    }
    LRF_accessUnlock();

    /* Data written to the Rx FIFO including two parts:
     * - [RP, SWP): data written but not read
     * - [SWP, WP): data written but not yet committed
     */
    uint32_t writtenWords;
    if (rxWp >= rxRp)
    {
       writtenWords = (rxWp - rxRp);
    }
    else
    {
        /* [rxRp, rxEnd] U [rxStart, rxWp) */
        writtenWords = (rxEnd - rxRp + 1U) + (rxWp - rxStart);
    }

    /* Convert the read pointer to byte offset and save it into the given pointer */
    *currentRp = (rxRp << 1U);

    /* Words written to Rx FIFO (16-bit each) are converted to bytes */
    return (writtenWords << 1U);
}

/*
 * ======== LRF_writeTxFifoWords ========
 */
void LRF_writeTxFifoWords(const uint32_t *data32, uint32_t wordLength)
{
    RCL_Debug_assert(data32 != NULL);

    if (wordLength == 0U)
    {
        return;
    }

    uint16_t txStart;
    uint16_t txEnd;
    uint16_t nextTxWp;
    LRF_accessLock();
    {
        txStart = lrfTxFifoHwMetadata->startAddr;
        txEnd = lrfTxFifoHwMetadata->endAddr;
        nextTxWp = lrfTxFifoHwMetadata->writePtr;
    }
    LRF_accessUnlock();

    uint16_t capacity = txEnd - txStart + 1U;
    for (uint32_t i = 0; i < wordLength; i++)
    {
        if (nextTxWp == txEnd)
        {
            /* If write pointer is exactly at the txEnd, the next 32-bit word needs to split
             * into two 2 16-bit half words
             * - lower 16-bit word is written to the end address
             * - higher 16-bit word is written to the start address
             */
            LRF_FIFO_writeWord16((uint32_t)txEnd << 1U, (uint16_t)(data32[i] & 0xFFFF));
            LRF_FIFO_writeWord16((uint32_t)txStart << 1U, (uint16_t)((data32[i] >> 16) & 0xFFFF));
        }
        else
        {
            LRF_FIFO_writeWord32((uint32_t)nextTxWp << 1U, data32[i]);
        }

        /* Advance write pointer by 2 LRF words and wrap if necessary */
        nextTxWp += 2U;
        if (nextTxWp > txEnd)
        {
            nextTxWp -= capacity;
        }
    }

    /* Auto-commit the Tx FIFO by advancing txSwp to txWp */
    LRF_accessLock();
    {
        lrfTxFifoHwMetadata->startWritePtr = nextTxWp;
        lrfTxFifoHwMetadata->writePtr = nextTxWp;
    }
    LRF_accessUnlock();
}

/*
 * ======== LRF_resetTxFifo ========
 */
void LRF_resetTxFifo(void)
{
    /** Workaround:
     * FIFO start address will be part of the radio settings, which is programmed
     * directly to the FIFO metadata registers in the doorbell RAM. Once this is
     * ready, the start address should be read directly from the FIFO metadata
     * registers, and it needs to be moved to the LRF_accessLock protected
     * section.
     */
    uint16_t txStart = LRF_FIFO_getTxFifoStartAddr();
    LRF_accessLock();
    {
        lrfTxFifoHwMetadata->writePtr = txStart;
        lrfTxFifoHwMetadata->readPtr = txStart;
        lrfTxFifoHwMetadata->startWritePtr = txStart;
        lrfTxFifoHwMetadata->startReadPtr = txStart;
    }
    LRF_accessUnlock();
}

/*
 * ======== LRF_deallocateTxFifo ========
 */
void LRF_deallocateTxFifo(void)
{
    LRF_accessLock();
    {
        /* Move the startReadPtr to the current readPtr to deallocate the read data */
        uint16_t txRp = lrfTxFifoHwMetadata->readPtr;
        lrfTxFifoHwMetadata->startReadPtr = txRp;
    }
    LRF_accessUnlock();
}
