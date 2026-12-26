// Game.c -- the loop of the game: menus, races, their start and end, what is drawn, and what a race unlocks

// RULE-EXCEPTION: R25, the original called ScriptFnFEPrepareSave, ReplayUseLoadedData and XTexResetTextures without prototypes: the registers of
// their results aren't free behind the calls in GameInitFrontEndFromGame, GameStartAttractReplay and GameLvlLoop. functions.h has the three, so
// they get other names while the headers are read
#define ScriptFnFEPrepareSave ScriptFnFEPrepareSave_with_prototype
#define ReplayUseLoadedData ReplayUseLoadedData_with_prototype
#define XTexResetTextures XTexResetTextures_with_prototype
#include "common.h"
#undef ScriptFnFEPrepareSave
#undef ReplayUseLoadedData
#undef XTexResetTextures
#include "input/inc/input.h"
#include "stream/inc/strm.h"
#include "maths/inc/vecmat.h"
#include "snd/inc/snd.h"

bool gDebugStepping = false;
s32 gSoundsArePaused = 0;
bool FeckOff = false;
bool IGFeckOff = false;
s32 gMipMapBias = -75;
sLevelLight gLvlLights[4][4] = {
    {
        { { 0.0f, 0.0f, 0.0f }, 176, 176, 176, 40 },
        { { -0.586f, -0.175f, 0.791f }, 176, 176, 176, 255 },
        { { 0.8f, -0.6f, 0.0f }, 176, 176, 176, 0 },
        { { 0.0f, 1.0f, 0.0f }, 176, 176, 176, 0 }
    },
    { { { 0.0f, 0.0f, 0.0f }, 176, 192, 192, 56 } },
    { { { 0.0f, 0.0f, 0.0f }, 176, 192, 192, 56 } },
    {
        { { 0.0f, 0.0f, 0.0f }, 176, 176, 176, 40 },
        { { -0.586f, -0.175f, 0.791f }, 176, 176, 176, 255 },
        { { 0.8f, -0.6f, 0.0f }, 176, 176, 176, 0 },
        { { 0.0f, 1.0f, 0.0f }, 176, 176, 176, 0 }
    }
};
s32 vehicleLookup[3][10] = {
    { 4, 1, 2, 6, 0, 7, 3, 5 },
    { 16, 17, 14, 15 },
    { 13, 12, 8, 11, 9, 10 }
};
s32 vfxpressevent = 0;
s32 vfxpressmat = 0;
s32 currentEvent = 1;
s32 currentMat = 0;
sFatLine gShadePos[] = {
    { { 1024.0f, -646.0f }, 2.0f, 0 },
    { { 1017.0f, -663.0f }, 2.0f, 0 },
    { { 1006.0f, -683.0f }, 2.0f, 0 },
    { { 995.0f, -696.0f }, 2.0f, 0 },
    { { 985.0f, -712.0f }, 2.0f, 0 },
    { { 980.0f, -726.0f }, 2.0f, 0 },
    { { 980.0f, -741.0f }, 2.0f, 0 },
    { { 990.0f, -759.0f }, 2.0f, 0 },
    { { 1000.0f, -777.0f }, 2.0f, 1 },
    { { 970.0f, -865.0f }, 2.0f, 0 },
    { { 955.0f, -861.0f }, 2.0f, 0 },
    { { 941.0f, -856.0f }, 2.0f, 0 },
    { { 927.0f, -851.0f }, 2.0f, 0 },
    { { 906.0f, -847.0f }, 2.0f, 0 },
    { { 886.0f, -843.0f }, 2.0f, 0 },
    { { 866.0f, -838.0f }, 2.0f, 0 },
    { { 845.0f, -838.0f }, 2.0f, 0 },
    { { 824.0f, -837.0f }, 2.0f, 0 },
    { { 804.0f, -836.0f }, 2.0f, 1 }
};
s32 gIntroExit = 0;
sFontGroup *gpConsoleFontGroup;
sGameClass gGameVar;
sTask gamePhysObjTask;
bool gStepping;
sPartSysClass gPSys;
s32 uploadTrack;
s32 uploadCar1;
s32 uploadCar2;
sEnvEffect gEnvEffect;
sTask gameLevelTask;
sTask gameTimeLimitTask;
sTask gameFrameTask;
sTask gameLevelSoundTask1;
sTask gameLevelSoundTask2;
sTask gameLevelSoundTask3;
sTask gameLevelSoundTask4;
sTask gameLevelSoundTask5;
sTask gameLevelSoundTask6;
sTask tskExitIntro;
sAnimData *gpOfficial;
sAnimCtrl gOfficialCtrl;
static sConsole *pCon;

/*
================
MenuIsActive

Whether a menu of the game is on the screen, or a part of one is open. The list that it should return is only 1 or NULL
================
*/
sMenuList *MenuIsActive(void)
{
    if (gFeckLibVar.currentMenu >= 2 || gScriptVar.pGameVarStruct->bSubOptionActive) {
        return (sMenuList *) 1;
    }

    return NULL;
}

/*
================
GameSkipFlyBy

Whether a button is held that ends the flight over the level at the start: on the first pad or on the third
================
*/
bool GameSkipFlyBy(void)
{
    if (InputPadIsButtonHeld(0, PAD_CROSS)) {
        return true;
    }
    if (InputPadIsButtonHeld(0, PAD_START)) {
        return true;
    }
    if (InputPadIsButtonHeld(2, PAD_CROSS)) {
        return true;
    }
    if (InputPadIsButtonHeld(2, PAD_START)) {
        return true;
    }
    if (InputPadIsButtonHeld(2, PAD_R2)) {
        return true;
    }
    if (InputPadIsButtonHeld(2, PAD_STICK1_UP)) {
        return true;
    }

    return false;
}

/*
================
GameInit

Starts what a race needs: sorting, the replay unless one is shown, pads, cameras, damage and physics
================
*/
void GameInit(void)
{
    AlphaSortInit();

    if (gScriptVar.pGameVarStruct->GameMode < 5) {
        ReplayInit();
    }

    GamePadInit();
    CameraInit();
    CameraSetAspectRatio(1.25f);
    DamageInit();
    PhysicsBodyInit();
}

s32 IntroCamFlag = 1;

/*
================
GameTerm

Ends what GameInit has started
================
*/
void GameTerm(void)
{
    PhysicsBodyTerm();
    CameraSetAspectRatio(1.25f);
    GamePadTerm();
    AlphaSortTerm();
}

s32 replayActivate = 0;

/*
================
GameLoop

One level, from the flight over it to the replay: loads the menus of the game, then plays rounds of GameLvlLoop until the player
has had enough
================
*/
void GameLoop(void)
{
    s32 temp;

    TriggerLvlInit();
    VFXInit();

    if (gScriptVar.pGameVarStruct->GameMode < 5) {
        replayActivate = 0;
        ReplayPrepare(gGameVar.numPlayers, 10);
        ReplaySetMode(REPLAY_DISABLED);
    } else {
        gGameVar.mode = GAME_MODE_REPLAY;
        replayActivate = 1;
    }

    if (gGameVar.mode == GAME_MODE_INTRO) {
        if (!gLevelVar.pLevelRes->pCamLvlRes->pIntroCam || !IntroCamFlag) {
            gGameVar.mode = GAME_MODE_RACE;
        }
    }
    if (gGameVar.mode > GAME_MODE_DONE) {
        gGameVar.mode = GAME_MODE_REPLAY;
    }

    FrontEndUseRes(1);
    FrontEndInit();
    FrontEndLoad();
    gFrontEndVar.bExit = false;

    while (gGameVar.mode != GAME_MODE_DONE) {
        if (gGameVar.mode == GAME_MODE_RACE) {
            gGameVar.bRaceCompleted = false;
            ReplaySetMode(REPLAY_RECORD_DATA);
        }

        MainDisplayLoading(2, true);

        switch (gGameVar.gameType) {
        case GAME_TYPE_ARCADE:
            MainSetVideoMode(MAIN_VIDEO_ARCADE, true);
            break;
        case GAME_TYPE_TIMETRIAL:
            MainSetVideoMode(MAIN_VIDEO_TIMETRIAL, true);
            break;
        case GAME_TYPE_CAMPAIGN:
            MainSetVideoMode(MAIN_VIDEO_CAMPAIGN, true);
            break;
        case GAME_TYPE_MULTIPLAYER:
            MainSetVideoMode(MAIN_VIDEO_MULTIPLAYER, true);
            break;
        default:
            MainSetVideoMode(MAIN_VIDEO_ARCADE, true);
            break;
        }

        GameLvlInit();

        if (gGameVar.mode == GAME_MODE_INTRO) {
            SoundBeginIntroFlyby();
        }

        // FeckLibProcess may change the mode
        gGameVar.gamePaused = 0;
        temp = gGameVar.mode;
        FeckLibProcess();
        gGameVar.mode = temp;

        GameLvlLoop();

        if (gGameVar.mode == GAME_MODE_INTRO) {
            gGameVar.mode = GAME_MODE_RACE;
        } else if (gGameVar.race_finished) {
            gGameVar.race_finished = 0;
            switch (gGameVar.mode) {
            case GAME_MODE_RACE:
            case GAME_MODE_REPLAY:
                gGameVar.mode = GAME_MODE_REPLAY;
                ReplaySetMode(REPLAY_PLAYBACK_DATA);
                break;
            case GAME_MODE_RESTART:
                gGameVar.mode = GAME_MODE_RACE;
                replayActivate = 0;
                SoundRestartLevel();
                break;
            }
        } else if (gGameVar.mode == GAME_MODE_RESTART) {
            gGameVar.bRaceCompleted = false;
            gGameVar.mode = GAME_MODE_RACE;
            replayActivate = 0;
            SoundRestartLevel();
        } else if (gGameVar.mode == GAME_MODE_RACE) {
            gGameVar.mode = GAME_MODE_DONE;
        } else if (gGameVar.mode == GAME_MODE_REPLAY) {
            ReplaySetMode(REPLAY_PLAYBACK_DATA);
        }

        GameLvlTerm();
        XSwapBuffers();
    }

    SoundLvlUnload();
    TriggerLvlTerm();
    LevelFree();
    VehicleLvlFree();
    VFXTerm();
    FrontEndTerm();
    FrontEndUseRes(0);
}

/*
================
GameDoFrontEnd

The menus, frame after frame, until the player leaves them
================
*/
void GameDoFrontEnd(void)
{
    gFrontEndVar.bReload = true;
    gFrontEndVar.bExit = false;

    do {
        while (gFrontEndVar.bExit == false) {
            if (gFrontEndVar.state == FE_STATE_LOADED) {
                XClearColor(0, 0, 0, 0);
                XClear(3);
                FMVPlayBackgroundDraw();
            }

            FrontEndUpdate(&gGameVar);

            if (gFrontEndVar.state == FE_STATE_LOADED) {
                MainDisplayLoading(2, false);
            }

            InputPadUpdateState();
            SoundUpdate(1);
            GameResetStates();
            FrontEndRender();
            XSwapBuffers();
            XScissor(0, 0, 640, 512);
        }
    } while (gFrontEndVar.bReload == true);

    FontSetDefaults();
}

/*
================
PutSteeringSensitivityIntoGameVar

Takes the steering sensitivity of both players from the menus, or the middle of everything when there are no menus
================
*/
void PutSteeringSensitivityIntoGameVar(void)
{
    u32 i;

    for (i = 0; i < 2; i++) {
        if (FeckOff) {
            gGameVar.uSteering[i] = 2;
            gGameVar.uGears[i] = 2;
            gGameVar.uSuspension[i] = 2;
            gGameVar.uTyrePressure[i] = 2;
            gGameVar.uTyreCompound[i] = 2;
        } else {
            gGameVar.uSteering[i] = FEGetSetting(FE_SET_STEERING_SENSITIVITY, i);
        }
    }
}

/*
================
GameInitFrontEndSettings

Takes over what the player chose in the menus: the kind of the race, the level, the vehicle and how it is set up. The quick race gets a
level and a vehicle at random, of those that are unlocked. Does its work only once per race
================
*/
void GameInitFrontEndSettings(bool bChangeGameMode)
{
    s32 i;
    s32 type;
    s32 sel;

    gScriptVar.pGameVarStruct->bSubOptionActive = 0;
    if (bChangeGameMode) {
        if (gGameVar.gameType == GAME_TYPE_CAMPAIGN || gGameVar.gameType == GAME_TYPE_ARCADE) {
            gGameVar.mode = GAME_MODE_INTRO;
        } else {
            gGameVar.mode = GAME_MODE_RACE;
        }
    }

    if (bGamePlayed) {
        return;
    }

    bGamePlayed = true;
    if (gScriptVar.pGameVarStruct->GameMode < 5) {
        if (FEGetSetting(FE_SET_REVERSEMODE, 0)) {
            gGameVar.reverse_mode = 1;
        } else {
            gGameVar.reverse_mode = 0;
        }

        switch (ScriptGetGameVar(SCRIPT_GAMEVAR_GAMEMODE)) {
        case 0:
            gGameVar.gameType = GAME_TYPE_ARCADE;
            gGameVar.numPlayers = 1;
            gGameVar.numAIPlayers = 3;
            break;
        case 1:
            gGameVar.gameType = GAME_TYPE_TIMETRIAL;
            gGameVar.numPlayers = 1;
            gGameVar.numAIPlayers = 0;
            break;
        case 2:
            gGameVar.gameType = GAME_TYPE_CAMPAIGN;
            gGameVar.numPlayers = 1;
            gGameVar.numAIPlayers = 3;
            break;
        case 3:
            gGameVar.gameType = GAME_TYPE_MULTIPLAYER;
            gGameVar.numPlayers = 2;
            gGameVar.numAIPlayers = 0;
            break;
        case 4:
            gGameVar.gameType = GAME_TYPE_ARCADE;
            gScriptVar.pGameVarStruct->TrackNum = RandomGet2()
                    % MAX(gScriptVar.pGameVarStruct->TracksEasyCamp, gScriptVar.pGameVarStruct->TracksEasyArcade);
            gScriptVar.pGameVarStruct->TrackNum = MIN(gScriptVar.pGameVarStruct->TrackNum, 11);

            do {
                type = RandomGet2() % 3;
                if (type == 0) {
                    sel = RandomGet2() % gVehicleVar.pAllVehData->num4x4;
                } else if (type == 1) {
                    sel = RandomGet2() % gVehicleVar.pAllVehData->numTruck;
                } else if (type == 2) {
                    sel = RandomGet2() % gVehicleVar.pAllVehData->numBike;
                }

                gGameVar.vehicle = vehicleLookup[type][sel];
                gScriptVar.pGameVarStruct->VehicleType = type;
                gScriptVar.pGameVarStruct->VehicleSelected = sel;
                gFrontEndVar.vehicleSelect.currentType[0] = type;
                gFrontEndVar.vehicleSelect.currentSelect[0][type] = sel;
            } while (!gbAvailVehicles[type][sel]);

            gGameVar.difficulty = GAME_DIFFICULTY_MEDIUM;
            gGameVar.numPlayers = 1;
            gGameVar.numAIPlayers = 3;
            break;
        case 5:
        case 6:
            break;
        }

        if (gScriptVar.pGameVarStruct->GameMode == 2) {
            gScriptVar.pGameVarStruct->VehicleType = gFrontEndVar.gameData.campaignVehicleType;
            gScriptVar.pGameVarStruct->VehicleSelected = gFrontEndVar.gameData.campaignVehicleSelect;
            gFrontEndVar.vehicleSelect.currentType[0] = gFrontEndVar.gameData.campaignVehicleType;
            gFrontEndVar.vehicleSelect.currentSelect[0][gFrontEndVar.vehicleSelect.currentType[0]]
                    = gFrontEndVar.gameData.campaignVehicleSelect;
        }

        gGameVar.vehicle = FEGetSetting(FE_SET_VEHICLE, 0);

        for (i = 0; i < 2; i++) {
            GamePadPlayerSetup(i, FEGetSetting(FE_SET_CONTROLLER_SETUP, i));
            gGameVar.bRumble[i] = FEGetSetting(FE_SET_VIBRATION, i) ? 255 : 0;
            gGameVar.bGearing[i] = !FEGetSetting(FE_SET_GEARBOX_TYPE, i);
            gGameVar.uGears[i] = FEGetSetting(FE_SET_GEAR_RATIO, i);
            gGameVar.uSuspension[i] = FEGetSetting(FE_SET_SUSPENSION, i);
            gGameVar.uTyrePressure[i] = FEGetSetting(FE_SET_TYRE_PRESSURE, i);
            gGameVar.uTyreCompound[i] = FEGetSetting(FE_SET_TYRE_COMPOUND, i);
            gGameVar.playerVehicles[i] = FEGetSetting(FE_SET_VEHICLE, i);
            gGameVar.uWheelStyleee[i] = FEGetSetting(FE_SET_WHEEL_SETUP, i);
        }

        PutSteeringSensitivityIntoGameVar();

        gGameVar.difficulty = gScriptVar.pGameVarStruct->Difficulty = FEGetSetting(FE_SET_DIFFICULTY, 0);

        gGameVar.level = gScriptVar.pGameVarStruct->TrackNum + 1;
        if (gGameVar.level >= 4) {
            gGameVar.level++;
        }
        if (gGameVar.level >= 10) {
            gGameVar.level++;
        }
    }
}

/*
================
GameCheckUnlocks

What the race that is over unlocks: the number of the text about it, or 0. GameRewardUnlocks unlocks it
================
*/
s32 GameCheckUnlocks(void)
{
    sScriptClass *pScriptVar = &gScriptVar;    // our name

    switch (gGameVar.gameType) {
    case GAME_TYPE_ARCADE: {
        s32 pos = VehicleAIResultPlayerRow(0, 48);    // our name

        if (pos == 1) {
            if (gScriptVar.pGameVarStruct->bArcadeStage1 && gScriptVar.pGameVarStruct->bArcadeStage2
                    && gScriptVar.pGameVarStruct->bArcadeStage3) {
                if (gScriptVar.pGameVarStruct->TracksEasyArcade >= 12 && gScriptVar.pGameVarStruct->TrackNum == 11) {
                    if (!gbAvailVehicles[0][vehicleLookup[0][6]]) {
                        return 4;
                    }
                    return 0;
                }
                if (gScriptVar.pGameVarStruct->TracksEasyArcade >= gScriptVar.pGameVarStruct->TracksEasyCamp) {
                    if (gScriptVar.pGameVarStruct->TracksEasyArcade == 3) {
                        return 15;
                    }
                    if (gScriptVar.pGameVarStruct->TracksEasyArcade == gScriptVar.pGameVarStruct->TrackNum + 1) {
                        return gScriptVar.pGameVarStruct->TrackNum + 13;
                    }
                }
            }
        }
        break;
    }
    case GAME_TYPE_CAMPAIGN:
        if (FrontEndPlayerQualified()) {
            if (FEGetSetting(FE_SET_REVERSEMODE, 0)) {
                if (pScriptVar->pGameVarStruct->CurrentStage <= 0) {
                    switch (pScriptVar->pGameVarStruct->VehicleType) {
                    case 0:
                        if (gGameVar.difficulty == GAME_DIFFICULTY_MEDIUM) {
                            return gbAvailVehicles[0][vehicleLookup[0][5]] ? 0 : 3;
                        } else if (gGameVar.difficulty == GAME_DIFFICULTY_HARD) {
                            return gbAvailVehicles[0][vehicleLookup[0][3]] ? 0 : 5;
                        }
                        // fall through
                    case 1:
                        if (gGameVar.difficulty != GAME_DIFFICULTY_EASY) {
                            return gbAvailVehicles[1][3] ? 0 : 10;
                        }
                        break;
                    case 2:
                        if (gGameVar.difficulty != GAME_DIFFICULTY_EASY) {
                            return gbAvailVehicles[2][4] ? 0 : 8;
                        }
                        break;
                    }
                }
            } else {
                if (pScriptVar->pGameVarStruct->CurrentStage >= 11) {
                    if (gGameVar.difficulty == GAME_DIFFICULTY_MEDIUM) {
                        switch (pScriptVar->pGameVarStruct->VehicleType) {
                        case 0:
                            return gbAvailVehicles[0][4] ? 0 : 1;
                        case 1:
                            return gbAvailVehicles[1][2] ? 0 : 9;
                        case 2:
                            return gbAvailVehicles[2][3] ? 0 : 6;
                        }
                    } else if (gGameVar.difficulty == GAME_DIFFICULTY_HARD) {
                        switch (pScriptVar->pGameVarStruct->VehicleType) {
                        case 0:
                            return gbAvailVehicles[0][vehicleLookup[0][7]] ? 0 : 2;
                        case 1:
                            return gbAvailVehicles[1][2] ? 0 : 9;
                        case 2:
                            return gbAvailVehicles[2][5] ? 0 : 7;
                        }
                    }
                }
            }
        }
        break;
    }

    return 0;
}

/*
================
GameRewardUnlocks

Unlocks what the race that is over is worth: levels, vehicles, the music and the campaign backwards, and moves the campaign on
================
*/
void GameRewardUnlocks(void)
{
    if (gScriptVar.pGameVarStruct->TrackNum >= 8) {
        gScriptVar.pGameVarStruct->bMusicUnlock = 1;
    }

    switch (gGameVar.gameType) {
    case GAME_TYPE_ARCADE: {
        s32 pos = VehicleAIResultPlayerRow(0, 48);

        if (pos == 1) {
            switch (gScriptVar.pGameVarStruct->TrackNum) {
            case 0:
                gScriptVar.pGameVarStruct->bArcadeStage1 = 1;
                break;
            case 1:
                gScriptVar.pGameVarStruct->bArcadeStage2 = 1;
                break;
            case 2:
                gScriptVar.pGameVarStruct->bArcadeStage3 = 1;
                break;
            }

            if (gScriptVar.pGameVarStruct->bArcadeStage1 && gScriptVar.pGameVarStruct->bArcadeStage2
                    && gScriptVar.pGameVarStruct->bArcadeStage3) {
                gScriptVar.pGameVarStruct->TracksEasyArcade = MAX(gScriptVar.pGameVarStruct->TracksEasyArcade, 4);
                gScriptVar.pGameVarStruct->TracksEasyArcade
                        = MAX(gScriptVar.pGameVarStruct->TrackNum + 2, gScriptVar.pGameVarStruct->TracksEasyArcade);
                if (gScriptVar.pGameVarStruct->TrackNum == 11 && gScriptVar.pGameVarStruct->TracksEasyArcade >= 12) {
                    DebugPrintf(0xDFFFFFFF, "Arcade Mode Completed\n");
                    gbAvailVehicles[0][3] = 1;
                }
            }
        }
        break;
    }
    case GAME_TYPE_CAMPAIGN:
        if (FrontEndPlayerQualified()) {
            gScriptVar.pGameVarStruct->TracksEasyCamp
                    = MAX(gScriptVar.pGameVarStruct->TrackNum + 2, gScriptVar.pGameVarStruct->TracksEasyCamp);
            if (FEGetSetting(FE_SET_REVERSEMODE, 0)) {
                if (gScriptVar.pGameVarStruct->CurrentStage <= 0) {
                    DebugPrintf(0xDFFFFFFF, "*** REVERSE MODE GAME COMPLETED ***\n\n");
                    gScriptVar.pGameVarStruct->bCampaignStarted = 0;
                    gFrontEndVar.linkModeStore[0] = 0;
                    FeckLibInputSetLinkMode(0);

                    switch (gScriptVar.pGameVarStruct->VehicleType) {
                    case 0:
                        if (gGameVar.difficulty == GAME_DIFFICULTY_MEDIUM) {
                            gbAvailVehicles[0][vehicleLookup[0][5]] = 1;
                        } else if (gGameVar.difficulty == GAME_DIFFICULTY_HARD) {
                            gbAvailVehicles[0][vehicleLookup[0][3]] = 1;
                        }
                        break;
                    case 1:
                        if (gGameVar.difficulty != GAME_DIFFICULTY_EASY) {
                            gbAvailVehicles[1][3] = 1;
                        }
                        break;
                    case 2:
                        if (gGameVar.difficulty != GAME_DIFFICULTY_EASY) {
                            gbAvailVehicles[2][4] = 1;
                        }
                        break;
                    }
                } else {
                    gScriptVar.pGameVarStruct->CurrentStage--;
                }
            } else {
                if (gFrontEndVar.gameData.campaignDifficulty == GAME_DIFFICULTY_EASY
                        && gScriptVar.pGameVarStruct->CurrentStage >= 2) {
                    DebugPrintf(0xDFFFFFFF, "****** EASY CAMPAIGN COMPLETED ******\n\n");
                    gScriptVar.pGameVarStruct->bCampaignStarted = 0;
                    gFrontEndVar.linkModeStore[0] = 0;
                    FeckLibInputSetLinkMode(0);
                } else if (gScriptVar.pGameVarStruct->CurrentStage >= 11) {
                    DebugPrintf(0xDFFFFFFF, "****** GAME COMPLETED ******\n\n");
                    gScriptVar.pGameVarStruct->bCampaignStarted = 0;
                    gScriptVar.pGameVarStruct->bUnlockReverse = 1;
                    gFrontEndVar.linkModeStore[0] = 0;
                    FeckLibInputSetLinkMode(0);

                    if (gGameVar.difficulty == GAME_DIFFICULTY_MEDIUM) {
                        switch (gScriptVar.pGameVarStruct->VehicleType) {
                        case 0:
                            gbAvailVehicles[0][4] = 1;
                            break;
                        case 1:
                            gbAvailVehicles[1][2] = 1;
                            break;
                        case 2:
                            gbAvailVehicles[2][3] = 1;
                            break;
                        }
                    } else if (gGameVar.difficulty == GAME_DIFFICULTY_HARD) {
                        switch (gScriptVar.pGameVarStruct->VehicleType) {
                        case 0:
                            gbAvailVehicles[0][vehicleLookup[0][7]] = 1;
                            break;
                        case 1:
                            gbAvailVehicles[1][2] = 1;
                            break;
                        case 2:
                            gbAvailVehicles[2][5] = 1;
                            break;
                        }
                    }
                } else {
                    gScriptVar.pGameVarStruct->CurrentStage++;
                }
            }
        }
        break;
    }
}

/*
================
GameCheckRaceRecords

Puts the time of each player into the list of the ten best times of the level, if it is good enough
================
*/
void GameCheckRaceRecords(void)
{
    s32 i;
    s32 player;
    sRecordSet *pRecSet;
    s32 currentMode;
    s32 currentTrack;
    s32 time;
    sVehicleAI_Challenge *pChallenge;

    currentMode = gScriptVar.pGameVarStruct->GameMode == 1 ? 1 : 0;
    currentTrack = gScriptVar.pGameVarStruct->TrackNum;
    if (gGameVar.reverse_mode) {
        currentMode += 2;
    }

    for (player = 0; player < gGameVar.numPlayers; player++) {
        s32 curType;
        s32 curSel;
        s32 vehTypeCBT;

        // the records have cars, bikes and trucks in this order, the menus cars, trucks and bikes
        vehTypeCBT = gFrontEndVar.vehicleSelect.currentType[player];
        if (vehTypeCBT == 1) {
            vehTypeCBT = 2;
        } else if (vehTypeCBT == 2) {
            vehTypeCBT = 1;
        }

        pRecSet = &gFrontEndVar.config.RaceRecords.recordMode[currentMode][vehTypeCBT].track[currentTrack];

        if (gScriptVar.pGameVarStruct->GameMode == 2) {
            curType = gFrontEndVar.gameData.campaignVehicleType;
            curSel = gFrontEndVar.gameData.campaignVehicleSelect;
        } else {
            curType = gFrontEndVar.vehicleSelect.currentType[player];
            curSel = gFrontEndVar.vehicleSelect.currentSelect[player][curType];
        }

        pChallenge = &gaVehicleAI_Challenge[player];
        time = pChallenge->timeStage;

        if (gGameVar.bRaceCompleted) {
            for (i = 0; i < 10; i++) {
                if (time < FEGetRecordTime(i + 1, player)) {
                    s32 j;

                    DebugPrintf(0xDFFFFFFF, "Record broken: update records...\n\nNeed to get make and model numbers sorted\n");

                    for (j = 8; j >= i; j--) {
                        pRecSet->record[j + 1] = pRecSet->record[j];
                    }

                    pRecSet->record[i].minutes = (time / 60000) % 60;
                    pRecSet->record[i].seconds = (time / 1000) % 60;
                    pRecSet->record[i].hundredths = (time / 10) % 100;
                    pRecSet->record[i].pilotOrVehicleNumber = vehicleLookup[curType][curSel];

                    if (player == 0) {
                        strcpy(pRecSet->record[i].playerName, gFrontEndVar.gameData.profileName);
                    } else {
                        strcpy(pRecSet->record[i].playerName, gFrontEndVar.nameEntryText2);
                    }
                    break;
                }
            }
        }
    }
}

/*
================
GameInitFrontEndFromGame

Back from a race: chooses the menu to begin with and whether the replay can be saved, and looks for records
================
*/
void GameInitFrontEndFromGame(void)
{
    sScriptParameters params;

    params.numValidParams = 2;
    params.uParameters.scInt[0] = 1;
    params.uParameters.scInt[1] = 0;
    ScriptFnFEPrepareSave(&params);

    if (gScriptVar.pGameVarStruct->GameMode < 5) {
        if ((gReplay.replayCurrTime[0] >= 6 || gReplay.replayLastTime[0] >= 6) && gGameVar.bRaceCompleted) {
            gScriptVar.pGameVarStruct->ReplaySaveMode = 100;
        } else {
            gScriptVar.pGameVarStruct->ReplaySaveMode = 0;
        }
    }

    switch (ScriptGetGameVar(SCRIPT_GAMEVAR_GAMEMODE)) {
    case 0:
        if (gGameVar.bRaceCompleted) {
            FeckLibSetStartMenu(93);
        } else {
            FeckLibSetStartMenu(19);
        }
        break;
    case 1:
        if (gGameVar.bRaceCompleted) {
            FeckLibSetStartMenu(66);
        } else {
            FeckLibSetStartMenu(19);
        }
        break;
    case 2:
        if (FrontEndPlayerQualified()) {
            FrontEndCampaignTimeMSAdd();
        }
        FeckLibSetStartMenu(93);
        break;
    case 3:
        if ((gReplay.replayCurrTime[0] >= 6 || gReplay.replayLastTime[0] >= 6) && gGameVar.bRaceCompleted) {
            gScriptVar.pGameVarStruct->ReplaySaveMode = 100;
            FeckLibSetStartMenu(22);
        } else {
            gScriptVar.pGameVarStruct->ReplaySaveMode = 0;
            FeckLibSetStartMenu(19);
        }
        break;
    case 4:
        FeckLibSetStartMenu(2);
        break;
    case 5:
        FeckLibSetStartMenu(20);
        break;
    case 6:
        FeckLibSetStartMenu(-1);
        break;
    }

    if (gScriptVar.pGameVarStruct->GameMode < 5) {
        GameCheckRaceRecords();
    }
}

/*
================
GameAttractMovie

Plays the introduction film
================
*/
void GameAttractMovie(void)
{
    MainSetVideoMode(MAIN_VIDEO_INTRO_FMV, true);
    sceGsSyncV(0);
    FlushCache(WRITEBACK_DCACHE);
    sceGsSyncV(0);

    if (StreamGetFileSource() == STREAM_NET) {
        mpegStrPlay("host0:x:\\dvd\\movies\\ps2\\Intro0.pss", 1, 0);
    } else {
        mpegStrPlay("cdrom0:\\movies\\ps2\\Intro0.pss", 1, 0);
    }
}

u32 gGameLoopAdvanceTime = 0;
static int alreadyPlayed = -1;

/*
================
GameStartAttractReplay

Loads the replays that the game shows by itself and starts one: a random one at first, then the next one each time
================
*/
void GameStartAttractReplay(void)
{
    sReplayHeader **ppReplayData = NULL;
    char *pDataPtr;
    s32 player;
    s32 numReplays = 0;
    s32 i;

    ResLoad("Replays.REP", (void **) &ppReplayData, 0xFFFFFFFF);

    for (i = 0; i < 100; i++) {
        if (!ppReplayData[i]) {
            break;
        }
        numReplays++;
    }

    if (alreadyPlayed == -1) {
        numReplays = (GetCPUTicks() >> 29) % numReplays;
    } else {
        numReplays = (alreadyPlayed + 1) % numReplays;
    }
    alreadyPlayed = numReplays;

    ReplaySaveRestoreGameData(ppReplayData[numReplays]);
    ReplayInit();
    ReplaySetMode(REPLAY_PLAYBACK_DATA);

    pDataPtr = (char *) ppReplayData[numReplays]->replayData;
    for (player = 0; player < ppReplayData[numReplays]->numPlayers; player++) {
        ReplayUseLoadedData(pDataPtr, ppReplayData[numReplays]->uDataSizeBytes[player], player);
        pDataPtr += ppReplayData[numReplays]->uDataSizeBytes[player];
    }

    ResFree((void **) &ppReplayData);
    gScriptVar.pGameVarStruct->GameMode = 6;

    if (RandomGetND2() & 3) {
        gGameLoopAdvanceTime = 8000000;
    } else {
        gGameLoopAdvanceTime = 0;
    }
}

/*
================
GameMainLoop

The whole program after the start: the menus and the films, then a race, and again
================
*/
void GameMainLoop(void)
{
    VehicleInit();
    VehicleAIInit();

    if (!FeckOff) {
        FeckLibPreInit();
        FrontEndPreInit("FeckData.DAT");
    }

    while (1) {
        if (!FeckOff) {
            do {
                gFrontEndVar.bAttractMovie = false;
                ScriptSetGameVarF(SCRIPT_GAMEVAR_SPRITEPOS8, 635.0f);
                GameDoFrontEnd();

                if (gScriptVar.pGameVarStruct->GameMode == 6) {
                    GameStartAttractReplay();
                }

                if (gFrontEndVar.bAttractMovie) {
                    GameAttractMovie();
                    MainSetVideoMode(MAIN_VIDEO_FRONTEND, true);
                    FeckLibSetStartMenu(-1);
                } else {
                    printf("Calling ScriptFnLoadLevel in Game.c\n");
                    while (!ScriptFnLoadLevel(NULL)) {
                        SoundUpdate(1);
                    }
                    GameInitFrontEndSettings(true);
                    if (gScriptVar.pGameVarStruct->GameMode != 5) {
                        FeckLibSetStartMenu(-1);
                    } else {
                        FeckLibSetStartMenu(12);
                    }
                }
            } while (gFrontEndVar.bAttractMovie);
        } else {
            gGameVar.numPlayers = 1;
            PutSteeringSensitivityIntoGameVar();
            XVideoAdjust(10, 12);
        }

        GameInit();
        SceneInit();
        MemListUsed();
        GameLoop();
        MemListUsed();
        GameTerm();
        MainSetVideoMode(MAIN_VIDEO_FRONTEND, true);
        MainDisplayLoading(0, false);
    }
}

/*
================
GameLvlInit

Starts everything for a round of a level: time, world, vehicles, cameras, display, light, and the tasks that run it, with
those for the sounds of the start
================
*/
void GameLvlInit(void)
{
    sVec3 *pSun;
    s32 player;

    RandomSetNDSeed2(GetCPUTicks());
    RandomSetSeed2(0x24F26E06);

    if (!FeckOff) {
        gMainVar.wideScreen = gScriptVar.pGameVarStruct->Widescreen;
    }
    if (gMainVar.wideScreen) {
        CameraSetAspectRatio(16.0f / 9.0f);
    } else {
        CameraSetAspectRatio(1.25f);
    }

    gGameVar.gameLevelTime = 0;
    gGameVar.gameLevelTimeMS = 0;
    gGameVar.gameTickTime = 0;
    gGameVar.gameTickTimeMS = 0;

    if (gLevelVar.pLevelRes->pDuneLevel) {
        TerrLvlInit();
    }
    if (gLevelVar.pLevelRes->pWorldInfo) {
        WorldLvlInit();
    }
    if (!gLevelVar.pLevelRes->pDuneLevel) {
        gTerraVar.refresh[0] = 0;
        gTerraVar.refresh[1] = 0;
    }

    pSun = &gLevelVar.pLevelRes->pWorldInfo->sunPosition;
    if (pSun->x == 0.0f && pSun->y == 0.0f && pSun->z == 0.0f) {
        pSun->x = 2.0f;
        pSun->y = 2.0f;
    }

    XEnable(X_ANTI_ALIAS);
    XBluriness(X_BLUR_MID, X_BLUR_MID);

    VFXLvlInit();
    VehicleAILvlPreInit();
    VehicleLvlInit(gLevelVar.pLevelRes->pEnvMapTex);
    VehicleAILvlInit(gGameVar.numAIPlayers, gLevelVar.pLevelRes->pEnvMapTex);
    CameraLvlInit(gLevelVar.pLevelRes->pCamLvlRes, gGameVar.mode);

    gGameVar.maxLaps = 1;
    if (gGameVar.gameType != GAME_TYPE_TIMETRIAL) {
        switch (gGameVar.level) {
        case 14:
            gGameVar.maxLaps = 3;
            break;
        case 1:
            gGameVar.maxLaps = 2;
            break;
        case 3:
            gGameVar.maxLaps = 2;
            break;
        }
    }
    gGameVar.campaignQualify = VehicleAI_GetQualifyTime(&gVehicleVar.Vehicle[0]);

    HudLvlInit();
    SkeletonInit();
    DakColLvlInit();

    if (gGameVar.numPlayers == 2) {
        CameraTwoPlayerOrientation(gScriptVar.pGameVarStruct->SplitMode);
    }

    XLight(X_LIGHT0, 1.0f, -1.0f, 0.0f, -1.0f, 150, 150, 150);
    XEnable(X_LIGHTING);
    XEnable(X_LIGHT_0);
    XDisable(X_CULL_FACE);

    ShadLvlInit();

    gGameVar.time = GetTimeUS();
    gGameVar.countDownStartUS = 6000000;

    TaskInit();
    TaskSet(&gameLevelTask, GameLvlTask, NULL, 0);
    TaskCachedInsert(&gameLevelTask);
    TaskSet(&gameFrameTask, GameFrameTask, NULL, 1);
    TaskCachedInsert(&gameFrameTask);
    TaskSet(&gameTimeLimitTask, GameTimesUp, NULL, 30 * 60 * 1000000);
    TaskCachedInsert(&gameTimeLimitTask);
    TaskSet(&gamePhysObjTask, PhysObjMoverTask, NULL, 0);
    TaskCachedInsert(&gamePhysObjTask);

    SoundLvlInit();

    if (gGameVar.mode == GAME_MODE_RACE) {
        TaskSet(&gameLevelSoundTask1, GameLvlSoundTask, (void *) 2, gGameVar.countDownStartUS - 3000000);
        TaskCachedInsert(&gameLevelSoundTask1);
        TaskSet(&gameLevelSoundTask2, GameLvlSoundTask, (void *) 1, gGameVar.countDownStartUS - 2000000);
        TaskCachedInsert(&gameLevelSoundTask2);
        TaskSet(&gameLevelSoundTask3, GameLvlSoundTask, (void *) 0, gGameVar.countDownStartUS - 1000000);
        TaskCachedInsert(&gameLevelSoundTask3);
        TaskSet(&gameLevelSoundTask4, GameLvlSoundTask, (void *) 3, gGameVar.countDownStartUS);
        TaskCachedInsert(&gameLevelSoundTask4);
        TaskSet(&gameLevelSoundTask5, GameLvlSoundStarMusicTask, (void *) MUSIC_STATE_RACING, gGameVar.countDownStartUS + 2000000);
        TaskCachedInsert(&gameLevelSoundTask5);
    } else if (gGameVar.mode == GAME_MODE_REPLAY) {
        TaskSet(&gameLevelSoundTask6, GameLvlSoundStarMusicTask, (void *) MUSIC_STATE_REPLAY, gGameVar.countDownStartUS + 2000000);
        TaskCachedInsert(&gameLevelSoundTask6);
    }

    CameraSetLvlStartupMode(gCameraVar.pCamera);

    if (gGameVar.level == 2 || gGameVar.level == 12) {
        WeatherRainInit();
    }

    for (player = 0; player < gGameVar.numPlayers; player++) {
        InputPadEffectSettings(player, 0, 0);
    }

    gIntroExit = 0;
}

/*
================
GameLvlTerm

The end of a level: ends all its parts and tasks
================
*/
void GameLvlTerm(void)
{
    s32 player;

    SoundLvlTerm();
    CameraLvlTerm();
    VehicleAILvlTerm();
    VehicleLvlTerm();

    if (gLevelVar.pLevelRes->pDuneLevel) {
        TerrLvlTerm();
    }

    WorldLvlTerm();
    ShadLvlTerm();
    DakColLvlTerm();
    VFXLvlTerm();

    if (gameLevelSoundTask1.flags & TASK_IN_LIST) {
        TaskDelete(&gameLevelSoundTask1);
    }
    if (gameLevelSoundTask2.flags & TASK_IN_LIST) {
        TaskDelete(&gameLevelSoundTask2);
    }
    if (gameLevelSoundTask3.flags & TASK_IN_LIST) {
        TaskDelete(&gameLevelSoundTask3);
    }
    if (gameLevelSoundTask4.flags & TASK_IN_LIST) {
        TaskDelete(&gameLevelSoundTask4);
    }
    if (gameLevelSoundTask5.flags & TASK_IN_LIST) {
        TaskDelete(&gameLevelSoundTask5);
    }
    if (gameLevelSoundTask6.flags & TASK_IN_LIST) {
        TaskDelete(&gameLevelSoundTask6);
    }

    TaskDelete(&gameLevelTask);
    TaskDelete(&gameFrameTask);
    TaskDelete(&gameTimeLimitTask);
    TaskDelete(&gamePhysObjTask);
    TaskTerm();

    XDisable(X_ANTI_ALIAS);
    XBluriness(X_BLUR_SOFT, X_BLUR_SOFT);

    for (player = 0; player < gGameVar.numPlayers; player++) {
        InputPadEffectSettings(player, 0, 0);
    }

    if (gGameVar.level == 2 || gGameVar.level == 12) {
        WeatherRainTerm();
    }
}

f32 zots = 479.0f;
f32 zits = 0.0f;

/*
================
SetGameVideoMode

Remembers the last line of the screen
================
*/
void SetGameVideoMode(int xsize, int ysize)
{
    zots = (f32) ysize - 1.0f;
}

static u32 lightScaleR = 256;
static u32 lightScaleG = 256;
static u32 lightScaleB = 256;

/*
================
SetAmbientLight

Sets the light without direction, in a vehicle's tint
================
*/
void SetAmbientLight(sVehicle *pVeh, sLevelLight *pLight)
{
    u32 sr;
    u32 sg;
    u32 sb;

    sr = (pLight->r * pVeh->tintR * (pLight->power + 1)) >> 16;
    sg = (pLight->g * pVeh->tintG * (pLight->power + 1)) >> 16;
    sb = (pLight->b * pVeh->tintB * (pLight->power + 1)) >> 16;

    XLight(X_LIGHT_AMBIENT, 1.0f, pLight->direction.x, pLight->direction.y, pLight->direction.z, sr, sg, sb);
    if (pLight->power) {
        XEnable(X_LIGHT_0);
    } else {
        XDisable(X_LIGHT_0);
    }
}

/*
================
SetLight

Sets one of the lights, brightened or darkened by lightScaleR, G and B when it is the first
================
*/
void SetLight(int light, sLevelLight *pLight)
{
    u32 sr;
    u32 sg;
    u32 sb;

    if (light == 0) {
        sr = (pLight->r * lightScaleR * (pLight->power + 1)) >> 16;
        sg = (pLight->g * lightScaleG * (pLight->power + 1)) >> 16;
        sb = (pLight->b * lightScaleB * (pLight->power + 1)) >> 16;
    } else {
        sr = (pLight->r * (pLight->power + 1)) >> 8;
        sg = (pLight->g * (pLight->power + 1)) >> 8;
        sb = (pLight->b * (pLight->power + 1)) >> 8;
    }

    XLight(light, 1.0f, pLight->direction.x, pLight->direction.y, pLight->direction.z, sr, sg, sb);
    if (pLight->power) {
        XEnable(X_LIGHT_0 + light);
    } else {
        XDisable(X_LIGHT_0 + light);
    }
}

/*
================
GameTimesUp

A task: shows that the time is up
================
*/
void GameTimesUp(void *pData, tTime time)
{
    gHudVar.timeupCounter = 200;
}

/*
================
GameLvlSoundTask

A task: plays a sound of the start, pData being its number, and shows 3, 2, 1 or GO with the first four
================
*/
void GameLvlSoundTask(void *pData, tTime time)
{
    SndOneShotPlay(gSoundVar.gameplayBank, (s32) pData);
    if ((u32) pData < 4) {
        gHudVar.goChar = (s32) pData;
        gHudVar.goFade = 255.0f;
    }
}

/*
================
GameLvlSoundStarMusicTask

A task: starts the music of the level
================
*/
void GameLvlSoundStarMusicTask(void *pData, tTime time)
{
    SoundStartLevelMusic((s32) pData);
}

/*
================
GameExitIntro

A task: ends the flight over the level at the start
================
*/
void GameExitIntro(void *pData, tTime time)
{
    gGameVar.restart = 1;
}

/*
================
GameFrameTask

A task, every 20 ms of the game: the challenge of the AI, the ground below the vehicles, the fading of the cameras, the effects,
the triggers and the train
================
*/
void GameFrameTask(void *pData, tTime time)
{
    s32 vn;

    VehicleAI_UpdateChallenge();

    for (vn = 0; vn < gVehicleVar.vehicleNumActive; vn++) {
        sVehicle *pVeh = &gVehicleVar.Vehicle[vn];    // our name

        DakColStoreAreaCache(&pVeh->vehPhysics.sDCC, &pVeh->vehPhysics.Body.vPosition);
    }

    CameraFadeLerp(time);
    VFXProcess(time);

    gameFrameTask.time = time + 20000;
    TaskCachedInsert(&gameFrameTask);

    if (!gGameVar.race_finished) {
        TriggerUpdate();
    }

    if (gTrain.bActive) {
        sWorldObjectEntry *pWO;

        pWO = gTrain.pTrain;
        Vec3_Copy(&gTrain.vel, (sVec3 *) &pWO->mat.Zx);
        Vec3_Scale(&gTrain.vel, gTrain.fSpeed * 0.02f);
        Vec3_AddEq((sVec3 *) &gTrain.mat.Wx, &gTrain.vel);
    }
}

static s32 fadein = 0;

/*
================
GameLvlTask

A task, 100 times a second: the countdown, pads or replay, vehicles, physics, cameras and the order in the race
================
*/
void GameLvlTask(void *pData, tTime time)
{
    bool bRace_finished = true;
    u32 i;
    static s32 once = 0;    // only set to 0 in the original as well

    gGameVar.gameTickTime = time;
    gGameVar.gameTickTimeMS = time / 1000;
    for (i = 0; i < gVehicleVar.numPlayerVehicles; i++) {
        bRace_finished &= gVehicleVar.Vehicle[i].bPlayerFinished;
    }
    if (bRace_finished) {
        gGameVar.race_finished = 1;
    }

    if (gGameVar.countDownStartUS) {
        if (gGameVar.gameType == GAME_TYPE_CAMPAIGN) {
            // the others have started already
            for (i = gVehicleVar.numPlayerVehicles; i < gVehicleVar.vehicleNumActive; i++) {
                VehIntoGear(&gVehicleVar.Vehicle[i].vehPhysics);
            }
        }

        if (gGameVar.countDownStartUS > 10000) {
            if (gGameVar.countDownStartUS > 5500000) {
                s32 cam;

                for (cam = 0; cam < gCameraVar.numCamerasActive; cam++) {
                    CameraFadeSet(&gCameraVar.camera[cam], 0, 0, 0, 255);
                }
            } else if (!fadein) {
                s32 cam;

                fadein = 1;
                for (cam = 0; cam < gCameraVar.numCamerasActive; cam++) {
                    CameraSetLvlStartupMode(&gCameraVar.camera[cam]);
                }
            }
            gGameVar.countDownStartUS -= 10000;
        } else {
            u32 i;

            gGameVar.countDownStartUS = 0;
            for (i = 0; i < gVehicleVar.vehicleNumActive; i++) {
                VehIntoGear(&gVehicleVar.Vehicle[i].vehPhysics);
            }

            if (gGameVar.mode == GAME_MODE_RACE) {
                for (i = 0; i < gGameVar.numPlayers; i++) {
                    gGameVar.bRumble[i] = FEGetSetting(FE_SET_VIBRATION, i) ? 255 : 0;
                    InputPadEffectSettings(i, gGameVar.bRumble[i], 0);
                }
            }
        }

        if (gGameVar.countDownStartUS == 0) {
            fadein = 0;
            once = 0;
        }
    }

    ReplayTickProcess(time);
    if (gGameVar.mode != GAME_MODE_INTRO) {
        VehicleProcess(time);
    }
    PhysicsBodySimulate(0.01f);
    CameraProcess(time);

    if (gGameVar.mode != GAME_MODE_INTRO) {
        sVehicleClass *pVehicleVar = &gVehicleVar;
        u32 vn;

        for (vn = 0; vn < pVehicleVar->vehicleNumActive; vn++) {
            sVehicle *pVeh = &pVehicleVar->Vehicle[vn];    // our name

            VehicleUpdateProgress(pVeh, &pVeh->vehPhysics.Body.vPosition);
        }
    }

    gameLevelTask.time = time + 10000;
    TaskCachedInsert(&gameLevelTask);
}

s32 gTurnOffCarRender = 0;
s32 gAllowFogRender = 1;
f32 gNearPlane = 0.001f;
f32 gFarPlane = 6000.0f;
s32 disabler = 0;
s32 disabler2 = 0;
s32 disableTime = 0;
s32 gShadowOn = 1;
s32 gTestXMDMod = 1;
bool bYesIAmInTheFuckingGameLvlLoop = false;

/*
================
GameLvlLoop

A round, frame after frame until it is restarted or left: the time, the pads, the tasks, the picture with all that lies over it, the
menus, and what follows on the end of the race
================
*/
void GameLvlLoop(void)
{
    sGameClass *pGameVar = &gGameVar;
    bool bOldInMenus;
    bool bOutofMenus;
    u64 gameTime;
    s32 i;
    u64 replayTimer = 0;
    u32 stepping = 0;
    u32 replayPause = 0;
    s32 replayState = 0;    // 1: the race is over, 2: its replay may begin

    fadein = 0;
    pGameVar->restart = 0;
    pGameVar->race_finished = 0;
    if (gGameVar.mode == GAME_MODE_REPLAY) {
        gScriptVar.pGameVarStruct->bReplayReady = 1;
    }

    disabler2 = 0;
    if (gGameVar.level == 14 && gLevelVar.pLevelRes->pWaves) {
        WavesInit(gLevelVar.pLevelRes->pWaves);
    }

    bYesIAmInTheFuckingGameLvlLoop = true;

    while (!gGameVar.restart) {
        bOldInMenus = gGameVar.bInMenus;
        bOutofMenus = false;

        // a replay that the game shows by itself ends shortly before its data do
        if (gScriptVar.pGameVarStruct->GameMode == 6 && !gFrontEndVar.bExit) {
            if (!gScriptVar.pGameVarStruct->bSubOptionActive) {
                gFeckLibVar.menuFrac = 10.0f;
            }
            if (gReplay.replayCurrTime[0] > gReplay.replayLastTime[0] - 8) {
                gFrontEndVar.bExit = true;
            }
        }

        {
            u32 i;

            gFeckLibInputVar.activeWheels = 0;
            for (i = 0; i < 2; i++) {
                if ((InputPadGetCaps(i + 2) & 0xC0) == 0x40) {
                    gFeckLibInputVar.activeWheels |= i + 1;
                }
            }
        }

        if (MenuIsActive()) {
            gGameVar.bInMenus = true;
        } else {
            gGameVar.bInMenus = false;
            if (bOldInMenus) {
                bOutofMenus = true;
            }
        }
        gGameVar.bJustLeftMenus = bOutofMenus;
        if (bOutofMenus) {
            PutSteeringSensitivityIntoGameVar();
        }

        if (gAllowFogRender) {
            XEnable(X_FOG);
        } else {
            XDisable(X_FOG);
        }

        XTexResetTextures();

        pGameVar->oldTime = pGameVar->time;
        pGameVar->time = GetTimeUS();

        VehiclePreProcess();

        if (MenuIsActive() && !replayActivate) {
            pGameVar->gamePaused = 1;
        } else {
            pGameVar->gamePaused = 0;
        }
        if (replayPause || gGameVar.mode == GAME_MODE_RESTART || replayState == 2) {
            pGameVar->gamePaused = 1;
        }

        InputPadUpdateState();
        CameraFrameProcess();

        if (!pGameVar->gamePaused) {
            u32 tempTime = pGameVar->time - pGameVar->oldTime;

            if (stepping || gStepping) {
                if (tempTime > 10000) {
                    tempTime = 10000;
                }
            } else {
                if (tempTime > 40000) {
                    tempTime = 40000;
                }
            }
            if (gGameLoopAdvanceTime) {
                tempTime = gGameLoopAdvanceTime;
                gGameLoopAdvanceTime = 0;
            }

            pGameVar->gameLevelTime += tempTime;
            pGameVar->gameLevelTimeMS = pGameVar->gameLevelTime / 1000;

            if (gSoundsArePaused == 1) {
                if (gGameVar.mode != GAME_MODE_RESTART) {
                    SndUnpauseAll();
                }
                gSoundsArePaused = 0;
                SoundSetLevels();
            }

            ReplayFrameProcess();
        } else {
            if (!gSoundsArePaused) {
                SndPauseAll();
                gSoundsArePaused = 1;
                if (pGameVar->mode == GAME_MODE_REPLAY || replayState == 2) {
                    if (gSoundVar.gameMusicSource != -1) {
                        SndUnpauseSource(gSoundVar.gameMusicSource);
                    }
                }
                if (gSoundVar.commentatorSource != -1) {
                    SndUnpauseSource(gSoundVar.commentatorSource);
                }
            }
        }

        gameTime = pGameVar->gameLevelTime;
        if (!pGameVar->gamePaused) {
            TaskProcess(gameTime);
            VehiclePostProcess(gameTime);
        }

        GameResetStates();

        if (gGameVar.mode != GAME_MODE_INTRO) {
            if (gScriptVar.pGameVarStruct->bCommentator) {
                if (gSoundVar.commentatorSource != -1) {
                    u32 ms;

                    // in the first five seconds of the menu two buttons only make a sound; then the commentator is cut off
                    ms = (s32) (gFeckLibVar.menuFrac * gFeckLibResVar.pFeckProject->m_menuFade);
                    if (ms < 5000) {
                        if (InputPadIsButtonHit(0, PAD_CROSS) || InputPadIsButtonHit(0, PAD_TRIANGLE)) {
                            SoundFeckSound(4);
                            InputPadClearHitsAllPads();
                        }
                    } else {
                        printf("5 second limit reached - destroying commentator source\n");
                        SndStop(gSoundVar.commentatorSource);
                        SndDestroySource(gSoundVar.commentatorSource, SND_DESTROY_NOW);
                        gSoundVar.commentatorSource = -1;
                    }
                }
            }
            FeckLibProcess();
        }

        if (gGameVar.mode == GAME_MODE_RESTART) {
            gHudVar.goChar = 0;
            gHudVar.goFade = 0.0f;
        }

        DetailAlphaReset();
        GameRender();

        if (gGameVar.level == 14 && gLevelVar.pLevelRes->pWaves) {
            if (!pGameVar->gamePaused) {
                WavesUpdate(gLevelVar.pLevelRes->pWaves);
            }
        }

        SoundUpdate(0);

        if (gGameVar.level == 6) {
            ShadHaze();
        }

        // over the picture: what each player sees of the race
        if (!gCameraVar.replayDebug || gCameraVar.numCamerasActive != 2) {
            if (gGameVar.mode == GAME_MODE_RACE && !MenuIsActive()) {
                int cam;
                sCameraClass *pCameraVar = &gCameraVar;    // our name

                if (disabler != 5) {
                    for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
                        sCamera *pCam = gCameraVar.pCamera = &pCameraVar->camera[cam];    // our name
                        sCameraViewPort *pVp = pCam->pViewPort;

                        XDrawOffset(pVp->x, pVp->y * 0.5f);
                        FontSetDefaults();
                        XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
                        HudRender(cam, pCam->target.pData);
                    }
                }
            }
        } else {
            CameraResetViewPort();
            CameraInfoRender();
            HudRender(0, gCameraVar.pCamera->target.pData);
        }

        CameraResetViewPort();

        if (MenuIsActive() == &gMenuSound) {
            DrawEngineGraphs(NULL, MENU_CALL_RENDER);
        }

        {
            int cam;

            for (cam = 0; cam < gCameraVar.numCamerasActive; cam++) {
                sCameraClass *pCameraVar = &gCameraVar;
                sCameraViewPort *pVp;
                sCamera *pCam;    // our name

                if (pCameraVar->numCamerasActive > 1) {
                    pCam = gCameraVar.pCamera = &pCameraVar->camera[cam];
                    pVp = pCam->pViewPort;
                    XDrawOffsetFast(pVp->offx, pVp->offy);
                    CameraSetView(pCam);
                    XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
                    VFXRenderFlare();
                } else {
                    VFXRenderFlare();
                }
            }
        }

        CameraRenderFade();

        if (gGameVar.mode != GAME_MODE_REPLAY && !MenuIsActive()) {
            int cam;

            for (cam = 0; cam < gCameraVar.numCamerasActive; cam++) {
                sCameraClass *pCameraVar = &gCameraVar;
                sCameraViewPort *pVp;
                sCamera *pCam;    // our name

                if (pCameraVar->numCamerasActive > 1) {
                    pCam = gCameraVar.pCamera = &pCameraVar->camera[cam];
                    pVp = pCam->pViewPort;
                    XDrawOffset(pVp->x, pVp->y * 0.5f);
                    CameraSetView(pCam);
                    XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
                }
                HudDrawRepairRecoverDelayed(&gVehicleVar.Vehicle[cam]);
            }
        }

        FeckLibRender();

        // the menus with the results of the race
        if (gFrontEndVar.pFeckDataDat->activeFrontEnd == 1 && (gFeckLibVar.currentMenu == 10 || gFeckLibVar.currentMenu == 20)) {
            s32 numRacers;
            s32 pageSize;    // our name

            switch (gGameVar.gameType) {
            case GAME_TYPE_ARCADE:
                numRacers = 4;
                break;
            case GAME_TYPE_CAMPAIGN:
                if (gFrontEndVar.gameData.campaignVehicleType == 0) {
                    numRacers = gpVehicleAIStatistics->pChallengeDat->n4x4 + gGameVar.numPlayers;
                } else if (gFrontEndVar.gameData.campaignVehicleType == 1) {
                    numRacers = gpVehicleAIStatistics->pChallengeDat->nTruck + gGameVar.numPlayers;
                } else if (gFrontEndVar.gameData.campaignVehicleType == 2) {
                    numRacers = gpVehicleAIStatistics->pChallengeDat->nBike + gGameVar.numPlayers;
                }
                break;
            case GAME_TYPE_MULTIPLAYER:
                numRacers = 2;
                break;
            case GAME_TYPE_TIMETRIAL:
                numRacers = 1;
                break;
            }
            pageSize = numRacers > 7 ? 7 : numRacers;
            FEDisplayResults(85.0f, pageSize, numRacers, true);
        }

        sceGsSyncPath(0, 0);
        ReadZBuffer();
        XSwapBuffers();
        if (!gGameVar.gamePaused) {
            VehicleUpdateXMD();
        }

        if (gGameVar.mode == GAME_MODE_RESTART) {
            gGameVar.restart = 1;
            SndStopAll();
        }

        if (gFrontEndVar.bExit == true) {
            SndStopAll();
            if (gGameVar.mode == GAME_MODE_REPLAY) {
                gGameVar.race_finished = 1;
                gGameVar.mode = GAME_MODE_DONE;
            }
            gGameVar.restart = 1;
            for (i = 0; i < gGameVar.numPlayers; i++) {
                InputPadEffectSettings(i, 0, 0);
            }
        }

        // the end of the race: a sound and a menu for its result, and three seconds later the picture stops
        if (gGameVar.race_finished) {
            switch (replayState) {
            case 0:
                if (!replayActivate) {
                    gScriptVar.pGameVarStruct->bReplayReady = 1;
                    VehicleAI_RaceOver();
                }
                replayState = 1;
                replayTimer = gameTime + 3000000;
                for (i = 0; i < gGameVar.numPlayers; i++) {
                    InputPadEffectSettings(i, 0, 0);
                }

                if (!replayActivate) {
                    switch (gScriptVar.pGameVarStruct->GameMode) {
                    case 0: {
                        int row = VehicleAIResultPlayerRow(0, 48);    // our name

                        if (row == 1) {
                            SndOneShotPlay(gSoundVar.gameplayBank, 6);
                        } else {
                            SndOneShotPlay(gSoundVar.gameplayBank, 9);
                        }
                        FeckLibSwitchMenuTag(9);
                        break;
                    }
                    case 1:
                        FeckLibSwitchMenuTag(19);
                        SndOneShotPlay(gSoundVar.gameplayBank, 6);
                        break;
                    case 2:
                        if (FrontEndPlayerQualified()) {
                            SndOneShotPlay(gSoundVar.gameplayBank, 6);
                            FeckLibSwitchMenuTag(17);
                        } else {
                            SndOneShotPlay(gSoundVar.gameplayBank, 9);
                            FeckLibSwitchMenuTag(18);
                        }
                        break;
                    case 3:
                        SndOneShotPlay(gSoundVar.gameplayBank, 6);
                        FeckLibSwitchMenuTag(10);
                        break;
                    default:
                        SndOneShotPlay(gSoundVar.gameplayBank, 6);
                        FeckLibSwitchMenuTag(9);
                        break;
                    }
                }
                replayActivate = 1;
                break;
            case 1:
            case 2:
                if (gameTime >= replayTimer) {
                    replayState = 2;
                    if (gFeckLibVar.currentMenu == 12) {
                        gGameVar.restart = 1;
                    }
                }
                break;
            }
        }

        if (gGameVar.mode == GAME_MODE_RESTART) {
            gGameVar.restart = 1;
        }

        // what the player chose in the menu of the replay: again, stop or slow motion
        if (gGameVar.mode == GAME_MODE_REPLAY) {
            switch (gScriptVar.pGameVarStruct->bReplayReady) {
            case 3:
                gGameVar.restart = 1;
                SndStopAll();
                break;
            case 4:
                replayPause ^= 1;
                break;
            case 5:
                if (replayPause) {
                    replayPause = 0;
                    stepping = 0;
                    SndSetGroupPitch(1, 100);
                    SndSetGroupPitch(3, 100);
                } else {
                    stepping ^= 1;
                    if (stepping) {
                        SndSetGroupPitch(1, 50);
                        SndSetGroupPitch(3, 50);
                    } else {
                        SndSetGroupPitch(1, 100);
                        SndSetGroupPitch(3, 100);
                    }
                }
                break;
            }
            gScriptVar.pGameVarStruct->bReplayReady = 1;
        }

        // the flight over the level can be skipped: the picture fades for a second, the round ends after two
        if (gGameVar.mode == GAME_MODE_INTRO && !MenuIsActive()) {
            if (GameSkipFlyBy()) {
                if (!gIntroExit) {
                    SoundEndIntroFlyby();
                    CameraFade(gCameraVar.pCamera, 1.0f, 0, 0, 0, 255);
                    gIntroExit = 1;
                    TaskSet(&tskExitIntro, GameExitIntro, NULL, gGameVar.gameTickTime + 2000000);
                    TaskCachedInsert(&tskExitIntro);
                }
            }
        }
    }

    bYesIAmInTheFuckingGameLvlLoop = false;

    if (gGameVar.level == 14 && gLevelVar.pLevelRes->pWaves) {
        WavesTerm(gLevelVar.pLevelRes->pWaves);
    }
}

char vehRender[17] = "Vehicle Render 0";

/*
================
GameRender

Draws a frame for all cameras: the level, the water, the shadows, the vehicles, the effects and what lies over the picture
================
*/
void GameRender(void)
{
    s32 cam;
    s32 camChanges = 0;
    sCameraClass *pCameraVar = &gCameraVar;
    sCamera *pCam;
    sCameraViewPort *pVp;
    s32 v;
    s32 i;
    sVehicleClass *pVehicleVar = &gVehicleVar;    // our name

    XTexFilter(X_FILTER_TRILINEAR, X_FILTER_TRILINEAR);

    // with one camera, its view is set once for the whole frame
    if (pCameraVar->numCamerasActive > 1) {
        camChanges = 1;
        XDrawOffset(0, 0);
        XScissor(0, 0, 640, 512);
        XClear(1);
    } else {
        pCam = gCameraVar.pCamera = &pCameraVar->camera[0];
        pVp = pCam->pViewPort;
        XDrawOffsetFast(pVp->offx, pVp->offy);
        CameraSetView(pCam);
        XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
    }

    XMipMapBias(gMipMapBias);

    if (disabler != 1) {
        for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
            sLevelLight *pL = &gLvlLights[1][1];

            if (gTerraVar.refresh[cam]) {
                CameraFadeSet(&gCameraVar.camera[cam], 0, 0, 0, 255);
                CameraFade(&gCameraVar.camera[cam], 1.0f, 0, 0, 0, 0);
            }
            if (camChanges) {
                pCam = gCameraVar.pCamera = &pCameraVar->camera[cam];
                pVp = pCam->pViewPort;
                XDrawOffsetFast(pVp->offx, pVp->offy);
                CameraSetView(pCam);
                XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
            }
            XClearColor(0, 0, 0, 0);
            XClear(3);
            XSpecular(pCam->pos.x, pCam->pos.y, pCam->pos.z, pL->direction.x, pL->direction.y, pL->direction.z, pL->r, pL->g, pL->b);
            WorldRender(cam);
            CameraUpdateViewFrustrum(pCam);
        }
    }

    if (gGameVar.level == 14 && gLevelVar.pLevelRes->pWaves) {
        WavesRenderFirstPass(gLevelVar.pLevelRes->pWaves);
    }

    XSetTexture(0, NULL);

    // the shadows, one vehicle after the other in the same texture
    if (gGameVar.mode != GAME_MODE_INTRO && gShadowOn) {
        XCreateImmediateTexture(&gShadowVar.shadow[0].pShadowTex, 256, 256, X_TEXTURE_HARDWARE_SMALL);
        for (v = 0; v < pVehicleVar->vehicleNumActive; v++) {
            if (gGameVar.mode != GAME_MODE_INTRO) {
                if (gVehicleVar.Vehicle[v].vehicleRider.physFallen) {
                    ShadCreate(v, 1);
                    for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
                        pCam = gCameraVar.pCamera = &pCameraVar->camera[cam];
                        pVp = pCam->pViewPort;
                        XDrawOffsetFast(pVp->offx, pVp->offy);
                        CameraSetView(pCam);
                        XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
                        ShadRender(cam);
                    }
                }

                ShadCreate(v, 0);
                ShadHeadlightCreate(v);
                for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
                    pCam = gCameraVar.pCamera = &pCameraVar->camera[cam];
                    pVp = pCam->pViewPort;
                    XDrawOffsetFast(pVp->offx, pVp->offy);
                    CameraSetView(pCam);
                    XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
                    ShadHeadlightRender(cam);
                    ShadRender(cam);
                }
            }
        }
        MemBlockFree((void **) &gShadowVar.shadow[0].pShadowTex);
    }

    vehRender[15] = gVehicleVar.vehicleNumActive + '0';

    if (gGameVar.mode != GAME_MODE_INTRO) {
        if (disabler != 3) {
            XEnable(X_DEPTH_TEST);
            gVehicleVar.frameVerts = 0;
            for (v = 0; v < pVehicleVar->vehicleNumActive; v++) {
                for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
                    if (camChanges) {
                        pCam = gCameraVar.pCamera = &pCameraVar->camera[cam];
                        pVp = pCam->pViewPort;
                        XDrawOffsetFast(pVp->offx, pVp->offy);
                        CameraSetView(pCam);
                        XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
                    }

                    {
                        sVehicle *pVeh = &pVehicleVar->Vehicle[v];

                        XEnable(X_LIGHTING);
                        XDepthMask(true);
                        XEnable(X_DEPTH_TEST);
                        SetAmbientLight(pVeh, &gLvlLights[pVeh->burntOn ? GAME_LIGHT_BURNT : GAME_LIGHT_NORMAL][0]);
                        for (i = 1; i < 3; i++) {
                            SetLight(i, &gLvlLights[pVeh->burntOn ? GAME_LIGHT_BURNT : GAME_LIGHT_NORMAL][i]);
                        }
                        VehicleRiderRender(pVeh, pCam);
                        VehicleRenderVehicle(pVeh, pCam);
                        XDisable(X_LIGHTING);
                    }
                }
                pVehicleVar->Vehicle[v].minLod = 100;
            }
        }

        if (gWorldShowPolyCount) {
            u8 buff[64];

            FontSetJustify(FONT_JUSTIFY_NONE, FONT_V_TOP);
            XDepthMask(false);
            XDisable(X_DEPTH_TEST);
            FontSetGroupFont(gpConsoleFontGroup, 6);
            FontSetColour(0xFFFFFFFF);
            sprintf(buff, "# vehicle vertices %u", gVehicleVar.frameVerts);
            FontPrintAsc(20.0f, 300.0f, true, buff);
            XEnable(X_DEPTH_TEST);
        }
    }

    for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
        if (camChanges) {
            pCam = gCameraVar.pCamera = &pCameraVar->camera[cam];
            pVp = pCam->pViewPort;
            XDrawOffsetFast(pVp->offx, pVp->offy);
            CameraSetView(pCam);
            XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
        }
        WorldSortListWaterRender(cam);
    }

    if (disabler != 4) {
        for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
            if (camChanges) {
                pCam = gCameraVar.pCamera = &pCameraVar->camera[cam];
                pVp = pCam->pViewPort;
                XDrawOffsetFast(pVp->offx, pVp->offy);
                CameraSetView(pCam);
                XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
            }
            VFXRender();
            if (gGameVar.level == 2 || gGameVar.level == 12) {
                WeatherSetupCameraMatrix();
                WeatherRainRender(cam);
            }
        }
    }

    if (gGameVar.mode != GAME_MODE_INTRO) {
        for (cam = 0; cam < pCameraVar->numCamerasActive; cam++) {
            pCam = gCameraVar.pCamera = &pCameraVar->camera[cam];
            if (pCam->mode != CAMERA_MODE_HELI) {
                if (camChanges) {
                    pVp = pCam->pViewPort;
                    XDrawOffsetFast(pVp->offx, pVp->offy);
                    CameraSetView(pCam);
                    XScissor(pVp->x, pVp->y, pVp->dx, pVp->dy);
                }
                CameraHeliRender();
            }
        }
    }

    if (gCameraCountDown) {
        gCameraCountDown--;
        XDisable(X_DEPTH_TEST);
        FontSetGroupFont(gpConsoleFontGroup, 5);
        FontSetColour(0x00FFFFFF | gCameraCountDown << 27);
    }

    AlphaSortRender();
    AlphaSortReset();
    CameraRender();

    if (gGameVar.level == 14 && gLevelVar.pLevelRes->pWaves) {
        WavesRenderSecondPass(gLevelVar.pLevelRes->pWaves);
    }

    XDisable(X_CULL_FACE);

    if (gCameraCountDown) {
        gCameraCountDown--;
        XDisable(X_DEPTH_TEST);
        FontSetGroupFont(gpConsoleFontGroup, 5);
        FontSetColour(0x00FFFFFF | gCameraCountDown << 27);
    }

    DbgRenderDrawLineList();
}

/*
================
GameResetStates

Switches off the lights, blending, textures and vertex arrays of the renderer
================
*/
void GameResetStates(void)
{
    XDisable(X_LIGHTING);
    XDisable(X_LIGHT_0);
    XDisable(X_LIGHT_1);
    XDisable(X_LIGHT_2);
    XDisable(X_LIGHT_3);
    XDisable(X_BLEND);
    XDisable(X_TEXTURE_MATRIX_0);
    XDisable(X_TEXTURE_MATRIX_1);
    XDisable(X_TEXTURE_MATRIX_2);
    XDisable(X_TEXTURE_MATRIX_3);
    XDisable(X_TEXTURE_PASS_0);
    XDisable(X_TEXTURE_PASS_1);
    XDisable(X_TEXTURE_PASS_2);
    XDisable(X_TEXTURE_PASS_3);

    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);

    XTexCoordPointer(0, NULL, 0);
    XTexCoordPointer(1, NULL, 0);
    XTexCoordPointer(2, NULL, 0);
    XTexCoordPointer(3, NULL, 0);
    XColorPointer(NULL, 0);
    XVertexPointer(NULL, 0);
    XNormalPointer(NULL, 0);
    XEdgeFlagPointer(NULL, 0);

    gXClass.currProg = 0;
}

/*
================
GameSetLights

Sets the two lights with a direction for a kind of level
================
*/
void GameSetLights(eLightType lightType)
{
    s32 i;

    for (i = 1; i < 3; i++) {
        SetLight(i, &gLvlLights[lightType][i]);
    }
}
