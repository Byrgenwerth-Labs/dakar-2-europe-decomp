// replaysave_ps2.c -- saves replays to a memory card, and loads them

#include "common.h"
#include "input/inc/input.h"
#include "stream/inc/strm.h"

sReplaySaveClass *pReplaySaveVar = NULL;

/*
================
ReplaySaveStart

Allocates the state of saving and loading, unless it is there, and sets it to the start
================
*/
void ReplaySaveStart(void)
{
    if (!pReplaySaveVar) {
        MemBlockAllocLo((memHandle *) &pReplaySaveVar, sizeof(sReplaySaveClass));
    }

    pReplaySaveVar->awaitResult = false;
    pReplaySaveVar->currentState = REPLAY_STATE_START;
    pReplaySaveVar->nextState = REPLAY_STATE_START;
    pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_NOT_READY;
    pReplaySaveVar->cardState = MEMCARD_RESULT_NOT_READY;
    pReplaySaveVar->formatA = 0;
    pReplaySaveVar->result = MEMCARD_RESULT_NOT_READY;
    pReplaySaveVar->fileData.slotNo = 0;
    pReplaySaveVar->fileData.overwriteExistingSave = false;
}

/*
================
ReplaySaveTerm

Frees it
================
*/
void ReplaySaveTerm(void)
{
    if (pReplaySaveVar) {
        MemBlockFree((memHandle *) &pReplaySaveVar);
    }
}

/*
================
ReplaySaveStoreGameData

Puts the settings of the race and the pads' recorded data of each player into the buffer that is saved
================
*/
void ReplaySaveStoreGameData(sReplayHeader *pHeader)
{
    sGamePadData *pData;
    s32 player;

    pHeader->dataSizeBytes = sizeof(sReplayHeader);
    pHeader->difficulty = gGameVar.difficulty;
    pHeader->numPlayers = gGameVar.numPlayers;
    pHeader->numAIPlayers = gGameVar.numAIPlayers;
    pHeader->gameType = gGameVar.gameType;
    pHeader->level = gGameVar.level;
    pHeader->reverse_mode = gGameVar.reverse_mode;
    pHeader->maxLaps = gGameVar.maxLaps;

    pData = pHeader->replayData;

    for (player = 0; player < pHeader->numPlayers; player++) {
        pHeader->playerVehicles[player] = gGameVar.playerVehicles[player];
        pHeader->bGearing[player] = gGameVar.bGearing[player];
        pHeader->uGears[player] = gGameVar.uGears[player];
        pHeader->uSuspension[player] = gGameVar.uSuspension[player];
        pHeader->uTyrePressure[player] = gGameVar.uTyrePressure[player];
        pHeader->uSteering[player] = gGameVar.uSteering[player];
        pHeader->uTyreCompound[player] = gGameVar.uTyreCompound[player];
        pHeader->uWheelStyleee[player] = gGameVar.uWheelStyleee[player];

        pHeader->uDataSizeBytes[player] = gReplay.replayLastTime[player] * sizeof(sGamePadData);

        memcpy(pData, gReplay.pReplayData[player], pHeader->uDataSizeBytes[player]);
        pData += gReplay.replayLastTime[player];

        pHeader->dataSizeBytes += pHeader->uDataSizeBytes[player];
    }
}

/*
================
ReplaySaveRestoreGameData

Sets the game up as the loaded replay's header says
================
*/
void ReplaySaveRestoreGameData(sReplayHeader *pHeader)
{
    s32 player;

    gGameVar.difficulty = pHeader->difficulty;
    gGameVar.numPlayers = pHeader->numPlayers;
    gGameVar.numAIPlayers = pHeader->numAIPlayers;
    gGameVar.gameType = pHeader->gameType;
    gGameVar.level = pHeader->level;
    gGameVar.reverse_mode = pHeader->reverse_mode;
    gGameVar.maxLaps = pHeader->maxLaps;
    gGameVar.vehicle = pHeader->playerVehicles[0];

    for (player = 0; player < 2; player++) {
        gGameVar.playerVehicles[player] = pHeader->playerVehicles[player];
        gGameVar.bGearing[player] = pHeader->bGearing[player];
        gGameVar.uGears[player] = pHeader->uGears[player];
        gGameVar.uSuspension[player] = pHeader->uSuspension[player];
        gGameVar.uSteering[player] = pHeader->uSteering[player];
        gGameVar.uTyrePressure[player] = pHeader->uTyrePressure[player];
        gGameVar.uTyreCompound[player] = pHeader->uTyreCompound[player];
        gGameVar.uWheelStyleee[player] = pHeader->uWheelStyleee[player];
    }
}

/*
================
ReplaySaveGetError

The last error
================
*/
eReplaySaveError ReplaySaveGetError(void)
{
    return pReplaySaveVar->currentError;
}

/*
================
ReplaySaveGetMenu

The menu that belongs to the state, or 0 when it is on the screen already. A new one goes into the scripts' variable
================
*/
s32 ReplaySaveGetMenu(void)
{
    s32 currentMenu = gFeckLibVar.currentMenu;
    s32 menu = currentMenu;

    switch (pReplaySaveVar->currentState) {
    case REPLAY_STATE_START:
    case REPLAY_STATE_CHECKING_CARD:
    case REPLAY_STATE_CHECKING_SPACE:
    case REPLAY_STATE_FORMATTING:
    case REPLAY_STATE_SAVING:
    case REPLAY_STATE_LOADING:
    case REPLAY_STATE_READ_DIRECTORY:
        menu = 89;
        break;
    case REPLAY_STATE_CHECKING_ERROR:
    case REPLAY_STATE_FORMATTING_ERROR:
    case REPLAY_STATE_SAVING_ERROR:
    case REPLAY_STATE_LOADING_ERROR:
    case REPLAY_STATE_NO_DATA:
        menu = 90;
        break;
    case REPLAY_STATE_FORMAT_Q:
        menu = 2;
        break;
    case REPLAY_STATE_END:
        menu = 91;
        break;
    case REPLAY_STATE_CHOOSE_FILE:
        menu = 63;
        break;
    }

    if (currentMenu == menu) {
        return 0;
    }

    gScriptVar.pGameVarStruct->ReplaySaveMenu = menu;
    return menu;
}

/*
================
ReplaySaveMakeFilename

Makes the name on the memory card out of the product's code, the replay's number, direction, track, vehicle, number of
players and kind of game
================
*/
void ReplaySaveMakeFilename(sReplayFileInfo *pFileInfo)
{
    sprintf(pFileInfo->fileName, "%s%02u%c%c%02d%c%c", gpMemCardSaveIconRes->productCode, pFileInfo->uniqueKey,
            pFileInfo->bReverse ? 'R' : 'N', pFileInfo->trackNum + 'a', pFileInfo->vehicleLookedUp,
            pFileInfo->numPlayers + '0', pFileInfo->gameType + '0');
}

/*
================
ReplaySaveDecodeFilename

The way back: fills in the fields from the name. Returns whether it can be the name of a replay
================
*/
bool ReplaySaveDecodeFilename(sReplayFileInfo *pFileInfo)
{
    bool bValid = true;
    char tokenstring[64];    // unused in the original as well

    pFileInfo->uniqueKey = (pFileInfo->fileName[12] - '0') * 10;
    pFileInfo->uniqueKey += pFileInfo->fileName[13] - '0';
    pFileInfo->trackNum = pFileInfo->fileName[15] - 'a';
    pFileInfo->vehicleLookedUp = (pFileInfo->fileName[16] - '0') * 10;
    pFileInfo->vehicleLookedUp += pFileInfo->fileName[17] - '0';
    pFileInfo->numPlayers = pFileInfo->fileName[18] - '0';
    pFileInfo->gameType = pFileInfo->fileName[19] - '0';
    pFileInfo->bReverse = pFileInfo->fileName[14] == 'R';

    if (pFileInfo->fileName[14] != 'R' && pFileInfo->fileName[14] != 'N') {
        bValid = false;
    }
    if (pFileInfo->trackNum >= 12) {
        bValid = false;
    }
    if (pFileInfo->vehicleLookedUp >= 21) {
        bValid = false;
    }

    return bValid;
}

/*
================
ReplaySaveMachine

One step of saving or loading a replay, called in every frame of the menu: checks the card and its space, offers to
format it, writes the replay, or lists those on the card and reads the one that the player chooses. The text for the
menu goes into the variables of its scripts. Returns the state
================
*/
eReplaySaveState ReplaySaveMachine(void)
{
    sScriptGameVars *pVars = gScriptVar.pGameVarStruct;
    static u32 stateChangeTime = 0;
    static s32 replayRetries = 0;

    if (GetTimeMS() < stateChangeTime) {
        return pReplaySaveVar->currentState;
    }

    if (pReplaySaveVar->nextState != pReplaySaveVar->currentState) {
        if (pReplaySaveVar->nextState == REPLAY_STATE_CHECKING_CARD) {
            // so that one can read the text
            stateChangeTime = GetTimeMS() + 700;
        }
        replayRetries = 0;
        pReplaySaveVar->currentState = pReplaySaveVar->nextState;
        pVars->ReplaySaveMsg = pReplaySaveVar->nextMsg;
    }

    switch (pReplaySaveVar->currentState) {
    case REPLAY_STATE_START:
        DebugPrintf(4, "ReplaySave: Started\n");
        pReplaySaveVar->nextState = REPLAY_STATE_CHECKING_CARD;
        pReplaySaveVar->nextMsg = 5000;
        DebugPrintf(4, "ReplaySave: Checking\n");
        break;
    case REPLAY_STATE_CHECKING_CARD:
        if (pReplaySaveVar->cardState == MEMCARD_RESULT_NOT_READY) {
            pReplaySaveVar->cardState = CardSlotGetState(0);
        } else {
            if (replayRetries < 13 && pReplaySaveVar->cardState != MEMCARD_RESULT_READY) {
                pReplaySaveVar->cardState = MEMCARD_RESULT_NOT_READY;
                replayRetries++;
            }
            if (pReplaySaveVar->cardState == MEMCARD_RESULT_READY) {
                DebugPrintf(4, "ReplaySave: Card Check OK\n");
                if (pVars->ReplaySaveMode) {
                    pReplaySaveVar->nextState = REPLAY_STATE_CHECKING_SPACE;
                } else {
                    pReplaySaveVar->nextState = REPLAY_STATE_READ_DIRECTORY;
                }
            } else if (pReplaySaveVar->cardState == MEMCARD_RESULT_NO_CARD) {
                DebugPrintf(4, "ReplaySave: No Card\n");
                pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_NO_CARD;
                pReplaySaveVar->nextState = REPLAY_STATE_CHECKING_ERROR;
                pReplaySaveVar->nextMsg = 5001;
            } else if (pReplaySaveVar->cardState == MEMCARD_RESULT_NOT_FORMATTED) {
                DebugPrintf(4, "ReplaySave: Card Unformatted\n");
                pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_UNFORMATTED;
                if (pVars->ReplaySaveMode) {
                    pReplaySaveVar->nextMsg = 5018;
                    pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_UNFORMATTED;    // a second time
                    pReplaySaveVar->nextState = REPLAY_STATE_SAVING_ERROR;
                    pReplaySaveVar->formatA = 0;
                } else {
                    pReplaySaveVar->nextState = REPLAY_STATE_NO_DATA;
                    pReplaySaveVar->nextMsg = 5025;
                }
            } else {
                DebugPrintf(4, "ReplaySave: Card Check Failed, other error\n");
                pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_NO_CARD;
            }
        }
        break;
    case REPLAY_STATE_CHECKING_SPACE: {
        s32 dataSize = sizeof(sReplayHeader);
        s32 player;

        ReplaySetMode(REPLAY_PLAYBACK_DATA);
        for (player = 0; player < gGameVar.numPlayers; player++) {
            dataSize += gReplay.replayLastTime[player] * sizeof(sGamePadData);
        }
        pReplaySaveVar->fileData.dataSize = dataSize;

        // in blocks of 1024 bytes: the replay, the three icons and two for the directory and the header
        if (gMemCardVar.card[0].free >= (pReplaySaveVar->fileData.dataSize + 1023) / 1024
                + (gpMemCardSaveIconRes->pSaveIcons[0]->iconSizes[0] + 1023) / 1024
                + (gpMemCardSaveIconRes->pSaveIcons[0]->iconSizes[1] + 1023) / 1024
                + (gpMemCardSaveIconRes->pSaveIcons[0]->iconSizes[2] + 1023) / 1024 + 2) {
            bool bExists;

            DebugPrintf(4, "ReplaySave: Space OK\n");

            pReplaySaveVar->savesInfo[0].bReverse = gGameVar.reverse_mode;
            pReplaySaveVar->savesInfo[0].trackNum = gScriptVar.pGameVarStruct->TrackNum;
            pReplaySaveVar->savesInfo[0].gameType = gScriptVar.pGameVarStruct->GameMode;
            pReplaySaveVar->savesInfo[0].numPlayers = gGameVar.numPlayers;
            pReplaySaveVar->savesInfo[0].vehicleLookedUp = FEGetSetting(FE_SET_VEHICLE, 0);
            pReplaySaveVar->savesInfo[0].uniqueKey = 0;

            do {
                char testDirName[32];

                pReplaySaveVar->savesInfo[0].uniqueKey++;
                ReplaySaveMakeFilename(&pReplaySaveVar->savesInfo[0]);
                sprintf(testDirName, "/%s", pReplaySaveVar->savesInfo[0].fileName);

                if (MemCardFileExists(0, testDirName)) {
                    bExists = true;
                } else {
                    bExists = false;
                }
            } while (bExists);

            {
                sReplayHeader *pReplayData;

                strcpy(pReplaySaveVar->fileData.dirname, pReplaySaveVar->savesInfo[0].fileName);
                strcpy(pReplaySaveVar->fileData.filename, pReplaySaveVar->savesInfo[0].fileName);

                pReplayData = NULL;
                MemBlockAllocLo((memHandle *) &pReplayData, dataSize);
                ReplaySaveStoreGameData(pReplayData);
                pReplaySaveVar->fileData.dataSize = pReplayData->dataSizeBytes;
                pReplaySaveVar->fileData.pGameData = (char *) pReplayData;

                strcpy(gpMemCardSaveIconRes->pSaveIcons[0]->pSaveNameString, "Dakar 2 Replay");
                if (MemCardFileSave((s32) &pReplaySaveVar->fileData, NULL)) {
                    DebugPrintf(4, "ReplaySave: Saving...\n");
                    pReplaySaveVar->nextState = REPLAY_STATE_SAVING;
                    pReplaySaveVar->nextMsg = 5012;
                } else {
                    DebugPrintf(4, "ReplaySave: Couldn't Start Save\n");
                    pReplaySaveVar->nextState = REPLAY_STATE_SAVING_ERROR;
                    pReplaySaveVar->nextMsg = 5014;
                    strcpy(gpMemCardSaveIconRes->pSaveIcons[0]->pSaveNameString, "Dakar 2 Saved Game");
                }
            }
        } else {
            char *pC;

            // writes how much is needed into the text, in front of its "KB"
            pC = StringTableGetString(5024);
            pC = strstr(pC, "KB");
            pC -= 3;
            sprintf(pC, "%3d", MAX((dataSize + 1023) / 1024
                    + (gpMemCardSaveIconRes->pSaveIcons[0]->iconSizes[0] + 1023) / 1024
                    + (gpMemCardSaveIconRes->pSaveIcons[0]->iconSizes[1] + 1023) / 1024
                    + (gpMemCardSaveIconRes->pSaveIcons[0]->iconSizes[2] + 1023) / 1024 + 2, 1));
            pC[3] = 'K';

            pReplaySaveVar->nextMsg = 5024;
            DebugPrintf(4, "ReplaySave: Not enough space\n");
            pReplaySaveVar->nextState = REPLAY_STATE_CHECKING_ERROR;
            pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_NO_SPACE;
        }
        break;
    }
    case REPLAY_STATE_FORMAT_Q:
        if (pReplaySaveVar->formatA == 1) {
            if (CardSlotFormatCard(0) == 1) {
                pReplaySaveVar->awaitResult = true;
                pReplaySaveVar->nextState = REPLAY_STATE_FORMATTING;
                pReplaySaveVar->nextMsg = 5010;
            } else {
                pReplaySaveVar->nextMsg = 5011;
                pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_FAILED;
                pReplaySaveVar->nextState = REPLAY_STATE_FORMATTING_ERROR;
            }
            pReplaySaveVar->formatA = 0;
        } else if (pReplaySaveVar->formatA == 2) {
            pReplaySaveVar->nextMsg = 5018;
            pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_UNFORMATTED;
            pReplaySaveVar->nextState = REPLAY_STATE_SAVING_ERROR;
            pReplaySaveVar->formatA = 0;
        }
        break;
    case REPLAY_STATE_FORMATTING:
        pReplaySaveVar->result = CardSlotGetResult();
        if (pReplaySaveVar->result == MEMCARD_RESULT_READY) {
            pReplaySaveVar->nextState = REPLAY_STATE_SAVING;
            pReplaySaveVar->nextMsg = 5012;
        }
        break;
    case REPLAY_STATE_READ_DIRECTORY:
        if (MemCardDoGetDirectory(0)) {
            pReplaySaveVar->nextState = REPLAY_STATE_SYNC_DIRECTORY;
        } else {
            pReplaySaveVar->nextMsg = 5006;
            pReplaySaveVar->nextState = REPLAY_STATE_END;
        }
        break;
    case REPLAY_STATE_SYNC_DIRECTORY: {
        eMemCardResult result;

        if (MemCardResultDoGetDirectory(0, &result)) {
            if (result == MEMCARD_RESULT_READY) {
                if (gMemCardVar.card[0].entriesFound == 0) {
                    pReplaySaveVar->nextState = REPLAY_STATE_END;
                    pReplaySaveVar->nextMsg = 5025;
                } else {
                    pReplaySaveVar->nextState = REPLAY_STATE_PARSE_DIRECTORY;
                }
            } else {
                pReplaySaveVar->nextState = REPLAY_STATE_END;
                pReplaySaveVar->nextMsg = 5006;
            }
        }
        break;
    }
    case REPLAY_STATE_PARSE_DIRECTORY: {
        s32 i;

        pReplaySaveVar->savesAvailable = 0;
        // from the newest to the oldest
        for (i = gMemCardVar.card[0].entriesFound - 1; i >= 0; i--) {
            memset(pReplaySaveVar->savesInfo[pReplaySaveVar->savesAvailable].fileName, 0,
                    sizeof(pReplaySaveVar->savesInfo[pReplaySaveVar->savesAvailable].fileName));
            strcpy(pReplaySaveVar->savesInfo[pReplaySaveVar->savesAvailable].fileName, (char *) gMemCardVar.card[0].dirTable[i].EntryName);
            if (ReplaySaveDecodeFilename(&pReplaySaveVar->savesInfo[pReplaySaveVar->savesAvailable])) {
                pReplaySaveVar->savesAvailable++;
            }
        }

        if (pReplaySaveVar->savesAvailable) {
            pVars->ReplaySavesAvail = pReplaySaveVar->savesAvailable;
            pReplaySaveVar->nextState = REPLAY_STATE_CHOOSE_FILE;
        } else {
            pReplaySaveVar->nextState = REPLAY_STATE_END;
            pReplaySaveVar->nextMsg = 5025;
        }
        break;
    }
    case REPLAY_STATE_SAVING:
        pReplaySaveVar->result = CardSlotGetResult();
        if (pReplaySaveVar->result == MEMCARD_RESULT_READY) {
            pReplaySaveVar->nextState = REPLAY_STATE_END;
            pReplaySaveVar->nextMsg = 5015;
            strcpy(gpMemCardSaveIconRes->pSaveIcons[0]->pSaveNameString, "Dakar 2 Saved Game");
        } else if (pReplaySaveVar->result != MEMCARD_RESULT_NOT_READY) {
            pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_FAILED;
            pReplaySaveVar->nextState = REPLAY_STATE_SAVING_ERROR;
            pReplaySaveVar->nextMsg = 5014;
            strcpy(gpMemCardSaveIconRes->pSaveIcons[0]->pSaveNameString, "Dakar 2 Saved Game");
        }
        break;
    case REPLAY_STATE_CHOOSE_FILE: {
        s32 option;

        // the menu shows five of the files. Beyond the first and the last of them the list moves
        option = FeckLibGetCurrentOption();
        if (pVars->ReplaySaveScrollOffset > 0 && option == 0) {
            if (InputPadIsButtonHit(0, PAD_DPAD_UP) || InputPadIsButtonHit(0, PAD_STICK1_UP)) {
                pVars->ReplaySaveScrollOffset--;
                InputPadClearHits(0);
                SoundFeckSound(0);
            }
        }
        if (pVars->ReplaySaveScrollOffset + 5 < pReplaySaveVar->savesAvailable && option == 4) {
            if (InputPadIsButtonHit(0, PAD_DPAD_DOWN) || InputPadIsButtonHit(0, PAD_STICK1_DOWN)) {
                pVars->ReplaySaveScrollOffset++;
                InputPadClearHits(0);
                SoundFeckSound(1);
            }
        }

        if (InputPadIsButtonHit(0, PAD_CROSS)) {
            InputPadClearHits(0);
            SoundFeckSound(2);
            pReplaySaveVar->currentSaveIdx = pVars->ReplaySaveScrollOffset + option;
            pReplaySaveVar->fileData.dataSize = 0;
            pReplaySaveVar->fileData.pGameData = NULL;
            MemBlockAllocLo((memHandle *) &pReplaySaveVar->fileData.pGameData, 1024 * 1024);
            strcpy(pReplaySaveVar->fileData.dirname, pReplaySaveVar->savesInfo[pReplaySaveVar->currentSaveIdx].fileName);
            strcpy(pReplaySaveVar->fileData.filename, pReplaySaveVar->savesInfo[pReplaySaveVar->currentSaveIdx].fileName);
            if (MemCardFileLoad((s32) &pReplaySaveVar->fileData, NULL)) {
                pReplaySaveVar->nextState = REPLAY_STATE_LOADING;
                pReplaySaveVar->nextMsg = 5004;
            }
        }
        break;
    }
    case REPLAY_STATE_LOADING:
        pReplaySaveVar->result = CardSlotGetResult();
        if (pReplaySaveVar->result == MEMCARD_RESULT_READY) {
            s32 player;
            sReplayHeader *pReplayData;

            pReplaySaveVar->nextState = REPLAY_STATE_END;
            pReplaySaveVar->nextMsg = 5007;

            MemBlockResize((memHandle *) &pReplaySaveVar->fileData.pGameData, pReplaySaveVar->fileData.dataSize);
            pReplayData = (sReplayHeader *) pReplaySaveVar->fileData.pGameData;

            if (pReplayData->dataSizeBytes == pReplaySaveVar->fileData.dataSize) {
                char *pDataPtr = (char *) pReplayData->replayData;

                ReplaySaveRestoreGameData(pReplayData);
                ReplayInit();
                ReplaySetMode(REPLAY_PLAYBACK_DATA);
                for (player = 0; player < pReplayData->numPlayers; player++) {
                    ReplayUseLoadedData(pDataPtr, pReplayData->uDataSizeBytes[player], player);
                    pDataPtr += pReplayData->uDataSizeBytes[player];
                }

                if (StreamGetFileSource() == STREAM_NET) {
                    u32 handle;

                    handle = PCFileOpen("LoadedReplay.REP", 2);
                    PCFileSaveData("LoadedReplay.REP", pReplayData, pReplaySaveVar->fileData.dataSize);
                    PCFileClose(handle);
                }

                MemBlockFree((memHandle *) &pReplaySaveVar->fileData.pGameData);

                pVars->GameMode = 5;
                gFrontEndVar.bExit = true;
            } else {
                MemBlockFree((memHandle *) &pReplaySaveVar->fileData.pGameData);
                pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_FAILED;
                pReplaySaveVar->nextState = REPLAY_STATE_LOADING_ERROR;
                pReplaySaveVar->nextMsg = 5019;
            }
        } else if (pReplaySaveVar->result != MEMCARD_RESULT_NOT_READY) {
            MemBlockFree((memHandle *) &pReplaySaveVar->fileData.pGameData);
            pReplaySaveVar->currentError = REPLAY_SAVE_ERROR_FAILED;
            pReplaySaveVar->nextState = REPLAY_STATE_LOADING_ERROR;
            pReplaySaveVar->nextMsg = 5006;
        }
        break;
    case REPLAY_STATE_END:
        break;
    }

    ReplaySaveGetMenu();
    return pReplaySaveVar->currentState;
}

/*
================
ScriptFnReplaySaveStart

ReplaySaveStart for the scripts
================
*/
void ScriptFnReplaySaveStart(sScriptParameters *pParams)
{
    ReplaySaveStart();
}

/*
================
ScriptFnReplaySaveMachine

ReplaySaveMachine for the scripts
================
*/
void ScriptFnReplaySaveMachine(sScriptParameters *pParams)
{
    ReplaySaveMachine();
}
