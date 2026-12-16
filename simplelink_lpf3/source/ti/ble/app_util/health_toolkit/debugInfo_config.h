/******************************************************************************

@file  debugInfo_config.h

@brief App-owned record storage config and compile-time domain enable flags for the Health Toolkit Debug Info.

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

#ifndef DEBUGINFO_CONFIG_H
#define DEBUGINFO_CONFIG_H

#ifdef __cplusplus
extern "C"
{
#endif

/*********************************************************************
 * INCLUDES
 *********************************************************************/
#include <FreeRTOS.h>
#include <task.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef BLE_HEALTH

#include <ti/ble/stack_util/health_toolkit/debugInfo.h>

/*********************************************************************
 * COMPILE-TIME DOMAIN ENABLE FLAGS
 *********************************************************************/

/* Fallbacks for non-SysConfig builds; SysConfig emits the real -DDBGINF_EN_* values. */
#ifndef DBGINF_EN_SCHED
#define DBGINF_EN_SCHED      1
#endif
#ifndef DBGINF_EN_CONN
#define DBGINF_EN_CONN       1
#endif
#ifndef DBGINF_EN_ERROR
#define DBGINF_EN_ERROR      1
#endif
#ifndef DBGINF_EN_HOST
#define DBGINF_EN_HOST       1
#endif
#ifndef DBGINF_EN_SYS_HEALTH
#define DBGINF_EN_SYS_HEALTH 1
#endif
#ifndef DBGINF_EN_LOG
#define DBGINF_EN_LOG        0
#endif

/*********************************************************************
 * DBGINF_INIT_DOMAINS
 *********************************************************************/

/* DbgInf_init() bitmap; SysConfig emits it directly, this fallback derives it from DBGINF_EN_*. */
#ifndef DBGINF_INIT_DOMAINS
#define DBGINF_INIT_DOMAINS ( \
    (DBGINF_EN_SCHED      ? DBGINF_DOMAIN_SCHEDULER_BM  : 0) | \
    (DBGINF_EN_CONN       ? DBGINF_DOMAIN_CONNECTION_BM : 0) | \
    (DBGINF_EN_ERROR      ? DBGINF_DOMAIN_ERROR_BM      : 0) | \
    (DBGINF_EN_HOST       ? DBGINF_DOMAIN_HOST_BM       : 0) | \
    (DBGINF_EN_SYS_HEALTH ? DBGINF_DOMAIN_SYS_HEALTH_BM : 0) | \
    (DBGINF_EN_LOG        ? DBGINF_DOMAIN_LOG_BM        : 0) \
)
#endif

/*********************************************************************
 * FUNCTION PROTOTYPES
 *********************************************************************/

/**
 * @brief Copy a domain's app-owned record buffers (SCHEDULER, CONN, ERROR, LOG) into pDst.
 *
 * @param domain  domain whose buffers to retrieve
 * @param pDst    caller-owned destination buffer
 * @param maxSize size in bytes of pDst; needs numRecords * recSize per record type
 * @param pCopied (out) total bytes actually written; may be NULL
 * @return true if at least one record type was copied, false if the domain has no app
 *         buffers, pDst is NULL, or maxSize is too small for any record type
 */
bool DbgInf_GetDomainData(DbgInf_DomainType_t domain,
                          void *pDst,
                          size_t maxSize,
                          size_t *pCopied);

/**
 * @brief Register the calling task as the Health Toolkit "App" task for SysHealth stack reporting.
 *
 * @param appTaskHandle the calling task's own FreeRTOS handle
 */
void DbgInf_app_setAppTaskHandle(TaskHandle_t appTaskHandle);

#else /* !BLE_HEALTH */

/*********************************************************************
 * NO-OP STUBS
 *********************************************************************/

/* Callers can use these unconditionally, without #ifdef BLE_HEALTH. */

/* No SysConfig-emitted bitmap when the feature is off. */
#ifndef DBGINF_INIT_DOMAINS
#define DBGINF_INIT_DOMAINS 0
#endif

static inline void DbgInf_app_setAppTaskHandle(TaskHandle_t appTaskHandle)
{
    (void)appTaskHandle;
}

#endif /* BLE_HEALTH */

#ifdef __cplusplus
}
#endif

#endif /* DEBUGINFO_CONFIG_H */
