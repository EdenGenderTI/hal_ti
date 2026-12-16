/******************************************************************************

@file  debugInfo_conn.c

@brief Connection domain implementation for the Health Toolkit Debug Info.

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
#include <ti/ble/stack_util/health_toolkit/debugInfo_conn.h>
#include "ti/ble/stack_util/osal/osal.h"
#include "ti/ble/stack_util/lib_opt/map_direct.h"
#include "ti/ble/stack_util/bcomdef.h"
#include "ti/ble/controller/ll/ll.h"
#include <ti/drivers/utils/Math.h>

/*********************************************************************
 * LOCAL VARIABLES
 */

DbgInf_ConnInfo_t DbgInf_connInfo = {0};

/*********************************************************************
 * LOCAL FUNCTIONS
 */

static uint8_t DbgInf_getTermReasonIndex( uint8_t termReason );
static uint8_t DbgInf_encodeInterval( uint16_t interval );
static uint8_t DbgInf_encodeTimeout( uint16_t timeout );
static uint8_t DbgInf_encodeRssi( uint8_t rawRssi );

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

void DbgInf_ConnInit( void )
{
  (void)DbgInf_ConnClear();
  DbgInf_domainState |= DBGINF_DOMAIN_CONNECTION_BM;
}

void DbgInf_ConnClear( void )
{
  uint32_t cs;
  HAL_ENTER_CRITICAL_SECTION(cs);
  (void)MAP_osal_memset( &DbgInf_connInfo, 0, (int32_t)sizeof(DbgInf_connInfo) );
  HAL_EXIT_CRITICAL_SECTION(cs);
}

void* DbgInf_ConnGetData(void)
{
  return &DbgInf_connInfo;
}

uint8_t DbgInf_ConnAdd(uint16_t connId, uint8_t connRole, uint16_t interval, uint16_t timeout, uint8_t* peerAddr )
{
  uint8_t  status;
  uint32_t cs;

  status = DbgInf_isDomainActive(DBGINF_DOMAIN_CONNECTION_BM);

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);

    DbgInf_ConnActiveRec_t *pSlot = (DbgInf_ConnActiveRec_t *)DbgInf_domainConnActiveGetSlot(connId);
    if ( pSlot == NULL )
    {
      status = UFAILURE;
      HAL_EXIT_CRITICAL_SECTION(cs);
      return status;
    }

    /* Activate a re-used slot */
    if ( (pSlot->flags & DBGINF_CONN_FLAG_ACTIVE) != DBGINF_CONN_FLAG_ACTIVE )
    {
      pSlot->flags = DBGINF_CONN_FLAG_ACTIVE;
    }

    if ( connRole == DBGINF_CONN_PERI_ROLE )
    {
      pSlot->flags |= DBGINF_CONN_PERI_ROLE;
    }
    pSlot->flags |= (uint8_t)(DBGINF_CONN_FLAG_PHY_1M << DBGINF_CONN_FLAG_PHY_SHIFT);

    MAP_osal_memcpy(pSlot->peerAddr, peerAddr, 2);

    pSlot->connParamByte &= DBGINF_CONN_PARAM_RSSI_MASK;
    pSlot->connParamByte |= (uint8_t)(DbgInf_encodeInterval(interval)  << DBGINF_CONN_PARAM_INTERVAL_SHIFT);
    pSlot->connParamByte |= (uint8_t)(DbgInf_encodeTimeout(timeout)     << DBGINF_CONN_PARAM_TIMEOUT_SHIFT);

    pSlot->recordEstId = DbgInf_connInfo.recordCounter++;

    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return (status);
}

uint8_t DbgInf_ConnUpdateEnc( uint16_t connId, uint8_t encEnabled )
{
  uint8_t  status = DbgInf_isDomainActive( DBGINF_DOMAIN_CONNECTION_BM );
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);

    DbgInf_ConnActiveRec_t *pSlot = (DbgInf_ConnActiveRec_t *)DbgInf_domainConnActiveGetSlot(connId);

    if (( pSlot != NULL ) && (( pSlot->flags & DBGINF_CONN_FLAG_ACTIVE ) == DBGINF_CONN_FLAG_ACTIVE ))
    {
      if ( encEnabled == UTRUE )
      {
        pSlot->flags |= DBGINF_CONN_FLAG_ENC;
      }
      else
      {
        pSlot->flags &= (uint8_t)~DBGINF_CONN_FLAG_ENC;
      }
    }

    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return status;
}

uint8_t DbgInf_ConnAddHist( uint16_t connId, uint8_t termReason, uint16_t connEvent, uint8_t* peerAddr)
{
  uint8_t  status;
  uint32_t cs;

  status = DbgInf_isDomainActive(DBGINF_DOMAIN_CONNECTION_BM);

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);

    DbgInf_ConnActiveRec_t *pSlot = (DbgInf_ConnActiveRec_t *)DbgInf_domainConnActiveGetSlot(connId);
    DbgInf_ConnHistRec_t     termRec = {0};

    if ( pSlot != NULL )
    {
      termRec.termReasonFlags = pSlot->flags;
      termRec.connParamByte = pSlot->connParamByte;
      termRec.recordEstId   = (uint8_t)( pSlot->recordEstId & 0xFFU );
      pSlot->flags &= (uint8_t)~DBGINF_CONN_FLAG_ACTIVE;
    }

    uint8_t reasonIdx = DbgInf_getTermReasonIndex( termReason );

    termRec.connEvent    = connEvent;
    termRec.termReasonFlags = (uint8_t)( reasonIdx << DBGINF_CONN_TERM_FLAGS_REASONIDX_SHIFT);
    termRec.recordTermId = (uint8_t)( DbgInf_connInfo.recordCounter & 0xFFU );

    MAP_osal_memcpy(termRec.peerAddr, peerAddr, 2);

    DbgInf_domainAddRec(DBGINF_DOMAIN_CONN, &termRec);

    DbgInf_connInfo.recordCounter++;
    DbgInf_connInfo.numActiveConns = (DbgInf_connInfo.numActiveConns > 0U) ? (DbgInf_connInfo.numActiveConns - 1U) : 0U;
    if ( reasonIdx < DBGINF_CONN_NUM_OF_TERM_STAT )
    {
      DbgInf_connInfo.termReasonStat[reasonIdx]++;
    }

    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return ( status );
}

uint8_t DbgInf_ConnUpdateParams( uint16_t connId, uint16_t interval, uint16_t timeout )
{
  uint8_t  status = DbgInf_isDomainActive( DBGINF_DOMAIN_CONNECTION_BM );
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);

    DbgInf_ConnActiveRec_t *pSlot = (DbgInf_ConnActiveRec_t *)DbgInf_domainConnActiveGetSlot(connId);

    if (( pSlot != NULL ) && (( pSlot->flags & DBGINF_CONN_FLAG_ACTIVE ) == DBGINF_CONN_FLAG_ACTIVE ))
    {
      pSlot->connParamByte &= DBGINF_CONN_PARAM_RSSI_MASK;
      pSlot->connParamByte |= (uint8_t)( DbgInf_encodeInterval( interval )   << DBGINF_CONN_PARAM_INTERVAL_SHIFT );
      pSlot->connParamByte |= (uint8_t)( DbgInf_encodeTimeout( timeout ) << DBGINF_CONN_PARAM_TIMEOUT_SHIFT  );
    }

    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return status;
}

uint8_t DbgInf_ConnUpdateRssi( uint16_t connId, uint8_t rawRssi )
{
  uint8_t  status = DbgInf_isDomainActive( DBGINF_DOMAIN_CONNECTION_BM );
  uint32_t cs;

  if (( status == USUCCESS ) &&
      ( rawRssi != DBGINF_CONN_RSSI_UNDEF ) && ( rawRssi != DBGINF_CONN_RSSI_INVALID ))
  {
    HAL_ENTER_CRITICAL_SECTION(cs);

    uint8_t rssiBucket = DbgInf_encodeRssi( rawRssi );

    DbgInf_ConnActiveRec_t *pSlot = (DbgInf_ConnActiveRec_t *)DbgInf_domainConnActiveGetSlot(connId);

    if (( pSlot != NULL ) && (( pSlot->flags & DBGINF_CONN_FLAG_ACTIVE ) == DBGINF_CONN_FLAG_ACTIVE ))
    {
      pSlot->connParamByte &= (uint8_t)~DBGINF_CONN_PARAM_RSSI_MASK;
      pSlot->connParamByte |= (uint8_t)( rssiBucket << DBGINF_CONN_PARAM_RSSI_SHIFT );
    }

    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return status;
}

uint8_t DbgInf_ConnUpdatePhy( uint16_t connId, uint8_t llPhy )
{
  uint8_t  status = DbgInf_isDomainActive(DBGINF_DOMAIN_CONNECTION_BM);
  uint32_t cs;

  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);

    uint8_t phyCode;

    switch (llPhy)
    {
        case LL_PHY_2_MBPS: phyCode = DBGINF_CONN_FLAG_PHY_2M;    break;
        case LL_PHY_CODED:  phyCode = DBGINF_CONN_FLAG_PHY_CODED; break;
        default:            phyCode = DBGINF_CONN_FLAG_PHY_1M;    break;
    }

    DbgInf_ConnActiveRec_t *pSlot = (DbgInf_ConnActiveRec_t *)DbgInf_domainConnActiveGetSlot(connId);

    if (( pSlot != NULL ) && (( pSlot->flags & DBGINF_CONN_FLAG_ACTIVE ) == DBGINF_CONN_FLAG_ACTIVE ))
    {
      pSlot->flags &= (uint8_t)~DBGINF_CONN_FLAG_PHY_MASK;
      pSlot->flags |= (uint8_t)( phyCode << DBGINF_CONN_FLAG_PHY_SHIFT );
    }

    HAL_EXIT_CRITICAL_SECTION(cs);
  }

  return status;
}

uint8_t DbgInf_ConnUpdateNumConns(uint8_t numActiveConn)
{
  uint8_t  status;
  uint32_t cs;
  
  status = DbgInf_isDomainActive(DBGINF_DOMAIN_CONNECTION_BM);
  if ( status == USUCCESS )
  {
    HAL_ENTER_CRITICAL_SECTION(cs);
    DbgInf_connInfo.numActiveConns = numActiveConn;
    DbgInf_connInfo.maxActiveConns = Math_MAX(DbgInf_connInfo.numActiveConns, DbgInf_connInfo.maxActiveConns);
    HAL_EXIT_CRITICAL_SECTION(cs);
  }
  return status;
}

/*********************************************************************
 * LOCAL FUNCTIONS
 */

static uint8_t DbgInf_getTermReasonIndex( uint8_t termReason )
{
  uint8_t i;

  for ( i = 0; i < DBGINF_CONN_NUM_OF_TERM_STAT; i++ )
  {
    if ( DbgInf_termReasonTable[i] == termReason )
    {
      return ( i );
    }
  }

  return ( DBGINF_CONN_NUM_OF_TERM_STAT );
}

// Ascending interval boundaries, in 1.25 ms LL connection-interval units (8 == 10 ms.)
static const uint16_t DbgInf_connIntervalThresh[] =
{
  8U, 10U, 15U, 30U, 40U, 50U, 60U, 100U, 120U, 160U, 240U, 400U, 800U, 1600U, 3200U
};

static uint8_t DbgInf_encodeInterval( uint16_t interval )
{
  uint8_t i;
  uint8_t numThresh = (uint8_t)(sizeof(DbgInf_connIntervalThresh) / sizeof(DbgInf_connIntervalThresh[0]));

  if ( interval == 0U )
  {
    return 0x0U;
  }

  for ( i = 0U; i < numThresh; i++ )
  {
    if ( interval < DbgInf_connIntervalThresh[i] )
    {
      return (uint8_t)(i + 1U);
    }
  }

  return 0xFU;
}

// Ascending timeout boundaries, in 10 ms units (50 = 500 ms.)
static const uint16_t DbgInf_connTimeoutThresh[] = { 50U, 200U, 1000U };

static uint8_t DbgInf_encodeTimeout( uint16_t timeout )
{
  uint8_t i;
  uint8_t numThresh = (uint8_t)(sizeof(DbgInf_connTimeoutThresh) / sizeof(DbgInf_connTimeoutThresh[0]));

  for ( i = 0U; i < numThresh; i++ )
  {
    if ( timeout < DbgInf_connTimeoutThresh[i] )
    {
      return i;
    }
  }

  return numThresh;
}

static uint8_t DbgInf_encodeRssi( uint8_t rawRssi )
{
  int8_t rssiDbm = (int8_t)rawRssi;

  return ( rssiDbm >= DBGINF_CONN_PARAM_RSSI_THRESH_GOOD )   ? DBGINF_CONN_PARAM_RSSI_GOOD   :
         ( rssiDbm >= DBGINF_CONN_PARAM_RSSI_THRESH_MEDIUM ) ? DBGINF_CONN_PARAM_RSSI_MEDIUM  :
                                                                DBGINF_CONN_PARAM_RSSI_POOR;
}

#endif /* BLE_HEALTH */
