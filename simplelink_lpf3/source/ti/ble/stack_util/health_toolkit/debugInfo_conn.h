/******************************************************************************

@file  debugInfo_conn.h

@brief Connection domain internal interface for the Health Toolkit Debug Info.

Group: WCS, BTS
Target Device: cc23xx

******************************************************************************

 Copyright (c) 2026, Texas Instruments Incorporated
 All rights reserved.

 Redistribution and use in source and binary forms, with or without
 modification, are permitted provided that the following conditions
 are met:

 *  Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.

 *  Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

 *  Neither the name of Texas Instruments Incorporated nor the names of
    its contributors may be used to endorse or promote products derived
    from this software without specific prior written permission.

 THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

******************************************************************************


*****************************************************************************/

#ifndef DEBUGINFO_CONN_H
#define DEBUGINFO_CONN_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include "ti/ble/stack_util/health_toolkit/debugInfo.h"

/*********************************************************************
 * MACROS
 */
 
#define DBGINF_CONN_FLAG_ENC           (uint8_t)BVU8(1)   //!< Encryption enabled
#define DBGINF_CONN_FLAG_ACTIVE        (uint8_t)BVU8(4)   //!< Slot occupied / connection active 
#define DBGINF_CONN_FLAG_PHY_SHIFT     (uint8_t)2U
#define DBGINF_CONN_FLAG_PHY_MASK      (uint8_t)0xCU
#define DBGINF_CONN_PERI_ROLE          (uint8_t)1 //!< Peripheral (1), Central (0)

#define DBGINF_CONN_NUM_OF_TERM_STAT   (uint8_t)13 //!< Size of DbgInf_termReasonTable; keep in sync

typedef enum
{
  DBGINF_CONN_FLAG_PHY_1M       = 1U,
  DBGINF_CONN_FLAG_PHY_2M       = 2U,
  DBGINF_CONN_FLAG_PHY_CODED    = 3U,
} DbgInf_connPhy_t;

/* termReasonFlags packed byte in DbgInf_ConnHistRec_t:
 *   bits [7:4]  termReasonIdx (4b)
 *   bits [3:2]  PHY           (2b)
 *   bit  [1]    ENC
 *   bit  [0]    ROLE
 */
#define DBGINF_CONN_TERM_FLAGS_REASONIDX_SHIFT  (uint8_t)4U
#define DBGINF_CONN_TERM_FLAGS_REASONIDX_UNK    (uint8_t)0xFU
#define DBGINF_CONN_TERM_FLAGS_PHY_SHIFT        (uint8_t)2U

// Disconnect LL error codes (raw termReason values from the LL)

static const uint8_t DbgInf_termReasonTable[DBGINF_CONN_NUM_OF_TERM_STAT] =
{
  0x05U, //DBGINF_CONN_TERM_LL_AUTH_FAILURE
  0x08U, //DBGINF_CONN_TERM_LL_CONN_TIMEOUT
  0x13U, //DBGINF_CONN_TERM_LL_PEER_TERM
  0x14U, //DBGINF_CONN_TERM_LL_PEER_TERM_LOW_RESOURCES
  0x15U, //DBGINF_CONN_TERM_LL_PEER_TERM_POWER_OFF
  0x16U, //DBGINF_CONN_TERM_LL_HOST_TERM
  0x1AU, //DBGINF_CONN_TERM_LL_UNSUPPORTED_REMOTE_FEATURE
  0x22U, //DBGINF_CONN_TERM_LL_TIMEOUT
  0x28U, //DBGINF_CONN_TERM_LL_INSTANT_PASSED
  0x29U, //DBGINF_CONN_TERM_LL_KEY_PAIRING_NOT_SUPPORTED
  0x3BU, //DBGINF_CONN_TERM_LL_UNACCEPTABLE_CONN_PARAMETERS
  0x3DU, //DBGINF_CONN_TERM_LL_MIC_FAILURE
  0x3EU, //DBGINF_CONN_TERM_LL_CONN_FAILED_TO_BE_ESTABLISHED
};

/* connParamByte bit-field (in DbgInf_ConnActiveRec_t):
 *   bits [7:4] interval nibble  bits [3:2] RSSI bucket  bits [1:0] timeout bucket
 * Interval and timeout buckets come from DbgInf_encodeInterval()/DbgInf_encodeTimeout(). */
#define DBGINF_CONN_PARAM_INTERVAL_SHIFT    (uint8_t)4U
#define DBGINF_CONN_PARAM_RSSI_SHIFT        (uint8_t)2U
#define DBGINF_CONN_PARAM_RSSI_MASK         (uint8_t)0x0CU
#define DBGINF_CONN_PARAM_TIMEOUT_SHIFT     (uint8_t)0U

typedef enum
{
  DBGINF_CONN_PARAM_RSSI_GOOD          = 1U,
  DBGINF_CONN_PARAM_RSSI_MEDIUM        = 2U,
  DBGINF_CONN_PARAM_RSSI_POOR          = 3U,
} DbgInf_connRssiBucket_t;

#define DBGINF_CONN_PARAM_RSSI_THRESH_GOOD   ((int8_t)-65)
#define DBGINF_CONN_PARAM_RSSI_THRESH_MEDIUM ((int8_t)-80)

#define DBGINF_CONN_RSSI_UNDEF               (uint8_t)0x80U
#define DBGINF_CONN_RSSI_INVALID             (uint8_t)0x81U

/*********************************************************************
 * Structures
 */

typedef struct DbgInf_ConnActiveRec_t_
{
  uint8_t    peerAddr[2];      //!< 2 LSB bytes of peer device address
  uint8_t    flags;            //!< ROLE/ENC/PHY/ACTIVE
  uint8_t    connParamByte;    //!< Packed: interval[7:4] | RSSI[3:2] | timeout[1:0]
  uint16_t   recordEstId;      //!< DebugInfo record number at establish
} DbgInf_ConnActiveRec_t;

typedef struct DbgInf_ConnHistRec_t_
{
  uint8_t    peerAddr[2];      //!< 2 LSB bytes of peer device address
  uint8_t    termReasonFlags;  //!< ROLE/ENC/PHY/TERM REASON
  uint8_t    connParamByte;    //!< Snapshot of connParamByte at termination
  uint16_t   connEvent;        //!< BLE LL connection event counter at termination
  uint8_t    recordEstId;      //!< DebugInfo record number at establish (wraps at 0xFF)
  uint8_t    recordTermId;     //!< DebugInfo record number at terminate (wraps at 0xFF)
} DbgInf_ConnHistRec_t;

typedef struct DbgInf_ConnInfo_t_
{
  uint8_t    numActiveConns;                                 //!< Current active connections
  uint8_t    maxActiveConns;                                 //!< Peak active connections
  uint16_t   recordCounter;                                  //!< General record counter - lets a dump reader order records.
  uint8_t    termReasonStat[DBGINF_CONN_NUM_OF_TERM_STAT];   //!< Reason stats (saturates at 0xFF)
} DbgInf_ConnInfo_t;

#define DBGINF_CONN_HEADER_SIZE        sizeof(DbgInf_ConnInfo_t)

/**
 * @brief   Initialize Connection domain data
 */
void     DbgInf_ConnInit(void);

/**
 * @brief   Clear Connection domain data
 */
void     DbgInf_ConnClear(void);

/**
 * @brief   Writes Connection domain data
 *
 * @return  Pointer to data
 */
void* DbgInf_ConnGetData(void);

/**
 * @brief   Records a new connection establish event.
 *
 * @param connId   - LL connection handle
 * @param connRole - Central/Peripheral
 * @param interval - Connection interval, 1.25 ms units
 * @param timeout  - Supervision timeout
 * @param peerAddr - 2 LSB bytes of the peer address
 * 
 * @return  USUCCESS, or UFAILURE if the Connection domain is inactive
 */
uint8_t DbgInf_ConnAdd(uint16_t connId, uint8_t connRole, uint16_t interval, uint16_t timeout, uint8_t* peerAddr);
/**
 * @brief   Records a connection termination event and frees its pool slot.
 *
 * @param   connId     - LL connection handle; identifies the pool slot
 * @param   termReason - termination reason code
 * @param   connEvent  - current connection event number
 * @param   peerAddr   - 2 LSB bytes of the peer address (byte 0 in bits [7:0])
 * @return  USUCCESS, or UFAILURE if the Connection domain is inactive
 */
uint8_t  DbgInf_ConnAddHist(uint16_t connId, uint8_t termReason, uint16_t connEvent, uint8_t* peerAddr);

/**
 * @brief   Updates the cached connection-interval/timeout for a connection.
 *
 * @param   connId   - LL connection handle
 * @param   interval - Connection interval, 1.25 ms units
 * @param   timeout  - Supervision timeout, 10 ms units
 *
 * @return  USUCCESS, or UFAILURE if the domain is inactive or connId has no pool slot
 */
uint8_t  DbgInf_ConnUpdateParams(uint16_t connId, uint16_t interval, uint16_t timeout);

/**
 * @brief   Updates the cached RSSI bucket for a connection.
 *
 * @param   connId  - LL connection handle
 * @param   rawRssi - Raw RSSI reading, dBm
 *
 * @return  USUCCESS, or UFAILURE if the domain is inactive or connId has no pool slot
 */
uint8_t  DbgInf_ConnUpdateRssi(uint16_t connId, uint8_t rawRssi);

/**
 * @brief   Updates the cached PHY for a connection.
 *
 * @param   connId - LL connection handle
 * @param   llPhy  - LL PHY value to translate into DbgInf_connPhy_t
 *
 * @return  USUCCESS, or UFAILURE if the domain is inactive or connId has no pool slot
 */
uint8_t  DbgInf_ConnUpdatePhy(uint16_t connId, uint8_t llPhy);

/**
 * @brief   Updates the cached encryption flag for an established connection
 *
 * @param   connId     - LL connection handle
 * @param   encEnabled - Non-zero if the link is encrypted
 *
 * @return  USUCCESS, or UFAILURE if the domain is inactive or connId has no active pool slot
 */
uint8_t  DbgInf_ConnUpdateEnc(uint16_t connId, uint8_t encEnabled);

/**
 * @brief   Update the number of active connections
 *
 * @param   numActiveConn  - current number of active connections
 *
 * @return  USUCCESS, or UFAILURE if the Connection domain is inactive
 */
uint8_t  DbgInf_ConnUpdateNumConns(uint8_t numActiveConn);

#ifdef __cplusplus
}
#endif

#endif /* DEBUGINFO_CONN_H */
