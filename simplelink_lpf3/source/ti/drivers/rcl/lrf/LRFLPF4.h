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
#ifndef ti_drivers_rcl_lrf_LRFLPF4__include
#define ti_drivers_rcl_lrf_LRFLPF4__include

#include <stdint.h>
#include <stdbool.h>

#include <ti/devices/DeviceFamily.h>
#include DeviceFamily_constructPath(inc/hw_memmap.h)
#include DeviceFamily_constructPath(inc/hw_types.h)
#include DeviceFamily_constructPath(inc/hw_lrfddbell.h)

#include <ti/drivers/rcl/hal/RCL_Hal.h>
#include <ti/drivers/rcl/RCL_Types.h>

/* Macros */

/*! @brief Alias of LRFDDBELL_BASE, start address of MMR region for radio settings */
#define LRF_BASE_ADDR                  (LRFDDBELL_BASE)
/*! @brief Alias of LRFD_PBERAM_BASE, start address of RAM region for radio settings */
#define PBE_RAM_BASE_ADDR              (LRFD_PBERAM_BASE)
/*! @brief All the LRF RAMs have 3KB in LPF4 device familiy */
#define TOPSM_RAM_SZ                   (0xC00U)
/*! @brief Maximum number of radio configuration settings for 32-bit LRF registers */
#define MAX_REG_CONFIG_LEN             (TOPSM_RAM_SZ / sizeof(uint32_t))

/*! @brief LRF FW API opcode: hard stop of active operation */
#define LRF_FW_CMDAPI_OP_OPSTOP        (0xAU)
/*! @brief LRF FW API opcode: graceful stop of active operation */
#define LRF_FW_CMDAPI_OP_EOPSTOP       (0xBU)

#define LRF_EventNone                  ((LRF_Events){ .value = (0U << 0U)})   /*!< No events */
#define LRF_EventOpDone                ((LRF_Events){ .value = (1U << 0U)})   /*!< The PBE operation has finished */
#define LRF_EventPingRsp               ((LRF_Events){ .value = (1U << 1U)})   /*!< When receiving a CMD_PING, PBE responds with a PINGRSP. */
#define LRF_EventRxCtrl                ((LRF_Events){ .value = (1U << 2U)})   /*!< Frame filtering passed, or LL control packet received correctly */
#define LRF_EventRxCtrlAck             ((LRF_Events){ .value = (1U << 3U)})   /*!< LL control packet received with CRC OK, not to be ignored, then acknowledgement sent */
#define LRF_EventRxNok                 ((LRF_Events){ .value = (1U << 4U)})   /*!< Packet received with CRC error */
#define LRF_EventRxIgnored             ((LRF_Events){ .value = (1U << 5U)})   /*!< Packet received, but may be ignored by MCU */
#define LRF_EventRxEmpty               ((LRF_Events){ .value = (1U << 6U)})   /*!< Empty packet received, or Rx ACK treatment finished */
#define LRF_EventRxBufFull             ((LRF_Events){ .value = (1U << 7U)})   /*!< Packet received which did not fit in the RX FIFO and was not to be discarded.  */
#define LRF_EventRxOk                  ((LRF_Events){ .value = (1U << 8U)})   /*!< Packet received with CRC OK and not to be ignored by the MCU */
#define LRF_EventTxCtrl                ((LRF_Events){ .value = (1U << 9U)})   /*!< Transmitted LL control packet */
#define LRF_EventTxCtrlAckAck          ((LRF_Events){ .value = (1U << 10U)})  /*!< Acknowledgement received on a transmitted LL control packet, and acknowledgement transmitted for that packet */
#define LRF_EventTxRetrans             ((LRF_Events){ .value = (1U << 11U)})  /*!< Packet retransmitted with same SN */
#define LRF_EventTxAck                 ((LRF_Events){ .value = (1U << 12U)})  /*!< Acknowledgement transmitted, or acknowledgement received on a transmitted packet. */
#define LRF_EventTxDone                ((LRF_Events){ .value = (1U << 13U)})  /*!< Packet transmitted */
#define LRF_EventTxCtrlAck             ((LRF_Events){ .value = (1U << 14U)})  /*!< Acknowledgement received on a transmitted LL control packet */
#define LRF_EventOpError               ((LRF_Events){ .value = (1U << 15U)})  /*!< Something went awfully wrong, the reason is indicated in RAM-based register BLE_ENDCAUSE. */

#define LRF_EventRxfifo                ((LRF_Events){ .value = (1U << 16U)})  /*!< Event from fifo, triggered when crossing threshold. Normal use for rxfifo is to generate IRQ when crossing threshold upwards (filling fifo). But downwards is also possible to configure, could be use case for using both fifos for TX or both for RX */
#define LRF_EventTxfifo                ((LRF_Events){ .value = (1U << 17U)})  /*!< Event from fifo, triggered when crossing threshold. Normal use for txfifo is to generate IRQ when crossing threshold downwards (emptying fifo). But upwards is also possible to configure, could be use case for using both fifos for TX or both for RX */
#define LRF_EventLossOfLock            ((LRF_Events){ .value = (1U << 18U)})  /*!< LOSS_OF_LOCK event */
#define LRF_EventLock                  ((LRF_Events){ .value = (1U << 19U)})  /*!< LOCK event */
#define LRF_EventRfesoft0              ((LRF_Events){ .value = (1U << 20U)})  /*!< RFESOFT0 event */
#define LRF_EventRfesoft1              ((LRF_Events){ .value = (1U << 21U)})  /*!< RFESOFT1 event */
#define LRF_EventRfedone               ((LRF_Events){ .value = (1U << 22U)})  /*!< RFEDONE event */
#define LRF_EventMdmsoft0              ((LRF_Events){ .value = (1U << 23U)})  /*!< MDMSOFT event */
#define LRF_EventMdmsoft1              ((LRF_Events){ .value = (1U << 24U)})  /*!< MDMSOFT1 event */
#define LRF_EventMdmsoft2              ((LRF_Events){ .value = (1U << 25U)})  /*!< MDMSOFT event */
#define LRF_EventMdmout                ((LRF_Events){ .value = (1U << 26U)})  /*!< MDMOUT event */
#define LRF_EventMdmin                 ((LRF_Events){ .value = (1U << 27U)})  /*!< MDMIN event */
#define LRF_EventMdmdone               ((LRF_Events){ .value = (1U << 28U)})  /*!< MDMDONE event */
#define LRF_EventSystim0               ((LRF_Events){ .value = (1U << 29U)})  /*!< SYSTIM0 event */
#define LRF_EventSystim1               ((LRF_Events){ .value = (1U << 30U)})  /*!< SYSTIM1 event */
#define LRF_EventSystim2               ((LRF_Events){ .value = (1U << 31U)})  /*!< SYSTIM2 event */

/* Type Definitions */

/*!
 * @brief LRF firmware defined event bitfield representation.
 */
union LRF_Events_u {
    struct {
        uint32_t opDone              : 1; /*!< The PBE operation has finished */
        uint32_t pingRsp             : 1; /*!< When receiving a CMD_PING, PBE responds with a PINGRSP. */
        uint32_t rxCtrl              : 1; /*!< LL control packet received correctly */
        uint32_t rxCtrlAck           : 1; /*!< LL control packet received with CRC OK, not to be ignored, then acknowledgement sent */
        uint32_t rxNok               : 1; /*!< Packet received with CRC error */
        uint32_t rxIgnored           : 1; /*!< Packet received, but may be ignored by MCU */
        uint32_t rxEmpty             : 1; /*!< Empty packet received */
        uint32_t rxBufFull           : 1; /*!< Packet received which did not fit in the RX FIFO and was not to be discarded.  */
        uint32_t rxOk                : 1; /*!< Packet received with CRC OK and not to be ignored by the MCU */
        uint32_t txCtrl              : 1; /*!< Transmitted LL control packet */
        uint32_t txCtrlAckAck        : 1; /*!< Acknowledgement received on a transmitted LL control packet, and acknowledgement transmitted for that packet */
        uint32_t txRetrans           : 1; /*!< Packet retransmitted with same SN */
        uint32_t txAck               : 1; /*!< Acknowledgement received on a transmitted packet. */
        uint32_t txDone              : 1; /*!< Packet transmitted */
        uint32_t txCtrlAck           : 1; /*!< Acknowledgement received on a transmitted LL control packet */
        uint32_t opError             : 1; /*!< Something went awfully wrong, the reason is indicated in RAM-based register BLE_ENDCAUSE. */
        uint32_t rxfifo              : 1; /*!< Event from fifo, triggered when crossing threshold. Normal use for rxfifo is to generate IRQ when crossing threshold upwards (filling fifo). But downwards is also possible to configure, could be use case for using both fifos for TX or both for RX */
        uint32_t txfifo              : 1; /*!< Event from fifo, triggered when crossing threshold. Normal use for txfifo is to generate IRQ when crossing threshold downwards (emptying fifo). But upwards is also possible to configure, could be use case for using both fifos for TX or both for RX */
        uint32_t lossOfLock          : 1; /*!< LOSS_OF_LOCK event */
        uint32_t lock                : 1; /*!< LOCK event */
        uint32_t rfesoft0            : 1; /*!< RFESOFT0 event */
        uint32_t rfesoft1            : 1; /*!< RFESOFT1 event */
        uint32_t rfedone             : 1; /*!< RFEDONE event */
        uint32_t mdmsoft0            : 1; /*!< MDMSOFT event */
        uint32_t mdmsoft1            : 1; /*!< MDMSOFT1 event */
        uint32_t mdmsoft2            : 1; /*!< MDMSOFT event */
        uint32_t mdmout              : 1; /*!< MDMOUT event */
        uint32_t mdmin               : 1; /*!< MDMIN event */
        uint32_t mdmdone             : 1; /*!< MDMDONE event */
        uint32_t systim0             : 1; /*!< SYSTIM0 event */
        uint32_t systim1             : 1; /*!< SYSTIM1 event */
        uint32_t systim2             : 1; /*!< SYSTIM2 event */
    };
    uint32_t value;
};

/*!
 * @brief Packed radio register configurations.
 */
typedef struct LRF_RegConfig_s {
    uint32_t configLen;       /*!< Number of 32-bit register words in regConfig. */
    uint32_t regConfig[];     /*!< Variable-length register configuration payload. */
} LRF_RegConfig;

/*!
 * @brief Index/key used to select an entry in the TX power table.
 */
typedef union
{
    struct {
        uint8_t fraction : 1; /*!< If set to 1, raises the requested power level by 0.5 dB */
        int8_t dBm : 7; /*!< Unit of level used to indicate that a power level is expressed in decibels (dB) with reference to one milliwatt (mW). */
    };
    int8_t rawValue; /*!< rawValue is twice the dBm number, allowing 0.5 dB steps */
} LRF_TxPowerTable_Index;

/*!
 * @brief Temperature compensation coefficient associated with a TX power entry.
 */
typedef uint8_t LRF_TxPowerTable_TempCoeff;

/*!
 * @brief Packed hardware register value associated with a TX power entry.
 */
typedef union
{
    struct {
        uint16_t reserved;    /*!< Reserved for future TX power encoding fields. */
    };
    uint16_t rawValue;        /*!< Raw register value written by TX power programming. */
} LRF_TxPowerTable_Value;

/*! @brief Value indicating that no valid TX power table value was found. */
#define LRF_TxPowerTable_INVALID_VALUE ((LRF_TxPowerTable_Value){.rawValue = 0xFFFF})

/*!
 * @brief One TX power table entry mapping level to HW setting.
 */
typedef struct {
    LRF_TxPowerTable_Index power;            /*!< Power level */
    LRF_TxPowerTable_TempCoeff tempCoeff;    /*!< Temperature coefficient */
    LRF_TxPowerTable_Value value;            /*!< Settings to be compensated and written into register */
} LRF_TxPowerTable_Entry;

/*! @brief Invalid TX power table entry marker. */
#define LRF_TxPowerEntry_INVALID_VALUE \
    ((LRF_TxPowerTable_Entry) { \
        .power = LRF_TxPower_None, \
        .tempCoeff = 0, \
        .value = LRF_TxPowerTable_INVALID_VALUE, \
    })

/*!
 * @brief TX power table containing characterized level-to-setting mappings.
 */
typedef struct {
    uint32_t numEntries;              /*!< Number of entries in powerTable. */
    LRF_TxPowerTable_Entry powerTable[];  /*!< Sorted TX power entries (low to high). */
} LRF_TxPowerTable;

/*!
 * @brief Result codes for TX power programming APIs.
 */
typedef enum LRF_TxPowerResult_e {
    TxPowerResult_Ok,                  /*!< TX power value was OK */
    TxPowerResult_Error,               /*!< TX power value had an error */
} LRF_TxPowerResult;

/*!
 * @brief Aggregated LRF firmware images used during radio setup.
 */
typedef struct LRF_Config_s {
    const LRF_TOPsmImage    *ceeImage;       /*!< Image for the CEE */
    const LRF_TOPsmImage    *pbeImage;       /*!< Image for the PBE */
    const LRF_TOPsmImage    *mceImage;       /*!< Image for the MCE */
    const LRF_TOPsmImage    *rfeImage;       /*!< Image for the RFE */
    const LRF_RegConfigList *regConfigList;  /*!< List of pointers to register definitions */
} LRF_Config;

/*!
 * @brief TX pulse-shaping definition used by software configuration.
 */
typedef struct LRF_TxShape_s {
    struct {
        uint32_t      scale    :17;
        uint32_t      numCoeff :15;
    };
    uint8_t       coeff[];        /*!< Variable-length coefficient array. */
} LRF_TxShape;

/*!
 * @brief Software-defined PHY parameters used by LRF initialization.
 */
typedef struct LRF_SwConfig_s {
    int32_t           rxIntFrequency;         /*!< Receiver intermediate frequency [Hz] */
    int32_t           rxFrequencyOffset;      /*!< Receiver frequency offset [Hz] */
    int32_t           txFrequencyOffset;      /*!< Transmitter frequency offset [Hz] */
    uint32_t          modFrequencyDeviation;  /*!< Transmitter frequency deviation [Hz] */
    const LRF_TxShape *txShape;               /*!< Transmitter shape definition */
    uint8_t           bwIndex;                /*!< Index to use for bandwitdh dependent settings (0: normal 1: high) */
    uint8_t           bwIndexDither;          /*!< Index to use for bandwitdh dependent ADC dithering settings (0: low 1: normal/high) */
} LRF_SwConfig;

/*!
 * @brief Placeholder trim-definition container for LPF4.
 */
typedef struct {
    uint32_t                reserved;         /*!< Reserved for future use */
} LRF_TrimDef;

/*!
 * @brief Software defined parameter bundle provided to LRF.
 */
typedef struct LRF_SwParam_s {
    const LRF_SwConfig      *swConfig;          /*!< Software defined parameters. */
    const LRF_TxPowerTable  *txPowerTable;      /*!< TX power table */
    const LRF_TrimDef       *trimDef;           /*!< Trim definitions. NULL: Do not apply trim. */
} LRF_SwParam;

/* Inline Function Definitions */

/*!
 * @brief Request hard stop for the active LRF operation.
 */
static inline void LRF_sendHardStop(void)
{
    /* The API operation of stop is the same across different protocols */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_CMDAPI) = LRF_FW_CMDAPI_OP_OPSTOP;
}

/*!
 * @brief Request graceful stop for the active LRF operation.
 */
static inline void LRF_sendGracefulStop(void)
{
    /* The API operation of EOPSTOP is the same across different protocols */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_CMDAPI) = LRF_FW_CMDAPI_OP_EOPSTOP;
}

/*!
 * @brief Hard-stop hook for API compatibility (no-op on LPF4).
 */
static inline void LRF_hardStop(void)
{
    /* LRF does not need to do anything special after hard stop is sent */
}

/*!
 * @brief Enable selected RCL-controlled LRF clocks.
 *
 * @param[in] mask  Bit mask of clocks to enable.
 */
static inline void LRF_setRclClockEnable(uint16_t mask)
{
    RCL_Hal_setRclClockEnable(mask);
}

/*!
 * @brief Disable selected RCL-controlled LRF clocks.
 *
 * @param[in] mask  Bit mask of clocks to disable.
 */
static inline void LRF_clearRclClockEnable(uint16_t mask)
{
    RCL_Hal_clearRclClockEnable(mask);
}

/*  Public APIs */

/*!
 * @brief Programs current TX power setting in radio with temperature compensation
 */
void LRF_programTemperatureCompensatedTxPower(void);

/**
 * @brief Finds settings corresponding to the highest tx power lower than
 * the specified value in the tx power table and programs it in the radio
 *
 *  @param  powerLevel maximum allowed power level in dBm, or special value
 *      (%LRF_TxPower_Use_Min, %LRF_TxPower_Use_Max, %LRF_TxPower_Use_Raw, or %LRF_TxPower_None)
 *  @param  rfFreq Radio frequency in Hz for which the maximum Tx power is calculated
 *
 *  @return TxPowerResult_Ok on success; TxPowerResult_Error if no valid settings were found
 *
 */
LRF_TxPowerResult LRF_programTxPower(LRF_TxPowerTable_Index powerLevel, uint32_t rfFreq);

/*!
 * @brief Reads maximum RSSI from register
 */
int8_t LRF_readMaxRssi(void);

/*!
 * @brief Initialize maximum RSSI register
 */
void LRF_initializeMaxRssi(int8_t initRssi);

/*!
 * @brief Enable monitoring of coexistence grant signal in RFE
 *
 *  Turns on the coex grant signal for the configured IO pin (if any). The function must be called
 *  before starting a PBE operation. The handler is responsible for disabling in order to avoid
 *  coex operation in commands not supporting it.
 *
 * @note This function is intended as internal to RCL and its handlers
 *
 */
void LRF_enableCoexGrant(void);

/*!
 * @brief Disable monitoring of coexistence grant signal in RFE
 *
 *  Turns off the coex grant signal to the RFE. Should be called by the handler at the end of a
 *  command where LRF_enableCoexGrant was called. The function must be called after the PBE
 *  operation ended, but can safely be called even without a previous LRF_enableCoexGrant.
 *
 * @note This function is intended as internal to RCL and its handlers
 *
 */
void LRF_disableCoexGrant(void);

/*!
 * @brief Deassert coexistence REQUEST
 *
 *  Set coex REQUEST and PRIORITY lines low to indicate no request. Should only be done when PBE
 *  is finished.
 *
 * @note This function is intended as internal to RCL and its handlers
 *
 */
void LRF_deassertCoexRequest(void);

/*!
 * @brief Enable temperature monitoring to allow handlers to update temperature compensation
 *
 * @note This function is intended as internal to RCL and its handlers
 *
 */
void LRF_enableTemperatureMonitoring(void);

/*!
 * @brief Disable temperature monitoring
 *
 * @note This function is intended as internal to RCL and its handlers
 */
void LRF_disableTemperatureMonitoring(void);

/*!
 * @brief Update temperature compensation in radio
 *
 * Update temperature compensation by allowing TCXO updates, set new RF frequency correction,
 * update temperature compensated trim values, and update temperature compensation for TX power.
 *
 * @note This function is intended as internal to RCL and its handlers
 * @param rfFrequency RF frequency at which the command is operating
 * @param tx True if radio will be starting in TX; false if it will be starting in RX
 */
void LRF_updateTemperatureCompensation(uint32_t rfFrequency, bool tx);

/*!
 * @brief Get temperature used in last setting of trims
 */
int16_t LRF_getLastTrimTemperature(void);

#endif /* ti_drivers_rcl_lrf_LRFLPF4__include */