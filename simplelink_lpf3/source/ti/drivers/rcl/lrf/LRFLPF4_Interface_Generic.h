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
#ifndef ti_drivers_rcl_lrf_LRFLPF4_Interface_Generic__include
#define ti_drivers_rcl_lrf_LRFLPF4_Interface_Generic__include

#include <ti/devices/DeviceFamily.h>
#if (DeviceFamily_PARENT != DeviceFamily_PARENT_CC283X)
    #error "This LRFLPF4_Interface_Generic.h header file is only for CC283X devices!"
#endif

#include <stdint.h>

#include DeviceFamily_constructPath(inc/hw_lrfdrfe.h)
#include DeviceFamily_constructPath(inc/hw_memmap.h)
#include DeviceFamily_constructPath(inc/hw_types.h)
#include DeviceFamily_constructPath(inc/dbell_generic_fw_regs.h)
#include DeviceFamily_constructPath(inc/dbell_generic_ram_regs.h)
#include DeviceFamily_constructPath(inc/dbell_common_ram_regs.h)
#include DeviceFamily_constructPath(cmsis/core/cmsis_compiler.h)

#include <ti/drivers/rcl/RCL_Debug.h>
#include <ti/drivers/rcl/lrf/LRFLPF4_Access.h>
#include <ti/drivers/rcl/lrf/LRFLPF4_Interface.h>
#include <ti/drivers/rcl/lrf/LRFLPF4_Interface_Generic_Defs.h>

/* Macros */

/*! @brief Bit mask for synthesizer lock indication in SPARE4. */
#define LRFDRFE_SPARE4_SYNTHLOCK_M                                   (0x00000001U)
/*! @brief Value used when synthesizer lock is not asserted. */
#define LRFDRFE_SPARE4_SYNTHLOCK_NOT_LOCKED                          (0x00000000U)

/*! @brief Polynomial to use for PRBS15 data */
#define LRF_INTERFACE_GENERIC_PRBS15_POLY                            (0x80020000U)
/*! @brief Polynomial to use for PRBS32 data */
#define LRF_INTERFACE_GENERIC_PRBS32_POLY                            (0x00400007U)
/*! @brief Initial PRBS seed. */
#define LRF_INTERFACE_GENERIC_PRBS_INIT                              (0x00005555U)
/*! @brief Sync word used for PRBS test streams. */
#define LRF_INTERFACE_GENERIC_PRBS_SYNC                              (0xAB05FA1CU)
/*! @brief Do not restore modulation configuration. */
#define LRF_INTERFACE_GENERIC_MODULATION_RESTORE_NONE                (0x0000U)
/*! @brief Restore tone insertion bit in modulation control. */
#define LRF_INTERFACE_GENERIC_MODULATION_RESTORE_MODCTRL             (0x0001U)
/*! @brief Restore whitening init register. */
#define LRF_INTERFACE_GENERIC_MODULATION_RESTORE_WHITEN_INIT         (0x0002U)
/*! @brief Restore whitening polynomial (not supported on LPF4). */
#define LRF_INTERFACE_GENERIC_MODULATION_RESTORE_WHITEN_POLY         (0x0004U)

/*! @brief ACK timeout for first reception in NESB PTX mode (microseconds) */
#define LRF_INTERFACE_GENERIC_NESB_PTX_FIRST_RX_TIMEOUT_US           (2500U)
/*! @brief ACK timeout for subsequent receptions in NESB PTX mode (microseconds) */
#define LRF_INTERFACE_GENERIC_NESB_PTX_RX_TIMEOUT_US                 (800U)
/*! @brief Maximum ACK payload length in NESB PTX mode (bytes) */
#define LRF_INTERFACE_GENERIC_NESB_PTX_MAX_ACK_LEN                   (4U)

/*! @brief Maximum length of a single sycn word in Generic FW is allowed to be 32 bits */
#define LRF_INTERFACE_GENERIC_SYNC_WORD_MAX_BITS                     (32U)
/*! @brief Bit shift for splitting the upper half of a 32-bit address across two 16-bit registers. */
#define LRF_INTERFACE_GENERIC_ADDR_HIGH_SHIFT                        (16U)
/*! @brief Maximum packet length accepted in NESB PRX mode (bytes). */
#define LRF_INTERFACE_GENERIC_NESB_MAX_PACKET_LEN                    (255U)

/* Private Helper Functions */

/*!
 *  @brief Build the NESB register value for a given peer address length.
 *
 *  @param[in]  addrLen  Peer address length in bytes.
 *
 *  @return NESB register value with mode enabled and address length configured.
 */
static inline uint16_t LRF_Interface_Generic_buildNesbConfig(uint8_t addrLen)
{
    uint16_t nesbVal = DBELL_GENERIC_RAM_NESB_NESBMODE_ON;
    nesbVal |= ((uint16_t)addrLen << DBELL_GENERIC_RAM_NESB_PEERADRLEN_S) & DBELL_GENERIC_RAM_NESB_PEERADRLEN_M;
    return nesbVal;
}

/*!
 *  @brief Build the SEQSTAT register value for a single NESB address entry.
 *
 *  @param[in]  seqValid      True if the stored sequence number is valid.
 *  @param[in]  autoAckMode   Auto-ACK and auto-retransmit stop mode selection.
 *  @param[in]  syncWordIdx   Sync word index (0 = SEQSTAT0 fields, 1 = SEQSTAT1 fields).
 *
 *  @return SEQSTAT value with VALID and STOPAUTO fields populated.
 */
static inline uint32_t LRF_Interface_Generic_buildSeqStatValue(bool seqValid, uint8_t autoAckMode, uint8_t syncWordIdx)
{
    uint32_t seqStatVal;

    if (syncWordIdx == 0)
    {
        seqStatVal = ((uint32_t)seqValid << DBELL_GENERIC_RAM_SEQSTAT0_VALID_S) & DBELL_GENERIC_RAM_SEQSTAT0_VALID_M;
        seqStatVal |= ((uint32_t)autoAckMode << DBELL_GENERIC_RAM_SEQSTAT0_STOPAUTO_S) & DBELL_GENERIC_RAM_SEQSTAT0_STOPAUTO_M;
    }
    else
    {
        seqStatVal = ((uint32_t)seqValid << DBELL_GENERIC_RAM_SEQSTAT1_VALID_S) & DBELL_GENERIC_RAM_SEQSTAT1_VALID_M;
        seqStatVal |= ((uint32_t)autoAckMode << DBELL_GENERIC_RAM_SEQSTAT1_STOPAUTO_S) & DBELL_GENERIC_RAM_SEQSTAT1_STOPAUTO_M;
    }

    return seqStatVal;
}

/* Forward Declarations */

/*! @brief Defined in 'rcl/commands/generic.h', included at the top of this file. */
typedef struct RCL_CONFIG_ADDRESS_t RCL_ConfigAddress;
/*! @brief Runtime alias for sync search/modification control. */
typedef struct LRF_SYNC_SEARCH_CTRL_t LRF_SyncSearchCtrl;
/*! @brief Runtime alias for modulation restore control. */
typedef struct LRF_MODULATION_CTRL_t LRF_ModulationCtrl;

/*!
 *  @brief Configure generic NESB PRX operation context.
 *
 *  @param[in]  lrfOpCfg      Precomputed OPCFG value for PRX mode.
 *  @param[in]  addrLen       Address length in bytes.
 *  @param[in]  syncWordCfg   Sync/address configuration used by PRX matching.
 */
static void LRF_Interface_Generic_configOpNesbPrx(uint16_t lrfOpCfg, uint8_t addrLen, const RCL_ConfigAddress* syncWordCfg);

/*!
 *  @brief Apply temporary TX modulation settings for generic TX test modes.
 *
 *  @param[in]  sendCw          Enable continuous wave tone insertion when nonzero.
 *  @param[in]  whitenMode      Whitening mode selection for test transmission.
 *  @param[in]  modulationCtrl  State container used for later restoration.
 */
static void LRF_Interface_Generic_setModulationMode(uint32_t sendCw, uint32_t whitenMode, LRF_ModulationCtrl* modulationCtrl);

/*!
 *  @brief Update command sync-word configuration with LPF4-formatted values.
 *
 *  @param[in]  syncWordCfg  Sync-word configuration to update in place.
 */
static void LRF_Interface_Generic_updateSyncWordCfg(RCL_ConfigAddress* syncWordCfg);

/*!
 *  @brief  Configure the LRF sync word registers and demodulator sync control.
 *
 *  Programs SW0, SW1, and DGNCTL based on which sync words are active.
 *  SW0 (primary) is always required by the hardware; SW1 (secondary) is
 *  optional and only used when dual-sync mode is enabled via DGNCTL.
 *
 *  The configuration follows the logic below:
 *  - Both disabled:  only DGNCTL = NOSYNC is written; SW0/SW1 are left untouched.
 *  - Only A disabled: syncWordB is promoted to SW0 (primary); SW1 is cleared; DGNCTL = 0.
 *  - Only B disabled: syncWordA is written to SW0; SW1 is cleared; DGNCTL = 0.
 *  - Neither disabled: syncWordA to SW0, syncWordB to SW1; DGNCTL = DUALSYNC.
 *
 *  @param[in]  syncWordA        Primary sync word value.
 *  @param[in]  syncWordB        Secondary sync word value.
 *  @param[in]  disableSyncWordA True to disable sync word A synchronization.
 *  @param[in]  disableSyncWordB True to disable sync word B synchronization.
 *  @param[in]  syncSearchCtrl   Unused on LPF4 (kept for API consistency with LPF3).
 *                               LPF4 does not require state restoration since DGNCTL
 *                               switching is atomic and has no side effects.
 */
static void LRF_Interface_Generic_configDualSyncWords(uint32_t syncWordA, uint32_t syncWordB, bool disableSyncWordA, bool disableSyncWordB, LRF_SyncSearchCtrl * syncSearchCtrl);

/* Type Definitions */

/*!
 *  @brief Saved sync word state for temporary dual-sync configuration.
 */
struct LRF_SYNC_SEARCH_CTRL_t
{
    uint32_t syncWordA;
    uint32_t syncWordB;
};

/*!
 *  @brief Saved modulation-related state for temporary mode changes.
 */
struct LRF_MODULATION_CTRL_t
{
    uint16_t        restoreOpt;                /*!< Bit mask of LRF_INTERFACE_GENERIC_MODULATION_RESTORE_* options. */
    uint16_t        storedWhitenInit;          /*!< Saved whitening initializer value. */
    uint32_t        storedWhitenPoly;          /*!< Saved whitening polynomial (reserved for LPF4). */
};

/* Inline APIs */

/*!
 *  @brief Send frequency synthesizer start opcode to generic FW.
 */
static inline void LRF_Interface_Generic_sendOpFs(void)
{
    LRF_Interface_sendOp(DBELL_GENERIC_FW_CMDAPI_OP_FSON);
}

/*!
 *  @brief Send TX start opcode to generic FW.
 */
static inline void LRF_Interface_Generic_sendOpTx(void)
{
    LRF_Interface_sendOp(DBELL_GENERIC_FW_CMDAPI_OP_TX);
}

/*!
 *  @brief Send RX start opcode to generic FW.
 */
static inline void LRF_Interface_Generic_sendOpRx(void)
{
    LRF_Interface_sendOp(DBELL_GENERIC_FW_CMDAPI_OP_RX);
}

/*!
 *  @brief Send frequency synthesizer stop opcode to generic FW.
 */
static inline void LRF_Interface_Generic_sendOpFsOff(void)
{
    LRF_Interface_sendOp(DBELL_GENERIC_FW_CMDAPI_OP_FSOFF);
}

/*!
 *  @brief Send hard stop opcode to generic FW.
 */
static inline void LRF_Interface_Generic_sendOpStop(void)
{
    LRF_Interface_sendOp(DBELL_GENERIC_FW_CMDAPI_OP_OPSTOP);
}

/*!
 *  @brief Send graceful stop opcode to generic FW.
 */
static inline void LRF_Interface_Generic_sendOpEopStop(void)
{
    LRF_Interface_sendOp(DBELL_GENERIC_FW_CMDAPI_OP_EOPSTOP);
}

/*!
 *  @brief Mark next operation to skip FS recalibration.
 */
static inline void LRF_Interface_Generic_skipFreqProgramming(void)
{
    LRF_accessLock();
    {
        /* Turn off the FS calibration by writing 1 to the FS_NOCAL bit */
        uint16_t opCfg = HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_OPCFG);
        opCfg = (opCfg & ~DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_M) | (1U << DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_S);
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_OPCFG) = opCfg;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Get timestamp captured for the most recent received packet.
 *
 *  @return Last packet timestamp in radio timer ticks.
 */
static inline uint32_t LRF_Interface_Generic_getLastPacketTimestamp(void)
{
    uint32_t lastPktTimestamp;
    LRF_accessLock();
    {
        lastPktTimestamp = HWREG(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_LASTTIMESTAMPL);
    }
    LRF_accessUnlock();
    return lastPktTimestamp;
}

/*!
 *  @brief Set timestamp storage used by generic handler statistics.
 *
 *  @param[in]  timestamp  Packet timestamp in radio timer ticks.
 */
static inline void LRF_Interface_Generic_setLastPacketTimestamp(uint32_t timestamp)
{
    LRF_accessLock();
    {
        HWREG(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_LASTTIMESTAMPL) = timestamp;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Get RSSI value of the most recent received packet.
 *
 *  @return Last packet RSSI as signed dBm value.
 */
static inline int8_t LRF_Interface_Generic_getLastPacketRssi(void)
{
    int8_t rssi;
    LRF_accessLock();
    {
        rssi = (int8_t) HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_LASTRSSI);
    }
    LRF_accessUnlock();
    return rssi;
}

/*!
 *  @brief Get number of packets received with OK status.
 *
 *  @return RX OK packet counter.
 */
static inline uint16_t LRF_Interface_Generic_getNumOfRxOkPackets(void)
{
    uint16_t numOfRxOkPackets;
    LRF_accessLock();
    {
        numOfRxOkPackets = HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NRXOK);
    }
    LRF_accessUnlock();
    return numOfRxOkPackets;
}

/*!
 *  @brief Set number of packets received with OK status.
 *
 *  @param[in]  numOfRxOkPackets  RX OK packet counter value.
 */
static inline void LRF_Interface_Generic_setNumOfRxOkPackets(uint16_t numOfRxOkPackets)
{
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NRXOK) = numOfRxOkPackets;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Get number of packets received with non-OK status.
 *
 *  @return RX not-OK packet counter.
 */
static inline uint16_t LRF_Interface_Generic_getNumOfNotRxOkPackets(void)
{
    uint16_t numOfNotRxOkPackets;
    LRF_accessLock();
    {
        numOfNotRxOkPackets = HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NRXNOK);
    }
    LRF_accessUnlock();
    return numOfNotRxOkPackets;
}

/*!
 *  @brief Set number of packets received with non-OK status.
 *
 *  @param[in]  numOfNotRxOkPackets  RX not-OK packet counter value.
 */
static inline void LRF_Interface_Generic_setNumOfNotRxOkPackets(uint16_t numOfNotRxOkPackets)
{
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NRXNOK) = numOfNotRxOkPackets;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Get number of transmitted packets.
 *
 *  @return TX packet counter.
 */
static inline uint16_t LRF_Interface_Generic_getNumOfTxPackets(void)
{
    uint16_t numOfTxPackets;
    LRF_accessLock();
    {
        numOfTxPackets = HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NTX);
    }
    LRF_accessUnlock();
    return numOfTxPackets;
}

/*!
 *  @brief Set number of transmitted packets.
 *
 *  @param[in]  numOfTxPackets  TX packet counter value.
 */
static inline void LRF_Interface_Generic_setNumOfTxPackets(uint16_t numOfTxPackets)
{
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NTX) = numOfTxPackets;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Get number of ignored received packets.
 *
 *  @return RX ignored packet counter.
 */
static inline uint16_t LRF_Interface_Generic_getNumOfIgnoredRxPackets(void)
{
    uint16_t numOfIgnoredRxPackets;
    LRF_accessLock();
    {
        numOfIgnoredRxPackets = HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NRXIGNORED);
    }
    LRF_accessUnlock();
    return numOfIgnoredRxPackets;
}

/*!
 *  @brief Set number of ignored received packets.
 *
 *  @param[in]  numOfIgnoredRxPackets  RX ignored packet counter value.
 */
static inline void LRF_Interface_Generic_setNumOfIgnoredRxPackets(uint16_t numOfIgnoredRxPackets)
{
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NRXIGNORED) = numOfIgnoredRxPackets;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Get RX FIFO full counter.
 *
 *  @return Dummy value on LPF4 because the feature is not implemented.
 */
static inline uint16_t LRF_Interface_Generic_getRxFifoFullCount(void)
{
    /* Missing feature in LRF1D */
    return 0xFFFFU; /* Return a dummy value as the feature is not implemented */
}

/*!
 *  @brief Set RX FIFO full counter.
 *
 *  @param[in]  rxBufferFullCount  Unused on LPF4.
 */
static inline void LRF_Interface_Generic_setRxFifoFullCount(uint16_t rxBufferFullCount)
{
    /* Missing feature in LRF1D */
    (void)rxBufferFullCount; /* Do nothing as the feature is not implemented */
}

/*!
 *  @brief Determine whether NESB PTX should enter ACK listen phase.
 *
 *  @param[in]  mode  Auto-retransmit stop mode.
 *
 *  @return true when ACK listening is required by stop mode.
 */
static inline bool LRF_Interface_Generic_shouldNesbListenForAck(uint8_t mode)
{
    return (mode != DBELL_GENERIC_RAM_SEQSTAT0_STOPAUTO_ALWAYS);
}

/*!
 *  @brief Read FIFO configuration from doorbell RAM.
 *
 *  @return Current FIFO configuration bitfield.
 */
static inline uint16_t LRF_Interface_Generic_getFifoCfg(void)
{
    uint16_t fifoCfg;
    LRF_accessLock();
    {
        fifoCfg = HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_FIFOCFG);
    }
    LRF_accessUnlock();
    return fifoCfg;
}

/*!
 *  @brief Configure generic operation as FS-on only.
 */
static inline void LRF_Interface_Generic_configOpFs(void)
{
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_OPCFG) = (0U << DBELL_GENERIC_RAM_OPCFG_START_S);
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Configure generic operation as FS-off only.
 */
static inline void LRF_Interface_Generic_configOpFsOff(void)
{
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_OPCFG) = 0U;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Check whether frequency synthesizer is locked.
 *
 *  @return Always true on LPF4 (lock readback not supported).
 */
static inline bool LRF_Interface_Generic_isFreqSynthLocked(void)
{
    /* Missing feature in LRF1D */
    return true;
}

/*!
 *  @brief Configure TX operation settings in doorbell RAM.
 *
 *  @param[in]  fsOff     Nonzero to power down FS after operation.
 *  @param[in]  freqInHz  Nonzero to request FS calibration for programmed frequency.
 */
static inline void LRF_Interface_Generic_configOpTx(uint8_t fsOff, uint32_t freqInHz)
{
    uint16_t opCfgVal = (0U << DBELL_GENERIC_RAM_OPCFG_TXINFINITE_S)  |
                        (0U << DBELL_GENERIC_RAM_OPCFG_TXPATTERN_S)   |
                        (2U << DBELL_GENERIC_RAM_OPCFG_TXFCMD_S)      |
                        (0U << DBELL_GENERIC_RAM_OPCFG_START_S)       |
                        (1U << DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_S)    |
                        (1U << DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_S)   |
                        (0U << DBELL_GENERIC_RAM_OPCFG_RXREPEATOK_S)  |
                        (0U << DBELL_GENERIC_RAM_OPCFG_RXREPEATNOK_S) |
                        (0U << DBELL_GENERIC_RAM_OPCFG_NEXTOP_S)      |
                        (1U << DBELL_GENERIC_RAM_OPCFG_SINGLE_S)      |
                        (0U << DBELL_GENERIC_RAM_OPCFG_IFSPERIOD_S)   |
                        (0U << DBELL_GENERIC_RAM_OPCFG_RFINTERVAL_S);
    if (fsOff != 0U)
    {
        opCfgVal &= ~DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_M;
    }
    if (freqInHz != 0U)
    {
        opCfgVal &= ~DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_M;
    }
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_OPCFG) = opCfgVal;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NESB) = DBELL_GENERIC_RAM_NESB_NESBMODE_OFF;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXT1) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXCFG) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_STATUSBYTE) = 0U;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Configure repeated TX operation settings in doorbell RAM.
 *
 *  @param[in]  freqInHz  Nonzero to request FS calibration before TX sequence.
 *  @param[in]  fsRecal   Nonzero to allow recalibration between repeated TX packets.
 */
static inline void LRF_Interface_Generic_configOpTxRepeat(uint32_t freqInHz, uint8_t fsRecal)
{
    /* Handle FS off in the end, so disable it in PBE */
    uint16_t opCfgVal = (0U << DBELL_GENERIC_RAM_OPCFG_TXINFINITE_S) |
                        (0U << DBELL_GENERIC_RAM_OPCFG_TXPATTERN_S)  |
                        (1U << DBELL_GENERIC_RAM_OPCFG_TXFCMD_S)     |
                        (0U << DBELL_GENERIC_RAM_OPCFG_START_S)      |
                        (1U << DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_S)   |
                        (1U << DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_S)  |
                        (0U << DBELL_GENERIC_RAM_OPCFG_NEXTOP_S)     |
                        (0U << DBELL_GENERIC_RAM_OPCFG_RXREPEATOK_S) |
                        (1U << DBELL_GENERIC_RAM_OPCFG_SINGLE_S)     |
                        (0U << DBELL_GENERIC_RAM_OPCFG_IFSPERIOD_S)  |
                        (0U << DBELL_GENERIC_RAM_OPCFG_RFINTERVAL_S);
    if (freqInHz != 0U)
    {
        opCfgVal &= ~DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_M;
    }
    if (fsRecal != 0U)
    {
        opCfgVal &= ~DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_M;
    }
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_OPCFG) = opCfgVal;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NESB) = DBELL_GENERIC_RAM_NESB_NESBMODE_OFF;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXT1) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXCFG) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_STATUSBYTE) = 0U;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Configure continuous TX test-pattern operation.
 *
 *  @param[in]  fsOff     Nonzero to power down FS after operation.
 *  @param[in]  freqInHz  Nonzero to request FS calibration.
 *  @param[in]  txWord    Repeated 16-bit pattern transmitted in test mode.
 */
static inline void LRF_Interface_Generic_configOpTxTest(uint8_t fsOff, uint32_t freqInHz, uint16_t txWord)
{
    uint16_t opCfgVal = (1U << DBELL_GENERIC_RAM_OPCFG_TXINFINITE_S) |
                        (1U << DBELL_GENERIC_RAM_OPCFG_TXPATTERN_S)  |
                        (0U << DBELL_GENERIC_RAM_OPCFG_TXFCMD_S)     |
                        (0U << DBELL_GENERIC_RAM_OPCFG_START_S)      |
                        (1U << DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_S)   |
                        (1U << DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_S)  |
                        (0U << DBELL_GENERIC_RAM_OPCFG_RXREPEATOK_S) |
                        (0U << DBELL_GENERIC_RAM_OPCFG_NEXTOP_S)     |
                        (1U << DBELL_GENERIC_RAM_OPCFG_SINGLE_S)     |
                        (0U << DBELL_GENERIC_RAM_OPCFG_IFSPERIOD_S)  |
                        (0U << DBELL_GENERIC_RAM_OPCFG_RFINTERVAL_S);
    if (fsOff != 0U)
    {
        opCfgVal &= ~DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_M;
    }
    if (freqInHz != 0U)
    {
        opCfgVal &= ~DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_M;
    }
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_OPCFG) = opCfgVal;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NESB) = DBELL_GENERIC_RAM_NESB_NESBMODE_OFF;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_PATTERN) = txWord;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXT1) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXCFG) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_STATUSBYTE) = 0U;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Configure RX operation settings in doorbell RAM.
 *
 *  @param[in]  fsOff     Nonzero to power down FS after operation.
 *  @param[in]  freqInHz  Nonzero to request FS calibration.
 *  @param[in]  repeated  Nonzero for repeated RX mode; LPF4 uses IFSPERIOD path.
 *  @param[in]  maxPktLen Maximum allowed RX packet length in bytes.
 */
static inline void LRF_Interface_Generic_configOpRx(uint8_t fsOff, uint32_t freqInHz, uint8_t repeated, uint16_t maxPktLen)
{
    uint16_t opCfgVal = (0U << DBELL_GENERIC_RAM_OPCFG_RXFILTEROP_S)   |
                        (1U << DBELL_GENERIC_RAM_OPCFG_RXREPEATNOK_S)  |
                        (0U << DBELL_GENERIC_RAM_OPCFG_START_S)        |
                        (1U << DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_S)     |
                        (1U << DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_S)    |
                        (1U << DBELL_GENERIC_RAM_OPCFG_NEXTOP_S)       |
                        (0U << DBELL_GENERIC_RAM_OPCFG_SINGLE_S)       |
                        (0U << DBELL_GENERIC_RAM_OPCFG_IFSPERIOD_S)    |
                        (0U << DBELL_GENERIC_RAM_OPCFG_RXREPEATOK_S)   |
                        (0U << DBELL_GENERIC_RAM_OPCFG_RFINTERVAL_S);
    if (fsOff != 0U)
    {
        opCfgVal &= ~DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_M;
    }
    if (freqInHz != 0U)
    {
        opCfgVal &= ~DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_M;
    }
    if (repeated != 0U)
    {
        /** NOTE: RFINTERVAL is not usable on CC283X PG1.0 due to the known timer pre-scalar
         *        issue (LRF's internal timer). The suggested fix from the LRF team is to use the IFSPERIODI instead.
         *  NOTE: It is very important to ensure that the generic Rx behaves exactly in the same way
         *        on CC283X as that on LPF3. The key point is to ensure the IFSPERIOD and RFINTERVAL
         *        have a compatible value. Given the definition of the IFSPERIOD and RFINTERVAL is different,
         *        this needs to be carefully validated.
         */
        opCfgVal |= DBELL_GENERIC_RAM_OPCFG_IFSPERIOD_M;
    }
    else
    {
        opCfgVal |= DBELL_GENERIC_RAM_OPCFG_SINGLE_M;
    }
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_OPCFG) = opCfgVal;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NESB) = DBELL_GENERIC_RAM_NESB_NESBMODE_OFF;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_MAXLEN) = maxPktLen;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_RXTIMEOUT) = 0U;         /* No timeout except from SYSTIM */
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_FIRSTRXTIMEOUT) = 0U;    /* No timeout except from SYSTIM */
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXT1) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXCFG) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_STATUSBYTE) = 0U;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Configure NESB PTX operation settings in doorbell RAM.
 *
 *  @param[in]  fsOff               Nonzero to power down FS after operation.
 *  @param[in]  freqInHz            Nonzero to request FS calibration.
 *  @param[in]  autoRetransmitMode  Auto retransmit and stop behavior selection.
 */
static inline void LRF_Interface_Generic_configOpNesbPtx(uint8_t fsOff, uint32_t freqInHz, uint8_t autoRetransmitMode)
{
    uint16_t opCfgVal = (DBELL_GENERIC_RAM_OPCFG_NEXTOP_SWITCH)   |
                        (DBELL_GENERIC_RAM_OPCFG_TXFCMD_NONE)     |
                        (DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_NOCAL)  |
                        (DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_YES)   |
                        (DBELL_GENERIC_RAM_OPCFG_IFSPERIOD_EN)    |
                        (DBELL_GENERIC_RAM_OPCFG_RXREPEATNOK_YES) |
                        (DBELL_GENERIC_RAM_OPCFG_RXREPEATOK_YES)  |
                        (DBELL_GENERIC_RAM_OPCFG_RFINTERVAL_DIS)  |
                        (DBELL_GENERIC_RAM_OPCFG_SINGLE_DIS);
    if (fsOff != 0U)
    {
        opCfgVal &= ~DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_M;
    }
    if (freqInHz != 0U)
    {
        opCfgVal &= ~DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_M;
    }
    if (autoRetransmitMode != 0U)
    {
        opCfgVal |= DBELL_GENERIC_RAM_OPCFG_TXFCMD_RETRY;
    }
    else
    {
        opCfgVal |= DBELL_GENERIC_RAM_OPCFG_TXFCMD_DEALLOC;
    }
    uint16_t seqStat0Val = ((autoRetransmitMode << DBELL_GENERIC_RAM_SEQSTAT0_STOPAUTO_S) & DBELL_GENERIC_RAM_SEQSTAT0_STOPAUTO_M);
    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_FIRSTRXTIMEOUT) = LRF_INTERFACE_GENERIC_NESB_PTX_FIRST_RX_TIMEOUT_US;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_RXTIMEOUT) = LRF_INTERFACE_GENERIC_NESB_PTX_RX_TIMEOUT_US;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_MAXLEN) = LRF_INTERFACE_GENERIC_NESB_PTX_MAX_ACK_LEN;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_OPCFG) = opCfgVal;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NESB) = DBELL_GENERIC_RAM_NESB_NESBMODE_ON;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_SEQSTAT0) = seqStat0Val;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXT1) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXCFG) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_STATUSBYTE) = 0U;
    }
    LRF_accessUnlock();
}

/*!
 *  @brief Build OP configuration value for NESB PRX operation.
 *
 *  @param[in]  fsOff      Nonzero to power down FS after operation.
 *  @param[in]  freqInHz   Nonzero to request FS calibration.
 *  @param[in]  repeatNok  Nonzero to repeat after RX not-OK.
 *  @param[in]  repeatOk   Nonzero to repeat after RX OK.
 *
 *  @return OP configuration value to be written into OPCFG.
 */
static inline uint16_t LRF_Interface_Generic_getOpCfgNesbPrx(uint8_t fsOff, uint32_t freqInHz, uint8_t repeatNok, uint8_t repeatOk)
{
    uint16_t opCfg = (DBELL_GENERIC_RAM_OPCFG_NEXTOP_SWITCH)   |
                     (DBELL_GENERIC_RAM_OPCFG_TXFCMD_RETRY)    |
                     (DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_NOCAL)  |
                     (DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_YES)   |
                     (DBELL_GENERIC_RAM_OPCFG_IFSPERIOD_EN)    |
                     (DBELL_GENERIC_RAM_OPCFG_RXREPEATNOK_NO)  |
                     (DBELL_GENERIC_RAM_OPCFG_RXREPEATOK_NO)   |
                     (DBELL_GENERIC_RAM_OPCFG_RFINTERVAL_DIS)  |
                     (DBELL_GENERIC_RAM_OPCFG_SINGLE_DIS);
    if (fsOff != 0U)
    {
        opCfg &= ~DBELL_GENERIC_RAM_OPCFG_FS_KEEPON_M;
    }
    if (freqInHz != 0U)
    {
        opCfg &= ~DBELL_GENERIC_RAM_OPCFG_FS_NOCAL_M;
    }
    if (repeatNok != 0U)
    {
        opCfg |= DBELL_GENERIC_RAM_OPCFG_RXREPEATNOK_M;
    }
    if (repeatOk != 0U)
    {
        opCfg &= ~DBELL_GENERIC_RAM_OPCFG_RXREPEATOK_M;
    }

    return opCfg;
}

/*!
 *  @brief Re-initialize the CEE to prepare for the next Tx operation
 */
static inline void LRF_Interface_Generic_configNextOpTx(void)
{
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_INIT) = (1U << LRFDDBELL_INIT_CEE_S);
}

/*!
 *  @brief Adjust sync word bit order to match the configured header bit order.
 *
 *  @param[in]  syncWord  Sync word value (LSb-first convention).
 *
 *  @return Sync word adjusted to match header bit order, right-aligned to sync word length.
 */
static inline uint32_t LRF_Interface_Generic_updateSyncWord(uint32_t syncWord)
{
    /* PKTCFG[hdrorder] determines the bit-ordering of the header */
    uint16_t pktCfg;
    /* [WORKAROUND] Missing configuration register from LRF, hardcoded it to be 32 bits for now */
    uint16_t lrfSyncWordBits = 32U;
    LRF_accessLock();
    {
        pktCfg = HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_PKTCFG);
    }
    LRF_accessUnlock();

    /* Sanity check: configured sycn word length in bits must be within the allowed range */
    RCL_Debug_assert(lrfSyncWordBits <= LRF_INTERFACE_GENERIC_SYNC_WORD_MAX_BITS);
    uint32_t syncWordOut = syncWord;
    /* Check bit ordering of header and follow that */
    if ((pktCfg & DBELL_GENERIC_RAM_PKTCFG_HDRORDER_M) != 0U)
    {
        /* __RBIT reverses the bit order of the sync word.
         * If the sync word is less than 32 bits, right-align to the sync word length.
         */
        syncWordOut = __RBIT(syncWord) >> (LRF_INTERFACE_GENERIC_SYNC_WORD_MAX_BITS - lrfSyncWordBits);
    }

    return syncWordOut;
}

/*!
 *  @brief Program primary sync word (A) used by generic FW.
 *
 *  @param[in]  syncWord  Primary sync word value.
 */
static inline void LRF_Interface_Generic_programSyncWordA(uint32_t syncWord)
{
    /* Convert sync word bit order to match packet header configuration (MSB-first becomes LSB-first) */
    uint32_t syncWordUpdated = LRF_Interface_Generic_updateSyncWord(syncWord);
    LRF_Interface_programSyncWordA(syncWordUpdated);
}

/*!
 *  @brief Program secondary sync word (B) used by generic FW.
 *
 *  @param[in]  syncWord  Secondary sync word value.
 */
static inline void LRF_Interface_Generic_programSyncWordB(uint32_t syncWord)
{
    /* Convert sync word bit order to match packet header configuration (MSB-first becomes LSB-first) */
    uint32_t syncWordUpdated = LRF_Interface_Generic_updateSyncWord(syncWord);
    LRF_Interface_programSyncWordB(syncWordUpdated);
}

/*!
 *  @brief Mask RX-related events based on FIFO configuration.
 *
 *  @param[in]  mask          Input event mask.
 *  @param[in]  fifoCfg       FIFO configuration bitfield.
 *  @param[in]  activeUpdate  Keep full event set when active update is enabled.
 *
 *  @return Filtered event mask.
 */
static inline uint32_t LRF_Interface_Generic_maskEventsByFifoConf(uint32_t mask, uint16_t fifoCfg, bool activeUpdate)
{
    /* Remove events that will not give an entry in the RX FIFO, based on FIFOCFG, unless active update is used
       Note: never remove the CRC error event, as it is needed to update the long CRC error counter */
    if (activeUpdate == false)
    {
        mask &= ~(((fifoCfg & DBELL_COMMON_RAM_FIFOCFG_AUTOFLUSHIGN_M) != 0U ?
                   (uint32_t)LRF_EventRxIgnored.value : 0U) | (uint32_t)LRF_EventRxBufFull.value);
    }
    return mask;
}

/*!
 *  @brief Restore sync-search hardware state after temporary override.
 *
 *  @param[in]  syncSearchCtrl  Saved sync-search state (unused on LPF4).
 */
static inline void LRF_Interface_Generic_restoreSyncSearch(const LRF_SyncSearchCtrl* syncSearchCtrl)
{
    (void) syncSearchCtrl;
    /* Not needed on LPF4: configDualSyncWords always performs a complete
     * SW0/SW1/DGNCTL write, leaving no residual state to restore.
     */
}

/*!
 *  @brief Restore modulation settings changed by test modes.
 *
 *  @param[in]  modulationCtrl  Saved modulation control state.
 */
static inline void LRF_Interface_Generic_restoreModulationMode(const LRF_ModulationCtrl* modulationCtrl)
{
    if ((modulationCtrl->restoreOpt & LRF_INTERFACE_GENERIC_MODULATION_RESTORE_MODCTRL) != 0U)
    {
        LRF_accessLock();
        {
            uint16_t dgnCtl = HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_DGNCTL);
            dgnCtl &= ~DBELL_COMMON_RAM_DGNCTL_TONEINSERT_M;
            HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_DGNCTL) = dgnCtl;
        }
        LRF_accessUnlock();
    }
    if ((modulationCtrl->restoreOpt & LRF_INTERFACE_GENERIC_MODULATION_RESTORE_WHITEN_INIT) != 0U)
    {
        LRF_accessLock();
        {
            HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_WHITEINIT) = modulationCtrl->storedWhitenInit;
        }
        LRF_accessUnlock();


    }
    if ((modulationCtrl->restoreOpt & LRF_INTERFACE_GENERIC_MODULATION_RESTORE_WHITEN_POLY) != 0U)
    {
        /* NOT SUPPORTED */
    }
}

/* LRF Interface - Generic Implementations */

/*
 * ======== LRF_Interface_Generic_configOpNesbPrx ========
 */
static void LRF_Interface_Generic_configOpNesbPrx(uint16_t lrfOpCfg, uint8_t addrLen, const RCL_ConfigAddress* syncWordCfg)
{
    /* Pre-compile all configuration values */
    uint16_t nesbVal = LRF_Interface_Generic_buildNesbConfig(addrLen);
    uint32_t seqStat0Val = LRF_Interface_Generic_buildSeqStatValue(syncWordCfg[0].seqValid, syncWordCfg[0].autoAckMode, 0);
    uint32_t seqStat1Val = LRF_Interface_Generic_buildSeqStatValue(syncWordCfg[1].seqValid, syncWordCfg[1].autoAckMode, 1);

    uint32_t addr0 = syncWordCfg[0].address;
    uint32_t addr1 = syncWordCfg[1].address;
    LRF_accessLock();
    {
        /* Peer addresses */
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_PEERADR0AL) = (addr0 & DBELL_GENERIC_RAM_PEERADR0AL_VAL_M);
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_PEERADR0AH) = (addr0 >> LRF_INTERFACE_GENERIC_ADDR_HIGH_SHIFT) & DBELL_GENERIC_RAM_PEERADR0AH_VAL_M;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_PEERADR0BL) = (addr1 & DBELL_GENERIC_RAM_PEERADR0BL_VAL_M);
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_PEERADR0BH) = (addr1 >> LRF_INTERFACE_GENERIC_ADDR_HIGH_SHIFT) & DBELL_GENERIC_RAM_PEERADR0AH_VAL_M;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_PEERADR1AL) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_PEERADR1AH) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_PEERADR1BL) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_PEERADR1BH) = 0U;

        /* Timeout registers */
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NRXTIMEOUT) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_FIRSTRXTIMEOUT) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_RXTIMEOUT) = 0U;

        /* Configuration registers */
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_OPCFG) = lrfOpCfg;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_NESB) = nesbVal;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_SEQSTAT0) = (uint16_t)seqStat0Val;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_SEQSTAT1) = (uint16_t)seqStat1Val;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_MAXLEN) = LRF_INTERFACE_GENERIC_NESB_MAX_PACKET_LEN;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXT1) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_COEXCFG) = 0U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_STATUSBYTE) = 0U;
    }
    LRF_accessUnlock();
}

/*
 * ======== LRF_Interface_Generic_updateSyncWordCfg ========
 */
static void LRF_Interface_Generic_updateSyncWordCfg(RCL_ConfigAddress* syncWordCfg)
{
    uint16_t seqStat0;
    uint16_t seqStat1;
    uint16_t crcVal0;
    uint16_t crcVal1;

    LRF_accessLock();
    {
        seqStat0 = HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_SEQSTAT0);
        seqStat1 = HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_SEQSTAT1);
        crcVal0  = HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_CRCVAL0);
        crcVal1  = HWREGH(LRFD_DBRAM_BASE + DBELL_GENERIC_RAM_O_CRCVAL1);
    }
    LRF_accessUnlock();

    /* Update the sequence number to the one from to the last successfully received packet */
    syncWordCfg[0].seq = (uint8_t)((seqStat0 & DBELL_GENERIC_RAM_SEQSTAT0_PID_M) >> DBELL_GENERIC_RAM_SEQSTAT0_PID_S);
    syncWordCfg[1].seq = (uint8_t)((seqStat1 & DBELL_GENERIC_RAM_SEQSTAT1_PID_M) >> DBELL_GENERIC_RAM_SEQSTAT1_PID_S);

    /* Update the CRC value to the one from the last successfully received packet */
    syncWordCfg[0].crcVal = crcVal0;
    syncWordCfg[1].crcVal = crcVal1;
}

/*
 * ======== LRF_Interface_Generic_setModulationMode ========
 */
static void LRF_Interface_Generic_setModulationMode(uint32_t sendCw, uint32_t whitenMode, LRF_ModulationCtrl* modulationCtrl)
{
    if (sendCw != 0U)
    {
        modulationCtrl->restoreOpt = (LRF_INTERFACE_GENERIC_MODULATION_RESTORE_MODCTRL);
        LRF_accessLock();
        {
            HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_DGNCTL) = DBELL_COMMON_RAM_DGNCTL_TONEINSERT;
        }
        LRF_accessUnlock();
    }
    else
    {
        if (whitenMode == RCL_CMD_GENERIC_WH_MODE_NONE)
        {
            modulationCtrl->restoreOpt = (LRF_INTERFACE_GENERIC_MODULATION_RESTORE_WHITEN_INIT);
            LRF_accessLock();
            {
                modulationCtrl->storedWhitenInit = HWREGH_READ_LRF(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_WHITEINIT);
                HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_WHITEINIT) = 0U;
            }
            LRF_accessUnlock();
        }
        else
        {
            if (whitenMode >= RCL_CMD_GENERIC_WH_MODE_PRBS15)
            {
                /* NOT SUPPORTED */
            }
        }
    }
}

/*
 * ======== LRF_Interface_Generic_configDualSyncWords ========
 */
static void LRF_Interface_Generic_configDualSyncWords(uint32_t syncWordA, uint32_t syncWordB, bool disableSyncWordA, bool disableSyncWordB, LRF_SyncSearchCtrl * syncSearchCtrl)
{
    (void) syncSearchCtrl;

    uint32_t primarySyncWord;
    uint32_t secondarySyncWord;
    uint16_t dgnCtl;

    if (disableSyncWordA && disableSyncWordB)
    {
        primarySyncWord = 0U;
        secondarySyncWord = 0U;
        dgnCtl = DBELL_COMMON_RAM_DGNCTL_NOSYNC;
    }
    else if (disableSyncWordA)
    {
        /* promote B to primary */
        primarySyncWord = syncWordB;
        secondarySyncWord = 0U;
        dgnCtl = 0U;
    }
    else if (disableSyncWordB)
    {
        primarySyncWord = syncWordA;
        secondarySyncWord = 0U;
        dgnCtl = 0U;
    }
    else
    {
        primarySyncWord = syncWordA;
        secondarySyncWord = syncWordB;
        dgnCtl = DBELL_COMMON_RAM_DGNCTL_DUALSYNC_M;
    }

    LRF_accessLock();
    {
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_SW0L) = (uint16_t)(primarySyncWord & 0xFFFFU);
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_SW0H) = (uint16_t)(primarySyncWord >> LRF_INTERFACE_GENERIC_ADDR_HIGH_SHIFT);
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_SW1L) = (uint16_t)(secondarySyncWord & 0xFFFFU);
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_SW1H) = (uint16_t)(secondarySyncWord >> LRF_INTERFACE_GENERIC_ADDR_HIGH_SHIFT);
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_DGNCTL) = dgnCtl;
    }
    LRF_accessUnlock();
}

#endif /* ti_drivers_rcl_lrf_LRFLPF4_Interface_Generic__include */
