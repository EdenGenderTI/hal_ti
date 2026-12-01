/*
 * Copyright (c) 2021-2025, Texas Instruments Incorporated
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
 *  ======== RCL_Lite.c ========
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include <ti/drivers/rcl/hal/RCL_Hal.h>
#include <ti/drivers/rcl/RCL_Command.h>
#include <ti/drivers/rcl/RCL_Lite.h>
#include <ti/drivers/rcl/LRF.h>
#include <ti/drivers/rcl/RCL_Scheduler.h>
#include <ti/drivers/rcl/RCL_Debug.h>

#include <ti/drivers/dpl/HwiP.h>

#include <ti/log/Log.h>

#define RCL_LITE_SCHEDULE_MARGIN RCL_SCHEDULER_SYSTIM_US(185)

/*
 *  ======== RCL_Lite_CommandHwi ========
 */
void RCL_Lite_CommandHwi(void)
{
    RCL_Command *cmd = rclSchedulerState.currCmd;

    if (cmd == NULL)
    {
        return;
    }

    /*** 1. Get events */
    /* 1a. Posted RCL events */
    RCL_Events rclEventsIn = rclSchedulerState.postedRclEvents;
    RCL_Events rclEventsOut = RCL_EventNone;
    rclSchedulerState.postedRclEvents = RCL_EventNone;

    /* 1b. Timer events mapped to RCL events */
    HalTimerEvent timerEvt = RCL_Hal_checkClearTimerCompare();
    switch (timerEvt)
    {
        case HAL_TIMER_EVT_SETUP:
            rclEventsIn.setup = 1;
            break;
        case HAL_TIMER_EVT_START:
            rclEventsIn.timerStart = 1;
            break;
        case HAL_TIMER_EVT_HARD_STOP:
            rclEventsIn.hardStop = 1;
            break;
        case HAL_TIMER_EVT_GRACEFUL_STOP:
            rclEventsIn.gracefulStop = 1;
            break;
        default:
            break;
    }

    /* 1c. Hardware LRF events */
    LRF_Events lrfEvents = {.value = RCL_Hal_getCommandIfgReg()};

    Log_printf(LogModule_RCL, Log_VERBOSE, "RCL_Lite_CommandHwi: Command input events RCL: 0x%08X; LRF: 0x%08X", rclEventsIn.value, lrfEvents.value);

    /*** 2. Handle stop or setup event (either from timer or posted SW event) */
    /* Hardstop immediately, graceful is up to the handler */
    if ((rclEventsIn.gracefulStop != 0U) || (rclEventsIn.hardStop != 0U) || (rclEventsIn.descheduleStop != 0U))
    {
        /* If not started yet, just cancel timer and increment status to
         * finished; bypasses handler later */
        if (cmd->status == RCL_CommandStatus_Scheduled)
        {
            RCL_Hal_cancelSetupTime();
            if (rclEventsIn.hardStop != 0U)
            {
                rclSchedulerState.descheduleReason = rclSchedulerState.hardStopInfo.stopReason;
            }
            else if (rclEventsIn.gracefulStop != 0U)
            {
                rclSchedulerState.descheduleReason = rclSchedulerState.gracefulStopInfo.stopReason;
            }
            else
            {
                /* The event is descheduleStop - source already set */
            }
            cmd->status = RCL_Scheduler_findStopStatus(RCL_StopType_DescheduleOnly);
            /* This codepath skips the handler call below which is normally responsible for setting
             * this (see comment above). These eventsOut are stored into deferredEvents and eventually
             * trigger a callback to the client telling them about the requested stop on this command.
             */
            rclEventsOut.lastCmdDone = 1;
        }
        else /* Command started, handle hardStop here */
        {
            if (rclEventsIn.hardStop != 0U)
            {
                LRF_hardStop();
            }
        }
    }

    /*** 3. Invoke handler FSM with new events */
    Log_printf(LogModule_RCL, Log_VERBOSE, "RCL_Lite_CommandHwi: Handling 0x%04X; state 0x%02X", cmd->cmdId, cmd->status);
    Log_printf(LogModule_RCL, Log_VERBOSE, "RCL_Lite_CommandHwi: RCL in: %08X, LRF in: 0x%08X", rclEventsIn.value, lrfEvents.value);
    if (cmd->status >= RCL_CommandStatus_Scheduled && cmd->status < RCL_CommandStatus_Finished)
    {
        rclEventsOut = cmd->runtime.handler(cmd, lrfEvents, rclEventsIn);
    }
    Log_printf(LogModule_RCL, Log_VERBOSE, "RCL_Lite_CommandHwi: RCL out: 0x%08X", rclEventsOut.value);

    /*** 4. If the command was caused to start now, configure end timeouts */
    if (rclEventsOut.cmdStarted != 0U)
    {
        RCL_StopType immediateStop = RCL_Scheduler_setStopTimes();
        if (immediateStop != RCL_StopType_None)
        {
            (void) RCL_Lite_Command_stop(immediateStop);
        }
    }

    /*** 5. If events, do callbacks */
    RCL_Events rclCallbackEvents = { .value = rclEventsOut.value & cmd->runtime.rclCallbackMask.value };
    LRF_Events lrfCallbackEvents = { .value = lrfEvents.value & cmd->runtime.lrfCallbackMask.value };
    if ((rclCallbackEvents.value != 0U || lrfCallbackEvents.value != 0U) &&
        (cmd->runtime.callback != NULL))
    {
        cmd->runtime.callback(cmd, lrfCallbackEvents, rclCallbackEvents);
    }

    /*** 6. If finished, clean up */
    if (cmd->status >= RCL_CommandStatus_Finished)
    {
        Log_printf(LogModule_RCL, Log_VERBOSE, "RCL_Lite_CommandHwi: Done. Status 0x%02X", cmd->status);
        /* Stop any timer events still active */
        RCL_Hal_cancelGracefulStopTime();
        RCL_Hal_cancelHardStopTime();
        /* Disable and clear any pending interrupts on command ISR */
        RCL_Hal_disableAllCommandRadioInterrupts();
        /* Clear global scheduler state */
        rclSchedulerState = (RCL_SchedulerState) {0};
    }
}

/*
 *  ======== RCL_Lite_Command_start ========
 */
void RCL_Lite_Command_start(RCL_Command_Handle c)
{
    RCL_Command *cmd = (RCL_Command *)c;
    RCL_Debug_assert(cmd->status == RCL_CommandStatus_Idle);

    /* Try to submit */
    if (rclSchedulerState.currCmd == NULL)
    {
        rclSchedulerState.currCmd = cmd;
        cmd->status = RCL_CommandStatus_Scheduled;
        /* Enable interrupts needed for callbacks */
        RCL_Hal_enableCommandRadioInterrupt(cmd->runtime.lrfCallbackMask.value);
        /* Check scheduling */
        if (rclSchedulerState.currCmd->scheduling == RCL_Schedule_Now)
        {
            /* Trigger immediate start */
            (void) RCL_Scheduler_postEvent(cmd, RCL_EventSetup);
        }
        else
        {
            /* Program start time, but do not enable interrupt yet */
            uint32_t programmedStartTime = rclSchedulerState.currCmd->timing.absStartTime - RCL_LITE_SCHEDULE_MARGIN;
            uintptr_t key = HwiP_disable();
            RCL_Hal_setupSetupTime(programmedStartTime);
            if (!RCL_Scheduler_isLater(RCL_Scheduler_getCurrentTime(), programmedStartTime))
            {
                /* Start time is in the past  */
                if (rclSchedulerState.currCmd->allowDelay)
                {
                    /* Start immediately */
                    RCL_Hal_cancelSetupTime();

                    /* Trigger immediate start */
                    (void) RCL_Scheduler_postEvent(cmd, RCL_EventSetup);
                }
                else
                {
                    cmd->status = RCL_CommandStatus_Error_StartTooLate;
                    HwiP_restore(key);
                    return;
                }
            }
            HwiP_restore(key);
        }
    }
}

/*
 *  ======== RCL_Lite_Command_isFinished ========
 */
bool  RCL_Lite_Command_isFinished(void)
{
    return (rclSchedulerState.currCmd == NULL);
}

/*
 *  ======== RCL_Lite_Command_stop ========
 */
RCL_Command_Handle *RCL_Lite_Command_stop(RCL_StopType stopType)
{
    RCL_Command_Handle *c;
    uintptr_t key = HwiP_disable();

    RCL_Command *cmd = rclSchedulerState.currCmd;

    /* Check if command is already finished */
    if (cmd == NULL)
    {
        c = NULL;
    }
    else
    {
        RCL_Events rclEvent = RCL_EventNone;
        switch (stopType)
        {
            case RCL_StopType_DescheduleOnly:
                rclSchedulerState.descheduleReason = RCL_SchedulerStopReason_Api;
                rclEvent.descheduleStop = 1;
                break;
            case RCL_StopType_Graceful:
                rclEvent.gracefulStop = 1;
                rclSchedulerState.gracefulStopInfo.stopReason = RCL_SchedulerStopReason_Api;
                /* Do not send graceful stop if any stop is already sent */
                if (rclSchedulerState.gracefulStopInfo.apiStopEnabled == 0U &&
                    rclSchedulerState.hardStopInfo.apiStopEnabled == 0U)
                {
                    LRF_sendGracefulStop();
                    rclSchedulerState.gracefulStopInfo.apiStopEnabled = 1;
                }
                break;
            case RCL_StopType_Hard:
                /* Do not send hard stop if already sent (but send if graceful stop is sent) */
                rclEvent.hardStop = 1;
                rclSchedulerState.hardStopInfo.stopReason = RCL_SchedulerStopReason_Api;
                if (rclSchedulerState.hardStopInfo.apiStopEnabled == 0U)
                {
                    LRF_sendHardStop();
                    rclSchedulerState.hardStopInfo.apiStopEnabled = 1;
                }
                break;
            case RCL_StopType_None:
            default:
                RCL_Debug_assert(1 == 0);
                break;
        }
        (void) RCL_Scheduler_postEvent(cmd, rclEvent);

        c = (RCL_Command_Handle *)cmd;
    }

    HwiP_restore(key);

    return c;
}
