/*
 * Copyright (c) 2025-2026 Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#ifndef ti_drivers_rcl_lrf_LRFLPF4_Access__include
#define ti_drivers_rcl_lrf_LRFLPF4_Access__include

#include <ti/devices/DeviceFamily.h>
#if (DeviceFamily_PARENT != DeviceFamily_PARENT_CC283X)
    #error "This LRFLPF4_Access.h header file is only for CC283X devices!"
#endif

#include <stdint.h>

#include DeviceFamily_constructPath(inc/hw_lrfddbell.h)
#include DeviceFamily_constructPath(inc/hw_memmap.h)
#include DeviceFamily_constructPath(inc/hw_types.h)

/**
 * @brief Acquire hardware semaphore for LRF doorbell RAM access
 *
 * Requests exclusive DBRAM access by asserting LRFDDBELL_O_DBRAMREQ and waits
 * for hardware acknowledgment via LRFDDBELL_O_DBRAMACK. This prevents race
 * conditions between SYSCPU and LRFD modules.
 *
 * @note Must be paired with LRF_accessUnlock() to release the semaphore.
 *       Called from command handler context at highest interrupt priority.
 */
static inline void LRF_accessLock(void)
{
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_DBRAMREQ) = 1U;
    /**
     * Wait for hardware acknowledgment - this is safe and completes quickly.
     * The LRF hardware responds within ~0.1 microseconds.
     */
    while (HWREG(LRFDDBELL_BASE + LRFDDBELL_O_DBRAMACK) == 0U);
}

/**
 * @brief Release hardware semaphore for LRF doorbell RAM access
 *
 * Deasserts LRFDDBELL_O_DBRAMREQ to release DBRAM access, allowing LRFD
 * modules to access the doorbell RAM.
 *
 * @note Must be paired with LRF_accessLock(). Mismatched calls may cause
 *       access conflicts between SYSCPU and LRFD.
 */
static inline void LRF_accessUnlock(void)
{
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_DBRAMREQ) = 0U;
}

/**
 * @brief Initialize DBRAM access protection
 *
 * Clears the hardware semaphore request register (LRFDDBELL_O_DBRAMREQ) to
 * ensure SYSCPU does not hold DBRAM access. Called once at the start of
 * LRF_setupRadio() before any DBRAM accesses occur.
 *
 * Design: All DBRAM accesses are protected by LRF_accessLock/Unlock, regardless
 * of whether the radio is active. This uniform protection is simpler and less
 * error-prone than distinguishing between setup-time and runtime accesses.
 *
 * @note Hardware registers are not guaranteed to be zero after reset.
 *       Explicit initialization prevents stale semaphore state from blocking
 *       LRFD module access to DBRAM.
 */
static inline void LRF_dbramAccessInit(void)
{
    /* Clear hardware semaphore request to ensure clean state. */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_DBRAMREQ) = 0U;
}

#endif /* ti_drivers_rcl_lrf_LRFLPF4_Access__include */