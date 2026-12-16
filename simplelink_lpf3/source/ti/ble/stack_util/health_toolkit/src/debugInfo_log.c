/******************************************************************************

@file  debugInfo_log.c

@brief This file contains the DebugInfo Log domain buffer state and low-level
       writer.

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


/*********************************************************************
 * INCLUDES
 */
#ifdef BLE_HEALTH
#include <ti/ble/stack_util/health_toolkit/debugInfo_log.h>
#include "ti/ble/stack_util/osal/osal.h"
#include "ti/ble/stack_util/lib_opt/map_direct.h"
#include "ti/ble/controller/ll/ll_rat.h"   // llGetCurrentTime() prototype
#include "ti/ble/controller/ll/ll_ble.h"
#include "ti/ble/stack_util/bcomdef.h"

/*********************************************************************
 * LOCAL VARIABLES
 */

static const uint16_t  dbgInfLogMask[DBGINF_LOG_NUM_LAYERS] = DBGINF_LOG_DEFAULT_MASK;
static uint32_t  lastEventTimeRat;

// Log domain has no general-info section; this dummy byte gives DbgInf_LogGetData() a valid non-NULL pointer.
static uint8_t dbgInfLogNoInfo = 0U;
DbgInf_LogID_t prevLog = 0;

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

// Delta encoder: takes elapsed ticks, returns stored field (2 ms/unit, 16 bits); max ~131 seconds.

static uint16_t DbgInf_LogEncodeDelta(uint32_t elapsedTicks)
{
  uint32_t units = elapsedTicks / (RAT_TICKS_IN_1MS * 2u);   // 2 ms/unit

  return (units > DBGINF_LOG_DELTA_MAX) ? DBGINF_LOG_DELTA_INVALID
                                         : (uint16_t)units;
}

/*********************************************************************
 * @fn      DbgInf_LogAddRec
 *
 * @brief   Add a new record to the Log domain ring buffer (private to DbgInf_Log_<shape> family).
 *
 * @param   id  - DBGINF_LOG_ID(layer, module, textEnum)
 * @param   var - event payload, packed per the event's @var convention
 *
 * @return  @ref USUCCESS - the record was committed
 * @return  @ref UFAILURE : masked off for this (layer, module), Log domain not active, or no storage
 */
static uint8_t DbgInf_LogAddRec(DbgInf_LogID_t id, uint32_t var)
{
  uint8_t status = DbgInf_isDomainActive(DBGINF_DOMAIN_LOG_BM);
  uint32_t cs;
  DbgInf_LogRec_t rec = {0};
  uint32_t now = MAP_llGetCurrentTime();

  if (((dbgInfLogMask[DBGINF_LOG_ID_LAYER(id)] & (1u << DBGINF_LOG_ID_MODULE(id))) == 0)|| (status == UFAILURE))
  {
    return UFAILURE;
  }

  rec.id    = id;
  rec.delta = DbgInf_LogEncodeDelta(now - lastEventTimeRat);
  rec.var   = var;

  if (prevLog == id && (rec.delta < DBGINF_LOG_DELTA_SAME_LOG_THRESH))  // Suppress duplicate events.
  {
    return UFAILURE;
  }
  else
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    status = DbgInf_domainAddRec(DBGINF_DOMAIN_LOG, &rec);
    HAL_EXIT_CRITICAL_SECTION(cs);
    prevLog = id;
    lastEventTimeRat = now;
    return status;
  }
}

/*********************************************************************
 * @fn      DbgInf_Log_32u / _16u_16u / _8u_8u_16u / _8u_8u_8u_8u
 *
 * @brief   Shape family: pack narrower fields into uint32_t var and forward to DbgInf_LogAddRec.
 *
 * @return  @ref USUCCESS / @ref UFAILURE - see DbgInf_LogAddRec
 */
uint8_t DbgInf_Log_32u(DbgInf_LogID_t id, uint32_t var)
{
  return DbgInf_LogAddRec(id, var);
}

uint8_t DbgInf_Log_16u_16u(DbgInf_LogID_t id, uint16_t var1, uint16_t var2)
{
  return DbgInf_LogAddRec(id, ((uint32_t)var1 << 16) | var2);
}

uint8_t DbgInf_Log_8u_8u_16u(DbgInf_LogID_t id, uint8_t var1, uint8_t var2, uint16_t var3)
{
  return DbgInf_LogAddRec(id, ((uint32_t)var1 << 24) | ((uint32_t)var2 << 16) | var3);
}

uint8_t DbgInf_Log_8u_8u_8u_8u(DbgInf_LogID_t id, uint8_t var1, uint8_t var2, uint8_t var3, uint8_t var4)
{
  return DbgInf_LogAddRec(id, ((uint32_t)var1 << 24) | ((uint32_t)var2 << 16) | ((uint32_t)var3 << 8) | var4);
}

/*********************************************************************
 * @fn      DbgInf_LogInit
 *
 * @brief   Initialize Log domain data
 *
 * @param   None
 *
 * @return  None
 */
void DbgInf_LogInit( void )
{
  DbgInf_LogClear();
  DbgInf_domainState |= DBGINF_DOMAIN_LOG_BM;
}

/*********************************************************************
 * @fn      DbgInf_LogClear
 *
 * @brief   Clear Log domain data
 *
 * @param   None
 *
 * @return  None
 */
void DbgInf_LogClear( void )
{
  uint32_t cs;
  HAL_ENTER_CRITICAL_SECTION(cs);
  lastEventTimeRat = 0;
  HAL_EXIT_CRITICAL_SECTION(cs);
}

/*********************************************************************
 * @fn      DbgInf_LogGetData
 *
 * @brief   Return the Log domain general-info section
 *
 * @return  Non-NULL pointer to a dummy byte (section is 0 bytes)
 */
void* DbgInf_LogGetData(void)
{
  return &dbgInfLogNoInfo;
}

#endif // BLE_HEALTH
