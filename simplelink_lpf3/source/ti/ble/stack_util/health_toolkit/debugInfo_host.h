/******************************************************************************

@file  debugInfo_host.h

@brief Host/GAP domain internal interface for the Health Toolkit Debug Info.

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

#ifndef DEBUGINFO_HOST_H
#define DEBUGINFO_HOST_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include "ti/ble/stack_util/health_toolkit/debugInfo.h"

// DbgInf_HostSetFlag() flag values
#define DBGINF_HOST_FLAG_SCAN_RPT_DROP  (uint8_t)0x01

typedef struct DbgInf_HostInfo_t_
{
  uint8_t   gapState;               //!< GAP state flags
  uint8_t   maxQueueDepth;          //!< Peak BLEAppUtil queue occupancy
  uint16_t  connectInitCount;       //!< GapInit_connect() SUCCESS calls since init/clear
  uint16_t  linkEstCount;           //!< LINK_ESTABLISHED_EVENT deliveries since init/clear
  uint16_t  queueDropCount;         //!< BLEAppUtil messages dropped since init/clear
  uint8_t   pairingFailCount;       //!< Pairing failures since init/clear
  uint8_t   lastPairingFailReason;  //!< SMP reason code of last pairing failure
  uint8_t   bondCount;              //!< Current bond count (not cleared by dbg clear)
  uint8_t   statusFlags;            //!< Generic status flags (DBGINF_HOST_FLAG_*)
} DbgInf_HostInfo_t;

#define DBGINF_HOST_HEADER_SIZE        sizeof(DbgInf_HostInfo_t)  //!< General-info section size in bytes

void     DbgInf_HostInit(void);
void     DbgInf_HostClear(void);
void* DbgInf_HostGetData(void);

uint8_t  DbgInf_HostUpdateGapState(uint8_t gapStateVal);
uint8_t  DbgInf_HostIncConnectInit(void);
uint8_t  DbgInf_HostIncLinkEst(void);
uint8_t  DbgInf_HostUpdateQueueDepth(uint8_t depth);
uint8_t  DbgInf_HostIncQueueDrop(void);
uint8_t  DbgInf_HostIncPairingFail(uint8_t reason);
uint8_t  DbgInf_HostIncBondCount(void);
uint8_t  DbgInf_HostDecBondCount(void);
uint8_t  DbgInf_HostSetFlag(uint8_t flag);

#ifdef __cplusplus
}
#endif

#endif /* DEBUGINFO_HOST_H */
