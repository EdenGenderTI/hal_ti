/******************************************************************************

 @file  ll_cs_channel_selection.h

 @brief CS channel selection. Handels all algorithem of the channel selection
        and supported functions.

 Group: WCS, BTS
 Target Device: cc23xx

 ******************************************************************************
 
 Copyright (c) 2023-2026, Texas Instruments Incorporated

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
#ifndef LL_CS_CHANNEL_SELECTION_H
#define LL_CS_CHANNEL_SELECTION_H
/*******************************************************************************
 * INCLUDES
 */
#include "ti/ble/controller/ll/ll_common.h"
#include "ti/ble/controller/ll/ll_cs_common.h"
/*******************************************************************************
 * CONSTANTS
 */

/*******************************************************************************
 * MACROS
 */

#define CS_CH3C_SHAPE_HAT                  0x00U
#define CS_CH3C_SHAPE_X                    0x01U

/*******************************************************************************
 * EXTERNS
 */

/*******************************************************************************
 * TYPEDEFS
 */

// Parameters of one Channel Selection #3c procedure, shared by all pipeline stages
typedef struct
{
    uint8_t  shapeSelection;  // CS_CH3C_SHAPE_HAT / CS_CH3C_SHAPE_X
    uint8_t  channelJump;     // CSChannelJump (2-8)
    uint8_t  nRepetitions;    // CSNumRepetitions of the procedure
    uint8_t  nChan;           // number of valid entries in pFilteredChM
    uint8_t *pFilteredChM;    // filtered (allowed) channel array, decimal channel indices
} csChSelAlgo3cParams_t;

/*******************************************************************************
 * LOCAL VARIABLES
 */

/*******************************************************************************
 * FUNCTIONS
 */
/*******************************************************************************
 * LOCAL FUNCTION DECLARATIONS
 */

/*******************************************************************************
 * @fn          llCsChSel3aAnd3b
 *
 * @brief       Channel selection algorithem explained in CS spec
 * section 3.12.35: Channel selection algorithm #3a for mode-0 steps Channel
 * selection algorithm #3b for non-mode-0 steps The fucntion is used to generate
 * a randomized channel map with uniform distribution
 *
 * @design      BLE_LOKI-506
 *
 * input parameters
 *
 * @param       connId - connection ID
 * @param       pShuffledChannelArray  - shuffled channel array
 * @param       pFilteredArr           - Filtered (non shuffled channel array)
 * @param       nChannels              - num channels (array size)
 * @param       trId                   - CS transaction ID.
 * output parameters
 *
 * @param       pShuffledChannelArray  - Pointer to array of channels
 *                                       that had been shuffled with
 *                                       algorithem 3a or 3b
 *
 * @return      status
 *              CS_STATUS_INVALID_CHM  - not enough valid channels
 *                                       in pBitMapArrayOfChannels
 *              CS_STATUS_SUCCESS
 */
csStatus_e llCsChSel3aAnd3b(uint16 connId, uint8* pShuffledChannelArray, uint8* pFilteredArr,
                          uint8 nChannels, csTransactionId_e trId);

/*******************************************************************************
 * @fn          llCsChSel3c
 *
 * @brief       Channel selection algorithm #3c for non-mode-0 steps (Core
 * Spec 6.3, Vol 6, Part H, 4.1.4.2): builds a Hat/X channel ramp, mixes in
 * salt channels for uniform distribution, filters against pFilteredArr, and
 * block-shuffles the result. Per spec 4.1.4.2, one call generates ONE
 * repetition (nShapeIteration selects which); chanArr->shuffledChanIdxArray
 * is overwritten with that single rep's channels and chanArr->curLen is set
 * to the valid entry count. startJitter is drawn once per procedure by the
 * caller and passed in for reuse across all reps.
 *
 * @design      BLE_LOKI-296
 *
 * input parameters
 *
 * @param       connId          - connection ID
 * @param       chanArr         - non-mode-0 channel info
 * @param       pCh3cConfig     - grouped Ch3c config parameters (shape, jump,
 *                                 repetitions, filtered channel array and count)
 * @param       nShapeIteration - which repetition to generate (0-based)
 * @param       startJitter     - jitter drawn once per procedure by caller
 * @param       trId            - CS transaction ID
 *
 * output parameters
 *
 * @param       chanArr         - shuffledChanIdxArray and curLen updated
 *
 * @return      status
 */
csStatus_e llCsChSel3c(uint16 connId, modeSpecificChanInfo_t *chanArr,
                       const csChSelAlgo3cParams_t ch3cConfig,
                       uint8_t nShapeIteration, uint8_t startJitter,
                       csTransactionId_e trId);

/*******************************************************************************
 * @fn          llCsCh3cGetMaxRepsAllowed
 *
 * @brief       Looks up maxRepsAllowed (Table 4.2, Core Spec 6.3, Vol 6, Part
 * H, section 4.1.4.2.1) for a given Ch3cJump value. Intended for validating a
 * CS configuration's chMRepetition (CSNumRepetitions) before a procedure
 * starts, so llCsChSel3c never has to reject it at runtime.
 *
 * @design      BLE_LOKI-296
 *
 * input parameters
 *
 * @param       ch3cJump - CSChannelJump value to look up
 *
 * output parameters
 *
 * @param       None.
 *
 * @return      maxRepsAllowed for ch3cJump (1-3), or 0 if ch3cJump is outside
 *              the valid range (2-8)
 */
uint8_t llCsCh3cGetMaxRepsAllowed(uint8_t ch3cJump);

/*******************************************************************************
 * @fn          llCsCh3cShuffleMainMode
 *
 * @brief       #3c part of llCsShuffleMainModeChannelIndexArray: if #3c is the
 * active algorithm, generates all repetitions once and adjusts the main-mode
 * step budget to the real length.
 *
 * @param       connId   - connection identifier
 * @param       configId - CS configuration identifier
 *
 * @return      None.
 */
void llCsCh3cShuffleMainMode(uint16 connId, uint8_t configId);

/*******************************************************************************
 * @fn          llCsCh3cHandleExhaustion
 *
 * @brief       If the #3c sequence ran out of channels, zeroes the remaining
 * step budget and caps the subevent's planned step count, so the procedure
 * closes as DONE instead of ABORTED.
 *
 * @return      None.
 */
void llCsCh3cHandleExhaustion(void);

/*******************************************************************************
 * @fn          llCsCh3cCheckConfig
 *
 * @brief       Validates a #3c configuration: both sides must support #3c, and
 * ch3cJump / chMRepetition must fit Table 4.2.
 *
 * @param       pConfig           - configuration to validate
 * @param       pOwnCapabilities  - local CS capabilities
 * @param       pPeerCapabilities - peer CS capabilities
 *
 * @return      CS_STATUS_SUCCESS, CS_STATUS_FEATURE_NOT_SUPPORTED or
 *              CS_STATUS_UNEXPECTED_PARAMETER
 */
csStatus_e llCsCh3cCheckConfig(const csConfigurationSet_t *pConfig,
                               const llCsCapabilities_t *pOwnCapabilities,
                               const llCsCapabilities_t *pPeerCapabilities);

/*******************************************************************************
 * @fn          llCsCh3cInitCapability
 *
 * @brief       Marks #3c as supported in the given local CS capabilities.
 *
 * @param       pCapabilities - local capabilities to update
 *
 * @return      None.
 */
void llCsCh3cInitCapability(llCsCapabilities_t *pCapabilities);

/*******************************************************************************
 * @fn          llCsCh3cResetProcState
 *
 * @brief       Clear #3c per-procedure state (startJitter + saved DRBG thread
 *              position). Called from llCsDbProcedureReset() to prevent a new
 *              procedure from inheriting stale state from the previous one.
 *
 * input parameters
 *
 * @param       None.
 *
 * output parameters
 *
 * @param       None.
 *
 * @return      None.
 */
void llCsCh3cResetProcState(void);

#endif //LL_CS_CHANNEL_SELECTION_H
