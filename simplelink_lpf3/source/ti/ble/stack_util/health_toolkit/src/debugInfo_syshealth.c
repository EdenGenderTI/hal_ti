/******************************************************************************

@file  debugInfo_syshealth.c

@brief System/OS health domain implementation for the Health Toolkit Debug Info.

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
#include <ti/ble/stack_util/health_toolkit/debugInfo_syshealth.h>
#include "ti/ble/stack_util/osal/osal.h"
#include "ti/ble/stack_util/icall/app/icall.h"
#include "ti/ble/stack_util/lib_opt/map_direct.h"
#include "ti/ble/stack_util/bcomdef.h"
#include <ti/drivers/utils/Math.h>
#include <ti/drivers/dpl/TaskP.h>

#ifdef FREERTOS
#include <FreeRTOS.h>
#include <task.h>
#elif defined(CONFIG_ZEPHYR)
#include <zephyr/kernel.h>
#endif

/*********************************************************************
 * LOCAL FUNCTIONS
 */

static uint8_t DbgInf_bytesToWordField( uint32_t bytes );
static uint8_t DbgInf_getMinFreeStack( TaskP_Handle h );

/*********************************************************************
 * WEAK TASK-HANDLE PROVIDERS
 *
 * Override each in the file that owns the task handle; NULL signals "handle not available".
 */

WEAK_FUNC TaskP_Handle DbgInf_port_getBleStackHandle(void)    { return NULL; }
WEAK_FUNC TaskP_Handle DbgInf_port_getBleWorkerHandle(void)   { return NULL; }
WEAK_FUNC TaskP_Handle DbgInf_port_getBleAppUtilHandle(void)  { return NULL; }
WEAK_FUNC TaskP_Handle DbgInf_port_getAppHandle(void)         { return NULL; }



/*********************************************************************
 * PUBLIC FUNCTIONS
 */

void DbgInf_SysHealthInit( void )
{
  DbgInf_domainState |= DBGINF_DOMAIN_SYS_HEALTH_BM;
}

void DbgInf_SysHealthClear( void )
{
  /* All fields are live-queried at get time, nothing to clear */
}

void* DbgInf_SysHealthGetData(void)
{
  // Everything is live-queried; static so the pointer remains valid after return.
  static DbgInf_SysHealthInfo_t info;
  ICall_heapStats_t hs;
  ICall_getHeapStats(&hs);

  info.minFreeHeap           = DbgInf_bytesToWordField(hs.minFreeSize);
  info.currFreeHeap          = DbgInf_bytesToWordField(hs.totalFreeSize);
  info.minFreeStackBleStack  = DbgInf_getMinFreeStack(DbgInf_port_getBleStackHandle());
  info.minFreeStackBleWorker = DbgInf_getMinFreeStack(DbgInf_port_getBleWorkerHandle());
  info.minFreeStackBleAppUtil= DbgInf_getMinFreeStack(DbgInf_port_getBleAppUtilHandle());
  info.minFreeStackApp       = DbgInf_getMinFreeStack(DbgInf_port_getAppHandle());

  return &info;
}
/*********************************************************************
 * LOCAL FUNCTIONS
 */

/* Convert byte count to word-field encoding; real values pass through as 0x01..0xFD. */
static uint8_t DbgInf_bytesToWordField( uint32_t bytes )
{
  uint32_t words = bytes / sizeof(uint32_t);
  if ( words < DBGINF_SYS_SIZE_EXHAUSTED_THRESHOLD )      return DBGINF_SYS_SIZE_EXHAUSTED;
  if ( words >= DBGINF_SYS_SIZE_NA )                      return DBGINF_SYS_SIZE_HEALTHY;
  return (uint8_t)words;
}

/* Query minimum free stack words for a task/thread handle (OS-specific); returns DBGINF_SYS_SIZE_NA if NULL or fails. */

static uint8_t DbgInf_getMinFreeStack( TaskP_Handle h )
{
  uint32_t words;

  if ( h == NULL ) { return DBGINF_SYS_SIZE_NA; }

#ifdef FREERTOS

  // FreeRTOS stack high-water-mark query; already in stack words.
  TaskStatus_t info;
  vTaskGetInfo( (TaskHandle_t)h, &info, pdTRUE, eInvalid );
  words = (uint32_t)info.usStackHighWaterMark;

#elif defined(CONFIG_ZEPHYR)

  // Zephyr unused-stack-space query; returns bytes, not words.
  
  size_t unusedBytes;
  if ( k_thread_stack_space_get( (k_tid_t)h, &unusedBytes ) != 0 ) { return DBGINF_SYS_SIZE_NA; }
  words = (uint32_t)(unusedBytes / sizeof(uint32_t));
#endif

  // Pass through as 0x01..0xFD; cap below 0xFE to avoid NA/healthy sentinels.
  if ( words < DBGINF_SYS_SIZE_EXHAUSTED_THRESHOLD )      { return DBGINF_SYS_SIZE_EXHAUSTED; }
  if ( words >= DBGINF_SYS_SIZE_NA )                      { return DBGINF_SYS_SIZE_HEALTHY;   }

  return (uint8_t)words;
}

#endif /* BLE_HEALTH */
