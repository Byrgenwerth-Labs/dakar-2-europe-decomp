// ps2_snd.c -- Queue sound commands on the EE for playback on the IOP.

#include "library.h"
#include "Libraries/SND/inc/snd.h"
#include "ps2_snd.h"

static s32 SndInitRPC(void);
static void SndInitDMA(void);

u8 gRetFlags = 0;
s32 gIRXWait = 0;
static SndDmaDataStruct gCommandData[2] __attribute__((aligned(SND_DMA_ALIGNMENT)));
static u32 pDmaData[4] __attribute__((aligned(SND_DMA_ALIGNMENT)));
static u8 gSndSourcesFreed[SND_MAX_SOURCES + 1] __attribute__((aligned(SND_DMA_ALIGNMENT)));
static s32 gbUseBufferTwo;
static sceSifClientData gClientData __attribute__((aligned(SND_DMA_ALIGNMENT)));
u32 gSndSourceAllocated[SND_MAX_SOURCES];
sSndCuebank gSndCueBanks[SND_MAX_CUE_BANKS];

#define SND_CURRENT_BUFFER (gCommandData[gbUseBufferTwo])
#define SND_BUFFER_FULL() (SND_CURRENT_BUFFER.gCmndPointer == SND_MAX_COMMANDS)
#define SND_HOLDER_PTR(source) ((s32 *) (gSndSourceAllocated[(source)] & SND_SOURCE_HOLDER))

// Play a sound once and release the source when playback ends.
s32 SndOneShotPlay(s32 bank, s32 sound)
{
    s32 sourceNum;

    sourceNum = SndCreateSource(bank, sound);
    if (sourceNum != SND_INVALID_ID) {
        SndPlay(sourceNum, false);
        SndDestroySource(sourceNum, SND_DESTROY_AT_END);
    }

    return sourceNum;
}

// This version has no background work to do on the EE.
void SndDoWork(void)
{
    return;
}

// Connect to the driver and reset the command list, source slots and cue tables.
void SndInit(void)
{
    s32 n;

    SndInitRPC();
    SndInitDMA();

    gbUseBufferTwo = false;

    for (n = 0; n < SND_MAX_SOURCES; n++) {
        gSndSourceAllocated[n] = 0;
        gSndSourcesFreed[n] = 0;
    }

    gSndSourcesFreed[SND_MAX_SOURCES] = 0;

    for (n = 0; n < SND_MAX_CUE_BANKS; n++) {
        gSndCueBanks[n].bankNo = SND_INVALID_ID;
        gSndCueBanks[n].pCueLookup = NULL;
    }

    sceSifCallRpc(&gClientData, SND_RPC_INIT, 0, NULL, 0, NULL, 0, NULL, NULL);
}

// Shut down the IOP sound driver.
void SndTerm(void)
{
    sceSifCallRpc(&gClientData, SND_RPC_TERM, 0, NULL, 0, NULL, 0, NULL, NULL);
}

// Ask the IOP to reset the volumes.
void SndResetVols(void)
{
    sceSifCallRpc(&gClientData, SND_RPC_RESET_VOLS, 0, NULL, 0, NULL, 0, NULL, NULL);
}

// Bind to the sound server, retrying until it appears or the bind fails.
static s32 SndInitRPC(void)
{
    sceSifInitRpc(0);

    do {
        if (sceSifBindRpc(&gClientData, SND_RPC_SERVER, 0) < 0) {
            return -1;
        }
    } while (!gClientData.serve);

    return 0;
}

// Clear both write positions in the first command list.
static void SndInitDMA(void)
{
    gCommandData[0].gCmndPointer = 0;
    gCommandData[0].gpRPCArgBufferPos = 0;
}

// This version needs no work at the start of an update.
void SndUpdateBegin(void)
{
    return;
}

// Process the previous reply and send the current list, waiting only in blocking mode.
void SndKickTheIOP(u8 block)
{
    s32 n;

    if (block) {
        while (sceSifCheckStatRpc(&gClientData.rpcd)) {
        }
    }

    if (!sceSifCheckStatRpc(&gClientData.rpcd)) {
        // Release sources that finished during the previous update.
        for (n = 0; n < SND_MAX_SOURCES; n++) {
            if (gSndSourcesFreed[n] & SND_SOURCE_FINISHED) {
                s32 *pSourceHolder = SND_HOLDER_PTR(n);

                if (pSourceHolder) {
                    *pSourceHolder = SND_INVALID_ID;
                }

                gSndSourceAllocated[n] = 0;
                gSndSourcesFreed[n] = 0;
            }
        }

        // The reply predates any load requests still in this list.
        if (gRetFlags & SND_BANK_REQUESTED) {
            gRetFlags = SND_BANK_LOADING;
        } else {
            gRetFlags = 0;
        }

        gRetFlags |= gSndSourcesFreed[SND_MAX_SOURCES];

        SND_CURRENT_BUFFER.gCmndBuffer[SND_CURRENT_BUFFER.gCmndPointer++] = SND_CMD_END;

        FlushCache(WRITEBACK_DCACHE);

        pDmaData[0] = (u32) &SND_CURRENT_BUFFER;

        // The receive length counts only the source bytes, excluding the bank flag.
        sceSifCallRpc(&gClientData, SND_RPC_COMMANDS, block == false, pDmaData, sizeof(pDmaData),
                      gSndSourcesFreed, SND_MAX_SOURCES, NULL, NULL);

        gbUseBufferTwo = (gbUseBufferTwo + 1) & 1;

        SND_CURRENT_BUFFER.gCmndPointer = 0;
        SND_CURRENT_BUFFER.gpRPCArgBufferPos = 0;

        // Reclaim sources whose destroy command has just been sent.
        for (n = 0; n < SND_MAX_SOURCES; n++) {
            if (gSndSourceAllocated[n] & SND_SOURCE_FREE_WHEN_SENT) {
                s32 *pSourceHolder = SND_HOLDER_PTR(n);

                if (pSourceHolder) {
                    *pSourceHolder = SND_INVALID_ID;
                }

                gSndSourceAllocated[n] = 0;
            }
        }
    } else if (gIRXWait == SND_RPC_WARN_AFTER) {
        printf("\nRPC Waiting - THAT MEANS THE IOP IS NOT RESPONDING!\n\n");
        printf("Have you rebuilt the IRX?  Are you Sure?  Is your fileserver \n");
        printf("root directory set to x:\\dvd (or similar)? Really?\n");
        gIRXWait++;
    } else {
        gIRXWait++;
    }
}

// Try to send this update without waiting for the IOP.
void SndUpdateDone(void)
{
    SndKickTheIOP(false);
}

// Report whether all requested banks have finished loading.
bool SndAreAllBanksLoaded(void)
{
    return gRetFlags == 0;
}

// Load a bank now, or mark its request as pending until the next update.
s32 SndLoadBank(u8 bankID, u8 block)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_LOAD_BANK);
    SndPushArgu8(bankID);
    SndPushArgu8(block);

    if (block) {
        SndKickTheIOP(true);
    } else {
        gRetFlags |= SND_BANK_REQUESTED;
    }

    return 0;
}

// Queue the release of one sound bank.
s32 SndUnloadBank(u8 bankId)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_UNLOAD_BANK);
    SndPushArgu8(bankId);

    return 0;
}

// Release all banks previously marked for unloading.
s32 SndUnloadFlaggedBanks(void)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_UNLOAD_FLAGGED_BANKS);

    return 0;
}

// Mark a bank for the next unload request.
s32 SndFlagBankForUnload(u8 bankId)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_FLAG_BANK_FOR_UNLOAD);
    SndPushArgu8(bankId);

    return 0;
}

// Associate a cue lookup table with a sound bank.
s32 SndRegisterCueBank(s32 bank, s32 cueBank, s16 *pCuelist, s32 numCues)
{
    sSndCuebank *pCueBank = &gSndCueBanks[cueBank];

    pCueBank->bankNo = bank;
    pCueBank->pCueLookup = pCuelist;

    return 0;
}

// Remove the cue table and its bank number.
s32 SndUnregisterCueBank(s32 cueBank)
{
    sSndCuebank *pCueBank = &gSndCueBanks[cueBank];

    pCueBank->bankNo = SND_INVALID_ID;
    pCueBank->pCueLookup = NULL;

    return 0;
}

// Look up the sound for a cue and allocate its source if present.
s32 SndCreateSoundCueSource(s32 cueBank, s32 cue)
{
    sSndCuebank *pCueBank = &gSndCueBanks[cueBank];

    if (pCueBank->bankNo == SND_INVALID_ID) {
        return -1;
    }

    if (pCueBank->pCueLookup[cue] == SND_INVALID_ID) {
        return -1;
    }

    return SndCreateSource(pCueBank->bankNo, pCueBank->pCueLookup[cue]);
}

// Set the number of active listeners.
s32 SndSetNumListeners(u8 numListeners)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_NUM_LISTENERS);
    SndPushArgu8(numListeners);

    return 0;
}

// Send the listener's world position.
s32 SndSetListenerPos(s32 listenerNum, sVec3 *pPos)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_LISTENER_POS);
    SndPushArgs32(listenerNum);
    SndPushArgf321000(pPos->x);
    SndPushArgf321000(pPos->y);
    SndPushArgf321000(pPos->z);

    return 0;
}

// Send the three axes of the listener's orientation matrix.
s32 SndSetListenerMat(s32 listenerNum, sMat33 *pMat)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_LISTENER_MAT);
    SndPushArgs32(listenerNum);
    SndPushArgf321000(pMat->Xx);
    SndPushArgf321000(pMat->Xy);
    SndPushArgf321000(pMat->Xz);
    SndPushArgf321000(pMat->Yx);
    SndPushArgf321000(pMat->Yy);
    SndPushArgf321000(pMat->Yz);
    SndPushArgf321000(pMat->Zx);
    SndPushArgf321000(pMat->Zy);
    SndPushArgf321000(pMat->Zz);

    return 0;
}

// Send the listener's velocity.
s32 SndSetListenerVel(s32 listenerNum, sVec3 *pVel)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_LISTENER_VEL);
    SndPushArgs32(listenerNum);
    SndPushArgf321000(pVel->x);
    SndPushArgf321000(pVel->y);
    SndPushArgf321000(pVel->z);

    return 0;
}

// Allocate a source without keeping a pointer to the caller's handle.
s32 SndCreateSource(u8 bank, s32 sound)
{
    return SndCreateSourceWithNumPointer(bank, sound, NULL);
}

// Reserve a free source and optionally store its number in the caller's variable.
s32 SndCreateSourceWithNumPointer(u8 bank, s32 sound, s32 *pSourceHolder)
{
    s32 n;

    if (SND_BUFFER_FULL()) {
        return -1;
    }

    for (n = 0; n < SND_MAX_SOURCES; n++) {
        if (!gSndSourceAllocated[n]) {
            break;
        }
    }

    if (n == SND_MAX_SOURCES) {
        n = SND_INVALID_ID;
    } else {
        SndPushCommand(SND_CMD_CREATE_SOURCE);
        SndPushArgu8(n);
        SndPushArgu8(bank);
        SndPushArgs32(sound);

        gSndSourceAllocated[n] |= SND_SOURCE_TAKEN;
    }

    // Original bug. With a holder and no free slot, n indexes the word before the table.
    if (pSourceHolder) {
        gSndSourceAllocated[n] |= (u32) pSourceHolder;
        *pSourceHolder = n;
    }

    return n;
}

// Release a source now, on command submission or when playback finishes.
s32 SndDestroySource(s32 source, u8 doItNow)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    if (gSndSourceAllocated[source] & SND_SOURCE_FREE_WHEN_REPORTED) {
        if (doItNow < SND_DESTROY_AT_END) {
            doItNow = SND_DESTROY_AT_END;
            gSndSourceAllocated[source] &= ~SND_SOURCE_HOLDER;
        }
    }

    if (doItNow == SND_DESTROY_NOW) {
        s32 *pSourceHolder = SND_HOLDER_PTR(source);

        if (pSourceHolder) {
            *pSourceHolder = SND_INVALID_ID;
        }

        gSndSourceAllocated[source] = 0;
    } else if (doItNow == SND_DESTROY_AT_END) {
        gSndSourceAllocated[source] |= SND_SOURCE_FREE_WHEN_REPORTED;
    } else {
        gSndSourceAllocated[source] |= SND_SOURCE_FREE_WHEN_SENT;
    }

    SndPushCommand(SND_CMD_DESTROY_SOURCE);
    SndPushArgu8(source);
    SndPushArgu8(doItNow);

    return 0;
}

// Start the next source when the current one finishes.
s32 SndQueueNextSource(s32 thisSource, s32 nextSource)
{
    if (SND_BUFFER_FULL() || thisSource == SND_INVALID_ID || nextSource == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_QUEUE_NEXT_SOURCE);
    SndPushArgu8(thisSource);
    SndPushArgu8(nextSource);

    return 0;
}

// Change the pitch of a group of sounds.
s32 SndSetGroupPitch(s32 group, u8 pitch)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_GROUP_PITCH);
    SndPushArgu8(group);
    SndPushArgu8(pitch);

    return 0;
}

// Change the volume of a group of sounds.
s32 SndSetGroupVol(s32 group, s32 vol)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_GROUP_VOL);
    SndPushArgu8(group);
    SndPushArgu8(vol);

    return 0;
}

// Select the sound output mode.
s32 SndSetMode(u8 mode)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_MODE);
    SndPushArgu8(mode);

    return 0;
}

// Only check for command space. This version sends no bank priorities.
s32 SndSetBankPriority(u8 numBanks, u8 *bankIDs)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    return 0;
}

// Start playback on a source.
s32 SndPlay(s32 source, u8 force)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_PLAY);
    SndPushArgu8(source);
    SndPushArgu8(force);

    return 0;
}

// Stop playback on a source.
s32 SndStop(s32 source)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_STOP);
    SndPushArgu8(source);

    return 0;
}

// Queue a stop for every source and try to send it immediately.
void SndStopAll(void)
{
    SndPushCommand(SND_CMD_STOP_ALL);
    SndUpdateDone();
}

// Check the queue and source. This version sends no rewind command.
s32 SndRewind(s32 source)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    return 0;
}

// Send the source position followed by its velocity.
s32 SndSet3Dprops(s32 source, Snd_3DProps *pProps)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_3D_PROPS);
    SndPushArgu8(source);
    SndPushArgf321000(pProps->position.x);
    SndPushArgf321000(pProps->position.y);
    SndPushArgf321000(pProps->position.z);
    SndPushArgf321000(pProps->velocity.x);
    SndPushArgf321000(pProps->velocity.y);
    SndPushArgf321000(pProps->velocity.z);

    return 0;
}

// Check the queue and source. This version sends no distance override.
s32 SndOverride3DdistanceSettings(s32 source, s32 maxDist)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    return 0;
}

// Adjust the reverb level of a source.
s32 SndSetSourceReverbLevel(s32 source, s32 level)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    if (source == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_SOURCE_REVERB_LEVEL);
    SndPushArgu8(source);
    SndPushArgs32(level);

    return 0;
}

// Adjust the reverb level for a listener.
s32 SndSetListenerReverbLevel(s32 listener, s32 level)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    if (listener == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_LISTENER_REVERB_LEVEL);
    SndPushArgs32(listener);
    SndPushArgs32(level);

    return 0;
}

// Override the volume specified by the sound bank.
s32 SndOverrideVol(s32 source, u8 vol)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_OVERRIDE_VOL);
    SndPushArgu8(source);
    SndPushArgu8(vol);

    return 0;
}

// Override the source's stereo pan.
s32 SndOverridePan(s32 source, s32 pan)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_OVERRIDE_PAN);
    SndPushArgu8(source);
    SndPushArgs32(pan);

    return 0;
}

// Set the engine putt rate and the silence between putts.
s32 SndSetPuttRate(s32 source, u8 rate, u32 silence)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_SET_PUTT_RATE);
    SndPushArgu8(source);
    SndPushArgu8(rate);
    SndPushArgu32(silence);

    return 0;
}

// Override the playback frequency of a source.
s32 SndOverrideFreq(s32 source, u32 freq)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_OVERRIDE_FREQ);
    SndPushArgu8(source);
    SndPushArgu32(freq);

    return 0;
}

// Pause playback on one source.
s32 SndPauseSource(s32 source)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_PAUSE_SOURCE);
    SndPushArgu8(source);

    return 0;
}

// Resume playback on one source.
s32 SndUnpauseSource(s32 source)
{
    if (SND_BUFFER_FULL() || source == SND_INVALID_ID) {
        return -1;
    }

    SndPushCommand(SND_CMD_UNPAUSE_SOURCE);
    SndPushArgu8(source);

    return 0;
}

// Pause playback on every source.
s32 SndPauseAll(void)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_PAUSE_ALL);

    return 0;
}

// Resume playback on all paused sources.
s32 SndUnpauseAll(void)
{
    if (SND_BUFFER_FULL()) {
        return -1;
    }

    SndPushCommand(SND_CMD_UNPAUSE_ALL);

    return 0;
}

// Arguments are byte packed, but 32-bit values start on word boundaries.
#define SND_ARG_POS (SND_CURRENT_BUFFER.gpRPCArgBufferPos)
#define SND_NEXT_WORD(pos) ((((pos) >> 2) + 1) << 2)

// Append a command word to the current list.
void SndPushCommand(u32 cmnd)
{
    SND_CURRENT_BUFFER.gCmndBuffer[SND_CURRENT_BUFFER.gCmndPointer] = cmnd;
    SND_CURRENT_BUFFER.gCmndPointer++;
}

// Append an unsigned argument at the next word boundary.
void SndPushArgu32(u32 arg)
{
    if (SND_ARG_POS & (sizeof(u32) - 1)) {
        SND_ARG_POS = SND_NEXT_WORD(SND_ARG_POS);
    }

    *(u32 *) &SND_CURRENT_BUFFER.gRPCArgBuffer[SND_ARG_POS] = arg;
    SND_ARG_POS += sizeof(arg);
}

// Append a signed argument at the next word boundary.
void SndPushArgs32(s32 arg)
{
    if (SND_ARG_POS & (sizeof(u32) - 1)) {
        SND_ARG_POS = SND_NEXT_WORD(SND_ARG_POS);
    }

    *(s32 *) &SND_CURRENT_BUFFER.gRPCArgBuffer[SND_ARG_POS] = arg;
    SND_ARG_POS += sizeof(arg);
}

// Append a byte to the argument buffer.
void SndPushArgu8(u8 arg)
{
    SND_CURRENT_BUFFER.gRPCArgBuffer[SND_ARG_POS] = arg;
    SND_ARG_POS++;
}

// Encode a coordinate in thousandths and append it as an aligned signed word.
void SndPushArgf321000(f32 arg)
{
    s32 pushArg = arg * SND_ARG_SCALE;

    if (SND_ARG_POS & (sizeof(u32) - 1)) {
        SND_ARG_POS = SND_NEXT_WORD(SND_ARG_POS);
    }

    *(s32 *) &SND_CURRENT_BUFFER.gRPCArgBuffer[SND_ARG_POS] = pushArg;
    SND_ARG_POS += sizeof(pushArg);
}
