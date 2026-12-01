/******************************************************************************

 @file  ctrl_stub_pscan.h

 @brief This file contains prototype of default stub implementations for the
        feature wrapper functions.
        These weak placeholder implementations do nothing by default,
        allowing the feature to remain disabled without causing any issues in
        the build process.
        When the feature is enabled, these stubs are replaced by the actual
        implementations directed by ctrl_pscan.c.

 Group: WCS, BTS
 Target Device: cc23xx

 ******************************************************************************
 
 Copyright (c) 2025-2026, Texas Instruments Incorporated

 All rights reserved not granted herein.
 Limited License.

 Texas Instruments Incorporated grants a world-wide, royalty-free,
 non-exclusive license under copyrights and patents it now or hereafter
 owns or controls to make, have made, use, import, offer to sell and sell
 ("Utilize") this software subject to the terms herein. With respect to the
 foregoing patent license, such license is granted solely to the extent that
 any such patent is necessary to Utilize the software alone. The patent
 license shall not apply to any combinations which include this software,
 other than combinations with devices manufactured by or for TI ("TI
 Devices"). No hardware patent is licensed hereunder.

 Redistributions must preserve existing copyright notices and reproduce
 this license (including the above copyright notice and the disclaimer and
 (if applicable) source code license limitations below) in the documentation
 and/or other materials provided with the distribution.

 Redistribution and use in binary form, without modification, are permitted
 provided that the following conditions are met:

   * No reverse engineering, decompilation, or disassembly of this software
     is permitted with respect to any software provided in binary form.
   * Any redistribution and use are licensed by TI for use only with TI Devices.
   * Nothing shall obligate TI to provide you with source code for the software
     licensed and provided to you in object code.

 If software source code is provided to you, modification and redistribution
 of the source code are permitted provided that the following conditions are
 met:

   * Any redistribution and use of the source code, including any resulting
     derivative works, are licensed by TI for use only with TI Devices.
   * Any redistribution and use of any object code compiled from the source
     code and any resulting derivative works, are licensed by TI for use
     only with TI Devices.

 Neither the name of Texas Instruments Incorporated nor the names of its
 suppliers may be used to endorse or promote products derived from this
 software without specific prior written permission.

 DISCLAIMER.

 THIS SOFTWARE IS PROVIDED BY TI AND TI'S LICENSORS "AS IS" AND ANY EXPRESS
 OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 IN NO EVENT SHALL TI AND TI'S LICENSORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

 ******************************************************************************
 
 
 *****************************************************************************/

#ifndef CTRL_PSCAN_H_
#define CTRL_PSCAN_H_

#include "ti/ble/stack_util/comdef.h"
#include "ti/ble/stack_util/comdef.h"
#include "ti/ble/controller/hci/hci.h"
#include "ti/ble/controller/ll/ll_scheduler.h"
#include "ti/ble/controller/ll/ll_ae.h"
#include "ti/ble/controller/ll/ll_padv_scan.h"
#include "ti/ble/controller/ll/ll.h"

// Function prototypes for the actual implementations
extern void llSetTaskPeriodicScan(void);
extern taskInfo_t * llSelectTaskPeriodicScan(uint8_t secTaskID, uint32_t timeGap);
extern bool LL_PadvA_CheckSyncInfoCriteria(llAdvPDUInfo * pAdvPDUInfo);
extern void LL_PadvS_ProcessPeriodicSyncInfo(llAdvPDUInfo * pAdvInfo, aeExtAdvRptEvt_t * advEvent, uint32_t timeStamp);
extern void LL_PadvS_PostProcess(void);
extern void LL_PadvS_ProcessRxFIFO(void);
extern void * LL_PadvS_FindNextSet(uint16_t scanMaxNumMiss);
extern void LL_PadvS_Terminate(void);
extern llPeriodicScanSet_t* LL_PadvS_GetCurrent(uint8_t state);
extern llPeriodicScanSet_t* LL_PadvS_GetSetByHandle(uint16 handle);
extern void LL_PadvS_ClearSets(void);
extern void LL_PadvS_UpdateCmdParams(void);
extern hciStatus_t hciCmdParserPeriodicScan(uint8_t * pData, uint16_t cmdOpCode);
extern uint32_t LL_PadvS_ReturnCurrentSetStartTime(void);
extern uint8_t LL_PadvS_CheckPriority(uint16_t taskID, uint8_t connPriority);
extern bool LL_PadvS_IsEnable(void);
extern taskInfo_t * llSelectTaskPeriodicScanHandle(uint32_t* timeGap, uint16_t* secTaskID);
extern void llUpdatePeriodicScanTimeGap(uint16_t taskID, uint32_t* timeGap);
extern llStatus_t LE_PeriodicAdvCreateSync(uint8 options, uint8 advSID, uint8 advAddrType, uint8* advAddress, uint16 skip, uint16 syncTimeout, uint8 syncCteType);
extern llStatus_t LE_PeriodicAdvCreateSyncCancel(void);
extern llStatus_t LE_PeriodicAdvTerminateSync(uint16 syncHandle);
extern llStatus_t LE_AddDeviceToPeriodicAdvList(uint8 advAddrType, uint8* advAddress, uint8 advSID);
extern llStatus_t LE_RemoveDeviceFromPeriodicAdvList(uint8 advAddrType, uint8* advAddress, uint8 advSID);
extern llStatus_t LE_ClearPeriodicAdvList(void);
extern llStatus_t LE_ReadPeriodicAdvListSize(uint8* listSize);
extern llStatus_t LE_SetPeriodicAdvReceiveEnable(uint16 syncHandle, uint8 enable);
extern List_List* LL_PadvS_GetRxBuffers(void);
extern llPeriodicAdvSetType_e LL_PadvS_GetPerodicTypeBySyncHandle(uint16_t syncHandle);
extern llStatus_t LL_PadvS_GetPerodicSyncTransferInfo(uint16_t syncHandle, llPeriodicSyncTransferInfo_t* pPeriodicSyncTransferData);
extern llStatus_t LE_EXT_SetPeriodicScanSkip(uint16_t syncHandle, uint16_t newSkip);


// Wrapper functions for the feature implementations.
// OPT_WEAK is weak ONLY inside this feature's own stub translation unit
// (ctrl_stub_pscan.c), which defines CTRL_STUB_PSCAN_WEAK_IMPL
// before including this header. There the weak prototype matches the weak stub
// definition (keeps declaration/definition qualifiers consistent for
// MISRA/Klocwork DECL.FUNC.NAME.QUAL).
// Every other translation unit that merely references these wrappers -- the
// dispatch tables in hci_cmd_parser.c and the strong
// ctrl_opt_pscan.c -- sees a NON-weak prototype. This is
// required: those references must stay strong so the linker still extracts the
// weak stub definition from the library archive when the feature is disabled.
// A weak reference does NOT trigger archive member extraction, which would
// leave the referencing pointer (e.g. a hciCmdParsersArray[] slot) NULL and
// crash on first use.
#if defined(CTRL_STUB_PSCAN_WEAK_IMPL)
#define OPT_WEAK WEAK_FUNC
#else
#define OPT_WEAK
#endif

OPT_WEAK void OPT_llSetTaskPeriodicScan(void);
OPT_WEAK taskInfo_t * OPT_llSelectTaskPeriodicScan(uint8_t secTaskID, uint32_t timeGap);
OPT_WEAK bool OPT_LL_PadvA_CheckSyncInfoCriteria(llAdvPDUInfo * pAdvPDUInfo);
OPT_WEAK void OPT_LL_PadvS_ProcessPeriodicSyncInfo(llAdvPDUInfo * pAdvInfo, aeExtAdvRptEvt_t * advEvent, uint32_t timeStamp);
OPT_WEAK void OPT_LL_PadvS_PostProcess(void);
OPT_WEAK void OPT_LL_PadvS_ProcessRxFIFO(void);
OPT_WEAK void * OPT_LL_PadvS_FindNextSet(uint16_t scanMaxNumMiss);
OPT_WEAK void OPT_LL_PadvS_Terminate(void);
OPT_WEAK llPeriodicScanSet_t* OPT_LL_PadvS_GetCurrent(uint8_t state);
OPT_WEAK llPeriodicScanSet_t* OPT_LL_PadvS_GetSetByHandle(uint16 handle);
OPT_WEAK void OPT_LL_PadvS_ClearSets(void);
OPT_WEAK void OPT_LL_PadvS_UpdateCmdParams(void);
OPT_WEAK hciStatus_t OPT_hciCmdParserPeriodicScan(uint8_t * pData, uint16_t cmdOpCode);
OPT_WEAK uint32_t OPT_LL_PadvS_ReturnCurrentSetStartTime(void);
OPT_WEAK uint8_t OPT_LL_PadvS_CheckPriority(uint16_t taskID, uint8_t connPriority);
OPT_WEAK bool OPT_LL_PadvS_IsEnable(void);
OPT_WEAK taskInfo_t * OPT_llSelectTaskPeriodicScanHandle(uint32_t* timeGap, uint16_t* secTaskID);
OPT_WEAK void OPT_llUpdatePeriodicScanTimeGap(uint16_t taskID, uint32_t* timeGap);
OPT_WEAK llStatus_t OPT_LE_PeriodicAdvCreateSync(uint8 options, uint8 advSID, uint8 advAddrType, uint8* advAddress, uint16 skip, uint16 syncTimeout, uint8 syncCteType);
OPT_WEAK llStatus_t OPT_LE_PeriodicAdvCreateSyncCancel(void);
OPT_WEAK llStatus_t OPT_LE_PeriodicAdvTerminateSync(uint16 syncHandle);
OPT_WEAK llStatus_t OPT_LE_AddDeviceToPeriodicAdvList(uint8 advAddrType, uint8* advAddress, uint8 advSID);
OPT_WEAK llStatus_t OPT_LE_RemoveDeviceFromPeriodicAdvList(uint8 advAddrType, uint8* advAddress, uint8 advSID);
OPT_WEAK llStatus_t OPT_LE_ClearPeriodicAdvList(void);
OPT_WEAK llStatus_t OPT_LE_ReadPeriodicAdvListSize(uint8* listSize);
OPT_WEAK llStatus_t OPT_LE_SetPeriodicAdvReceiveEnable(uint16 syncHandle, uint8 enable);
OPT_WEAK List_List* OPT_LL_PadvS_GetRxBuffers(void);
OPT_WEAK llPeriodicAdvSetType_e OPT_LL_PadvS_GetPerodicTypeBySyncHandle(uint16_t syncHandle);
OPT_WEAK llStatus_t OPT_LL_PadvS_GetPerodicSyncTransferInfo(uint16_t syncHandle, llPeriodicSyncTransferInfo_t* pPeriodicSyncTransferData);
OPT_WEAK llStatus_t OPT_LE_EXT_SetPeriodicScanSkip(uint16_t syncHandle, uint16_t newSkip);

#undef OPT_WEAK

#endif /* CTRL_PSCAN_H_ */
