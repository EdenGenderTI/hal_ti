/******************************************************************************

@file  debugInfo.h

@brief Interface of the Debug Info public API and resources shared by all domains.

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
/**
 *  @defgroup DebugInfo DebugInfo
 *  @brief This module implements DebugInfo functions
 *  @{
 */

#ifndef DEBUGINFO_H
#define DEBUGINFO_H

#ifdef __cplusplus
extern "C"
{
#endif

/*********************************************************************
 * INCLUDES
 *********************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include "ti/ble/stack_util/bcomdef.h"

/*********************************************************************
 * TYPE DEFINITIONS
 *********************************************************************/

/// @cond NODOC

typedef uint16_t DbgInfDomainBitmap_t;

typedef enum
{
  DBGINF_DOMAIN_SCHEDULER    = 0,
  DBGINF_DOMAIN_CONN         = 1,
  DBGINF_DOMAIN_ERROR        = 2,
  DBGINF_DOMAIN_LOG          = 3,
  DBGINF_DOMAIN_HOST         = 4,
  DBGINF_DOMAIN_SYS_HEALTH   = 5
} DbgInf_DomainType_t;

/// @endcond

/*********************************************************************
 * MACROS AND CONSTANTS
 *********************************************************************/

/// @cond NODOC

/* Typed bit-value macros (MISRA-C compliant); see the untyped BV() in comdef.h */
#define BVU16(n)      (uint16_t)(1U << (n))
#define BVU8(n)       (uint8_t)(1U << (n))

#define DBGINF_NUM_DOMAINS 6

/* Debug info domain bitmaps */
#define DBGINF_DOMAIN_SCHEDULER_BM       (DbgInfDomainBitmap_t)BVU16(DBGINF_DOMAIN_SCHEDULER)   //!< Scheduler domain
#define DBGINF_DOMAIN_CONNECTION_BM      (DbgInfDomainBitmap_t)BVU16(DBGINF_DOMAIN_CONN)       //!< Connection domain
#define DBGINF_DOMAIN_ERROR_BM           (DbgInfDomainBitmap_t)BVU16(DBGINF_DOMAIN_ERROR)      //!< Error domain
#define DBGINF_DOMAIN_LOG_BM             (DbgInfDomainBitmap_t)BVU16(DBGINF_DOMAIN_LOG)       //!< Log domain
#define DBGINF_DOMAIN_HOST_BM            (DbgInfDomainBitmap_t)BVU16(DBGINF_DOMAIN_HOST)       //!< Host/GAP layer domain
#define DBGINF_DOMAIN_SYS_HEALTH_BM      (DbgInfDomainBitmap_t)BVU16(DBGINF_DOMAIN_SYS_HEALTH) //!< System/OS resource health domain

/* Mask of all valid domains */
#define DBGINF_DOMAIN_ALL (DbgInfDomainBitmap_t)( \
                          DBGINF_DOMAIN_SCHEDULER_BM  | \
                          DBGINF_DOMAIN_CONNECTION_BM | \
                          DBGINF_DOMAIN_ERROR_BM      | \
                          DBGINF_DOMAIN_HOST_BM       | \
                          DBGINF_DOMAIN_SYS_HEALTH_BM | \
                          DBGINF_DOMAIN_LOG_BM )

/* Module enable flag, packed into the top bit of the domain bitmap */
#define DBGINF_MODULE_ENABLED (DbgInfDomainBitmap_t)BVU16(15) //!< Module-enabled flag (not a domain)

/* General debug info defines */
#define DBGINF_GEN_BITMAP_LEN      sizeof(DbgInfDomainBitmap_t) //!< Domains bitmap length in bytes
#define DBGINF_GEN_DOMAIN_HDR_LEN  (uint16_t)4                  //!< Domain header length in bytes
#define DBGINF_GEN_WATERMARK       0xDBDBDBDBU                  //!< Water mark for get API
#define DBGINF_FORMAT_VERSION      (uint8_t)1                   //!< Bump on any wire layout change

/// @endcond

/*********************************************************************
 * STRUCTURES
 *********************************************************************/

/**
 *  @defgroup DbgInf_Structures Debug Info Structures
 *  @brief This module implements Debug Info structures
 *  @{
 */

/** DebugInfo header data structure */
typedef struct DbgInf_getHdr_t_
{
  uint32_t  waterMark;      //!< Water mark (0xDBDBDBDB)
  uint8_t   version;        //!< Dump-format version; matches DBGINF_FORMAT_VERSION
  uint8_t   stackVerMajor;  //!< BLE stack version major
  uint8_t   stackVerMinor;  //!< BLE stack version minor
  uint8_t   stackVerPatch;  //!< BLE stack version patch
  DbgInfDomainBitmap_t bitmap; //!< Bits indicating which domains are in the dump
  uint16_t  len;            //!< Total bytes in the dump (including this header)
} DbgInf_getHdr_t;

#define DBGINF_GEN_DATA_HDR_LEN sizeof(DbgInf_getHdr_t) //!< General header length in bytes

/** @} End DbgInf_Structures */

/*********************************************************************
 * GLOBAL VARIABLES
 *********************************************************************/

/* Active-domain bitmap with the DBGINF_MODULE_ENABLED flag in its top bit; defined in debugInfo.c */
extern DbgInfDomainBitmap_t DbgInf_domainState;

/*********************************************************************
 * FUNCTION PROTOTYPES
 *********************************************************************/

/**
 *  @defgroup DbgInf_Functions Debug Info Functions
 *  @brief This module implements Debug Info functions
 *  @{
 */

/**
 * @brief Initialize the debug info data
 *
 * @param domainBitmap domain(s) to initialize; see DBGINF_DOMAIN_* above
 * @return SUCCESS
 */
int32_t DbgInf_init(DbgInfDomainBitmap_t domainBitmap);

/**
 * @brief Clear Debug Info data
 *
 * @param domainBitmap domain(s) to clear; see DBGINF_DOMAIN_* above
 * @return SUCCESS
 */
int32_t DbgInf_clear(DbgInfDomainBitmap_t domainBitmap);

/**
 * @brief Writes debug info data to a buffer
 *
 * @param pBuf Pointer to write the debug info data
 * @param len Number of bytes to write into pBuf
 * @param reqDomainBitmap bits to indicate which domain to read from
 * @return Bytes read from debug info data
 */
uint16_t DbgInf_get(uint8_t * const pBuf, uint16_t len, DbgInfDomainBitmap_t reqDomainBitmap);

/**
 * @brief Halt the debug info module
 * @return SUCCESS
 */
int32_t DbgInf_halt(void);

/**
 * @brief Check if the debug info module is active and the domain is initialized
 *
 * @param domainBitmap bits to indicate which domain(s) to check
 * @return USUCCESS - the debug info module is active and the domain is initialized
 * @return UFAILURE -  the debug info module is not active or the domain is not initialized
 */
uint8_t DbgInf_isDomainActive(DbgInfDomainBitmap_t domainBitmap);

/**
 * @brief Adds a single record from a domain to its cyclic buffer and advances the write index
 *
 * @param domain domain owning the buffer; see DBGINF_DOMAIN_* above
 * @param Rec the record itself
 * @return USUCCESS on success, UFAILURE if unconfigured
 */
uint8_t DbgInf_domainAddRec(DbgInf_DomainType_t domain, void* Rec);

/**
 * @brief Returns an unsynchronised pointer to a record in a domain's ring; the caller holds the lock
 *
 * @param domain domain owning the buffer; see DBGINF_DOMAIN_* above
 * @param isPrev false: next-write slot; true: most-recently-written slot
 * @return Pointer to record, or NULL if unconfigured
 */
void* DbgInf_domainGetRec(DbgInf_DomainType_t domain, bool isPrev);

/**
 * @brief Returns an unsynchronised pointer to the active-connection slot for connId
 *
 * @param connId LL connection handle; identifies the pool slot
 * @return Pointer to the slot, or NULL if no pool is configured or connId has no slot
 */
void* DbgInf_domainConnActiveGetSlot(uint16_t connId);

#ifdef __cplusplus
}
#endif

#endif /* DEBUGINFO_H */

/** @} End DebugInfo */
