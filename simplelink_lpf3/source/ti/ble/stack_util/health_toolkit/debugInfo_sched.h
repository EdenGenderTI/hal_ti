/******************************************************************************

@file  debugInfo_sched.h

@brief Scheduler domain internal interface for the Health Toolkit Debug Info.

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

#ifndef DEBUGINFO_SCHED_H
#define DEBUGINFO_SCHED_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include "ti/ble/stack_util/health_toolkit/debugInfo.h"

/*********************************************************************
 * MACROS
 */

/* Scheduler record slotAndTimes bit-field layout:
 *   bits [15:10]  reserved (6b): written as 0
 *   bits  [9:5]   taskDuration (5b): inter-task interval, 32-bucket log table
 *   bits  [4:0]   startTimeDelta (5b): scheduling lead time, same table
 *
 * The bucket-boundary table and DbgInf_encodeSchedTime are private to debugInfo_sched.c.
 */
#define DBGINF_SCHED_REC_DELTA_SHIFT       (uint8_t)0U
#define DBGINF_SCHED_REC_DURATION_SHIFT    (uint8_t)5U
#define DBGINF_SCHED_REC_DURATION_MASK     ((uint16_t)0x03E0U)

#define ENCODE_TIME_KTRESH_SIZE            30

/*********************************************************************
 * Structures
 */

typedef struct DbgInf_schedRec_t_
{
  uint8_t      taskID;           //!< Type of LL task
  uint8_t      llState;          //!< State of LL
  uint16_t     slotAndTimes;     //!< Packed: reserved[15:10] | taskDuration[9:5] | startTimeDelta[4:0]
} DbgInf_schedRec_t;

typedef struct DbgInf_SchedInfo_t_
{
  uint16_t     activeTasks;       //!< Bits that indicate which tasks are active
  uint16_t     totalSchedCount;   //!< Total records added since dbg init (wraps at 0xFFFF)
  uint32_t     lastCmdStartTime;  //!< RAT-tick start time of most recent command
} DbgInf_SchedInfo_t;

#define DBGINF_SCHED_HEADER_SIZE       sizeof(DbgInf_SchedInfo_t)  //!< Scheduler general-info section size in bytes

void     DbgInf_SchedInit(void);
void     DbgInf_SchedClear(void);
void* DbgInf_SchedGetData(void);

/**
 * @brief   Updates the system current active LL tasks
 *
 * @param   activeTasks  - bitmask of currently active LL tasks
 */
uint8_t DbgInf_SchedUpdateActiveTasks(uint16_t activeTasks);

/**
 * @brief   Record a new scheduler command entry, patching the previous ring entry's duration field.
 *
 * @param   activeTasks  - bitmask of currently active LL tasks
 * @param   taskID       - type of LL task
 * @param   llStateVal   - current LL state
 * @param   cmdStartTime - start time of new scheduled command (RAT ticks); must be >= current time
 *
 * @return  USUCCESS, or INVALIDPARAMETER if cmdStartTime < current time
 */
uint8_t  DbgInf_SchedAddRec(uint16_t activeTasks, uint8_t taskID, uint8_t llStateVal,
                            uint32_t cmdStartTime);

#ifdef __cplusplus
}
#endif

#endif /* DEBUGINFO_SCHED_H */
