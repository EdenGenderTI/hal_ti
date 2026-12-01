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

/*
 *  ======== LRFLPF4.c ========
 */

#include <stdint.h>
#include <stddef.h>

#include <ti/drivers/rcl/RCL_Scheduler.h>
#include <ti/drivers/rcl/RCL_Command.h>
#include <ti/drivers/rcl/RCL_Feature.h>
#include <ti/drivers/rcl/hal/RCL_Hal.h>

#include <ti/drivers/rcl/LRF.h>
#include <ti/drivers/rcl/lrf/LRFLPF4.h>
#include <ti/drivers/rcl/lrf/LRFLPF4_Access.h>

#include <ti/log/Log.h>

#include <ti/devices/DeviceFamily.h>
#include DeviceFamily_constructPath(inc/hw_lrfddbell.h)
#include DeviceFamily_constructPath(inc/hw_lrfdrfe.h)
#include DeviceFamily_constructPath(inc/hw_memmap.h)
#include DeviceFamily_constructPath(inc/hw_types.h)
#include DeviceFamily_constructPath(inc/dbell_common_fw_regs.h)

/* Static Globals */

uint32_t swParamList[sizeof(LRF_SwParam)/sizeof(uint32_t)];
const size_t swParamListSz = sizeof(LRF_SwParam);

/* Type Definitions */

static struct {
    const LRF_TOPsmImage   *ceeLoaded;
    const LRF_TOPsmImage   *pbeLoaded;
    const LRF_TOPsmImage   *mceLoaded;
    const LRF_TOPsmImage   *rfeLoaded;
    uint16_t                phyFeatures;
} lrfPhyState = {0};

/* Forward Declarations */

static LRF_SetupResult LRF_loadRadioImages(const LRF_Config *lrfConfig, LRF_RadioState lrfState);
static LRF_SetupResult LRF_applyRadioSettings(const LRF_Config *lrfConfig, uint16_t phyFeatures, LRF_RadioState lrfState);
static void LRF_applyTrim(void);

/** Weak definition to allow override: FPGA requires additional settings */
__attribute__((weak)) void LRF_patchSettingsInternal(void);

/* Helper Functions */

static LRF_SetupResult LRF_loadRadioImages(const LRF_Config *lrfConfig, LRF_RadioState lrfState)
{
    LRF_SetupResult result;

    /* Load CEE image if needed */
    if (lrfPhyState.ceeLoaded != lrfConfig->ceeImage || lrfState < RadioState_ImagesLoaded)
    {
        result = LRF_loadImage(lrfConfig->ceeImage, LRFD_CEERAM_BASE);
        if (result != SetupResult_Ok)
        {
            return result;
        }
        lrfPhyState.ceeLoaded = lrfConfig->ceeImage;
    }

    /* Load PBE image if needed */
    if (lrfPhyState.pbeLoaded != lrfConfig->pbeImage || lrfState < RadioState_ImagesLoaded)
    {
        result = LRF_loadImage(lrfConfig->pbeImage, LRFD_PBERAM_BASE);
        if (result != SetupResult_Ok)
        {
            return result;
        }
        lrfPhyState.pbeLoaded = lrfConfig->pbeImage;
    }

    /* Load MCE image if needed */
    if (lrfPhyState.mceLoaded != lrfConfig->mceImage || lrfState < RadioState_ImagesLoaded)
    {
        result = LRF_loadImage(lrfConfig->mceImage, LRFD_MCERAM_BASE);
        if (result != SetupResult_Ok)
        {
            return result;
        }
        lrfPhyState.mceLoaded = lrfConfig->mceImage;
    }

    /* Load RFE image if needed */
    if (lrfPhyState.rfeLoaded != lrfConfig->rfeImage || lrfState < RadioState_ImagesLoaded)
    {
        result = LRF_loadImage(lrfConfig->rfeImage, LRFD_RFERAM_BASE);
        if (result != SetupResult_Ok)
        {
            return result;
        }
        lrfPhyState.rfeLoaded = lrfConfig->rfeImage;
    }

    return SetupResult_Ok;
}

static LRF_SetupResult LRF_applyRadioSettings(const LRF_Config *lrfConfig, uint16_t phyFeatures, LRF_RadioState lrfState)
{
    LRF_ApplySettingsBase includeBase;

    if (lrfState < RadioState_Configured)
    {
        includeBase = LRF_ApplySettings_IncludeBase;
        Log_printf(LogModule_RCL, Log_INFO, "LRF_setupRadio: Performing full setup");
    }
    else
    {
        includeBase = LRF_ApplySettings_NoBase;
        if (phyFeatures != lrfPhyState.phyFeatures)
        {
            Log_printf(LogModule_RCL, Log_INFO, "LRF_setupRadio: Changing PHY features");
        }
    }

    /* Apply settings if needed */
    if (includeBase == LRF_ApplySettings_IncludeBase || phyFeatures != lrfPhyState.phyFeatures)
    {
        LRF_ApplySettingsState settingsState;
        LRF_SetupResult result;

        /* Initialize setup state */
        lrfPhyState.phyFeatures = phyFeatures;
        LRF_initSettingsState(&settingsState, includeBase, phyFeatures);

        /* Apply each config entry */
        uint32_t numEntries = lrfConfig->regConfigList->numEntries;
        for (uint32_t i = 0; i < numEntries; i++)
        {
            LRF_ConfigWord *config = lrfConfig->regConfigList->entries[i];
            result = LRF_applySettings(config, &settingsState, LRF_SETTINGS_BUFFER_UNLIMITED);
            if (result != SetupResult_Ok)
            {
                return result;
            }
        }

        /* Update or overwrite some RF settings to certain registers if necessary */
        LRF_patchSettingsInternal();
    }

    return SetupResult_Ok;
}

/**
 * Manually apply all the trim registers required by the LRF.
 *
 * @NOTE: there has been no FCFG update for LPF4, and the various trim handling functions
 *        have not been implemented yet. This function does the intialization of the trim
 *        registers referring to the lrf.c implementation in the lrfluna repository.
 *
 * link to the lrfluna implementation for reference:
 * https://bitbucket.itg.ti.com/projects/CMCU_CONFW/repos/lrfluna/browse/tc/liblrf/lrf.c#683
 */
static void LRF_applyTrim(void)
{
#include "LRFLPF4_trim.h"
}

/* LRF Common APIs */

/*
 * ======== LRF_setupRadio ========
 */
LRF_SetupResult LRF_setupRadio(const LRF_Config *lrfConfig, uint16_t phyFeatures, LRF_RadioState lrfState)
{
    LRF_SetupResult result;

    /**
     * Initialize DBRAM access protection.
     *
     * This is the first point in the radio command lifecycle where SYSCPU
     * accesses DBRAM. Clear the hardware semaphore request (DBRAMREQ) to
     * ensure a clean baseline before any DBRAM operations begin.
     */
    LRF_dbramAccessInit();

    /* Load radio images */
    result = LRF_loadRadioImages(lrfConfig, lrfState);
    if (result != SetupResult_Ok)
    {
        return result;
    }

    /**
     * Apply radio settings with batch DBRAM access protection.
     * The entire settings application is wrapped in a single lock/unlock
     * pair to hold the hardware semaphore continuously.
     */
    if (lrfConfig->regConfigList != NULL)
    {
        LRF_accessLock();
        {
            result = LRF_applyRadioSettings(lrfConfig, phyFeatures, lrfState);
            if (result != SetupResult_Ok)
            {
                LRF_accessUnlock();
                return result;
            }
        }
        LRF_accessUnlock();
    }

    /* Apply trim */
    LRF_SwParam *swParam = (LRF_SwParam *) swParamList;
    if (swParam->swConfig != NULL)
    {
        LRF_applyTrim();
    }
    else
    {
        return SetupResult_ErrorSwConfig;
    }

    return SetupResult_Ok;
}

/*
 * ======== LRF_imagesNeedUpdate ========
 */
bool LRF_imagesNeedUpdate(const LRF_Config *lrfConfig)
{
    return ((lrfPhyState.pbeLoaded != lrfConfig->pbeImage && lrfConfig->pbeImage != NULL) ||
            (lrfPhyState.mceLoaded != lrfConfig->mceImage && lrfConfig->mceImage != NULL) ||
            (lrfPhyState.rfeLoaded != lrfConfig->rfeImage && lrfConfig->rfeImage != NULL) ||
            (lrfPhyState.ceeLoaded != lrfConfig->ceeImage && lrfConfig->ceeImage != NULL));
}

/*
 * ======== LRF_enable ========
 */
void LRF_enable(void)
{
    /* Enable and initialize the MCE */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ENABLE) |= (1U << LRFDDBELL_ENABLE_MCE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) &= ~(1U << LRFDDBELL_PDREQ_MCE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_INIT) |= (1U << LRFDDBELL_INIT_MCE_S);

    /* Enable and initialize the CEE */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ENABLE) |= (1U << LRFDDBELL_ENABLE_CEE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) &= ~(1U << LRFDDBELL_PDREQ_CEE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_INIT) |= (1U << LRFDDBELL_INIT_CEE_S);

    /* Enable and initialize the RFE */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ENABLE) |= (1U << LRFDDBELL_ENABLE_RFE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) &= ~(1U << LRFDDBELL_PDREQ_RFE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_INIT) |= (1U << LRFDDBELL_INIT_RFE_S);

    /* Enable and initialize the PBE */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ENABLE) |= (1U << LRFDDBELL_ENABLE_PBE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) &= ~(1U << LRFDDBELL_PDREQ_PBE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_INIT) |= (1U << LRFDDBELL_INIT_PBE_S);
}

/*
 * ======== LRF_disable ========
 */
void LRF_disable(void)
{
    /* Request and stop powerdown for each module */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) = (1U << LRFDDBELL_PDREQ_CEE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ENABLE) &= ~(1U << LRFDDBELL_ENABLE_CEE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) = (0U << LRFDDBELL_PDREQ_CEE_S);

    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) = (1U << LRFDDBELL_PDREQ_MCE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ENABLE) &= ~(1U << LRFDDBELL_ENABLE_MCE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) = (0U << LRFDDBELL_PDREQ_MCE_S);

    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) = (1U << LRFDDBELL_PDREQ_RFE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ENABLE) &= ~(1U << LRFDDBELL_ENABLE_RFE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) = (0U << LRFDDBELL_PDREQ_RFE_S);

    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) = (1U << LRFDDBELL_PDREQ_PBE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ENABLE) &= ~(1U << LRFDDBELL_ENABLE_PBE_S);
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_PDREQ) = (0U << LRFDDBELL_PDREQ_PBE_S);
}

/*
 * ======== LRF_powerDown ========
 */
void LRF_powerDown(void)
{
    /* This API seems not used by the SOC devices */
}

/*
 * ======== LRF_waitForTopsmReady ========
 */
void LRF_waitForTopsmReady(void)
{
    /* TOPsm typically finishes booting very quickly */
    while (HWREGH(LRFDDBELL_BASE + DBELL_COMMON_FW_O_CMDSTA) != DBELL_COMMON_FW_CMDSTA_STAT_BOOTDONE)
    {
        /* Wait for TOPsm to finish booting */
    }
}

/*
 * ======== LRF_programFrequency ========
 */
void LRF_programFrequency(uint32_t frequency, bool tx)
{
    (void)frequency;
    (void)tx;
    LRF_accessLock();
    {
        /** NOTE: This is a workaround for initial testing purpose */
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_INLTXIF) = 0x355U;
        HWREGH(LRFD_DBRAM_BASE + DBELL_COMMON_RAM_O_SWRXIF) = 0xFC00;
    }
    LRF_accessUnlock();

    /* additional hacks (remove once programDev is in place) */
    HWREG(LRFDRFE_BASE + LRFDRFE_O_MOD0) = 0x1814;
    HWREG(LRFDRFE_BASE + LRFDRFE_O_MOD2) = 0xDF;
}

/*
 * ======== LRF_enableSynthRefsys ========
 */
uint32_t LRF_enableSynthRefsys(void)
{
    /* Missing feature in LRFD */
    return RCL_Scheduler_getCurrentTime();
}

/*
 * ======== LRF_disableSynthRefsys ========
 */
void LRF_disableSynthRefsys(void)
{
    /* Missing feature in LRFD */
}

/*
 * ======== LRF_rclEnableRadioClocks ========
 */
void LRF_rclEnableRadioClocks(void)
{
    LRF_setRclClockEnable(LRFDDBELL_CLKCTL_DBRAM_M |
                          LRFDDBELL_CLKCTL_MDMRAM_M |
                          LRFDDBELL_CLKCTL_RFERAM_M |
                          LRFDDBELL_CLKCTL_MCERAM_M |
                          LRFDDBELL_CLKCTL_PBERAM_M |
                          LRFDDBELL_CLKCTL_CEERAM_M |
                          LRFDDBELL_CLKCTL_RFE_M |
                          LRFDDBELL_CLKCTL_MDM_M |
                          LRFDDBELL_CLKCTL_PBE_M |
                          LRFDDBELL_CLKCTL_CEE_M);
}

/*
 * ======== LRF_rclDisableRadioClocks ========
 */
void LRF_rclDisableRadioClocks(void)
{
    LRF_clearRclClockEnable(LRFDDBELL_CLKCTL_DBRAM_M |
                            LRFDDBELL_CLKCTL_MDMRAM_M |
                            LRFDDBELL_CLKCTL_RFERAM_M |
                            LRFDDBELL_CLKCTL_MCERAM_M |
                            LRFDDBELL_CLKCTL_PBERAM_M |
                            LRFDDBELL_CLKCTL_CEERAM_M |
                            LRFDDBELL_CLKCTL_RFE_M |
                            LRFDDBELL_CLKCTL_MDM_M |
                            LRFDDBELL_CLKCTL_PBE_M |
                            LRFDDBELL_CLKCTL_CEE_M);
}

/*
 * ======== LRF_programTxPower ========
 */
LRF_TxPowerResult LRF_programTxPower(LRF_TxPowerTable_Index powerLevel, uint32_t rfFreq)
{
    (void)powerLevel;
    (void)rfFreq;
    return TxPowerResult_Ok;
}

/*
 * ======== LRF_readMaxRssi ========
 */
int8_t LRF_readMaxRssi(void)
{
    return 0xFF;
}

/*
 * ======== LRF_initializeMaxRssi ========
 */
void LRF_initializeMaxRssi(int8_t initRssi)
{
    (void)initRssi;
}

/*
 * ======== LRF_enableCoexGrant ========
 */
void LRF_enableCoexGrant(void)
{
}

/*
 * ======== LRF_disableCoexGrant ========
 */
void LRF_disableCoexGrant(void)
{
}

/*
 * ======== LRF_deassertCoexRequest ========
 */
void LRF_deassertCoexRequest(void)
{
}

/*
 * ======== LRF_enableTemperatureMonitoring ========
 */
void LRF_enableTemperatureMonitoring(void)
{
}

/*
 * ======== LRF_disableTemperatureMonitoring ========
 */
void LRF_disableTemperatureMonitoring(void)
{
}

/*
 * ======== LRF_updateTemperatureCompensation ========
 */
void LRF_updateTemperatureCompensation(uint32_t rfFrequency, bool tx)
{
    (void)rfFrequency;
    (void)tx;
}

/*
 * ======== LRF_getLastTrimTemperature ========
 */
int16_t LRF_getLastTrimTemperature(void)
{
    return 0;
}

/*
 * ======== LRF_programTemperatureCompensatedTxPower ========
 */
void LRF_programTemperatureCompensatedTxPower(void)
{
}

/*
 * ======== LRF_readRssi ========
 */
int8_t LRF_readRssi(void)
{
    return 0xFF;
}
