/******************************************************************************

@file  debugInfo_log.h

@brief Log domain internal interface for the Health Toolkit Debug Info.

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

#ifndef DEBUGINFO_LOG_H
#define DEBUGINFO_LOG_H

#ifdef __cplusplus
extern "C"
{
#endif


/*********************************************************************
 * INCLUDES
 */
#include <stdint.h>
#include "ti/ble/stack_util/bcomdef.h"
#include "ti/ble/stack_util/health_toolkit/debugInfo.h"

/*********************************************************************
 * MACROS
 */

#define DBGINF_LOG_DELTA_MAX             (0xFFFEu)
#define DBGINF_LOG_DELTA_INVALID         (0xFFFFu)
#define DBGINF_LOG_DELTA_SAME_LOG_THRESH 20        //40 ms between log to log indicates it refers to the same situation.

// ID field geometry - every shift/mask below is derived from these.
#define DBGINF_LOG_TEXTENUM_BITS  9u
#define DBGINF_LOG_MODULE_BITS    4u
#define DBGINF_LOG_LAYER_BITS     3u
#define DBGINF_LOG_MODULE_SHIFT   (DBGINF_LOG_TEXTENUM_BITS)                        // 9
#define DBGINF_LOG_LAYER_SHIFT    (DBGINF_LOG_MODULE_SHIFT + DBGINF_LOG_MODULE_BITS) // 13
#define DBGINF_LOG_MODULE_MASK    ((1u << DBGINF_LOG_MODULE_BITS)   - 1u)  // 0xF
#define DBGINF_LOG_LAYER_MASK     ((1u << DBGINF_LOG_LAYER_BITS)    - 1u)  // 0x7

// Packed layer|module|textEnum identifier.
typedef uint16_t DbgInf_LogID_t;

// ID macros - NO shift on textEnum.
#define DBGINF_LOG_ID(layer, module, textEnum) \
    ((DbgInf_LogID_t)((((unsigned int)((layer))    << DBGINF_LOG_LAYER_SHIFT)  | \
                       ((unsigned int)((module))   << DBGINF_LOG_MODULE_SHIFT) | \
                        (unsigned int)((textEnum))) & 0xFFFFu))
#define DBGINF_LOG_ID_LAYER(id)    ((uint8_t)(((id) >> DBGINF_LOG_LAYER_SHIFT)  & DBGINF_LOG_LAYER_MASK))
#define DBGINF_LOG_ID_MODULE(id)   ((uint8_t)(((id) >> DBGINF_LOG_MODULE_SHIFT) & DBGINF_LOG_MODULE_MASK))

/// @endcond // NODOC

/*********************************************************************
 * TYPEDEFS
 */

// Layer enum (3 bits)
typedef enum
{
    DBGINF_LOG_LAYER_RCL     = 0,
    DBGINF_LOG_LAYER_LL      = 1,
    DBGINF_LOG_LAYER_HCI     = 2,
    DBGINF_LOG_LAYER_HOST    = 3,
    DBGINF_LOG_LAYER_PROFILE = 4,
    DBGINF_LOG_LAYER_APPUTIL = 5,
    // 6, 7 spare
    DBGINF_LOG_NUM_LAYERS    = 8,
} DbgInf_LogLayers_t;                          // 3 bits

// LL modules
typedef enum
{
    DBGINF_LOG_MODULE_LL_ERROR     = 0,   // reserved: per-layer error module
    DBGINF_LOG_MODULE_LL_GENERAL   = 1,
    DBGINF_LOG_MODULE_LL_CONN      = 2,
    DBGINF_LOG_MODULE_LL_ADV       = 3,
    DBGINF_LOG_MODULE_LL_SCAN      = 4,
    DBGINF_LOG_MODULE_LL_INIT      = 5,
    DBGINF_LOG_MODULE_LL_PADV      = 6,
    DBGINF_LOG_MODULE_LL_CS        = 7,
    DBGINF_LOG_MODULE_LL_SCHEDULER = 8,
    // 9-15 spare
} DbgInf_LogLLModules_t;                       // 4 bits

// RCL (source/ti/drivers/rcl/) modules
typedef enum
{
    DBGINF_LOG_MODULE_RCL_ERROR     = 0,  // reserved: per-layer error module
    DBGINF_LOG_MODULE_RCL_GENERAL   = 1,  // RCL.c - core dispatch/hwi
    DBGINF_LOG_MODULE_RCL_SCHEDULER = 2,  // RCL_Scheduler.c
    DBGINF_LOG_MODULE_RCL_HANDLER   = 3,  // handlers/ (ble5, ble_cs, ieee, generic, adc_noise)
    DBGINF_LOG_MODULE_RCL_HAL       = 4,  // hal/RCLLPF3_Hal.c
    DBGINF_LOG_MODULE_RCL_LRF       = 5,  // lrf/LRFLPF3.c
    // 6-15 spare
} DbgInf_LogRCLModules_t;                      // 4 bits

// HCI (source/ti/ble/controller/hci/) modules
typedef enum
{
    DBGINF_LOG_MODULE_HCI_ERROR = 0,      // reserved: per-layer error module
    DBGINF_LOG_MODULE_HCI_CMD   = 1,      // hci_cmd_parser.c, hci_cmd_parser_legacy.c
    DBGINF_LOG_MODULE_HCI_EVENT = 2,      // hci_event.c, hci_event_raw.c
    DBGINF_LOG_MODULE_HCI_DATA  = 3,      // hci_data.c
    DBGINF_LOG_MODULE_HCI_TL    = 4,      // hci_tl.c - transport layer
    // 5-15 spare
} DbgInf_LogHCIModules_t;                      // 4 bits

// HOST (source/ti/ble/host/) modules
typedef enum
{
    DBGINF_LOG_MODULE_HOST_ERROR              = 0,  // reserved: per-layer error module
    DBGINF_LOG_MODULE_HOST_GAP                = 1,
    DBGINF_LOG_MODULE_HOST_GATT               = 2,
    DBGINF_LOG_MODULE_HOST_ATT                = 3,
    DBGINF_LOG_MODULE_HOST_SM                 = 4,
    DBGINF_LOG_MODULE_HOST_L2CAP              = 5,
    DBGINF_LOG_MODULE_HOST_GAPBONDMGR         = 6,
    DBGINF_LOG_MODULE_HOST_CS                 = 7,
    DBGINF_LOG_MODULE_HOST_HANDOVER           = 8,
    DBGINF_LOG_MODULE_HOST_CONNECTION_MONITOR = 9,
    DBGINF_LOG_MODULE_HOST_COMMON             = 10,
    // 11-15 spare
} DbgInf_LogHOSTModules_t;                     // 4 bits

// PROFILE (source/ti/ble/profiles/) modules
typedef enum
{
    DBGINF_LOG_MODULE_PROFILE_ERROR              = 0,  // reserved: per-layer error module
    DBGINF_LOG_MODULE_PROFILE_GLUCOSE            = 1,
    DBGINF_LOG_MODULE_PROFILE_BATTERY            = 2,
    DBGINF_LOG_MODULE_PROFILE_OAD                = 3,
    DBGINF_LOG_MODULE_PROFILE_CAR_ACCESS         = 4,
    DBGINF_LOG_MODULE_PROFILE_SIMPLE_GATT        = 5,
    DBGINF_LOG_MODULE_PROFILE_RANGING            = 6,
    DBGINF_LOG_MODULE_PROFILE_ESL                = 7,
    DBGINF_LOG_MODULE_PROFILE_HEALTH_THERMOMETER = 8,
    DBGINF_LOG_MODULE_PROFILE_CGM                = 9,
    DBGINF_LOG_MODULE_PROFILE_DATA_STREAM        = 10,
    // 11-15 spare
} DbgInf_LogProfileModules_t;                  // 4 bits

// APPUTIL (source/ti/ble/app_util/) modules
typedef enum
{
    DBGINF_LOG_MODULE_APPUTIL_ERROR      = 0,   // reserved: per-layer error module
    DBGINF_LOG_MODULE_APPUTIL_FRAMEWORK  = 1,
    DBGINF_LOG_MODULE_APPUTIL_NPI        = 2,
    DBGINF_LOG_MODULE_APPUTIL_UNPI       = 3,
    DBGINF_LOG_MODULE_APPUTIL_MENU       = 4,
    DBGINF_LOG_MODULE_APPUTIL_SW_UPDATE  = 5,
    DBGINF_LOG_MODULE_APPUTIL_CONFIG     = 6,
    DBGINF_LOG_MODULE_APPUTIL_COMMON     = 7,
    DBGINF_LOG_MODULE_APPUTIL_CS_RANGING = 8,
    // 9-15 spare
} DbgInf_LogAppUtilModules_t;                  // 4 bits

// LL_ERROR events (module DBGINF_LOG_MODULE_LL_ERROR)
typedef enum
{
    // @fmt "llRssiInvalid: RSSI is invalid for connHandle %u" @var connHandle:16
    LL_ERROR_RSSI_INVALID = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_ERROR), (0)),
    // @fmt "llHandleOutOfMemory: Out of Memory Error." @var none
    LL_ERROR_OUT_OF_MEMORY  = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_ERROR), (1)),
    // @fmt "LL Tx buffer overflow: no more Tx data buffers available" @var none
    LL_ERROR_OUT_OF_TX_MEM       = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_ERROR), (2)),
} DbgInf_LL_ERROR_t;

// LL_GENERAL events (module DBGINF_LOG_MODULE_LL_GENERAL)
typedef enum
{
    // @fmt "LL_Init: Initializing Link Layer" @var none
    LL_GENERAL_INIT                = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_GENERAL), (0)),
    // @fmt "llHandleInitDone: Device Initialization is done." @var none
    LL_GENERAL_INIT_DONE           = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_GENERAL), (1)),
    // @fmt "LL_Reset: Resetting Link Layer" @var none
    LL_GENERAL_RESET               = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_GENERAL), (2)),
    // @fmt "LL_Reset: Done" @var none
    LL_GENERAL_RESET_DONE          = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_GENERAL), (3)),
    // @fmt "llHandleResetSystem: System Reset, Mode: %u" @var mode:32
    LL_GENERAL_RESET_SYSTEM_MODE   = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_GENERAL), (4)),
    // @fmt "HAL Assert Handler called." @var none
    LL_GENERAL_ASSERT              = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_GENERAL), (5)),
} DbgInf_LL_GENERAL_t;

// LL_CONN events (module DBGINF_LOG_MODULE_LL_CONN)
typedef enum
{
    // @fmt "llConnTerminate: Connection Terminated: connHandle %u, reason %u" @var connId:16 reason:16
    LL_CONN_TERMINATED   = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CONN), (0)), // 0x2400
    // @fmt "llPerSetConnAddr: peerAddr LSB 0x%02X" @var peerAddrLsb:32
    LL_CONN_PER_SET_ADDR = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CONN), (1)), // 0x2401
} DbgInf_LL_CONN_t;

// LL_ADV events (module DBGINF_LOG_MODULE_LL_ADV)
typedef enum
{
    // @fmt "LE_SetExtAdvParams: handle %u, advProps 0x%02X" @var handle:8 eventProps0:8 eventProps1:8 reserved:8
    LL_ADV_SET_EXT_PARAMS         = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_ADV), (0)),
    // @fmt "llSendAdvSetEndEvent: Advertising Ended after Disable. Handle %u" @var handle:32
    LL_ADV_SET_END_AFTER_DISABLE  = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_ADV), (1)),
    // @fmt "llCmdAdvStartedEventHandle: Advertising Started after Enable, advHandle %u" @var advHandle:32
    LL_ADV_STARTED_AFTER_ENABLE   = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_ADV), (2)),
    // @fmt "llAdv_TaskConnect: Received connection indication, advHandle %u" @var advHandle:32
    LL_ADV_TASK_CONNECT_HANDLE    = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_ADV), (3)),
} DbgInf_LL_ADV_t;

// LL_SCAN events (module DBGINF_LOG_MODULE_LL_SCAN)
typedef enum
{
    // @fmt "llCmdScanStartedEventHandle: Scanning Started" @var none
    LL_SCAN_STARTED = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_SCAN), (0)),
    // @fmt "llExtScan_PostProcess: Scanning stopped" @var none
    LL_SCAN_STOPPED = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_SCAN), (1)),
} DbgInf_LL_SCAN_t;

// LL_INIT events (module DBGINF_LOG_MODULE_LL_INIT)
typedef enum
{
    // @fmt "llExtInit_PostProcess: Initiating connection handle %u, nRxOk %u" @var connId:16 nRxOk:16
    LL_INIT_POST_PROCESS = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_INIT), (0)),
} DbgInf_LL_INIT_t;

// LL_CS events (module DBGINF_LOG_MODULE_LL_CS)
typedef enum
{
    // @fmt "Receive CS Control Packet Type: 0x%x Exit Status: 0x%x" @var ctrlType:16 status:16
    LL_CS_RX_CTRL_PKT    = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CS), (0)),
    // @fmt "Prepare Transmit CS Control Packet Type: 0x%x Exit Status: 0x%x" @var ctrlPkt:16 status:16
    LL_CS_TX_CTRL_PKT    = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CS), (1)),
    // @fmt "CS SUCCESS: Schedule CS NOW ConnEvtCount = %d" @var connEvtCount:32
    LL_CS_SCHEDULE_NOW   = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CS), (2)),
    // @fmt "llCsStartProcedure: CS procedure aborted, connId %u, status %u" @var connId:16 status:16
    LL_CS_PROC_ABORT     = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CS), (3)),
    // @fmt "llCsInitProcedure: Invalid Config Id, connId %u" @var connId:32
    LL_CS_INVALID_CONFIG_ID = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CS), (4)),
    // @fmt "llCsFillBuffer: Invalid Channel Index, connId %u, mode %u" @var connId:16 mode:16
    LL_CS_INVALID_CHAN_IDX = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CS), (5)),
    // @fmt "llCsSetupStep: Invalid Step Mode %u, connId %u" @var stepMode:16 connId:16
    LL_CS_INVALID_STEP_MODE = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CS), (6)),
    // @fmt "llCsHandleProcedureDesync: 2 consecutive missed procedures, terminate connId %u" @var connId:32
    LL_CS_PROC_DESYNC_TERMINATE = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CS), (7)),
    // @fmt "llCsTerminateCsProcedure: CS procedure terminated, connId %u, termStatus %u" @var connId:16 termStatus:16
    LL_CS_PROC_TERMINATED = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CS), (8)),
} DbgInf_LL_CS_t;

// LL_SCHEDULER events (module DBGINF_LOG_MODULE_LL_SCHEDULER)
typedef enum
{
    // @fmt "llSetupScheduler: Command Submit Failed, taskID %u, status %u" @var taskID:16 status:16
    LL_SCHEDULER_SUBMIT_FAILS = DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_SCHEDULER), (0)),
} DbgInf_LL_SCHEDULER_t;

// HOST_GAP events (module DBGINF_LOG_MODULE_HOST_GAP)
typedef enum
{
    // @fmt "GapAdv_create: command buffer alloc failed" @var none
    HOST_GAP_ADV_CREATE_ALLOC_FAIL  = DBGINF_LOG_ID((DBGINF_LOG_LAYER_HOST), (DBGINF_LOG_MODULE_HOST_GAP), (0)),
    // @fmt "GapAdv_enable: LE_SetExtAdvEnable failed" @var none
    HOST_GAP_ADV_ENABLE_LL_FAIL     = DBGINF_LOG_ID((DBGINF_LOG_LAYER_HOST), (DBGINF_LOG_MODULE_HOST_GAP), (1)),
    // @fmt "GapInit_connect: failed, reason %u" @var reason:32
    HOST_GAP_INIT_CONNECT_FAIL      = DBGINF_LOG_ID((DBGINF_LOG_LAYER_HOST), (DBGINF_LOG_MODULE_HOST_GAP), (2)),
    // @fmt "GapScan_enable: scan params command buffer alloc failed" @var none
    HOST_GAP_SCAN_PARAMS_ALLOC_FAIL = DBGINF_LOG_ID((DBGINF_LOG_LAYER_HOST), (DBGINF_LOG_MODULE_HOST_GAP), (3)),
    // @fmt "GapScan_enable: advertising report list alloc failed" @var none
    HOST_GAP_SCAN_RPTLIST_ALLOC_FAIL = DBGINF_LOG_ID((DBGINF_LOG_LAYER_HOST), (DBGINF_LOG_MODULE_HOST_GAP), (4)),
    // @fmt "GapScan_enable: enable command buffer alloc failed" @var none
    HOST_GAP_SCAN_ENABLE_ALLOC_FAIL = DBGINF_LOG_ID((DBGINF_LOG_LAYER_HOST), (DBGINF_LOG_MODULE_HOST_GAP), (5)),
    // @fmt "gapProcessConnectionCompleteEvt: conn-complete dropped, GAP state lost INIT bit, connHandle %u" @var connHandle:32
    HOST_GAP_CONN_COMPLETE_DROPPED = DBGINF_LOG_ID((DBGINF_LOG_LAYER_HOST), (DBGINF_LOG_MODULE_HOST_GAP), (6)),
    // @fmt "sendEstLinkEvent: LINK_ESTABLISHED event alloc failed, connHandle %u" @var connHandle:32
    HOST_GAP_LINKMGR_EVT_ALLOC_FAIL = DBGINF_LOG_ID((DBGINF_LOG_LAYER_HOST), (DBGINF_LOG_MODULE_HOST_GAP), (7)),
} DbgInf_HOST_GAP_t;

// HOST_GATT events (module DBGINF_LOG_MODULE_HOST_GATT)
typedef enum
{
    // @fmt "GATT_Notification: HandleValueNoti failed, connHandle %u status %u" @var connHandle:16 status:16
    HOST_GATT_NOTI_FAIL = DBGINF_LOG_ID((DBGINF_LOG_LAYER_HOST), (DBGINF_LOG_MODULE_HOST_GATT), (0)),
} DbgInf_HOST_GATT_t;

// APPUTIL_FRAMEWORK events (module DBGINF_LOG_MODULE_APPUTIL_FRAMEWORK)
typedef enum
{
    // @fmt "BLEAppUtil_processStackMsgCB: wrapper alloc failed, event %u handlerType %u" @var event:8 handlerType:8 reserved:16
    APPUTIL_FRAMEWORK_STACK_MSG_ALLOC_FAIL   = DBGINF_LOG_ID((DBGINF_LOG_LAYER_APPUTIL), (DBGINF_LOG_MODULE_APPUTIL_FRAMEWORK), (0)),
    // @fmt "BLEAppUtil_processStackMsgCB: enqueue failed, event %u handlerType %u" @var event:8 handlerType:8 reserved:16
    APPUTIL_FRAMEWORK_STACK_MSG_ENQUEUE_FAIL = DBGINF_LOG_ID((DBGINF_LOG_LAYER_APPUTIL), (DBGINF_LOG_MODULE_APPUTIL_FRAMEWORK), (1)),
    // @fmt "BLEAppUtil_enqueueMsg: message dropped under queue pressure, event %u" @var event:32
    APPUTIL_FRAMEWORK_QUEUE_MSG_DROPPED      = DBGINF_LOG_ID((DBGINF_LOG_LAYER_APPUTIL), (DBGINF_LOG_MODULE_APPUTIL_FRAMEWORK), (2)),
} DbgInf_APPUTIL_FRAMEWORK_t;

// Compile-time layout guards - fail `make`, not a test weeks later.
_Static_assert(DBGINF_LOG_LAYER_BITS + DBGINF_LOG_MODULE_BITS +
               DBGINF_LOG_TEXTENUM_BITS == 16u, "id fields must fill 16 bits");
_Static_assert(DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CONN), (0)) == 0x2400u,
               "LL_CONN_TERMINATED layout regressed");
_Static_assert(DBGINF_LOG_ID((DBGINF_LOG_LAYER_LL), (DBGINF_LOG_MODULE_LL_CONN), (1)) == 0x2401u,
               "textEnum must not be shifted");

// Record struct (8 bytes)
typedef struct
{
    DbgInf_LogID_t id;
    uint16_t delta;
    uint32_t var;
} DbgInf_LogRec_t;

// The Log domain has no general-info section; the payload is write-index followed by the ring buffer.
#define DBGINF_LOG_HEADER_SIZE  0U  //!< General-info section size in bytes (none)

/// @cond NODOC

// Per-layer default mask words (non-SysConfig fallback); bit m enables module m.
#ifndef DBGINF_LOG_LAYER_RCL_MASK
#define DBGINF_LOG_LAYER_RCL_MASK     0x0001u
#endif
#ifndef DBGINF_LOG_LAYER_LL_MASK
#define DBGINF_LOG_LAYER_LL_MASK      0x01FFu
#endif
#ifndef DBGINF_LOG_LAYER_HCI_MASK
#define DBGINF_LOG_LAYER_HCI_MASK     0x0001u
#endif
#ifndef DBGINF_LOG_LAYER_HOST_MASK
#define DBGINF_LOG_LAYER_HOST_MASK    0x0001u
#endif
#ifndef DBGINF_LOG_LAYER_PROFILE_MASK
#define DBGINF_LOG_LAYER_PROFILE_MASK 0x0001u
#endif
#ifndef DBGINF_LOG_LAYER_APPUTIL_MASK
#define DBGINF_LOG_LAYER_APPUTIL_MASK 0x0001u
#endif

#ifndef DBGINF_LOG_DEFAULT_MASK
// Array indexed by layer: index 0=RCL, 1=LL, 2=HCI, 3=HOST, 4=PROFILE, 5=APPUTIL; 6/7 spare.
//                                       RCL                         LL                          HCI                          HOST                          PROFILE                          APPUTIL                        sp  sp
#define DBGINF_LOG_DEFAULT_MASK { DBGINF_LOG_LAYER_RCL_MASK, DBGINF_LOG_LAYER_LL_MASK, DBGINF_LOG_LAYER_HCI_MASK, DBGINF_LOG_LAYER_HOST_MASK, DBGINF_LOG_LAYER_PROFILE_MASK, DBGINF_LOG_LAYER_APPUTIL_MASK, 0, 0 }
#endif

/// @endcond // NODOC

/*********************************************************************
 * FUNCTIONS
 */

// Log domain shape family - packs narrower fields into uint32_t var and forwards to the private writer.
uint8_t DbgInf_Log_32u( DbgInf_LogID_t id, uint32_t var );
uint8_t DbgInf_Log_16u_16u( DbgInf_LogID_t id, uint16_t var1, uint16_t var2 );
uint8_t DbgInf_Log_8u_8u_16u( DbgInf_LogID_t id, uint8_t var1, uint8_t var2, uint16_t var3 );
uint8_t DbgInf_Log_8u_8u_8u_8u( DbgInf_LogID_t id, uint8_t var1, uint8_t var2, uint8_t var3, uint8_t var4 );

// Domain framework callbacks registered in debugInfo.c domain tables.

/**
 * @brief   Initialize Log domain data
 */
void DbgInf_LogInit( void );

/**
 * @brief   Clear Log domain data
 */
void DbgInf_LogClear( void );

/**
 * @brief   Returns the Log domain general-info section
 *
 * @return  Non-NULL pointer to a dummy byte (section is 0 bytes long)
 */
void* DbgInf_LogGetData(void);

// The OPT_DbgInf_Log_<shape> family is generated by host_config_ble_health.json; call sites include host_stub_ble_health.h.

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* DEBUGINFO_LOG_H */
