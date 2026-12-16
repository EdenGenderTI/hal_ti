/******************************************************************************

@file  debugInfo_error.h

@brief Error domain internal interface for the Health Toolkit Debug Info.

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

#ifndef DEBUGINFO_ERROR_H
#define DEBUGINFO_ERROR_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include "ti/ble/stack_util/health_toolkit/debugInfo.h"

typedef struct DbgInf_ErrorInfo_t_
{
  uint8_t totalErrorCount;  //!< Total errors logged since init (wraps at 0xFF)
} DbgInf_ErrorInfo_t;

typedef uint16_t DbgInf_ErrorRec_t;

// Error numbers
static const DbgInf_ErrorRec_t DBGINF_ERROR_SCHED_SUBMIT_FAILS         = 1U; //!< Scheduler post command fails
static const DbgInf_ErrorRec_t DBGINF_ERROR_LL_OUT_OF_TX_MEM           = 2U; //!< Tx buffer overflow
static const DbgInf_ErrorRec_t DBGINF_ERROR_HOST_EVT_ALLOC_FAIL        = 3U; //!< Host event msg alloc fail (ICall heap exhausted) - app event dropped
static const DbgInf_ErrorRec_t DBGINF_ERROR_HOST_CONN_COMPLETE_DROPPED = 4U; //!< Central conn-complete dropped: GAP not in INIT state when LL conn completed - app gets no LINK_ESTABLISHED
static const DbgInf_ErrorRec_t DBGINF_ERROR_HOST_GAP_INIT_CONNECT_FAIL = 5U; //!< GapInit_connect() rejected before SUCCESS
static const DbgInf_ErrorRec_t DBGINF_ERROR_HOST_SCAN_ENABLE_FAIL      = 6U; //!< GapScan_enable() heap alloc failed
static const DbgInf_ErrorRec_t DBGINF_ERROR_ADV_CREATE_ALLOC_FAIL      = 7U; //!< GapAdv_create() heap alloc failed; advertising set could not be created
static const DbgInf_ErrorRec_t DBGINF_ERROR_ADV_ENABLE_LL_FAIL         = 8U; //!< GapAdv_enable() MAP_LE_SetExtAdvEnable failed; LL rejected the HCI command (should not happen)
static const DbgInf_ErrorRec_t DBGINF_ERROR_GATT_NOTI_FAIL             = 9U; //!< GATT_Notification() failed


#define DBGINF_ERROR_HEADER_SIZE     sizeof(DbgInf_ErrorInfo_t)

void     DbgInf_ErrorInit(void);
void     DbgInf_ErrorClear(void);
void* DbgInf_ErrorGetData(void);
uint8_t  DbgInf_ErrorAddRec(DbgInf_ErrorRec_t newError);

#ifdef __cplusplus
}
#endif

#endif /* DEBUGINFO_ERROR_H */
