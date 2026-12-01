/******************************************************************************

@file  debugInfo_syshealth.h

@brief System/OS resource health domain internal interface for the Health
       Toolkit Debug Info.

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

#ifndef DEBUGINFO_SYSHEALTH_H
#define DEBUGINFO_SYSHEALTH_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include "ti/ble/stack_util/health_toolkit/debugInfo.h"

#define DBGINF_SYS_SIZE_EXHAUSTED      ((uint8_t)0x00U)
#define DBGINF_SYS_SIZE_NA             ((uint8_t)0xFEU)
#define DBGINF_SYS_SIZE_HEALTHY        ((uint8_t)0xFFU)
#define DBGINF_SYS_SIZE_EXHAUSTED_THRESHOLD ((uint32_t)4U)

typedef struct DbgInf_SysHealthInfo_t_
{
  uint8_t  minFreeHeap;              //!< ICall heap min-free watermark, word-field
  uint8_t  currFreeHeap;             //!< ICall heap current free, word-field
  uint8_t  minFreeStackBleStack;     //!< BLE_Stack task min free stack, word-field
  uint8_t  minFreeStackBleWorker;    //!< Icall_Worker task min free stack, word-field
  uint8_t  minFreeStackBleAppUtil;   //!< BLEAppUtil task min free stack, word-field
  uint8_t  minFreeStackApp;          //!< Application task min free stack, word-field
} DbgInf_SysHealthInfo_t;

#define DBGINF_SYS_HEALTH_HEADER_SIZE  sizeof(DbgInf_SysHealthInfo_t)

void     DbgInf_SysHealthInit(void);
void     DbgInf_SysHealthClear(void);
void*    DbgInf_SysHealthGetData(void);

#ifdef __cplusplus
}
#endif

#endif /* DEBUGINFO_SYSHEALTH_H */
