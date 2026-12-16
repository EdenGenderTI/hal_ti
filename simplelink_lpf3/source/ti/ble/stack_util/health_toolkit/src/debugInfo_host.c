/******************************************************************************

@file  debugInfo_host.c

@brief Host/GAP domain implementation for the Health Toolkit Debug Info.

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
#include <ti/ble/stack_util/health_toolkit/debugInfo_host.h>
#include "ti/ble/stack_util/osal/osal.h"
#include "ti/ble/stack_util/lib_opt/map_direct.h"
#include "ti/ble/stack_util/bcomdef.h"

/*********************************************************************
 * LOCAL VARIABLES
 */

DbgInf_HostInfo_t DbgInf_hostInfo = {0};

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

void DbgInf_HostInit( void )
{
  (void)DbgInf_HostClear();
  DbgInf_domainState |= DBGINF_DOMAIN_HOST_BM;
}

void DbgInf_HostClear( void )
{
  uint32_t cs;
  uint8_t  savedBondCount;

  HAL_ENTER_CRITICAL_SECTION(cs);
  savedBondCount = DbgInf_hostInfo.bondCount;
  (void)MAP_osal_memset( &DbgInf_hostInfo, 0, (int32_t)sizeof(DbgInf_hostInfo) );
  DbgInf_hostInfo.bondCount = savedBondCount;
  HAL_EXIT_CRITICAL_SECTION(cs);
}

void* DbgInf_HostGetData(void)
{
  return &DbgInf_hostInfo;
}

uint8_t DbgInf_HostIncPairingFail( uint8_t reason )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_HOST_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    if ( DbgInf_hostInfo.pairingFailCount < (uint8_t)0xFF )
    {
      DbgInf_hostInfo.pairingFailCount++;
    }
    DbgInf_hostInfo.lastPairingFailReason = reason;
    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return (status);
}

uint8_t DbgInf_HostIncBondCount( void )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_HOST_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    if ( DbgInf_hostInfo.bondCount < (uint8_t)0xFF )
    {
      DbgInf_hostInfo.bondCount++;
    }
    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return (status);
}

uint8_t DbgInf_HostDecBondCount( void )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_HOST_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    if ( DbgInf_hostInfo.bondCount > 0U )
    {
      DbgInf_hostInfo.bondCount--;
    }
    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return (status);
}

uint8_t DbgInf_HostUpdateGapState( uint8_t gapStateVal )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_HOST_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    DbgInf_hostInfo.gapState = gapStateVal;
    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return (status);
}

uint8_t DbgInf_HostIncConnectInit( void )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_HOST_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    if ( DbgInf_hostInfo.connectInitCount < (uint16_t)0xFFFFU )
    {
      DbgInf_hostInfo.connectInitCount++;
    }
    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return (status);
}

uint8_t DbgInf_HostIncLinkEst( void )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_HOST_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    if ( DbgInf_hostInfo.linkEstCount < (uint16_t)0xFFFFU )
    {
      DbgInf_hostInfo.linkEstCount++;
    }
    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return (status);
}

uint8_t DbgInf_HostUpdateQueueDepth( uint8_t depth )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_HOST_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    if ( depth > DbgInf_hostInfo.maxQueueDepth )
    {
      DbgInf_hostInfo.maxQueueDepth = depth;
    }
    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return (status);
}

uint8_t DbgInf_HostIncQueueDrop( void )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_HOST_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    if ( DbgInf_hostInfo.queueDropCount < (uint16_t)0xFFFFU )
    {
      DbgInf_hostInfo.queueDropCount++;
    }
    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return (status);
}

uint8_t DbgInf_HostSetFlag( uint8_t flag )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_HOST_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    DbgInf_hostInfo.statusFlags |= flag;
    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return (status);
}

#endif /* BLE_HEALTH */
