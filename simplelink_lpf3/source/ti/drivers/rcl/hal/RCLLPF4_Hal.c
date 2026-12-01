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
 *  ======== RCLLPF4_Hal.c ========
 */

#include <stdint.h>
#include <ti/drivers/dpl/HwiP.h>
#include <ti/drivers/Power.h>
#include <ti/drivers/rcl/hal/RCL_Hal.h>
#include <ti/drivers/rcl/LRF.h>
#include <ti/log/Log.h>

#include <ti/devices/DeviceFamily.h>
#include DeviceFamily_constructPath(inc/hw_types.h)
#include DeviceFamily_constructPath(inc/hw_memmap.h)
#include DeviceFamily_constructPath(inc/hw_ints.h)
#include DeviceFamily_constructPath(inc/hw_lrfddbell.h)
#include DeviceFamily_constructPath(inc/hw_prcmull.h)
#include DeviceFamily_constructPath(driverlib/lrfd.h)
#include DeviceFamily_constructPath(driverlib/systimer.h)
#include DeviceFamily_constructPath(driverlib/evtsvt.h)

/* Type Definitions */

enum {
    SYSTIM_CH3_SETUP = 1, /* Early start, to kick off setup */
    SYSTIM_CH3_START = 2, /* Start event to radio */
    SYSTIM_CH3_STOP  = 3, /* Hard stop time */
} channel3usage = SYSTIM_CH3_SETUP;

enum {
    SYSTIMER_CHANNEL_CH3 = 3U, /* SYSTIMER channel number 3: multiple purpose, including setup, radio start and hard-stop event*/
    SYSTIMER_CHANNEL_CH4 = 4U, /* SYSTIMER channel number 4: graceful stop event */
    SYSTIMER_CHANNEL_CH5 = 5U, /* SYSTIMER channel number 5: capture timestamp of sync found */
};

/* Forward Declarations */

static void RCL_Hal_enableSystimCh3Irq(void);
static void RCL_Hal_disableSystimCh3Irq(void);
static void RCL_Hal_cancelLrfdSystim0(void);
static void RCL_Hal_systimISR(uintptr_t a);

#ifndef SOCFPGA
static int RCL_Hal_powerPostNotifyFxn(unsigned int eventType, uintptr_t eventArg, uintptr_t clientArg);
#endif

/* Static Globals */

static volatile uint32_t systimEvents = 0U;

#ifndef SOCFPGA
static Power_NotifyObj powerAwakeStandbyObj;
static Power_NotifyObj powerEnterStandbyObj;
#endif

static HwiP_Struct schedHwi;
void (*halSchedFsmCb)(void) = NULL;

static HwiP_Struct dispatchHwi;
void (*halDispatchFsmCb)(void) = NULL;

static HwiP_Struct commandHwi;
void (*halCommandFsmCb)(void) = NULL;

static HwiP_Struct systimerCh3Hwi;
static HwiP_Struct systimerCh4Hwi;

static void RF_schedHwi(uintptr_t a)
{
    (void) a;
    if (halSchedFsmCb != NULL)
    {
        halSchedFsmCb();
    }
}

static void RF_dispatchHwi(uintptr_t a)
{
    (void) a;
    if (halDispatchFsmCb != NULL)
    {
        halDispatchFsmCb();
    }
}

static void RF_commandHwi(uintptr_t a)
{
    (void) a;
    if (halCommandFsmCb != NULL)
    {
        halCommandFsmCb();
    }
}

/* HAL Implementations */

void RCL_Hal_initFsm(void (*dispatchFsmCb)(void), void (*schedFsmCb)(void), void (*commandFsmCb)(void))
{
    HwiP_Params hp;
    HwiP_Params_init(&hp);

    hp.priority = INT_PRI_LEVEL4;
    (void) HwiP_construct(&schedHwi, INT_CPUIRQ4, RF_schedHwi, &hp);

    hp.priority = INT_PRI_LEVEL2;
    (void) HwiP_construct(&dispatchHwi, INT_LRFD_IRQ1, RF_dispatchHwi,  &hp);

    hp.priority = INT_PRI_LEVEL1;
    (void) HwiP_construct(&commandHwi, INT_LRFD_IRQ0, RF_commandHwi,  &hp);

    halDispatchFsmCb = dispatchFsmCb;
    halSchedFsmCb = schedFsmCb;
    halCommandFsmCb = commandFsmCb;

    /* Clear the past SYSTIM events if any to avoid any stale state from previous run */
    systimEvents = 0U;

    hp.priority = INT_PRI_LEVEL1;
    (void) HwiP_construct(&systimerCh3Hwi, INT_CPUIRQ3, RCL_Hal_systimISR, &hp);
    /* Route SYSTIM:CH3 event to CPUIRQ3, triggering RCL_Hal_systimISR for radio setup, start, and hard-stop */
    EVTSVTConfigureEvent(EVTSVT_O_CPUIRQ3SEL, EVTSVT_CPUIRQ3SEL_PUBID_SYSTIM3);

    hp.priority = INT_PRI_LEVEL1;
    (void) HwiP_construct(&systimerCh4Hwi, INT_CPUIRQ2, RCL_Hal_systimISR, &hp);
    /* Route SYSTIM:CH4 event to CPUIRQ2, triggering RCL_Hal_systimISR for handling the radio graceful-stop */
    EVTSVTConfigureEvent(EVTSVT_O_CPUIRQ2SEL, EVTSVT_CPUIRQ2SEL_PUBID_SYSTIM4);
}

void RCL_Hal_triggerCommandFsm(void)
{
    /* Software trig command IRQ */
    HwiP_post(INT_LRFD_IRQ0);
}

void RCL_Hal_triggerDispatchFsm(void)
{
    /* Software trig dispatch IRQ */
    HwiP_post(INT_LRFD_IRQ1);
}

void RCL_Hal_triggerSchedulerFsm(void)
{
    /* Software schedule IRQ */
    HwiP_post(INT_CPUIRQ4);
}

uint32_t RCL_Hal_getCommandIfgReg(void)
{
    /* Using masked interrupt */
    uint32_t dbellIrq = HWREG(LRFDDBELL_BASE + LRFDDBELL_O_MIS0);
    /* Clear interrupts (unmasked only) */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ICLR0) = dbellIrq;

    return dbellIrq;
}

uint32_t RCL_Hal_getDispatchIfgReg(void)
{
    /* Using masked interrupt */
    uint32_t dbellIrq = HWREG(LRFDDBELL_BASE + LRFDDBELL_O_MIS1);
    /* Clear interrupts (unmasked only) */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ICLR1) = dbellIrq;

    return dbellIrq;
}

uint32_t RCL_Hal_getCurrentTime(void)
{
    return SysTimerGetTime250Ns();
}

static void RCL_Hal_enableSystimCh3Irq(void)
{
    SysTimerEnableInterrupt(SYSTIMER_CHANNEL_CH3);
}

static void RCL_Hal_disableSystimCh3Irq(void)
{
    SysTimerDisableInterrupt(SYSTIMER_CHANNEL_CH3);
}

void RCL_Hal_enableSetupTimeIrq(void)
{
    RCL_Hal_enableSystimCh3Irq();
}

void RCL_Hal_enableGracefulStopTimeIrq(void)
{
    SysTimerEnableInterrupt(SYSTIMER_CHANNEL_CH4);
}

void RCL_Hal_enableHardStopTimeIrq(void)
{
    RCL_Hal_enableSystimCh3Irq();
}

void RCL_Hal_disableHardStopTimeIrq(void)
{
    RCL_Hal_disableSystimCh3Irq();
}

void RCL_Hal_setupSetupTime(uint32_t time)
{
    channel3usage = SYSTIM_CH3_SETUP;

    /* Configure SysTimer channel 3 for 250ns time resolution, and set it in idle mode.
     * It will change to compare mode, when a compare value is written below.
     */
    SysTimerSetChannelConfig(SYSTIMER_CHANNEL_CH3, SYSTIMER_CONFIG_MODE_IDLE | SYSTIMER_CONFIG_RESOLUTION_250NS);
    SysTimerSetCompareValue(SYSTIMER_CHANNEL_CH3, time);
    /* Enable the radio setup time interrupt */
    RCL_Hal_enableSetupTimeIrq();
}

void RCL_Hal_setupStartTime(uint32_t time)
{
    channel3usage = SYSTIM_CH3_START;

    /* Configure SysTimer channel 3 for 250ns time resolution, and set it in idle mode.
     * It will change to compare mode, when a compare value is written below.
     */
    SysTimerSetChannelConfig(SYSTIMER_CHANNEL_CH3, SYSTIMER_CONFIG_MODE_IDLE | SYSTIMER_CONFIG_RESOLUTION_250NS);
    SysTimerSetCompareValue(SYSTIMER_CHANNEL_CH3, time);
    /* Enable the radio start time interrupt */
    RCL_Hal_enableSystimCh3Irq();
}

void RCL_Hal_setupHardStopTime(uint32_t time)
{
    channel3usage = SYSTIM_CH3_STOP;

    /* Configure SysTimer channel 3 for 250ns time resolution, and set it in idle mode.
     * It will change to compare mode, when a compare value is written below.
     */
    SysTimerSetChannelConfig(SYSTIMER_CHANNEL_CH3, SYSTIMER_CONFIG_MODE_IDLE | SYSTIMER_CONFIG_RESOLUTION_250NS);
    SysTimerSetCompareValue(SYSTIMER_CHANNEL_CH3, time);
    /* Interrupt is not always needed, as event will be handled by LRF */
}

void RCL_Hal_setupGracefulStopTime(uint32_t time)
{
    /* Clear any pending interrupt */
    SysTimerClearInterrupt(SYSTIMER_CHANNEL_CH4);

    /* Configure channel 4 for graceful stop */
    SysTimerSetChannelConfig(SYSTIMER_CHANNEL_CH4, SYSTIMER_CONFIG_MODE_IDLE | SYSTIMER_CONFIG_RESOLUTION_250NS);
    SysTimerSetCompareValue(SYSTIMER_CHANNEL_CH4, time);
}

void RCL_Hal_setupSyncFoundCap(void)
{
    /* LRF_EventSystim2 (sync found) - LRFDDBELL_MIS0_MCE0/LRFDDBELL_MIS0_RFE0 (MCE0 instead of SYSTIM in CC283x)
       When a sync is found, LRF loads SYSTIM2 which is available as an interrupt source for RCL
       For HDT it may be LRFDDBELL_MIS0_PBE0 */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_IMASK0) = LRFDDBELL_IMASK0_MCE0;

    /* Output this event to Systimer using LRFDDBELL_SYSTIMOEV_SRC2_MCE0, set LRFDDBELL_O_SYSTIMOEV */
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_SYSTIMOEV) = LRFDDBELL_SYSTIMOEV_SRC2_MCE0;

    /* SYSTIM channel 5 uses srat_ievent(0) as repeated capture trigger */
    SysTimerSetChannelConfig(SYSTIMER_CHANNEL_CH5, SYSTIMER_CONFIG_MODE_CONTINUOUS_CAPTURE | SYSTIMER_CONFIG_TRIGGER_RISING | SYSTIMER_CONFIG_RESOLUTION_250NS);
}

static void RCL_Hal_cancelLrfdSystim0(void)
{
    /* Configure SYSTIM channel 3 for 250ns time resolution, and set it in idle mode. */
    SysTimerSetChannelConfig(SYSTIMER_CHANNEL_CH3, SYSTIMER_CONFIG_MODE_IDLE | SYSTIMER_CONFIG_RESOLUTION_250NS);
    RCL_Hal_disableSystimCh3Irq();
}

void RCL_Hal_cancelSetupTime(void)
{
    RCL_Hal_cancelLrfdSystim0();
}

void RCL_Hal_cancelStartTime(void)
{
    RCL_Hal_cancelLrfdSystim0();
}

void RCL_Hal_cancelHardStopTime(void)
{
    RCL_Hal_cancelLrfdSystim0();
}

void RCL_Hal_cancelGracefulStopTime(void)
{
    /* Configure SYSTIM channel 4 for 250ns time resolution, and set it in idle mode. */
    SysTimerSetCompareValue(SYSTIMER_CHANNEL_CH4, 0);
    SysTimerSetChannelConfig(SYSTIMER_CHANNEL_CH4, SYSTIMER_CONFIG_MODE_IDLE | SYSTIMER_CONFIG_RESOLUTION_250NS);
    SysTimerDisableInterrupt(SYSTIMER_CHANNEL_CH4);
    SysTimerClearInterrupt(SYSTIMER_CHANNEL_CH4);
}

void RCL_Hal_enableClkBuffer(void)
{
    /**
     * [WORKAROUND] Set the PRCMULL:SPARE0[1] to enable HFOSC clock to LRF RXTX
     * It is uncertain whether it should be the power driver or RCL to enable this clock.
     * As a temporary workaround, we enable this clock from the RCL_open. In theory, this
     * clock only needs to be enabled before performing any RF opeartion. It does no harm
     * to enable it in an early manner from the functional perspective.
     *
     * [NOTE]       Set the PRCMULL:SPARE0[1] to enable the clock instead of clearing it. The
     *              doc-release needs to be updated to correct the documentation!
     */
    HWREG(PRCMULL_BASE + PRCMULL_O_SPARE0) = (HWREG(PRCMULL_BASE + PRCMULL_O_SPARE0) & ~PRCMULL_SPARE0_CLK2RXTX_M) | (0x2U);
}

static void RCL_Hal_systimISR(uintptr_t a)
{
    (void)a;

    /* Read pending events once */
    uint32_t newEvents = HWREG(SYSTIM_BASE + SYSTIM_O_MIS);

    /* Only CH3 (CPUIRQ3) and CH4 (CPUIRQ2) are routed to this ISR */
    newEvents &= (SYSTIM_MIS_CH3_M | SYSTIM_MIS_CH4_M);
    if (newEvents != 0U)
    {
        /* Clear only the bits we observed, so a freshly-arrived bit (if any) re-asserts the CPUIRQ2 or CPUIRQ3 */
        HWREG(SYSTIM_BASE + SYSTIM_O_ICLR)  = newEvents;
        HWREG(SYSTIM_BASE + SYSTIM_O_IMCLR) = newEvents;

        systimEvents |= newEvents;
        Log_printf(LogModule_RCL, Log_VERBOSE, "RCL_Hal_systimISR: unhandled events: 0x%08X", systimEvents);

        RCL_Hal_triggerCommandFsm();
    }
}

HalTimerEvent RCL_Hal_checkClearTimerCompare(void)
{
    HalTimerEvent event = HAL_TIMER_EVT_NONE;

    /* Start or hard-stop takes priority, meaning hard-stop takes priority over graceful. */
    if (systimEvents & (1U << SYSTIMER_CHANNEL_CH3))
    {
        /* Clear the interrupt */
        SysTimerClearInterrupt(SYSTIMER_CHANNEL_CH3);
        SysTimerDisableInterrupt(SYSTIMER_CHANNEL_CH3);

        /* Determine event type based on channel usage */
        switch (channel3usage)
        {
            case SYSTIM_CH3_SETUP:
                event = HAL_TIMER_EVT_SETUP;
                break;
            case SYSTIM_CH3_START:
                event = HAL_TIMER_EVT_START;
                break;
            case SYSTIM_CH3_STOP:
                event = HAL_TIMER_EVT_HARD_STOP;
                break;
            default:
                break;
        }
    }
    else if (systimEvents & (1U << SYSTIMER_CHANNEL_CH4))
    {
        SysTimerClearInterrupt(SYSTIMER_CHANNEL_CH4);
        SysTimerDisableInterrupt(SYSTIMER_CHANNEL_CH4);
        event = HAL_TIMER_EVT_GRACEFUL_STOP;
    }
    else
    {
        /* Do nothing */
    }

    systimEvents = 0; /* Clear stored events after processing */
    return event;
}

void RCL_Hal_initDispatchRadioInterrupts(uint32_t mask)
{
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ICLR1) = UINT32_MAX;
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_IMASK1) = mask;
}

void RCL_Hal_enableCommandRadioInterrupt(uint32_t mask)
{
    uint32_t imask0 = HWREG(LRFDDBELL_BASE + LRFDDBELL_O_IMASK0);
    imask0 |= mask;
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_IMASK0) = imask0;
}

void RCL_Hal_clearCommandRadioInterrupt(uint32_t mask)
{
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ICLR0) = mask;
}

void RCL_Hal_disableCommandRadioInterrupt(uint32_t mask)
{
    uint32_t imask0 = HWREG(LRFDDBELL_BASE + LRFDDBELL_O_IMASK0);
    imask0 &= ~mask;
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_IMASK0) = imask0;
}

void RCL_Hal_disableAllCommandRadioInterrupts(void)
{
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_IMASK0) = 0U;
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ICLR0) = UINT32_MAX;
}

void RCL_Hal_disableAllDispatchRadioInterrupts(void)
{
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_IMASK1) = 0U;
    HWREG(LRFDDBELL_BASE + LRFDDBELL_O_ICLR1) = UINT32_MAX;
}

void RCL_Hal_setRclClockEnable(uint16_t mask)
{
    uintptr_t key = HwiP_disable();
    LRFDSetClockDependency(mask, LRFD_CLK_DEP_RCL);
    HwiP_restore(key);
}

void RCL_Hal_clearRclClockEnable(uint16_t mask)
{
    uintptr_t key = HwiP_disable();
    LRFDReleaseClockDependency(mask, LRFD_CLK_DEP_RCL);
    HwiP_restore(key);
}

void RCL_Hal_clearHardStopTimerEvent(void)
{
    /* TODO: implement if needed */
}

#ifndef SOCFPGA
static int RCL_Hal_powerPostNotifyFxn(unsigned int eventType, uintptr_t eventArg, uintptr_t clientArg)
{
    (void) eventArg;

    void (*rclPowerNotify)(RCL_PowerEvent) = (void (*)(RCL_PowerEvent)) clientArg;

    if (rclPowerNotify != NULL)
    {
        if (eventType == PowerLPF4_AWAKE_STANDBY)
        {
            rclPowerNotify(RCL_POWER_STANDBY_AWAKE);
        }
        else if (eventType == PowerLPF4_ENTERING_STANDBY)
        {
            rclPowerNotify(RCL_POWER_STANDBY_ENTER);
        }
    }
    return (Power_NOTIFYDONE);
}
#endif

void RCL_Hal_powerSetStandbyConstraint(void)
{
    /* Note: The power driver requires that setting and releasing constraints come in pairs */
#ifndef SOCFPGA /* FPGA doesn't support standby */
    Power_setConstraint(PowerLPF4_DISALLOW_STANDBY);
    Log_printf(LogModule_RCL, Log_INFO, "RCL_Hal_powerSetStandbyConstraint: Power constraints set");
#endif
}

void RCL_Hal_powerReleaseStandbyConstraint(void)
{
    /* Note: The power driver requires that setting and releasing constraints come in pairs */
#ifndef SOCFPGA /* FPGA doesn't support standby */
    Power_releaseConstraint(PowerLPF4_DISALLOW_STANDBY);
    Log_printf(LogModule_RCL, Log_INFO, "RCL_Hal_powerReleaseStandbyConstraint: Power constraints released");
#endif
}

void RCL_Hal_powerOpen(void (*rclPowerNotifyFunction)(RCL_PowerEvent))
{
#ifndef SOCFPGA
   /* Register power notification functions */
    Power_registerNotify(&powerEnterStandbyObj, PowerLPF4_ENTERING_STANDBY, RCL_Hal_powerPostNotifyFxn, (uintptr_t)rclPowerNotifyFunction);
    Power_registerNotify(&powerAwakeStandbyObj, PowerLPF4_AWAKE_STANDBY, RCL_Hal_powerPostNotifyFxn, (uintptr_t)rclPowerNotifyFunction);
#endif
}

void RCL_Hal_powerClose(void)
{
#ifndef SOCFPGA
    /* Unregister power notification objects */
    Power_unregisterNotify(&powerEnterStandbyObj);
    Power_unregisterNotify(&powerAwakeStandbyObj);
#endif
}

void RCL_Hal_powerSetSwTcxoUpdateConstraint(void)
{
}

void RCL_Hal_powerReleaseSwTcxoUpdateConstraint(void)
{
}

void RCL_Hal_temperatureInit(void)
{
}

__attribute__((weak)) int16_t RCL_Hal_getTemperature(void)
{
    return 25; /* Placeholder, should return actual temperature */
}

__attribute__((weak)) uint16_t RCL_Hal_getVddsVoltage(void)
{
    return 0; /* Placeholder, should return actual VDDS voltage */
}

uint32_t RCL_Hal_getHfxtRatio(void)
{
    return 0; /* Placeholder, should return actual HFXT ratio */
}

uint32_t RCL_Hal_getHfxtRatioDefault(void)
{
    return 0; /* Placeholder, should return actual default HFXT ratio */
}

void RCL_Hal_setTemperatureNotification(int16_t currentTemperature, uint16_t temperatureRange, void (*rclTemperatureNotify)(int16_t))
{
    (void) currentTemperature;
    (void) temperatureRange;
    (void) rclTemperatureNotify;
}

void RCL_Hal_stopTemperatureNotification(void)
{
}
