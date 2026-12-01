/******************************************************************************

@file  debugInfo_bufcfg.h

@brief Buffer-storage override point for the Health Toolkit Debug Info.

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

#ifndef DEBUGINFO_BUFCFG_H
#define DEBUGINFO_BUFCFG_H

#include "ti/ble/stack_util/health_toolkit/debugInfo.h"

#ifdef __cplusplus
extern "C"
{
#endif

//// Bufcfg Structs ///////////////////////////////////////////////

/**
 * @brief SysConfig-backed constant (flash) descriptor of one domain's cyclic record buffer
 */
typedef struct DbgInf_bufCfg_t_
{
  void    *pBuf;        //!< App-owned array; NULL if this domain is not configured
  uint8_t  numRecords;  //!< Array capacity (0..255); 0 if not configured
  uint8_t  recSize;     //!< sizeof() of one record of this domain's buffer
} DbgInf_bufCfg_t;

/**
 * @brief Zero the app-owned record storage of the given domain(s)
 *
 * @param domain - domain(s) whose bufcfg storage to clear
 *
 * @return None
 */
void DbgInf_clearBuff(DbgInf_DomainType_t domain);

/**
 * @brief Reset a domain's cyclic-buffer write index to 0 in a critical section; ring data is kept
 *
 * @param domain - domain whose write-index to reset; ignored if >= DBGINF_NUM_DOMAINS
 *
 * @return None
 */
void DbgInf_ResetIdx(DbgInf_DomainType_t domain);

/**
 * @brief Appends whole domain cyclic buffer, prefixed with 2-byte write-index
 *
 * @param type  - domain whose bufcfg-backed record(s) to append
 * @param pbuf  - destination write position in the dump buffer
 * @param len - bytes available at pbuf (must account for 2-byte idx prefix)
 *
 * @return Bytes written, 0 if invalid/unconfigured: 2-byte LE write index, then ring data
 */
uint16_t DbgInf_getBuff(DbgInf_DomainType_t type, uint8_t *pbuf, uint16_t len);

/**
 * @brief Adds a record to a domain's cyclic buffer and advances the write index.
 *
 * @param domain    Domain owning the buffer to add to
 * @param Rec       Pointer to the record to copy
 * @return USUCCESS on success, UFAILURE if the domain is unconfigured
 */

uint8_t DbgInf_AddRec(DbgInf_DomainType_t domain, void* Rec);

/**
 * @brief Returns a pointer to a record from a domain's cyclic buffer.
 *
 * @param domain Domain owning the buffer to query
 * @param isPrev false: next-write slot (dbgBufIdxTable[domain]); true: last-written slot
 * @return Pointer to the record, or NULL if the domain is unconfigured
 */

void* DbgInf_GetRec(DbgInf_DomainType_t domain, bool isPrev);

/**
 * @brief Returns a pointer to the active-connection slot for connId (direct-mapped)
 *
 * @param connId LL connection handle; identifies the pool slot
 * @return Pointer to the slot, or NULL if unconfigured or connId is out of range
 */
void* DbgInf_ConnGetActiveSlot(uint16_t connId);

/**
 * @brief Appends the whole active-connection slot pool, direct-mapped by connId, with no index prefix
 *
 * @param pbuf - destination write position in the dump buffer
 * @param len  - bytes available at pbuf
 *
 * @return Bytes written, 0 if pbuf/len invalid or the pool is unconfigured
 */
uint16_t DbgInf_ConnActive_GetBuff(uint8_t *pbuf, uint16_t len);

/**
 * @brief Zero the active-connection slot pool.
 *
 * @return None
 */
void DbgInf_ConnActive_Clear(void);

#ifdef __cplusplus
}
#endif

#endif /* DEBUGINFO_BUFCFG_H */
