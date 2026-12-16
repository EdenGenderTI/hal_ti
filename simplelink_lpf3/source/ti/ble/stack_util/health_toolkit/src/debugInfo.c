/******************************************************************************

@file  debugInfo.c

@brief Debug Info public API and shared resorces of all domains

Group: WCS, BTS
Target Device: cc23xx

******************************************************************************

 Copyright (c) 2024-2026, Texas Instruments Incorporated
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
#include <ti/ble/stack_util/health_toolkit/debugInfo.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_bufcfg.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_log.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_sched.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_conn.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_error.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_host.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_syshealth.h>
#include "ti/ble/stack_util/ble_stack_version.h"
#include "ti/ble/stack_util/osal/osal.h"
#include "ti/ble/stack_util/lib_opt/map_direct.h"
#include "ti/ble/stack_util/bcomdef.h"
#include <ti/drivers/utils/Math.h>

/*********************************************************************
* TYPEDEFS
*/

// Init domain function type
typedef void (*DbgInf_initDomainFunc_t)(void);

// Get domain function
typedef void* (*DbgInf_getDomainFunc_t)( void);

// Clear domain function
typedef void (*DbgInf_clearDomainFunc_t)(void);

/*********************************************************************
* GLOBAL VARIABLES
*/

// Active-domain bitmap shared by all domains; top bit is the DBGINF_MODULE_ENABLED flag
DbgInfDomainBitmap_t DbgInf_domainState = 0U;

// The module-enabled flag shares the bitmap, so it must not overlap a domain bit
_Static_assert(( DBGINF_DOMAIN_ALL & DBGINF_MODULE_ENABLED ) == 0U,
               "DBGINF_MODULE_ENABLED overlaps a domain bit");

/*********************************************************************
* LOCAL FUNCTIONS - DECLERATION
*/

static uint8_t DbgInf_updateDomainHdr(uint8_t *pBuf, uint16_t domainSize, DbgInfDomainBitmap_t domainType);
static uint8_t DbgInf_getHdr( uint8_t *pBuf, DbgInfDomainBitmap_t domainBitmap ,uint16_t len );
static uint16_t DbgInf_getDomainData( DbgInf_DomainType_t domain, uint8_t *pDomainBuf, uint16_t domainAvail );

/*************  Functions pointers  *************/

// Init domain function pointer table, indexed by domain bit position.
const DbgInf_initDomainFunc_t DbgInf_initDomainTable[] =
{
  DbgInf_SchedInit,      // bit 0
  DbgInf_ConnInit,       // bit 1
  DbgInf_ErrorInit,      // bit 2
  DbgInf_LogInit,        // bit 3
  DbgInf_HostInit,       // bit 4
  DbgInf_SysHealthInit,  // bit 5
};


// Get function pointer table, indexed by domain bit position
const DbgInf_getDomainFunc_t DbgInf_getDomainTable[] =
{
  DbgInf_SchedGetData,      // bit 0
  DbgInf_ConnGetData,       // bit 1
  DbgInf_ErrorGetData,      // bit 2
  DbgInf_LogGetData,        // bit 3
  DbgInf_HostGetData,       // bit 4
  DbgInf_SysHealthGetData,  // bit 5
};

// Clear function pointer table, indexed by domain bit position
const DbgInf_clearDomainFunc_t DbgInf_clearDomainTable[] =
{
  DbgInf_SchedClear,      // bit 0
  DbgInf_ConnClear,       // bit 1
  DbgInf_ErrorClear,      // bit 2
  DbgInf_LogClear,        // bit 3
  DbgInf_HostClear,       // bit 4
  DbgInf_SysHealthClear,  // bit 5
};

/*************  Info-struct size table  *************/

static const uint16_t DbgInf_domainInfoSizeTable[] =
{
  DBGINF_SCHED_HEADER_SIZE,       // bit 0
  DBGINF_CONN_HEADER_SIZE,        // bit 1
  DBGINF_ERROR_HEADER_SIZE,       // bit 2
  DBGINF_LOG_HEADER_SIZE,         // bit 3
  DBGINF_HOST_HEADER_SIZE,        // bit 4
  DBGINF_SYS_HEALTH_HEADER_SIZE,  // bit 5
};

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/*********************************************************************
 * @fn      DbgInf_init
 *
 * @brief   Initialize the Debug Info data
 *
 * @param   domainBitmap - domain(s) to initialize; see DBGINF_DOMAIN_* in debugInfo.h
 *
 * @return  SUCCESS
 */
int32_t DbgInf_init(DbgInfDomainBitmap_t domainBitmap)
{
  DbgInfDomainBitmap_t domainsToInit = 0U;

  // Clear active domains
  DbgInf_domainState = 0U;

  // Domains bitmap for init
  domainsToInit |= ( domainBitmap & DBGINF_DOMAIN_ALL );

  // Check if there are valid domains for initialize
  if ( domainsToInit != 0U )
  {
    // Go over all requested domains
    for ( uint8_t domain = 0; domain < DBGINF_NUM_DOMAINS; domain++ )
    {
      // Check if this domain was requested and has an init function
      if ((( BVU16(domain) & domainsToInit) != 0U ) &&
           ( DbgInf_initDomainTable[domain] != NULL ))
      {
        // Clear Cyclic Buffer
        DbgInf_clearBuff((DbgInf_DomainType_t)domain);
        DbgInf_ResetIdx((DbgInf_DomainType_t)domain);
        
        // Init debug info domain
        DbgInf_initDomainTable[domain]();
      }
    }

    // activate the debug info module
    DbgInf_domainState |= DBGINF_MODULE_ENABLED;
  }

  return (SUCCESS);
}

/*********************************************************************
 * @fn      DbgInf_clear
 *
 * @brief   Clear Debug Info data
 *
 * @param   domainBitmap - domain(s) to clear; see DBGINF_DOMAIN_* in debugInfo.h
 *
 * @status  @ref SUCCESS
 */
int32_t DbgInf_clear(DbgInfDomainBitmap_t domainBitmap)
{
  DbgInfDomainBitmap_t domainsToClear = 0;

  // Domains bitmap for clear
  domainsToClear |= ( domainBitmap & DbgInf_domainState );

  // Check if there are valid domains for clear
  if ( domainsToClear != 0U )
  {
    // Go over all requested domains
    for ( uint8_t domain = 0; domain < DBGINF_NUM_DOMAINS; domain++ )
    {
      DbgInfDomainBitmap_t currdomain = BVU16(domain);
      // Check if this domain is active and has a clear function
      if (( 0U != ( currdomain & domainsToClear )) &&
          ( DbgInf_clearDomainTable[domain] != NULL ))
      {
        // Clear debug info domain data
        (void)DbgInf_clearDomainTable[domain]();

        // Clear Cyclic Buffer
        DbgInf_clearBuff((DbgInf_DomainType_t)domain);
        DbgInf_ResetIdx((DbgInf_DomainType_t)domain);

        // Connection domain also carries the active-connection slot pool
        if ((DbgInf_DomainType_t)domain == DBGINF_DOMAIN_CONN)
        {
          DbgInf_ConnActive_Clear();
        }
      }
    }
  }

  return (SUCCESS);
}

/*********************************************************************
 * @fn      DbgInf_get
 *
 * @brief   Writes debug info data to a buffer
 *
 * @param   pBuf - Pointer to write the debug info data
 * @param   len - Number of bytes to write into pBuf
 * @param   reqDomainBitmap - bits to indicate which domain to read from
 *
 * @status  In case of success: Bytes read from debug info data
 * @return  In case of invalid input: 0
 */
uint16_t DbgInf_get( uint8_t * const pBuf, uint16_t len, DbgInfDomainBitmap_t reqDomainBitmap )
{
  DbgInfDomainBitmap_t hdrDomainBitmap = 0U;
  DbgInfDomainBitmap_t domainsToRead = 0;
  uint16_t dataLen = 0;
  uint8_t  *pBufData = pBuf;

 // Domains bitmap for read
  domainsToRead |= reqDomainBitmap & DbgInf_domainState;

  // Validate input
  if (( domainsToRead != 0U ) &&
      ( pBuf != NULL ) &&
      ( len > DBGINF_GEN_DATA_HDR_LEN ))
  {
    // Skip the first indexes to leave space for general header
    dataLen += DBGINF_GEN_DATA_HDR_LEN; 

    //Iterate over all domains in numerical order
    for (uint8_t domain = 0; domain < DBGINF_NUM_DOMAINS; domain++ )
    {
      // Check space, and whether this domain is requested/has a get function
      if (( len > (dataLen + DBGINF_GEN_DOMAIN_HDR_LEN )) &&
          ( 0U != ( BVU16(domain) & domainsToRead )) &&
          ( DbgInf_getDomainTable[domain] != NULL ))
      {
        // Space left after this domain's header + previous datalen
        uint16_t domainAvail = (uint16_t)(len - dataLen - DBGINF_GEN_DOMAIN_HDR_LEN);

        // Skip the first indexes to leave space for domain header
        uint8_t *pDomainBuf = &pBufData[dataLen + DBGINF_GEN_DOMAIN_HDR_LEN];

        // domainSize covers only the payload actually written below
        uint16_t domainSize = DbgInf_getDomainData((DbgInf_DomainType_t)domain, pDomainBuf, domainAvail );

        // Copy domain header to the start
        if( DbgInf_updateDomainHdr( &pBufData[dataLen], domainSize, BVU16(domain)) == USUCCESS)
        {
          // Update data size
          dataLen += domainSize + DBGINF_GEN_DOMAIN_HDR_LEN;

          // Update header bitmap with this domain
          hdrDomainBitmap |= BVU16(domain);
        }
      }
    }

    // Set debug info header
    (void)DbgInf_getHdr( pBuf, hdrDomainBitmap, dataLen );
  }

  // Return data length value
  return (dataLen);
}

/*********************************************************************
 * @fn      DbgInf_halt
 *
 * @brief   Halt the debug info module
 *
 * @param   None
 *
 * @return  SUCCESS
 */
int32_t DbgInf_halt( void )
{
  // Clear only the module-enabled flag; domain bits stay so DbgInf_get can still dump data
  DbgInf_domainState &= (DbgInfDomainBitmap_t)~DBGINF_MODULE_ENABLED;

  return SUCCESS;
}

/*********************************************************************
* LOCAL FUNCTIONS - IMPLEMENTAION
*/

/*********************************************************************
 * @fn      DbgInf_updateDomainHdr
 *
 * @brief   Write domain header (domain name and size) to a buffer
 *
 * @param   pBuf - Pointer to write the domain header data
 * @param   domainSize - domain data size
 * @param   domainType - domain type
 *
 * @return  @ref SUCCESS
 * @return  @ref INVALIDPARAMETER : the input is not valid
 */
static uint8_t DbgInf_updateDomainHdr(uint8_t *pBuf, uint16_t domainSize, DbgInfDomainBitmap_t domainType)
{
  uint8_t status = USUCCESS;

  // Validate input
  if ( pBuf == NULL )
  {
    status = INVALIDPARAMETER;
  }
  else
  {
    // Copy domain name and size to the header
    (void)MAP_osal_memcpy( pBuf , &domainType, DBGINF_GEN_BITMAP_LEN );
    (void)MAP_osal_memcpy( &pBuf[DBGINF_GEN_BITMAP_LEN] , &domainSize, DBGINF_GEN_BITMAP_LEN );
  }

  // Return status value
  return (status);
}

/*********************************************************************
 * @fn      DbgInf_getHdr
 *
 * @brief   Get debug info header
 *
 * @param   pBuf - pointer to write the debug info header
 * @param   domainBitmap - domains included in the dump; see DBGINF_DOMAIN_* in debugInfo.h
 * @param   len - number of bytes read from debug info
 *
 * @return  @ref SUCCESS
 * @return  @ref INVALIDPARAMETER : the input is not valid
 */
static uint8_t DbgInf_getHdr( uint8_t *pBuf, DbgInfDomainBitmap_t domainBitmap ,uint16_t len )
{
  uint8_t status = USUCCESS;
  DbgInf_getHdr_t hdr;

  // Validate input
  if ( pBuf == NULL )
  {
    status = INVALIDPARAMETER;
  }
  else
  {
    // Set header
    hdr.waterMark     = DBGINF_GEN_WATERMARK;
    hdr.version       = DBGINF_FORMAT_VERSION;
    hdr.stackVerMajor = BLE_STACK_VERSION_MAJOR;
    hdr.stackVerMinor = BLE_STACK_VERSION_MINOR;
    hdr.stackVerPatch = BLE_STACK_VERSION_PATCH;
    hdr.bitmap        = domainBitmap;
    hdr.len           = len;

    // Copy header
    (void)MAP_osal_memcpy( pBuf, &hdr, DBGINF_GEN_DATA_HDR_LEN );
  }

  // Return status value
  return (status);
}

/*********************************************************************
 * @fn      DbgInf_getDomainData
 *
 * @brief   Write one domain's info struct and record buffer(s) into pDomainBuf
 *
 * @param   domain - domain type
 * @param   pDomainBuf - Pointer to pBuf insertion
 * @param   domainAvail - space available for this domain's payload
 *
 * @return  Number of bytes written into pDomainBuf
 */
static uint16_t DbgInf_getDomainData( DbgInf_DomainType_t domain, uint8_t *pDomainBuf, uint16_t domainAvail )
{
  uint16_t infoLen = 0;
  uint16_t recLen  = 0;

  // 1. Copy the domain's info struct, clipped to domainAvail (may be 0 bytes, e.g. Log)
  void *pInfo = DbgInf_getDomainTable[domain]();
  infoLen = Math_MIN( domainAvail, DbgInf_domainInfoSizeTable[domain] );
  if (( infoLen != 0U ) && ( pInfo != NULL ))
  {
    (void)MAP_osal_memcpy( pDomainBuf, pInfo, infoLen );
  }

  // 2. Append this domain's bufcfg-backed record buffer (if one exists)
  uint16_t recAvail = (uint16_t)(domainAvail - infoLen);
  if (recAvail > 0)
  {
    recLen = DbgInf_getBuff( (DbgInf_DomainType_t)domain, &pDomainBuf[infoLen], recAvail );

    // 3. Connection domain also carries the active-connection slot pool
    if ( (DbgInf_DomainType_t)domain == DBGINF_DOMAIN_CONN )
    {
      recAvail = (uint16_t)(recAvail - recLen);
      if (recAvail > 0)
      {
        recLen += DbgInf_ConnActive_GetBuff( &pDomainBuf[infoLen + recLen], recAvail );
      }
    }
  }

  // Return length written
  return ((uint16_t)(infoLen + recLen));
}

/*********************************************************************
 * @fn      DbgInf_isDomainActive
 *
 * @brief   Check if the debug info module is active and the domain is initialized
 *
 * @param   domainBitmap - domain(s) to check; see DBGINF_DOMAIN_* in debugInfo.h
 *
 * @return  @ref USUCCESS - the debug info module is active and the domain is initialized
 * @return  @ref UFAILURE -  the debug info module is not active or the domain is not initialized
 */
uint8_t DbgInf_isDomainActive( DbgInfDomainBitmap_t domainBitmap )
{
  uint8_t status = USUCCESS;

  // Check if the debug info module is active and the domain is initialized
  if (( 0U == ( DbgInf_domainState & DBGINF_MODULE_ENABLED )) ||
      ( 0U == ( DbgInf_domainState & domainBitmap )))
  {
    status = UFAILURE;
  }

  // Return status value
  return (status);
}


uint8_t DbgInf_domainAddRec(DbgInf_DomainType_t domain, void* Rec)
{
  return DbgInf_AddRec(domain, Rec);
}

/* NOTE: returns a raw, unsynchronised pointer. Caller must serialize access. */
void* DbgInf_domainGetRec(DbgInf_DomainType_t domain, bool isPrev)
{
  return DbgInf_GetRec(domain, isPrev);
}

/* NOTE: returns a raw, unsynchronised pointer. Caller must serialize access. */
void* DbgInf_domainConnActiveGetSlot(uint16_t connId)
{
  return DbgInf_ConnGetActiveSlot(connId);
}

#endif // BLE_HEALTH
