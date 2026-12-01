/******************************************************************************

@file  debugInfo_sched.c

@brief Scheduler domain implementation for the Health Toolkit Debug Info.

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

#ifdef BLE_HEALTH
#include <ti/ble/stack_util/health_toolkit/debugInfo_sched.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_bufcfg.h>
#include "ti/ble/stack_util/osal/osal.h"
#include "ti/ble/stack_util/lib_opt/map_direct.h"
#include "ti/ble/stack_util/bcomdef.h"
#include "ti/ble/controller/ll/ll_rat.h"

/*********************************************************************
 * LOCAL VARIABLES
 */

DbgInf_SchedInfo_t DbgInf_schedInfo = {0};

/*********************************************************************
 * LOCAL FUNCTIONS
 */

static uint8_t DbgInf_encodeSchedTime( uint32_t ratTicks );

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

void DbgInf_SchedInit( void )
{
  (void)DbgInf_SchedClear();
  DbgInf_domainState |= DBGINF_DOMAIN_SCHEDULER_BM;
}

void DbgInf_SchedClear( void )
{
  uint32_t cs;
  HAL_ENTER_CRITICAL_SECTION(cs);
  (void)MAP_osal_memset( &DbgInf_schedInfo, 0, (int32_t)sizeof(DbgInf_schedInfo) );
  HAL_EXIT_CRITICAL_SECTION(cs);
}

void* DbgInf_SchedGetData(void)
{
  return &DbgInf_schedInfo;
}

uint8_t DbgInf_SchedUpdateActiveTasks(uint16_t activeTasks)
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_SCHEDULER_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    DbgInf_schedInfo.activeTasks = activeTasks;
    HAL_EXIT_CRITICAL_SECTION(cs);
  }
  return status;
}

uint8_t DbgInf_SchedAddRec( uint16_t activeTasks, uint8_t taskID, uint8_t llStateVal,
                            uint32_t cmdStartTime )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_SCHEDULER_BM);
  uint32_t cs;
  uint32_t timeStamp = MAP_llGetCurrentTime();

  if (( status == USUCCESS ) && ( MAP_llTimeCompare(timeStamp,cmdStartTime)))
  {
    status = INVALIDPARAMETER;
  }

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);

    if ( DbgInf_schedInfo.totalSchedCount != 0U )
    {
      DbgInf_schedRec_t* pSrc = (DbgInf_schedRec_t*)DbgInf_domainGetRec(DBGINF_DOMAIN_SCHEDULER, true /* isPrev */);
      if (pSrc == NULL)
      {
        status = UFAILURE;
        HAL_EXIT_CRITICAL_SECTION(cs);
        return status;
      }

      uint32_t durTicks = ( timeStamp >= DbgInf_schedInfo.lastCmdStartTime ) ?
                          ( timeStamp - DbgInf_schedInfo.lastCmdStartTime ) : 0U;
      uint8_t  durCode = DbgInf_encodeSchedTime( durTicks );

      pSrc->slotAndTimes &= (uint16_t)~DBGINF_SCHED_REC_DURATION_MASK;
      pSrc->slotAndTimes |= (uint16_t)( (uint16_t)durCode << DBGINF_SCHED_REC_DURATION_SHIFT );
    }

    DbgInf_schedRec_t rec = {0};

    uint8_t deltaCode = DbgInf_encodeSchedTime( cmdStartTime - timeStamp );

    rec.taskID       = taskID;
    rec.llState      = llStateVal;
    rec.slotAndTimes = (uint16_t)( (uint16_t)deltaCode << DBGINF_SCHED_REC_DELTA_SHIFT );

    status = DbgInf_domainAddRec(DBGINF_DOMAIN_SCHEDULER, &rec);

    DbgInf_schedInfo.activeTasks      = activeTasks;
    DbgInf_schedInfo.lastCmdStartTime = cmdStartTime;
    if ( DbgInf_schedInfo.totalSchedCount < (uint16_t)0xFFFFU )
    {
      DbgInf_schedInfo.totalSchedCount++;
    }

    HAL_EXIT_CRITICAL_SECTION(cs);
  }
  return (status);
}

/*********************************************************************
 * LOCAL FUNCTIONS
 */

static uint8_t DbgInf_encodeSchedTime( uint32_t ratTicks )
{
  static const uint32_t kThresh[ENCODE_TIME_KTRESH_SIZE] = {
    200U,      400U,      600U,      1000U,     1600U,
    2400U,     4000U,     6000U,     10000U,    20000U,
    30000U,    40000U,    60000U,    80000U,    120000U,
    200000U,   300000U,   400000U,   600000U,   800000U,
    1200000U,  2000000U,  3000000U,  4000000U,  6000000U,
    8000000U,  12000000U, 16000000U, 24000000U, 40000000U,
  };
  uint8_t lo = 0U;
  uint8_t hi = ENCODE_TIME_KTRESH_SIZE;

  if ( ratTicks == 0U ) { return 0x00U; }

  while ( lo < hi )
  {
    uint8_t mid = (uint8_t)(lo + (hi - lo) / 2U);

    if ( ratTicks < kThresh[mid] )
    {
      hi = mid;
    }
    else
    {
      lo = (uint8_t)(mid + 1U);
    }
  }

  return (uint8_t)(lo + 1U);
}

#endif /* BLE_HEALTH */
