/******************************************************************************

@file  debugInfo_config.c

@brief App-owned cyclic-buffer storage and bufcfg table for the Health Toolkit Debug Info.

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

/*********************************************************************
 * INCLUDES
 */
#include "ti/ble/app_util/health_toolkit/debugInfo_config.h"
#include <ti/ble/stack_util/health_toolkit/debugInfo_bufcfg.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_sched.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_conn.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_error.h>
#include <ti/ble/stack_util/health_toolkit/debugInfo_log.h>
#include <ti/drivers/dpl/TaskP.h>
#include <ti/drivers/utils/Math.h>

#include <string.h>
#include "ti/ble/stack_util/osal/osal.h"
#include "ti/ble/stack_util/lib_opt/map_direct.h"

/********************************************************************* 
 * MACROS
 *
 * Record-count defaults, overridable via -D; DBGINF_EN_* fallbacks are in debugInfo_config.h.
 */

#ifndef DBGINF_SCHED_MAX_NUM_OF_RECORDS
#define DBGINF_SCHED_MAX_NUM_OF_RECORDS       20
#endif
#ifndef DBGINF_CONN_MAX_NUM_OF_ACTIVE_RECORDS
#define DBGINF_CONN_MAX_NUM_OF_ACTIVE_RECORDS   4  /* >= MAX_NUM_BLE_CONNS */
#endif
#ifndef DBGINF_CONN_MAX_NUM_OF_HIST_RECORDS
#define DBGINF_CONN_MAX_NUM_OF_HIST_RECORDS    8
#endif
#ifndef DBGINF_ERROR_MAX_NUM_OF_ERROR_RECORDS
#define DBGINF_ERROR_MAX_NUM_OF_ERROR_RECORDS  16
#endif
#ifndef DBGINF_LOG_MAX_NUM_OF_RECORDS
#define DBGINF_LOG_MAX_NUM_OF_RECORDS          50
#endif

/*********************************************************************
 * LOCAL VARIABLES -- app-owned record storage
 *
 * Per domain, one #if block defines its buffer-decl and table-entry macros (empty if disabled).
 */

#if DBGINF_EN_SCHED
#define DBGINF_SCHED_BUF_DECL    static DbgInf_schedRec_t dbgSchedBuf[DBGINF_SCHED_MAX_NUM_OF_RECORDS];
#define DBGINF_SCHED_TABLE_ENTRY [DBGINF_DOMAIN_SCHEDULER] = { dbgSchedBuf, DBGINF_SCHED_MAX_NUM_OF_RECORDS, sizeof(DbgInf_schedRec_t) },
#else
#define DBGINF_SCHED_BUF_DECL
#define DBGINF_SCHED_TABLE_ENTRY
#endif

#if DBGINF_EN_CONN
#define DBGINF_CONN_BUF_DECL       static DbgInf_ConnHistRec_t dbgConnHistBuf[DBGINF_CONN_MAX_NUM_OF_HIST_RECORDS];
#define DBGINF_CONN_TABLE_ENTRY    [DBGINF_DOMAIN_CONN] = { dbgConnHistBuf, DBGINF_CONN_MAX_NUM_OF_HIST_RECORDS, sizeof(DbgInf_ConnHistRec_t) },
#define DBGINF_CONN_ACTIVE_BUF_DECL static DbgInf_ConnActiveRec_t dbgConnActiveBuf[DBGINF_CONN_MAX_NUM_OF_ACTIVE_RECORDS];
#define DBGINF_CONN_ACTIVE_CFG_INIT { dbgConnActiveBuf, DBGINF_CONN_MAX_NUM_OF_ACTIVE_RECORDS, sizeof(DbgInf_ConnActiveRec_t) }
#else
#define DBGINF_CONN_BUF_DECL
#define DBGINF_CONN_TABLE_ENTRY
#define DBGINF_CONN_ACTIVE_BUF_DECL
#define DBGINF_CONN_ACTIVE_CFG_INIT { NULL, 0U, 0U }
#endif

#if DBGINF_EN_ERROR
#define DBGINF_ERROR_BUF_DECL    static uint16_t dbgErrorBuf[DBGINF_ERROR_MAX_NUM_OF_ERROR_RECORDS];
#define DBGINF_ERROR_TABLE_ENTRY [DBGINF_DOMAIN_ERROR] = { dbgErrorBuf, DBGINF_ERROR_MAX_NUM_OF_ERROR_RECORDS, sizeof(DbgInf_ErrorRec_t) },
#else
#define DBGINF_ERROR_BUF_DECL
#define DBGINF_ERROR_TABLE_ENTRY
#endif

#if DBGINF_EN_LOG
#define DBGINF_LOG_BUF_DECL      static DbgInf_LogRec_t dbgLogBuf[DBGINF_LOG_MAX_NUM_OF_RECORDS];
#define DBGINF_LOG_TABLE_ENTRY   [DBGINF_DOMAIN_LOG] = { dbgLogBuf, DBGINF_LOG_MAX_NUM_OF_RECORDS, sizeof(DbgInf_LogRec_t) },
#else
#define DBGINF_LOG_BUF_DECL
#define DBGINF_LOG_TABLE_ENTRY
#endif

DBGINF_SCHED_BUF_DECL
DBGINF_CONN_BUF_DECL
DBGINF_CONN_ACTIVE_BUF_DECL
DBGINF_ERROR_BUF_DECL
DBGINF_LOG_BUF_DECL

// Per-domain cyclic buffer config in flash, indexed by DbgInf_DomainType_t; disabled domains stay {0}.
static const DbgInf_bufCfg_t dbgBufCfgTable[DBGINF_NUM_DOMAINS] =
{
    DBGINF_SCHED_TABLE_ENTRY
    DBGINF_CONN_TABLE_ENTRY
    DBGINF_ERROR_TABLE_ENTRY
    DBGINF_LOG_TABLE_ENTRY
};

// Write-index per domain, indexed like dbgBufCfgTable (separate so that table stays const).
static uint16_t dbgBufIdxTable[DBGINF_NUM_DOMAINS];

// Active-connection slot pool, direct-mapped by connId; no write-index, never cyclic.
static const DbgInf_bufCfg_t dbgConnActiveCfg = DBGINF_CONN_ACTIVE_CFG_INIT;

// Set by DbgInf_app_setAppTaskHandle(); TaskP_Handle matches DbgInf_port_getAppHandle's return type.
static TaskP_Handle dbgAppTaskHandle = NULL;

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/*********************************************************************
 * @fn      DbgInf_copyBuff
 *
 * @brief   Helper: copies whole records from a bufcfg, clamped to whole records
 *
 * @param   pCfg  - bufcfg descriptor
 * @param   pBuf  - destination write position
 * @param   len   - bytes available at pBuf
 *
 * @return  Total bytes written (0 if any input is invalid or buffer unconfigured)
 */
static uint16_t DbgInf_copyBuff(const DbgInf_bufCfg_t *pCfg, uint8_t *pBuf, uint16_t len)
{
    uint16_t written = 0U;
    if ((pBuf != NULL) && (len != 0U) && (pCfg != NULL) && (pCfg->pBuf != NULL) &&
        (pCfg->recSize != 0U))
    {
        uint16_t ringBytes = (uint16_t)pCfg->numRecords * pCfg->recSize;

        // Whole records only, so a decoder never hits a runt tail.
        uint16_t copyLen = Math_MIN(len, ringBytes);
        copyLen -= copyLen % pCfg->recSize;

        (void)memcpy(pBuf, (const uint8_t *)pCfg->pBuf, copyLen);

        written += copyLen;
    }

    return (written);
}

/*********************************************************************
 * @fn      DbgInf_clearBuff
 *
 * @brief   Zero the app-owned cyclic-buffer storage of the given domain.
 *
 * @param   domain - domain whose bufcfg storage to clear
 *
 * @return  None
 */
void DbgInf_clearBuff(DbgInf_DomainType_t domain)
{
    if (domain >= DBGINF_NUM_DOMAINS)
    {
        return;
    }

    const DbgInf_bufCfg_t *pCfg = &dbgBufCfgTable[domain];

    if (pCfg->pBuf != NULL)
    {
        memset(pCfg->pBuf, 0, (uint16_t)pCfg->numRecords * pCfg->recSize);
    }

    DbgInf_ResetIdx(domain);
}

/*********************************************************************
 * @fn      DbgInf_ResetIdx
 *
 * @brief   Reset a domain's cyclic-buffer write-index to 0 (ring contents untouched).
 *
 * @param   domain - domain whose write-index to reset; ignored if out of range
 *
 * @return  None
 */
void DbgInf_ResetIdx(DbgInf_DomainType_t domain)
{
    uint32_t cs;

    if (domain >= DBGINF_NUM_DOMAINS)
    {
        return;
    }

    HAL_ENTER_CRITICAL_SECTION(cs);
    dbgBufIdxTable[domain] = 0U;
    HAL_EXIT_CRITICAL_SECTION(cs);
}

/*********************************************************************
 * @fn      DbgInf_getBuff
 *
 * @brief   Appends a domain's bufcfg records, prefixed with the 2-byte write-index
 *
 * @param   type  - domain whose bufcfg-backed record(s) to append
 * @param   pBuf  - destination write position in the dump buffer
 * @param   len   - bytes available at pBuf (must account for 2-byte idx prefix)
 *
 * @return  Total bytes written (0 if pBuf/len invalid or domain has no buffer)
 */
uint16_t DbgInf_getBuff(DbgInf_DomainType_t type, uint8_t *pBuf, uint16_t len)
{
    uint16_t written = 0U;

    if ((pBuf != NULL) && (len >= sizeof(uint16_t)))
    {
        const DbgInf_bufCfg_t *pCfg = &dbgBufCfgTable[type];

        if (pCfg->pBuf != NULL)
        {
            (void)memcpy(pBuf, &dbgBufIdxTable[type], sizeof(uint16_t));
            written = (uint16_t)(sizeof(uint16_t) +
                       DbgInf_copyBuff(pCfg, pBuf + sizeof(uint16_t), len - sizeof(uint16_t)));
        }
    }

    return (written);
}

/**
 * @brief Adds a record to a domain's cyclic buffer.
 *
 * @param domain    Domain owning the buffer to add to
 * @param Rec       Pointer to the record to copy
 * @return USUCCESS on success, UFAILURE if the domain is unconfigured
 *
 * Write-index comes from dbgBufIdxTable[domain] and advances after each write.
 */

uint8_t DbgInf_AddRec(DbgInf_DomainType_t domain, void *Rec)
{
    uint32_t cs;
    const DbgInf_bufCfg_t *pCfg = &dbgBufCfgTable[domain];

    if ((pCfg->pBuf == NULL) || (pCfg->numRecords == 0U))
    {
        return UFAILURE;
    }

    /* Critical section */
    HAL_ENTER_CRITICAL_SECTION(cs);
    uint16_t offset = (uint16_t)(dbgBufIdxTable[domain] * pCfg->recSize);
    (void)MAP_osal_memcpy(&((uint8_t *)pCfg->pBuf)[offset], Rec, pCfg->recSize);
    dbgBufIdxTable[domain] = (uint16_t)((dbgBufIdxTable[domain] + 1U) % pCfg->numRecords);
    HAL_EXIT_CRITICAL_SECTION(cs);

    return USUCCESS;
}


/**
 * @brief Returns a pointer to a record from a domain's cyclic buffer.
 *
 * @param domain Domain owning the buffer to query
 * @param isPrev false: return pointer to next-write slot (dbgBufIdxTable[domain]);
 *               true: return pointer to most-recently-written slot
 * @return Pointer to the record, or NULL if the domain is unconfigured
 */

void *DbgInf_GetRec(DbgInf_DomainType_t domain, bool isPrev)
{
    const DbgInf_bufCfg_t *pCfg = &dbgBufCfgTable[domain];

    if ((pCfg->pBuf == NULL) || (pCfg->numRecords == 0U))
    {
        return NULL;
    }

    uint16_t index = isPrev ? (uint16_t)((dbgBufIdxTable[domain] + pCfg->numRecords - 1U) % pCfg->numRecords)
                             : dbgBufIdxTable[domain];
    uint16_t offset = (uint16_t)(index * pCfg->recSize);

    return (void *)&((uint8_t *)pCfg->pBuf)[offset];
}

/**
 * @brief Returns a pointer to the active-connection slot for connId (direct-mapped).
 *
 * @param connId LL connection handle; identifies the pool slot
 * @return Pointer to the slot, or NULL if unconfigured or connId is out of range
 */
void *DbgInf_ConnGetActiveSlot(uint16_t connId)
{
    if ((dbgConnActiveCfg.pBuf == NULL) || (connId >= dbgConnActiveCfg.numRecords))
    {
        return NULL;
    }

    return (void *)&((DbgInf_ConnActiveRec_t *)dbgConnActiveCfg.pBuf)[connId];
}

/**
 * @brief Appends the whole active-connection slot pool.
 *
 * @param pBuf - destination write position in the dump buffer
 * @param len  - bytes available at pBuf
 * @return Total bytes written (0 if pBuf/len invalid or the pool is unconfigured)
 */
uint16_t DbgInf_ConnActive_GetBuff(uint8_t *pBuf, uint16_t len)
{
    return DbgInf_copyBuff(&dbgConnActiveCfg, pBuf, len);
}

/**
 * @brief Zero the active-connection slot pool.
 */
void DbgInf_ConnActive_Clear(void)
{
    if (dbgConnActiveCfg.pBuf != NULL)
    {
        memset(dbgConnActiveCfg.pBuf, 0, (uint16_t)dbgConnActiveCfg.numRecords * sizeof(DbgInf_ConnActiveRec_t));
    }
}

/*********************************************************************
 * @fn      DbgInf_app_setAppTaskHandle
 *
 * @brief   Register the calling task as the Health Toolkit "App" task (see debugInfo_config.h).
 *
 * @param   appTaskHandle - the calling task's own FreeRTOS handle
 *
 * @return  None
 */
void DbgInf_app_setAppTaskHandle(TaskHandle_t appTaskHandle)
{
    dbgAppTaskHandle = (TaskP_Handle)appTaskHandle;
}

/*********************************************************************
 * @fn      DbgInf_port_getAppHandle
 *
 * @brief   Overrides the weak default in debugInfo_syshealth.c; returns the app task handle.
 *
 * @return  The app task's handle, or NULL if not yet set.
 */
TaskP_Handle DbgInf_port_getAppHandle(void)
{
    return dbgAppTaskHandle;
}

#endif /* BLE_HEALTH */
