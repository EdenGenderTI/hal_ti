/******************************************************************************

 @file  ctrl_stub_legacy_cmd.h

 @brief This file contains prototype of default stub implementations for the
        feature wrapper functions.
        These weak placeholder implementations do nothing by default,
        allowing the feature to remain disabled without causing any issues in
        the build process.
        When the feature is enabled, these stubs are replaced by the actual
        implementations directed by ctrl_legacy_cmd.c.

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

#ifndef CTRL_LEGACY_CMD_H_
#define CTRL_LEGACY_CMD_H_

#include "ti/ble/stack_util/comdef.h"
#include "ti/ble/controller/hci/hci.h"
#include "ti/ble/controller/hci/hci_cmd_parser_legacy.h"

// Function prototypes for the actual implementations
extern hciStatus_t hciCmdParserLegacy(uint8_t* pData, uint16_t cmdOpCode);
extern hciStatus_t HCI_LegacyCmd_PreCheck(uint16_t cmdOpCode);
extern void HCI_LegacyCmd_Reset(void);
extern uint8_t processLegacyAdvCmd(uint8_t* param, uint16_t cmdOpCode);


// Wrapper functions for the feature implementations.
// OPT_WEAK is weak ONLY inside this feature's own stub translation unit
// (ctrl_stub_legacy_cmd.c), which defines CTRL_STUB_LEGACY_CMD_WEAK_IMPL
// before including this header. There the weak prototype matches the weak stub
// definition (keeps declaration/definition qualifiers consistent for
// MISRA/Klocwork DECL.FUNC.NAME.QUAL).
// Every other translation unit that merely references these wrappers -- the
// dispatch tables in hci_cmd_parser.c and the strong
// ctrl_opt_legacy_cmd.c -- sees a NON-weak prototype. This is
// required: those references must stay strong so the linker still extracts the
// weak stub definition from the library archive when the feature is disabled.
// A weak reference does NOT trigger archive member extraction, which would
// leave the referencing pointer (e.g. a hciCmdParsersArray[] slot) NULL and
// crash on first use.
#if defined(CTRL_STUB_LEGACY_CMD_WEAK_IMPL)
#define OPT_WEAK WEAK_FUNC
#else
#define OPT_WEAK
#endif

OPT_WEAK hciStatus_t OPT_hciCmdParserLegacy(uint8_t* pData, uint16_t cmdOpCode);
OPT_WEAK hciStatus_t OPT_HCI_LegacyCmd_PreCheck(uint16_t cmdOpCode);
OPT_WEAK void OPT_HCI_LegacyCmd_Reset(void);
OPT_WEAK uint8_t OPT_processLegacyAdvCmd(uint8_t* param, uint16_t cmdOpCode);

#undef OPT_WEAK

#endif /* CTRL_LEGACY_CMD_H_ */
