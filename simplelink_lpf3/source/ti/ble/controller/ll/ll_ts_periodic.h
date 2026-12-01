/******************************************************************************

 @file  ll_ts_periodic.h

 @brief This file contains the Link Layer (LL) types, constants,
        API's etc. for the Bluetooth Low Energy (BLE) Controller
        Periodic Advertising Time Sync.

 Group: WCS, BTS
 Target Device: cc23xx

 ******************************************************************************
 
 Copyright (c) 2009-2026, Texas Instruments Incorporated

 All rights reserved not granted herein.
 Limited License.

 Texas Instruments Incorporated grants a world-wide, royalty-free,
 non-exclusive license under copyrights and patents it now or hereafter
 owns or controls to make, have made, use, import, offer to sell and sell
 ("Utilize") this software subject to the terms herein. With respect to the
 foregoing patent license, such license is granted solely to the extent that
 any such patent is necessary to Utilize the software alone. The patent
 license shall not apply to any combinations which include this software,
 other than combinations with devices manufactured by or for TI ("TI
 Devices"). No hardware patent is licensed hereunder.

 Redistributions must preserve existing copyright notices and reproduce
 this license (including the above copyright notice and the disclaimer and
 (if applicable) source code license limitations below) in the documentation
 and/or other materials provided with the distribution.

 Redistribution and use in binary form, without modification, are permitted
 provided that the following conditions are met:

   * No reverse engineering, decompilation, or disassembly of this software
     is permitted with respect to any software provided in binary form.
   * Any redistribution and use are licensed by TI for use only with TI Devices.
   * Nothing shall obligate TI to provide you with source code for the software
     licensed and provided to you in object code.

 If software source code is provided to you, modification and redistribution
 of the source code are permitted provided that the following conditions are
 met:

   * Any redistribution and use of the source code, including any resulting
     derivative works, are licensed by TI for use only with TI Devices.
   * Any redistribution and use of any object code compiled from the source
     code and any resulting derivative works, are licensed by TI for use
     only with TI Devices.

 Neither the name of Texas Instruments Incorporated nor the names of its
 suppliers may be used to endorse or promote products derived from this
 software without specific prior written permission.

 DISCLAIMER.

 THIS SOFTWARE IS PROVIDED BY TI AND TI'S LICENSORS "AS IS" AND ANY EXPRESS
 OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 IN NO EVENT SHALL TI AND TI'S LICENSORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

 ******************************************************************************
 
 
 *****************************************************************************/

#ifndef LL_TS_PERIODIC_H
#define LL_TS_PERIODIC_H

#ifdef __cplusplus
extern "C"
{
#endif

/*******************************************************************************
 * INCLUDES
 ******************************************************************************/
#include "ti/ble/controller/ll/ll_ae.h"
#include "ti/ble/controller/ll/ll_padv_advertiser.h"

/*******************************************************************************
 * MACROS
 ******************************************************************************/

/*******************************************************************************
 * CONSTANTS
 ******************************************************************************/

// Invalid advertising handle for TSA
#define LL_TS_TSA_INVALID_ADV_HANDLE          0xFFU
// Invalid sync handle for TSO
#define LL_TS_TSO_INVALID_SYNC_HANDLE         0xFFFFU

// Size of time sync data in periodic advertising (4 bytes for uint32_t time value)
#define LL_PADV_TS_DATA_SIZE                  4   

/*******************************************************************************
 * TYPEDEFS
 ******************************************************************************/

// Source of the shared clock
typedef enum
{
  LL_TS_SRC_NONE = 0,             // Time sync is disabled
  LL_TS_SRC_TSA,                  // The device advertises the shared clock, LL_TS_start handle is the advHandle
  LL_TS_SRC_TSO,                  // The device follows a periodic advertiser, LL_TS_start handle is the syncHandle
  LL_TS_SRC_EXTERNAL_SOURCE,      // The shared clock is the local clock and is distributed by other means (e.g. CAN), no handle is used
  LL_TS_SRC_EXTERNAL_LISTENER     // The offset is pushed by the application via LL_TS_sync, no handle is used
} llTsSource_t;

/*******************************************************************************
 * GLOBAL VARIABLES
 ******************************************************************************/

/*******************************************************************************
 * FUNCTIONS
 ******************************************************************************/

/*************************************************************
 * @fn          LL_TS_isEnabled
 *
 * @brief       Check if time sync is enabled.
 *
 * input parameters
 *
 * @param       none.
 *
 *
 * @return      UTRUE if time sync is enabled,
 *              UFALSE otherwise.
 */
llStatus_t LL_TS_isEnabled( void );

/*******************************************************************************
 * @fn          LL_TS_getSharedClock
 *
 * @brief       Get the current shared (TSA) clock value.
 *
 * input parameters
 *
 * @param       None.
 *
 * output parameters
 *
 * @param       sharedClockOut - Pointer to store the current shared clock value, in RAT ticks.
 *
 * @return      USUCCESS if the shared clock value was successfully retrieved, UFAILURE otherwise.
 */
llStatus_t LL_TS_getSharedClock( uint32_t* sharedClockOut );

/*******************************************************************************
 * @fn          LL_TS_getTimeDelta
 *
 * @brief       Get the absolute time since or to timeStampInRAT, in the shared clock
 *              domain in microseconds.
 *
 * input parameters
 *
 * @param       timeStampInRAT - Reference time to measure from or to, in RAT ticks.
 *
 * output parameters
 *
 * @param       deltaOut - Pointer to store the calculated absolute time delta in microseconds.
 *
 *
 * @return      LL_STATUS_SUCCESS if the time delta was successfully calculated, error code otherwise.
 * 
 * @note        The time delta is assumed to be < (LL_MAX_32BIT_TIME / 2) - 8.5~ minutes.
 *
 */
llStatus_t LL_TS_getTimeDelta( uint32_t timeStampInRAT, uint32_t* deltaOut );

/*******************************************************************************
 * @fn          LL_TS_isTimePast
 *
 * @brief       Check if the given timeStampInRAT is in the past relative to the current shared clock.
 *
 * input parameters
 *
 * @param       timeStampInRAT - Reference time to measure, in RAT ticks.
 *
 * output parameters
 *
 * @param       None.

 * @return      true if the given timeStampInRAT is in the past relative to the shared clock
                false otherwise.
 *
 */
bool LL_TS_isTimePast( uint32_t timeStampInRAT );

/*******************************************************************************
 * @fn          LL_TS_sync
 *
 * @brief       Set the offset between the shared clock and the local clock,
 *              overriding the value stored in llTsDb. The shared clock
 *              returned by LL_TS_getSharedClock is the local RAT time plus
 *              this offset.
 *
 * input parameters
 *
 * @param       offset - Offset between the shared clock and the local clock,
 *                       in RAT ticks.
 *
 * output parameters
 *
 * @param       None.
 *
 * @return      LL_STATUS_SUCCESS if the offset was set,
 *              LL_STATUS_ERROR_INVALID_PARAMS if time sync was not started
 *              as an external follower (LL_TS_start with LL_TS_SRC_EXTERNAL_LISTENER).
 */
llStatus_t LL_TS_sync( uint32_t offset );

/*******************************************************************************
 * @fn          LL_TS_start
 *
 * @brief       Start time sync with the given source of the shared clock.
 *              Time sync must not be already started (see LL_TS_stop).
 *
 *              LL_TS_SRC_TSA      - the shared clock is the local clock, the
 *                                   time is sent in the periodic adv set
 *                                   identified by handle (advHandle).
 *              LL_TS_SRC_TSO      - the shared clock follows the periodic adv
 *                                   received on handle (syncHandle).
 *              LL_TS_SRC_EXTERNAL_SOURCE
 *                                 - the shared clock is the local clock, like
 *                                   TSA but without a periodic adv set. The
 *                                   application distributes it by other
 *                                   means. handle is ignored.
 *              LL_TS_SRC_EXTERNAL_LISTENER
 *                                 - the shared clock is set by the application
 *                                   via LL_TS_sync, handle is ignored. The
 *                                   shared clock is not available until the
 *                                   first LL_TS_sync.
 *
 * input parameters
 *
 * @param       source - Source of the shared clock.
 * @param       handle - advHandle for TSA, syncHandle for TSO, ignored otherwise.
 *
 * @return      LL_STATUS_SUCCESS if the operation was successful,
 *              LL_STATUS_ERROR_INVALID_PARAMS if time sync is already started
 *              or the source/handle is invalid, error code otherwise.
 */
llStatus_t LL_TS_start( llTsSource_t source, uint16_t handle );

/*******************************************************************************
 * @fn          LL_TS_calcPadvTimeDiff
 *
 * @brief       Calculate the time difference between the timestamp embedded
 *              in the first 4 bytes of pPkt and the given timeStamp, then
 *              store the result internally in RAT ticks for later retrieval
 *              via LL_TS_getSharedClock/LL_TS_getTimeDelta. The packet length
 *              must be at least 4 bytes to contain valid time sync data.
 *
 * input parameters
 *
 * @param       timeStamp  - Reference timestamp to subtract from pPkt time.
 * @param       syncHandle - Sync handle to match against registered handle.
 * @param       pPkt       - Pointer to packet data (first 4 bytes hold time).
 * @param       pktLen     - Length of the packet data in bytes.
 *
 * output parameters
 *
 * @param       None.
 *
 * @return      None.
 */
void LL_TS_calcPadvTimeDiff( uint32_t timeStamp, uint16_t syncHandle, const uint8_t* pPkt, uint16_t pktLen );

/*******************************************************************************
 * @fn          LL_TS_handlePeriodicAdvSyncLost
 *
 * @brief       Notify time sync that a periodic advertising sync was lost.
 *              If time sync runs as TSO on the given syncHandle, the shared
 *              clock is invalidated (LL_TS_getSharedClock fails) until the
 *              next periodic adv is received. Otherwise this is a no-op.
 *
 * input parameters
 *
 * @param       syncHandle - Sync handle of the lost periodic advertising sync.
 *
 * output parameters
 *
 * @param       None.
 *
 * @return      None.
 */
void LL_TS_handlePeriodicAdvSyncLost( uint16_t syncHandle );

/*******************************************************************************
 * @fn          LL_TS_prepareTimeSyncPacket
 *
 * @brief       Prepare the time sync packet by reserving space for time sync
 *              data in the common extended packet format. This sets pAdvData
 *              and advDataLen - the actual time value will be written later
 *              by LL_TS_insertTimeSyncData.
 *
 * input parameters
 *
 * @param       advHandle - Advertising handle.
 * @param       pComPkt   - Pointer to the common extended packet format.
 *
 * output parameters
 *
 * @param       None.
 *
 * @return      None.
 */
void LL_TS_prepareTimeSyncPacket( uint8_t advHandle, comExtPktFormat_t *pComPkt );

/*******************************************************************************
 * @fn          LL_TS_insertTimeSyncData
 *
 * @brief       Insert the time sync data into an already-built TX packet.
 *              This writes the actual over-the-air start time into the advData
 *              section of the AUX_SYNC_IND packet. The commanded start time
 *              (pPeriodicAdv->startTime) is corrected by the RCL start-time
 *              delay (PLL lock + ramp + sync overhead) so the transmitted
 *              timestamp reflects when the first bit actually leaves the
 *              antenna, not when the command was scheduled. Should be called
 *              after the packet is built and before transmission (e.g., missed
 *              events case, or just before TX).
 *
 * input parameters
 *
 * @param       pPeriodicAdv - Periodic advertising set. The handle, commanded
 *                             start time, RCL command, and TX buffer are all
 *                             derived from it.
 *
 * output parameters
 *
 * @param       None.
 *
 * @return      None.
 */
void LL_TS_insertTimeSyncData( const llPeriodicAdvSet_t *pPeriodicAdv );

/*******************************************************************************
 * @fn          LL_TS_stop
 *
 * @brief       Stop the controller's time sync operation
 *
 * @param       None.
 *
 * @return      LL_STATUS_SUCCESS if the operation was successful, error code otherwise.
 */
llStatus_t LL_TS_stop( void );

#ifdef __cplusplus
}
#endif

#endif /* LL_TS_PERIODIC_H */
