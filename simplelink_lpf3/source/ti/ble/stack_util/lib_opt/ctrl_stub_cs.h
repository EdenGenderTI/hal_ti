/******************************************************************************

 @file  ctrl_stub_cs.h

 @brief This file contains prototype of default stub implementations for the
        feature wrapper functions.
        These weak placeholder implementations do nothing by default,
        allowing the feature to remain disabled without causing any issues in
        the build process.
        When the feature is enabled, these stubs are replaced by the actual
        implementations directed by ctrl_cs.c.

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

#ifndef CTRL_CS_H_
#define CTRL_CS_H_

#include "ti/ble/stack_util/comdef.h"
#include "ti/ble/controller/ll/ll_cs_mgr.h"
#include "ti/ble/controller/ll/ll_cs_procedure.h"
#include "ti/ble/controller/ll/ll_cs_ctrl_pkt_mgr.h"
#include "ti/ble/controller/ll/ll_cs_rcl.h"
#include "ti/ble/controller/ll/ll_cs_handover.h"
#include "ti/ble/controller/ll/ll_cs_db.h"

// Function prototypes for the actual implementations
extern csStatus_e LL_CS_ReadLocalSupportedCapabilites(llCsCapabilities_t* pLocalCapabilities);
extern csStatus_e LL_CS_ReadRemoteSupportedCapabilities(uint16_t connId);
extern csStatus_e LL_CS_WriteCachedRemoteSupportedCapabilities(uint16_t connId, llCsCapabilities_t* pPeerCapabilitiesRaw);
extern csStatus_e LL_CS_CreateConfig(uint16_t connId, const csConfigurationSet_t* pConfig, uint8_t createContext);
extern csStatus_e LL_CS_RemoveConfig(uint16_t connId, uint8_t configId);
extern csStatus_e LL_CS_SecurityEnable(uint16_t connId);
extern csStatus_e LL_CS_SetDefaultSettings(uint16_t connId, csDefaultSettings_t* defaultSettings);
extern csStatus_e LL_CS_ReadLocalFAETable(csFaeTbl_t* pFaeTable);
extern csStatus_e LL_CS_ReadRemoteFAETable(uint16_t connId);
extern csStatus_e LL_CS_WriteCachedRemoteFAETable(uint16_t connId, int8* pFaeTbl);
extern csStatus_e LL_CS_SetChannelClassification(uint8_t* pChannelClassification);
extern csStatus_e LL_CS_GetRole(uint16_t connId, uint8_t configId, uint8_t* role);
extern csStatus_e LL_CS_SetProcedureParameters(uint16_t connId, uint8_t configId, csProcedureParams_t* csProcParams);
extern csStatus_e LL_CS_ProcedureEnable(uint16_t connId, uint8_t configId, uint8_t enable);
extern csStatus_e llCsReceiveCsControlPacket(uint8_t ctrlType, llConnState_t* connPtr, uint8_t* pBuf);
extern uint8_t llCsTransmitCsCtrlProcedure(llConnState_t* connPtr, uint8_t ctrlPkt);
extern uint8_t llCsInitPrecal(void);
extern void llCsReset(void);
extern bool llCsDbIsCsCtrlProcedureInProgress(uint16_t connId);
extern uint8_t llCsInit(void);
extern void llCsClearConnProcedures(uint16_t connId);
extern void llCsFreeAll(void);
extern void llCsSetFeatureBit(void);
extern void llCsStartProcedure(llConnState_t* connPtr);
extern void llCsSubevent_PostProcess(void);
extern void llCsSteps_PostProcess(void);
extern void llCsCurrSubEventCont_PostProcess(void);
extern void llCsNextSubEvent_PostProcess(void);
extern void llCsResults_PostProcess(void);
extern void llCsProcedureError(void);
extern RCL_Command* llScheduler_FindPrimStartType(const taskInfo_t* pNextConnTask, uint8_t* startType);
extern uint32_t llScheduler_getSwitchTime(uint16_t taskID);
extern uint8_t hciCmdParserChannelSounding(uint8_t* pData, uint16_t cmdOpCode);
extern RCL_Handle llScheduler_getHandle(uint16_t taskID);
extern void llCsPrecal_postProcess(void);
extern csStatus_e LL_CS_Handover_CnParseCnData(uint16 connHandle, const uint8_t * pParams);
extern void LL_CS_Handover_SnPopulateSnData(uint16 connHandle, uint8_t * pParams);
extern bool LL_CS_isCsInProgress(uint16_t connId);
extern bool llCsIsChannelClassificationAllowed(uint32_t currentTime);
extern uint32_t LL_CS_Handover_SnGetSNDataSize(uint16 connHandle);
extern void llCsPrecal_clear(void);
extern uint8_t LL_CS_GetTswByACI(csACI_e ACI, uint8_t initTsw, uint8_t reflTsw, uint8_t reflTswIpt, bool ipt);
extern const csConfigurationSet_t* llCsDbGetConfiguration(uint16 connId, uint8 configId);
extern uint32_t llCsGetConnTimeLimit(llConnState_t* connPtr);


// Wrapper functions for the feature implementations.
// OPT_WEAK is weak ONLY inside this feature's own stub translation unit
// (ctrl_stub_cs.c), which defines CTRL_STUB_CS_WEAK_IMPL
// before including this header. There the weak prototype matches the weak stub
// definition (keeps declaration/definition qualifiers consistent for
// MISRA/Klocwork DECL.FUNC.NAME.QUAL).
// Every other translation unit that merely references these wrappers -- the
// dispatch tables in hci_cmd_parser.c and the strong
// ctrl_opt_cs.c -- sees a NON-weak prototype. This is
// required: those references must stay strong so the linker still extracts the
// weak stub definition from the library archive when the feature is disabled.
// A weak reference does NOT trigger archive member extraction, which would
// leave the referencing pointer (e.g. a hciCmdParsersArray[] slot) NULL and
// crash on first use.
#if defined(CTRL_STUB_CS_WEAK_IMPL)
#define OPT_WEAK WEAK_FUNC
#else
#define OPT_WEAK
#endif

OPT_WEAK csStatus_e OPT_LL_CS_ReadLocalSupportedCapabilites(llCsCapabilities_t* pLocalCapabilities);
OPT_WEAK csStatus_e OPT_LL_CS_ReadRemoteSupportedCapabilities(uint16_t connId);
OPT_WEAK csStatus_e OPT_LL_CS_WriteCachedRemoteSupportedCapabilities(uint16_t connId, llCsCapabilities_t* pPeerCapabilitiesRaw);
OPT_WEAK csStatus_e OPT_LL_CS_CreateConfig(uint16_t connId, const csConfigurationSet_t* pConfig, uint8_t createContext);
OPT_WEAK csStatus_e OPT_LL_CS_RemoveConfig(uint16_t connId, uint8_t configId);
OPT_WEAK csStatus_e OPT_LL_CS_SecurityEnable(uint16_t connId);
OPT_WEAK csStatus_e OPT_LL_CS_SetDefaultSettings(uint16_t connId, csDefaultSettings_t* defaultSettings);
OPT_WEAK csStatus_e OPT_LL_CS_ReadLocalFAETable(csFaeTbl_t* pFaeTable);
OPT_WEAK csStatus_e OPT_LL_CS_ReadRemoteFAETable(uint16_t connId);
OPT_WEAK csStatus_e OPT_LL_CS_WriteCachedRemoteFAETable(uint16_t connId, int8* pFaeTbl);
OPT_WEAK csStatus_e OPT_LL_CS_SetChannelClassification(uint8_t* pChannelClassification);
OPT_WEAK csStatus_e OPT_LL_CS_GetRole(uint16_t connId, uint8_t configId, uint8_t* role);
OPT_WEAK csStatus_e OPT_LL_CS_SetProcedureParameters(uint16_t connId, uint8_t configId, csProcedureParams_t* csProcParams);
OPT_WEAK csStatus_e OPT_LL_CS_ProcedureEnable(uint16_t connId, uint8_t configId, uint8_t enable);
OPT_WEAK csStatus_e OPT_llCsReceiveCsControlPacket(uint8_t ctrlType, llConnState_t* connPtr, uint8_t* pBuf);
OPT_WEAK uint8_t OPT_llCsTransmitCsCtrlProcedure(llConnState_t* connPtr, uint8_t ctrlPkt);
OPT_WEAK uint8_t OPT_llCsInitPrecal(void);
OPT_WEAK void OPT_llCsReset(void);
OPT_WEAK bool OPT_llCsDbIsCsCtrlProcedureInProgress(uint16_t connId);
OPT_WEAK uint8_t OPT_llCsInit(void);
OPT_WEAK void OPT_llCsClearConnProcedures(uint16_t connId);
OPT_WEAK void OPT_llCsFreeAll(void);
OPT_WEAK void OPT_llCsSetFeatureBit(void);
OPT_WEAK void OPT_llCsStartProcedure(llConnState_t* connPtr);
OPT_WEAK void OPT_llCsSubevent_PostProcess(void);
OPT_WEAK void OPT_llCsSteps_PostProcess(void);
OPT_WEAK void OPT_llCsCurrSubEventCont_PostProcess(void);
OPT_WEAK void OPT_llCsNextSubEvent_PostProcess(void);
OPT_WEAK void OPT_llCsResults_PostProcess(void);
OPT_WEAK void OPT_llCsProcedureError(void);
OPT_WEAK RCL_Command* OPT_llScheduler_FindPrimStartType(const taskInfo_t* pNextConnTask, uint8_t* startType);
OPT_WEAK uint32_t OPT_llScheduler_getSwitchTime(uint16_t taskID);
OPT_WEAK uint8_t OPT_hciCmdParserChannelSounding(uint8_t* pData, uint16_t cmdOpCode);
OPT_WEAK RCL_Handle OPT_llScheduler_getHandle(uint16_t taskID);
OPT_WEAK void OPT_llCsPrecal_postProcess(void);
OPT_WEAK csStatus_e OPT_LL_CS_Handover_CnParseCnData(uint16 connHandle, const uint8_t * pParams);
OPT_WEAK void OPT_LL_CS_Handover_SnPopulateSnData(uint16 connHandle, uint8_t * pParams);
OPT_WEAK bool OPT_LL_CS_isCsInProgress(uint16_t connId);
OPT_WEAK bool OPT_llCsIsChannelClassificationAllowed(uint32_t currentTime);
OPT_WEAK uint32_t OPT_LL_CS_Handover_SnGetSNDataSize(uint16 connHandle);
OPT_WEAK void OPT_llCsPrecal_clear(void);
OPT_WEAK uint8_t OPT_LL_CS_GetTswByACI(csACI_e ACI, uint8_t initTsw, uint8_t reflTsw, uint8_t reflTswIpt, bool ipt);
OPT_WEAK const csConfigurationSet_t* OPT_llCsDbGetConfiguration(uint16 connId, uint8 configId);
OPT_WEAK uint32_t OPT_llCsGetConnTimeLimit(llConnState_t* connPtr);

#undef OPT_WEAK

#endif /* CTRL_CS_H_ */
