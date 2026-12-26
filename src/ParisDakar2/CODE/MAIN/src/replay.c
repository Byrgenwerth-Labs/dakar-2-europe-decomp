// replay.c -- records what the players do with their pads, and plays it back

#include "common.h"

sReplayClass gReplay;
sPartSysClass gPSys;

/*
================
ReplayInit

Starts without a replay. Frees the data of an earlier one
================
*/
void ReplayInit(void)
{
    int i;

    gReplay.currentMode = REPLAY_DISABLED;
    gReplay.numPlayers = 0;

    for (i = 0; i < 4; i++) {
        if (gReplay.pReplayData[i]) {
            MemBlockFree((memHandle *) &gReplay.pReplayData[i]);
        }
        gReplay.replayTimeLimit[i] = 0;
        gReplay.replayCurrTime[i] = 0;
        gReplay.repeatTime[i] = 0;
    }
}

/*
================
ReplayTerm

Frees the data of all players
================
*/
void ReplayTerm(void)
{
    int i;

    gReplay.currentMode = REPLAY_DISABLED;
    gReplay.numPlayers = 0;

    for (i = 0; i < 4; i++) {
        if (gReplay.pReplayData[i]) {
            MemBlockFree((memHandle *) &gReplay.pReplayData[i]);
        }
        gReplay.replayTimeLimit[i] = 0;
        gReplay.replayCurrTime[i] = 0;
        gReplay.repeatTime[i] = 0;
    }
}

/*
================
ReplayPrepare

Takes memory for a recording of so many minutes, with 60 entries a second for each player. An entry can stand for
several equal ones, so there is room for more than that
================
*/
void ReplayPrepare(u32 numPlayers, u32 minutes)
{
    u32 i;

    gReplay.numPlayers = numPlayers;

    for (i = 0; i < numPlayers; i++) {
        if (gReplay.pReplayData[i]) {
            MemBlockFree((memHandle *) &gReplay.pReplayData[i]);
        }

        MemBlockAllocLo((memHandle *) &gReplay.pReplayData[i], minutes * 60 * 60 * sizeof(sGamePadData));
        gReplay.replayTimeLimit[i] = minutes * 60 * 60;
        memset(gReplay.pReplayData[i], 0, sizeof(sGamePadData));
    }
    for (; i < 4; i++) {
        gReplay.pReplayData[i] = NULL;
        gReplay.replayTimeLimit[i] = 0;
    }
}

/*
================
ReplaySetMode

Starts recording or playing, or ends it. The length of a recording is known then. The same mode again starts from
the beginning
================
*/
void ReplaySetMode(eReplayMode mode)
{
    int i;

    if (gReplay.currentMode != mode) {
        gReplay.currentMode = mode;
        for (i = 0; i < 4; i++) {
            gReplay.replayLastTime[i] = gReplay.replayCurrTime[i];
            gReplay.replayCurrTime[i] = 0;
            gReplay.repeatTime[i] = 0;
        }
    } else {
        for (i = 0; i < 4; i++) {
            gReplay.replayCurrTime[i] = 0;
            gReplay.repeatTime[i] = 0;
        }
    }

    GamePadInit();
}

/*
================
ReplayFrameProcess

Reads the pads of all players once a frame, unless a replay is playing. While recording, a new entry begins when
something has changed, or when the last one can't count any further
================
*/
void ReplayFrameProcess(void)
{
    u32 i;
    sGamePadData *pData;
    sGamePadData dummy;
    u32 timeLimit;

    for (i = 0; i < gVehicleVar.vehicleNumActive; i++) {
        gVehicleVar.Vehicle[i].vehPhysics.uInputPad = 0xFFFFFFFF;
    }

    if (gReplay.currentMode == REPLAY_PLAYBACK_DATA) {
        return;
    }

    for (i = 0; i < gReplay.numPlayers; i++) {
        if (gReplay.currentMode != REPLAY_PLAYBACK_DATA) {
            gVehicleVar.Vehicle[i].vehPhysics.uInputPad = GamePadUpdateFromPad(i);
        }

        if (gReplay.currentMode == REPLAY_RECORD_DATA) {
            timeLimit = gReplay.replayTimeLimit[i];

            if (gReplay.replayCurrTime[i]) {
                pData = &gReplay.pReplayData[i][gReplay.replayCurrTime[i] - 1];
                if (*(u16 *) pData->analog == *(u16 *) gGamePad.playerData[i].analog
                        && *(u16 *) pData->axes == *(u16 *) gGamePad.playerData[i].axes
                        && pData->data.asMask == gGamePad.playerData[i].data.asMask
                        && pData->uSteering == gGameVar.uSteering[i] && pData->repeatCount < 240) {
                    continue;
                }
            }

            if (gReplay.currentMode != REPLAY_DISABLED) {
                if (gReplay.replayCurrTime[i] < timeLimit) {
                    pData = &gReplay.pReplayData[i][gReplay.replayCurrTime[i]];
                } else {
                    // no room left: the entry is lost
                    memset(&dummy, 0, sizeof(dummy));
                    pData = &dummy;
                }
                *pData = gGamePad.playerData[i];
                pData->repeatCount = 0;
                pData->uSteering = gGameVar.uSteering[i];

                gReplay.replayCurrTime[i]++;
            }
        }
    }
}

/*
================
ReplayTickProcess

One tick of the simulation: counts how long the last entry holds while recording, and takes the pads from the
replay while it is playing
================
*/
void ReplayTickProcess(tTime time)
{
    u32 i;
    sGamePadData *pData;
    sGamePadData dummy;
    u32 timeLimit;

    for (i = 0; i < gReplay.numPlayers; i++) {
        pData = NULL;

        if (gReplay.currentMode == REPLAY_RECORD_DATA) {
            timeLimit = gReplay.replayTimeLimit[i];
        } else if (gReplay.currentMode == REPLAY_PLAYBACK_DATA) {
            timeLimit = gReplay.replayLastTime[i];
        } else {
            timeLimit = 0;
        }

        if (gReplay.currentMode != REPLAY_DISABLED) {
            if (gReplay.replayCurrTime[i] < timeLimit) {
                pData = &gReplay.pReplayData[i][gReplay.replayCurrTime[i]];
            } else {
                // BUG: the size of the pointer, so that only the buttons and the axes become 0
                memset(&dummy, 0, sizeof(pData));
                pData = &dummy;
            }
        }

        if (gReplay.currentMode == REPLAY_RECORD_DATA && gReplay.replayCurrTime[i]) {
            // BUG: when there is no room left pData is &dummy, and this counts in the stack in front of it
            (pData - 1)->repeatCount++;
        }

        if (gReplay.currentMode == REPLAY_PLAYBACK_DATA) {
            gGamePad.playerData[i] = *pData;
            gGameVar.uSteering[i] = pData->uSteering;
            gVehicleVar.Vehicle[i].vehPhysics.uInputPad = pData->data.asBits.flagWheelSteer ? 2 : 0;
        }

        GamePadRebuildHits(i);

        if (gReplay.currentMode == REPLAY_PLAYBACK_DATA) {
            gReplay.repeatTime[i]++;
            if (gReplay.repeatTime[i] >= pData->repeatCount) {
                gReplay.replayCurrTime[i]++;
                gReplay.repeatTime[i] = 0;
            }

            if (gReplay.replayCurrTime[i] > timeLimit) {
                gVehicleVar.Vehicle[i].bPlayerFinished = true;
            }
        }
    }
}

static char *replayFile = "replay.dat";

/*
================
ReplaySaveData

Writes the first player's recording to a file on the PC
================
*/
void ReplaySaveData(void)
{
    sReplayClass *pReplay = &gReplay;

    PCFileSaveData(replayFile, pReplay->pReplayData[0], pReplay->replayCurrTime[0] * sizeof(sGamePadData));
}

/*
================
ReplayLoadData

Reads it back
================
*/
void ReplayLoadData(void)
{
    sReplayClass *pReplay = &gReplay;
    u32 size;
    u32 time;
    u32 handle;
    u32 minutes;    // our name

    handle = PCFileOpen(replayFile, 1);
    size = PCFileSize(handle);
    PCFileClose(handle);
    time = size / sizeof(sGamePadData);
    minutes = (time + 60 * 60 - 1) / (60 * 60);

    if (time > pReplay->replayTimeLimit[0]) {
        ReplayPrepare(pReplay->numPlayers, minutes);
    }

    PCFileLoadData(replayFile, pReplay->pReplayData[0], time * sizeof(sGamePadData));
    pReplay->replayLastTime[0] = time;
}

/*
================
ReplayUseLoadedData

Copies a replay that was read from a memory card, as that of one player
================
*/
void ReplayUseLoadedData(void *pData, u32 size, u32 player)
{
    sReplayClass *pReplay = &gReplay;
    u32 time = size / sizeof(sGamePadData);

    MemBlockAllocLo((memHandle *) &gReplay.pReplayData[player], size);
    memcpy(gReplay.pReplayData[player], pData, size);

    pReplay->numPlayers = MAX(player + 1, pReplay->numPlayers);

    pReplay->replayLastTime[player] = time;

    pReplay->replayTimeLimit[player] = time;
}

/*
================
ReplayToggleState

Switches one of the ways of choosing a camera on or off
================
*/
void ReplayToggleState(eReplayState replayMode)
{
    sReplayClass *pReplay = &gReplay;

    pReplay->replayState ^= replayMode;
}
