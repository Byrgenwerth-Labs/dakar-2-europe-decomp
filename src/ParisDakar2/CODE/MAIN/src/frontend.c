// frontend.c -- the front end: its state and the functions that its scripts call

#include "common.h"
#include "snd/inc/snd.h"
#include "input/inc/input.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/mathtrig.h"
#include "res/inc/res.h"
#include "maths/inc/maths.h"

sFrontEndClass gFrontEndVar;
char gInfoBuffer[256];

/*
================
FEInputPadIsButtonHit

Whether a button of a player was hit, on the player's pad or on the second pair of pads. A GT steering wheel stands in for the pad there: its buttons
are translated
================
*/
bool FEInputPadIsButtonHit(u32 pad, eInputPadButton button)
{
    u32 bWheelWithOutPS2 = 0;

    if (InputPadIsButtonHit(pad, button)) {
        return true;
    }

    if (pad == 0 && FeckLibInputIsGTWheelActive(0)) {
        bWheelWithOutPS2 = 2;
    }
    if (pad == 1 && FeckLibInputIsGTWheelActive(1)) {
        bWheelWithOutPS2 = 3;
    }

    if (bWheelWithOutPS2) {
        switch (button) {
        case PAD_START:
            return InputPadIsButtonHit(bWheelWithOutPS2, PAD_R2);
        case PAD_DPAD_LEFT:
            return InputPadIsButtonHit(bWheelWithOutPS2, PAD_STICK1_LEFT);
        case PAD_DPAD_RIGHT:
            return InputPadIsButtonHit(bWheelWithOutPS2, PAD_STICK1_RIGHT);
        case PAD_TRIANGLE:
            return InputPadIsButtonHit(bWheelWithOutPS2, PAD_STICK1_DOWN);
        case PAD_CROSS:
            return InputPadIsButtonHit(bWheelWithOutPS2, PAD_STICK1_UP);
        case PAD_DPAD_UP:
            return InputPadIsButtonHit(bWheelWithOutPS2, PAD_R3);
        case PAD_DPAD_DOWN:
            return InputPadIsButtonHit(bWheelWithOutPS2, PAD_L3);

        case PAD_STICK1_LEFT:
        case PAD_STICK1_RIGHT:
        case PAD_STICK1_UP:
        case PAD_STICK1_DOWN:
            break;

        default:
            dprintf("hit: not supported on GT yet %d", button);
            break;
        }
    } else {
        return InputPadIsButtonHit(pad + 2, button);
    }

    return false;
}

/*
================
FEInputPadIsButtonHeld

The same for a button that is held
================
*/
bool FEInputPadIsButtonHeld(u32 pad, eInputPadButton button)
{
    u32 bWheelWithOutPS2 = 0;

    if (InputPadIsButtonHeld(pad, button)) {
        return true;
    }

    if (pad == 0 && FeckLibInputIsGTWheelActive(0)) {
        bWheelWithOutPS2 = 2;
    }
    if (pad == 1 && FeckLibInputIsGTWheelActive(1)) {
        bWheelWithOutPS2 = 3;
    }

    if (bWheelWithOutPS2) {
        switch (button) {
        case PAD_START:
            return InputPadIsButtonHeld(bWheelWithOutPS2, PAD_R2);
        case PAD_DPAD_LEFT:
            return InputPadIsButtonHeld(bWheelWithOutPS2, PAD_STICK1_LEFT);
        case PAD_DPAD_RIGHT:
            return InputPadIsButtonHeld(bWheelWithOutPS2, PAD_STICK1_RIGHT);
        case PAD_TRIANGLE:
            return InputPadIsButtonHeld(bWheelWithOutPS2, PAD_STICK1_DOWN);
        case PAD_CROSS:
            return InputPadIsButtonHeld(bWheelWithOutPS2, PAD_STICK1_UP);
        case PAD_DPAD_UP:
            return InputPadIsButtonHeld(bWheelWithOutPS2, PAD_R3);
        case PAD_DPAD_DOWN:
            return InputPadIsButtonHeld(bWheelWithOutPS2, PAD_L3);

        case PAD_STICK1_LEFT:
        case PAD_STICK1_RIGHT:
        case PAD_STICK1_UP:
        case PAD_STICK1_DOWN:
            break;

        default:
            dprintf("held: not supported on GT yet %d", button);
            break;
        }
    } else {
        return InputPadIsButtonHeld(pad + 2, button);
    }

    return false;
}

s32 gFrontEndMusicSource = -1;
bool bGamePlayed = false;
static s32 startPos = 1;
f32 feckZNear = 0.01f;
s32 gLoadingVehicle = -1;
char *gpPitCrews[18] = {
    "pit\\PitCar1.pss", "pit\\PitCar2.pss", "pit\\PitCar3.pss", "pit\\PitCar4.pss", "pit\\PitCar7.pss",
    "pit\\PitCar8.pss", "pit\\PitCar5.pss", "pit\\PitCar6.pss", "pit\\PitBike5.pss", "pit\\PitBike6.pss",
    "pit\\PitBike2.pss", "pit\\PitBike1.pss", "pit\\PitBike4.pss", "pit\\PitBike3.pss", "pit\\PitTrck3.pss",
    "pit\\PitTrck2.pss", "pit\\PitTrck1.pss", "pit\\PitTrck4.pss"
};
char *gpFirstPlace[18] = {
    "1st\\1stCar1.pss", "1st\\1stCar2.pss", "1st\\1stCar3.pss", "1st\\1stCar4.pss", "1st\\1stCar7.pss",
    "1st\\1stCar8.pss", "1st\\1stCar5.pss", "1st\\1stCar6.pss", "1st\\1stBike5.pss", "1st\\1stBike6.pss",
    "1st\\1stBike2.pss", "1st\\1stBike1.pss", "1st\\1stBike4.pss", "1st\\1stBike3.pss", "1st\\1stTrck3.pss",
    "1st\\1stTrck2.pss", "1st\\1stTrck1.pss", "1st\\1stTrck4.pss"
};
char *gpLastPlace[18] = {
    "4th\\4thCar1.pss", "4th\\4thCar2.pss", "4th\\4thCar3.pss", "4th\\4thCar4.pss", "4th\\4thCar7.pss",
    "4th\\4thCar8.pss", "4th\\4thCar5.pss", "4th\\4thCar6.pss", "4th\\4thBike5.pss", "4th\\4thBike6.pss",
    "4th\\4thBike2.pss", "4th\\4thBike1.pss", "4th\\4thBike4.pss", "4th\\4thBike3.pss", "4th\\4thTrck3.pss",
    "4th\\4thTrck2.pss", "4th\\4thTrck1.pss", "4th\\4thTrck4.pss"
};
char *gpUnveil[18] = {
    "unlock\\UlCar1.pss", "unlock\\UlCar.pss", "unlock\\UlCar.pss", "unlock\\UlCar2.pss", "unlock\\UlCar.pss",
    "unlock\\UlCar5.pss", "unlock\\UlCar3.pss", "unlock\\UlCar4.pss", "unlock\\UlBike.pss", "unlock\\UlBike3.pss",
    "unlock\\UlBike1.pss", "unlock\\UlBike2.pss", "unlock\\UlBike2.pss", "unlock\\UlBike.pss",
    "unlock\\UlTrck2.pss", "unlock\\UlTrck1.pss", "unlock\\UlTrck.pss", "unlock\\UlTrck.pss"
};
char *gpFailed[18] = {
    "fail\\FailCar1.pss", "fail\\FailCar2.pss", "fail\\FailCar3.pss", "fail\\FailCar4.pss", "fail\\FailCar7.pss",
    "fail\\FailCar8.pss", "fail\\FailCar5.pss", "fail\\FailCar6.pss", "fail\\FailBke5.pss", "fail\\FailBke6.pss",
    "fail\\FailBke2.pss", "fail\\FailBke1.pss", "fail\\FailBke4.pss", "fail\\FailBke3.pss", "fail\\FailTrk3.pss",
    "fail\\FailTrk2.pss", "fail\\FailTrk1.pss", "fail\\FailTrk4.pss"
};
u8 gbAvailVehicles[3][10] = {
    { 1, 1, 1 },
    { 1, 1 },
    { 1, 1, 1 }
};
char *gpPlayerVehicleMakes[] = {
    "Ford Ranger", "Toyota", "Mitsubishi", "Aixam", "Mitsubishi", "Mitsubishi", "Nissan", "Nissan", "KTM", "KTM",
    "BMW", "BMW", "Kawasaki", "Honda", "MAN", "Kamaz", "Hino", "Tatra"
};
char *gpPlayerVehicleModels[] = {
    "Protruck", "Hilux", "L200 Strakar", "Mega Desert", "Pajero", "Pajero Evo", "Patrol GR", "Pickup", "660 Rally",
    "LC8", "900RR", "650", "KLR650", "400", "", "", "", ""
};
char *gpPlayerVehicleModelsSpanish[] = {
    "Protruck", "Hilux", "L200 Strakar", "Mega Desert", "Montero", "Montero Evo", "Patrol GR", "Pickup",
    "660 Rally", "LC8", "900RR", "650", "KLR650", "400", "", "", "", ""
};
char *gpVehicleSelect4x4Text[] = {
    "Ford Ranger\nProtruck", "Toyota\nHilux", "Mitsubishi\nL200 Strakar", "Aixam Mega\nDesert",
    "Mitsubishi\nPajero", "Mitsubishi\nPajero Evo", "Nissan\nPatrol GR", "Nissan\nPickup"
};
char *gpVehicleSelect4x4TextSpanish[] = {
    "Ford Ranger\nProtruck", "Toyota\nHilux", "Mitsubishi\nL200 Strakar", "Aixam Mega\nDesert",
    "Mitsubishi\nMontero", "Mitsubishi\nMontero Evo", "Nissan\nPatrol GR", "Nissan\nPickup"
};
char *gpVehicleSelectMotorbikeText[] = {
    "KTM 660\nRally", "KTM LC8", "BMW 900RR", "BMW 650", "Kawasaki\nKLR650", "Honda 400", "Husqvarna 610",
    "Yamaha YZ 426F"
};
char *gpVehicleSelectTruckText[] = { "MAN", "Kamaz", "Hino", "Tatra" };
bool gb2ndScene = false;
bool gbDoneScene = false;
s32 gbSceneCounter = 0;

/*
================
FEPlayCutScene

Chooses the film that is shown after a stage: a new vehicle, the first or a later place at the end of the campaign, or its failure. When a new vehicle
comes together with one of the others, there are two films, and the new vehicle's is the second. Gives the unlocked things out before the last film.
Returns whether there is a film to play
================
*/
bool FEPlayCutScene(void)
{
    char *pVehicleUnlocked = NULL;
    char *pFirstPlace = NULL;
    char *pLastPlace = NULL;
    char *pCampaignFailed = NULL;
    s32 curVehicle;
    s32 musicStream = 0;
    bool bMovieToPlay;
    s32 i;

    curVehicle = vehicleLookup[gFrontEndVar.gameData.campaignVehicleType][gFrontEndVar.gameData.campaignVehicleSelect];

    switch (GameCheckUnlocks()) {
    case 1:
        pVehicleUnlocked = gpUnveil[0];
        break;
    case 2:
        pVehicleUnlocked = gpUnveil[7];
        break;
    case 3:
        pVehicleUnlocked = gpUnveil[5];
        break;
    case 4:
        pVehicleUnlocked = gpUnveil[6];
        break;
    case 5:
        pVehicleUnlocked = gpUnveil[3];
        break;
    case 6:
        pVehicleUnlocked = gpUnveil[12];
        break;
    case 7:
        pVehicleUnlocked = gpUnveil[10];
        break;
    case 8:
        pVehicleUnlocked = gpUnveil[9];
        break;
    case 9:
        pVehicleUnlocked = gpUnveil[14];
        break;
    case 10:
        pVehicleUnlocked = gpUnveil[15];
        break;
    }

    if (gScriptVar.pGameVarStruct->GameMode == 2) {
        bool bEndCampaign;

        // the second campaign goes the other way round
        if (gScriptVar.pGameVarStruct->bReverseMode & 2) {
            bEndCampaign = gScriptVar.pGameVarStruct->CurrentStage == 0;
        } else {
            bEndCampaign = gScriptVar.pGameVarStruct->CurrentStage == 11;
        }

        if (bEndCampaign) {
            if (FrontEndPlayerQualified()) {
                if (VehicleAIResultPlayerRow(0, 39) < 4) {
                    pFirstPlace = gpFirstPlace[curVehicle];
                } else {
                    pLastPlace = gpLastPlace[curVehicle];
                }
            }
        }

        if (!FrontEndPlayerQualified()) {
            pCampaignFailed = gpFailed[curVehicle];
        }
    }

    if (pVehicleUnlocked && (pFirstPlace || pLastPlace || pCampaignFailed)) {
        gb2ndScene = true;
    }

    *(char *) FeckLibGetMenuTag(93)->pFMV = 0;

    if (pVehicleUnlocked && ((gbDoneScene && gb2ndScene) || !gb2ndScene)) {
        // the front end's vehicle needs some frames to go
        for (i = 0; i < 50; i++) {
            if (VehicleFETerm()) {
                break;
            }
            XSwapBuffers();
        }
        strcpy(FeckLibGetMenuTag(93)->pFMV, pVehicleUnlocked);
        gbDoneScene = true;

        gScriptVar.pGameVarStruct->MusicGenre = 1374;

        if (gFrontEndVar.gameData.campaignVehicleType == 0) {
            musicStream = 92;
        } else if (gFrontEndVar.gameData.campaignVehicleType == 1) {
            if (curVehicle == 15) {
                musicStream = 97;
            } else {
                musicStream = 98;
            }
        } else {
            musicStream = 94;
        }
    } else if (pFirstPlace) {
        for (i = 0; i < 50; i++) {
            if (VehicleFETerm()) {
                break;
            }
            XSwapBuffers();
        }
        strcpy(FeckLibGetMenuTag(93)->pFMV, pFirstPlace);
        gbDoneScene = true;

        gScriptVar.pGameVarStruct->MusicGenre = 1375;

        if (gFrontEndVar.gameData.campaignVehicleType == 0) {
            musicStream = 102;
        } else if (gFrontEndVar.gameData.campaignVehicleType == 1) {
            musicStream = 103;
        } else {
            musicStream = 101;
        }
    } else if (pLastPlace) {
        for (i = 0; i < 50; i++) {
            if (VehicleFETerm()) {
                break;
            }
            XSwapBuffers();
        }
        strcpy(FeckLibGetMenuTag(93)->pFMV, pLastPlace);

        gScriptVar.pGameVarStruct->MusicGenre = 1375;

        gbDoneScene = true;
        musicStream = 96;
    } else if (pCampaignFailed) {
        for (i = 0; i < 50; i++) {
            if (VehicleFETerm()) {
                break;
            }
            XSwapBuffers();
        }
        strcpy(FeckLibGetMenuTag(93)->pFMV, pCampaignFailed);
        gbDoneScene = true;

        gScriptVar.pGameVarStruct->MusicGenre = 1377;

        if (gFrontEndVar.gameData.campaignVehicleType == 0) {
            musicStream = 95;
        } else if (gFrontEndVar.gameData.campaignVehicleType == 1) {
            musicStream = 100;
        } else {
            musicStream = 93;
        }
    } else {
        gScriptVar.pGameVarStruct->MusicGenre = 0;
    }

    bMovieToPlay = *(char *) FeckLibGetMenuTag(93)->pFMV != 0;
    if (bMovieToPlay) {
        gbSceneCounter++;
    }
    if (gbSceneCounter == 0 && !gb2ndScene) {
        GameRewardUnlocks();
    } else if (gbSceneCounter == 1 && !gb2ndScene) {
        GameRewardUnlocks();
    } else if (gbSceneCounter == 2 && gb2ndScene) {
        GameRewardUnlocks();
    }

    if (gbSceneCounter > 2) {
        bMovieToPlay = false;
    }

    if (gbDoneScene) {
        // the film brings its own music
        SndStop(gFrontEndMusicSource);
        SndDestroySource(gFrontEndMusicSource, 1);
        gFrontEndMusicSource = -1;
        SoundUpdate(1);

        SndKickTheIOP(1);

        if (bMovieToPlay) {
            gFrontEndMusicSource = SndCreateSource(255, musicStream);
        }
    }

    return bMovieToPlay;
}

/*
================
FEGetSetting

Returns one of a player's settings, or of those for the race, or 0
================
*/
s32 FEGetSetting(eFESetting setting, s32 player)
{
    sScriptGameVars *pVars = gScriptVar.pGameVarStruct;

    switch (setting) {
    case FE_SET_STEERING_SENSITIVITY:
        if (player == 0) {
            return pVars->SteeringSensitivity;
        }
        if (player == 1) {
            return pVars->SteeringSensitivityP2;
        }
        break;
    case FE_SET_TYRE_COMPOUND:
        if (player == 0) {
            return pVars->TyreCompound;
        }
        if (player == 1) {
            return pVars->TyreCompoundP2;
        }
        break;
    case FE_SET_TYRE_PRESSURE:
        if (player == 0) {
            return pVars->TyrePressure;
        }
        if (player == 1) {
            return pVars->TyrePressureP2;
        }
        break;
    case FE_SET_GEAR_RATIO:
        if (player == 0) {
            return pVars->GearRatio;
        }
        if (player == 1) {
            return pVars->GearRatioP2;
        }
        break;
    case FE_SET_SUSPENSION:
        if (player == 0) {
            return pVars->Suspension;
        }
        if (player == 1) {
            return pVars->SuspensionP2;
        }
        break;
    case FE_SET_GEARBOX_TYPE:
        if (player == 0) {
            return pVars->bAutoGearsP1;
        }
        if (player == 1) {
            return pVars->bAutoGearsP2;
        }
        break;
    case FE_SET_VIBRATION:
        if (player == 0) {
            return pVars->Vibration1;
        }
        if (player == 1) {
            return pVars->Vibration2;
        }
        break;
    case FE_SET_CONTROLLER_SETUP:
        if (player == 0) {
            return pVars->ControllerConfigP1;
        }
        if (player == 1) {
            return pVars->ControllerConfigP2;
        }
        break;
    case FE_SET_WHEEL_SETUP:
        if (player == 0) {
            return pVars->WheelConfigP1;
        }
        if (player == 1) {
            return pVars->WheelConfigP2;
        }
        break;
    case FE_SET_PLAYER_NAME:
        if (player == 0) {
            return pVars->pNameText;
        }
        if (player == 1) {
            return pVars->pNameText2;
        }
        break;
    case FE_SET_VEHICLE: {
        s32 curType, curSel;

        curType = gFrontEndVar.vehicleSelect.currentType[player];
        curSel = gFrontEndVar.vehicleSelect.currentSelect[player][curType];

        return vehicleLookup[curType][curSel];
    }
    case FE_SET_VEHICLETYPE: {
        s32 curType;    // our name

        curType = gFrontEndVar.vehicleSelect.currentType[player];

        return curType;
    }
    case FE_SET_REVERSEMODE:
        if (gScriptVar.pGameVarStruct->GameMode == 2) {
            return gScriptVar.pGameVarStruct->bReverseMode & 2;
        } else {
            return gScriptVar.pGameVarStruct->bReverseMode & 1;
        }
    case FE_SET_DIFFICULTY:
        if (gScriptVar.pGameVarStruct->GameMode == 2) {
            return gFrontEndVar.gameData.campaignDifficulty;
        } else {
            return gScriptVar.pGameVarStruct->Difficulty;
        }
    case FE_SET_DEFAULT_VIEW:
        return gFrontEndVar.gameData.defaultView[player];
    }

    return 0;
}

/*
================
FEGenerateResults

Fills the tables of records with drivers of the computer and random times. They run from the best time of a track to about its worst
================
*/
void FEGenerateResults(void)
{
    sRecordSet *pRecSet;
    s32 track, mode, vehicle, place;
    s32 best, worst;

    // always the same ones
    RandomSetSeed2(3787);

    for (vehicle = 0; vehicle < 3; vehicle++) {
        for (mode = 0; mode < 4; mode++) {
            for (track = 0; track < 12; track++) {
                best = gFrontEndVar.pFeckDataDat->pRecordSheet->limits[vehicle][mode][track].best;
                worst = gFrontEndVar.pFeckDataDat->pRecordSheet->limits[vehicle][mode][track].worst;

                pRecSet = &gFrontEndVar.config.RaceRecords.recordMode[mode][vehicle].track[track];

                for (place = 0; place < 10; place++) {
                    s32 pilotIdx;
                    s32 prevTimeMS;    // BUG: is read in the next turn of the loop, where it hasn't been set

                    switch (vehicle) {
                    case 0:
                        pilotIdx = RandomGet2() % gpVehicleAIStatistics->pChallengeDat->n4x4;
                        break;
                    case 1:
                        pilotIdx = RandomGet2() % gpVehicleAIStatistics->pChallengeDat->nBike;
                        break;
                    case 2:
                        pilotIdx = RandomGet2() % gpVehicleAIStatistics->pChallengeDat->nTruck;
                        break;
                    }

                    pRecSet->record[place].playerName[0] = 0;
                    pRecSet->record[place].pilotOrVehicleNumber = pilotIdx;

                    if (place == 0) {
                        pRecSet->record[place].minutes = (best / 60000) % 60;
                        pRecSet->record[place].seconds = (best / 1000) % 60;
                        pRecSet->record[place].hundredths = (best / 10) % 100;

                        prevTimeMS = best;
                    } else {
                        s32 step;

                        step = (worst - prevTimeMS) / (10 - place);
                        step *= 2;

                        prevTimeMS += RandomGet2() % step;

                        pRecSet->record[place].minutes = (prevTimeMS / 60000) % 60;
                        pRecSet->record[place].seconds = (prevTimeMS / 1000) % 60;
                        pRecSet->record[place].hundredths = (prevTimeMS / 10) % 100;
                    }
                }
            }
        }
    }
}

/*
================
FESetProfileToDefaults

Sets the profile and all settings of the menus to what a new player gets
================
*/
void FESetProfileToDefaults(void)
{
    sFrontEndClass *pG = &gFrontEndVar;
    s32 i;

    memset(&pG->gameData, 0, sizeof(sFrontEndGameData));

    pG->cheatCodeText[0] = 'A';

    pG->nameEntryText[0] = 'A';
    pG->nameEntryText[1] = 0;

    pG->nameEntryText2[0] = 'A';
    pG->cheatCodeText[1] = 0;
    pG->nameEntryText2[1] = 0;

    ScriptSetGameVar(SCRIPT_GAMEVAR_PGAMEDATA, (u32) &pG->gameData);
    gScriptVar.pGameVarStruct->pConfigData = (int) &pG->config;
    ScriptSetGameVar(SCRIPT_GAMEVAR_PSAVEINFODATA, (u32) &pG->saveInfoData);
    ScriptSetGameVar(SCRIPT_GAMEVAR_PCHEATCODETEXT, (u32) pG->cheatCodeText);
    ScriptSetGameVar(SCRIPT_GAMEVAR_PNAMETEXT, (u32) pG->nameEntryText);
    ScriptSetGameVar(SCRIPT_GAMEVAR_PNAMETEXT2, (u32) pG->nameEntryText2);

    ScriptSetGameVar(SCRIPT_GAMEVAR_HUDARROWS, 1);
    ScriptSetGameVar(SCRIPT_GAMEVAR_HUDARROWSTEMP, 1);
    ScriptSetGameVar(SCRIPT_GAMEVAR_HUDCOMPASS, 1);
    ScriptSetGameVar(SCRIPT_GAMEVAR_HUDCOMPASSTEMP, 1);
    ScriptSetGameVar(SCRIPT_GAMEVAR_HUDMAP, 1);
    ScriptSetGameVar(SCRIPT_GAMEVAR_HUDMAPTEMP, 1);
    ScriptSetGameVar(SCRIPT_GAMEVAR_HUDSPEEDO, 1);
    ScriptSetGameVar(SCRIPT_GAMEVAR_HUDSPEEDOTEMP, 1);

    ScriptSetGameVarF(SCRIPT_GAMEVAR_COPILOTVOL, 7.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_COPILOTVOLTEMP, 7.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_SFXVOL, 7.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_SFXVOLTEMP, 7.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_MUSICVOL, 7.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_MUSICVOLTEMP, 7.0f);

    gScriptVar.pGameVarStruct->Speaker = gScriptVar.pGameVarStruct->SpeakerTemp = 1;

    ScriptSetGameVarF(SCRIPT_GAMEVAR_GEARRATIO, 2.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_GEARRATIOP2, 2.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_GEARRATIOTEMP, 2.0f);

    ScriptSetGameVar(SCRIPT_GAMEVAR_STEERINGSENSITIVITY, 2);
    ScriptSetGameVar(SCRIPT_GAMEVAR_STEERINGSENSITIVITYP2, 2);
    ScriptSetGameVar(SCRIPT_GAMEVAR_STEERINGSENSITIVITYTEMP, 2);

    ScriptSetGameVarF(SCRIPT_GAMEVAR_SUSPENSION, 2.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_SUSPENSIONTEMP, 2.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_SUSPENSIONP2, 2.0f);

    ScriptSetGameVarF(SCRIPT_GAMEVAR_TYRECOMPOUND, 2.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_TYRECOMPOUNDP2, 2.0f);
    ScriptSetGameVar(SCRIPT_GAMEVAR_TYRECOMPOUNDTEMP, 2);

    ScriptSetGameVarF(SCRIPT_GAMEVAR_TYREPRESSURE, 2.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_TYREPRESSUREP2, 2.0f);
    ScriptSetGameVarF(SCRIPT_GAMEVAR_TYREPRESSURETEMP, 2.0f);

    gScriptVar.pGameVarStruct->Vibration1 = 1;
    gScriptVar.pGameVarStruct->Vibration1Temp = 1;
    gScriptVar.pGameVarStruct->Vibration2 = 1;
    gScriptVar.pGameVarStruct->Vibration2Temp = 1;

    gScriptVar.pGameVarStruct->TracksEasyArcade = gScriptVar.pGameVarStruct->TracksMediumArcade
            = gScriptVar.pGameVarStruct->TracksHardArcade = 3;

    gScriptVar.pGameVarStruct->TracksEasyCamp = gScriptVar.pGameVarStruct->TracksMediumCamp
            = gScriptVar.pGameVarStruct->TracksHardCamp = 1;

    gScriptVar.pGameVarStruct->bCommentator = gScriptVar.pGameVarStruct->bCommentatorTemp = 1;

    for (i = 0; i < 2; i++) {
        s32 defMode = 2;

        // a wheel starts with another view than a pad
        if (i == 0) {
            if (InputPadGetCaps(2) & 0x40) {
                defMode = 1;
            }
            if (InputPadGetCaps(2) & 0x80) {
                defMode = 1;
            }
        } else if (i == 1) {
            if (InputPadGetCaps(3) & 0x80) {
                defMode = 1;
            }
            if (InputPadGetCaps(3) & 0x40) {
                defMode = 1;
            }
        }

        gFrontEndVar.gameData.defaultView[i] = defMode;
    }

    gScriptVar.pGameVarStruct->CurrentStage = 0;
    gScriptVar.pGameVarStruct->bCampaignStarted = 0;
    gScriptVar.pGameVarStruct->bReverseMode = 0;
    gScriptVar.pGameVarStruct->bUnlockReverse = 0;
    gScriptVar.pGameVarStruct->Difficulty = 1;
    gScriptVar.pGameVarStruct->bMusicUnlock = 0;

    gScriptVar.pGameVarStruct->bAutoGearsP1 = gScriptVar.pGameVarStruct->bAutoGearsP2 = gScriptVar.pGameVarStruct->bAutoGearsTemp = 0;

    memset(gFrontEndVar.vehicleSelect.currentSelect, 0, sizeof(gFrontEndVar.vehicleSelect.currentSelect));
    memset(gFrontEndVar.vehicleSelect.currentType, 0, sizeof(gFrontEndVar.vehicleSelect.currentType));

    gScriptVar.pGameVarStruct->bArcadeStage1 = gScriptVar.pGameVarStruct->bArcadeStage2 = gScriptVar.pGameVarStruct->bArcadeStage3 = 0;

    gScriptVar.pGameVarStruct->ControllerConfigP1 = 0;
    gScriptVar.pGameVarStruct->ControllerConfigP2 = 0;
    gScriptVar.pGameVarStruct->ControllerConfigP1Temp = 0;
    gScriptVar.pGameVarStruct->ControllerConfigP2Temp = 0;

    gScriptVar.pGameVarStruct->bCheat1Active = gScriptVar.pGameVarStruct->bCheat2Active = gScriptVar.pGameVarStruct->bCheat3Active = 0;
}

/*
================
FrontEndPreInit

Loads the front end table, resets the configuration and results, and reads the system language and screen aspect
================
*/
void FrontEndPreInit(char *pFeckDataResFilename)
{
    sFrontEndClass *pG = &gFrontEndVar;

    pG->pFeckDataDat = NULL;

    FrontEndCampaignTimeMSReset();

    FrontEndChangeState(FE_STATE_NOT_LOADED);

    ResLoad(pFeckDataResFilename, (void **) &pG->pFeckDataDat, 0xFFFFFFFF);

    gZoomSmallMod = 1.07f;

    memset(&pG->config, 0, sizeof(sFrontEndConfig));

    FESetProfileToDefaults();

    FrontEndVehicleSelectInit();

    FEGenerateResults();

    pG->nextFrontEnd = pG->pFeckDataDat->activeFrontEnd;

    pG->linkModeStore[0] = pG->linkModeStore[1] = pG->linkModeStore[2] = pG->linkModeStore[3] = 0;

    pG->bAttractMovie = false;

    gScriptVar.pGameVarStruct->CardSelectedCard = 0;

    ScfGetSystemSettings();

    switch (gScfSettingsVar.language) {
    case SCF_FRENCH_LANGUAGE:
        gScriptVar.pGameVarStruct->Language = 1;
        break;
    case SCF_SPANISH_LANGUAGE:
        gScriptVar.pGameVarStruct->Language = 3;
        break;
    case SCF_GERMAN_LANGUAGE:
        gScriptVar.pGameVarStruct->Language = 2;
        break;
    case SCF_ITALIAN_LANGUAGE:
        gScriptVar.pGameVarStruct->Language = 4;
        break;
    case SCF_DUTCH_LANGUAGE:
    case SCF_PORTUGUESE_LANGUAGE:
        gScriptVar.pGameVarStruct->Language = 0;
        break;
    default:
        gScriptVar.pGameVarStruct->Language = 0;
        break;
    }

    if (gScfSettingsVar.aspect == SCF_ASPECT_169) {
        gScriptVar.pGameVarStruct->Widescreen = 1;
    }

    FrontEndRegisterScriptFunctions();
}

/*
================
FrontEndPostTerm

Frees the front end table if it is loaded
================
*/
void FrontEndPostTerm(void)
{
    sFrontEndClass *pG = &gFrontEndVar;

    if (pG->pFeckDataDat) {
        ResFree((void **) &pG->pFeckDataDat);
    }
}

/*
================
FrontEndInit

Initialises the menus, film playback, vehicle preview, sound and memory card slots for the active front end
================
*/
void FrontEndInit(void)
{
    sFrontEndClass *pG = &gFrontEndVar;

    pG->bInitialised = true;
    pG->pFeckDataDat->activeFrontEnd = pG->nextFrontEnd;
    pG->bReload = false;

    gScriptVar.pGameVarStruct->CurrentPad = 0;
    FeckLibInputSetActivePad(0);

    FeckLibInit();

    FMVInit(false);
    FMVChDir("movies\\");

    startPos = 1;

    if (pG->pFeckDataDat->activeFrontEnd == 0) {
        VehicleFEInit();
        SoundFrontEndInit();
    }

    if (pG->pFeckDataDat->activeFrontEnd == 0 || pG->pFeckDataDat->activeFrontEnd == 2) {
        static eMemCardResult slotResult;

        MemCardInit();
        CardSlotInit(sizeof(sFrontEndConfig), sizeof(sFrontEndGameData), 5);
    }
}

/*
================
FrontEndLoad

Loads the text and menu resources for the next front end and updates its link mode and sound levels
================
*/
void FrontEndLoad(void)
{
    sFrontEndClass *pG = &gFrontEndVar;
    bool bComingbackfromgame;

    bComingbackfromgame = (pG->pFeckDataDat->activeFrontEnd == 1);

    pG->pFeckDataDat->activeFrontEnd = pG->nextFrontEnd;

    if (bGamePlayed && pG->pFeckDataDat->activeFrontEnd == 0) {
        bGamePlayed = false;
        GameInitFrontEndFromGame();
    }

    FeckLibInputSetLinkMode(pG->linkModeStore[pG->pFeckDataDat->activeFrontEnd]);
    FeckLibResSTCLoad(pG->pFeckDataDat->ppSTCFilenames[pG->pFeckDataDat->activeFrontEnd]);
    FeckLibResLoad(pG->pFeckDataDat->ppFekFilenames[pG->pFeckDataDat->activeFrontEnd]);
    FeckLibInputSetActivePad(0);

    FrontEndChangeState(FE_STATE_LOADED);

    if (bComingbackfromgame) {
        if (gFrontEndVar.linkModeStore[0] == 1) {
            gFrontEndVar.linkModeStore[0] = 3;
        }
    }

    SoundSetLevels();
}

/*
================
FrontEndTerm

Saves the current link mode and shuts down the vehicle preview, music, memory card, menus and film playback
================
*/
void FrontEndTerm(void)
{
    sFrontEndClass *pG = &gFrontEndVar;
    s32 i;

    pG->linkModeStore[pG->pFeckDataDat->activeFrontEnd] = FeckLibInputGetLinkMode();

    if (pG->pFeckDataDat->activeFrontEnd == 0) {
        printf("Front End Term ReplaySave Term\n");
        ReplaySaveTerm();

        for (i = 0; i < 50; i++) {
            if (VehicleFETerm()) {
                break;
            }
            XSwapBuffers();
        }
    }

    if (gFrontEndMusicSource != -1) {
        SndStop(gFrontEndMusicSource);
        SndDestroySource(gFrontEndMusicSource, 1);
        gFrontEndMusicSource = -1;
        SoundUpdate(1);
        SndKickTheIOP(1);
    }

    SoundFrontEndTerm();

    if (gFrontEndVar.pFeckDataDat->activeFrontEnd == 0 || gFrontEndVar.pFeckDataDat->activeFrontEnd == 2) {
        CardSlotTerm();
        MemCardTerm();
    }

    SoundSetLevels();

    pG->bInitialised = false;
    FeckLibTerm();
    FrontEndChangeState(FE_STATE_NOT_LOADED);
    FMVTerm();

    for (i = 0; i < 15; i++) {
    }
}

/*
================
FrontEndChangeState

Sets the state
================
*/
void FrontEndChangeState(eFEState state)
{
    sFrontEndClass *pG = &gFrontEndVar;

    pG->state = state;
}

/*
================
FrontEndUpdate

Runs the front end for a frame: what each menu needs (the vehicles, the films and the music), the steering wheels, and the script. Loads the front end
if need be
================
*/
void FrontEndUpdate(sGameClass *pGameVar)
{
    static u32 fePrevTime = 0;
    sFrontEndClass *pG = &gFrontEndVar;

    if (pG->pFeckDataDat->activeFrontEnd == 0) {
        // after a slow frame the background film goes on at once, otherwise in every second frame
        if (GetTimeMS() - fePrevTime >= 22) {
            gFMVVar.bFrame = false;
        }

        fePrevTime = GetTimeMS();

        if (pG->state == FE_STATE_LOADED) {
            // 3787 ends the background film and the music
            if (gScriptVar.pGameVarStruct->MusicGenre == 3787) {
                if (gFMVVar.fullName[0]) {
                    FMVChangeBackground("");
                    gScriptVar.pGameVarStruct->MusicGenre = 0;
                    SndStop(gFrontEndMusicSource);
                    SndDestroySource(gFrontEndMusicSource, 1);
                    gFrontEndMusicSource = -1;
                    SoundUpdate(1);

                    SndKickTheIOP(1);
                }
            }

            if (gFeckLibVar.currentMenu == 7) {
                if (gLoadingVehicle >= 0) {
                    if (VehicleFEStreamLoad(gLoadingVehicle)) {
                        gLoadingVehicle = -1;
                        DebugPrintf(4, "Vehicle Finished loading\n");
                    }

                    // no choice before the vehicle is there
                    if (FeckLibInputIsFireButtonHit()) {
                        InputPadClearHitsAllPads();
                        SoundFeckSound(4);
                    }
                }
            }

            if (gFeckLibVar.previousMenu == 3) {
                if (gScriptVar.pGameVarStruct->GameMode == 2) {
                    gFrontEndVar.gameData.campaignDifficulty = gScriptVar.pGameVarStruct->Difficulty;
                }
            }

            if (gFeckLibVar.currentMenu == 63) {
                FeckLibInputSetLinkMode(0);
            }

            // the film of the pit crew brings its own music, which starts with the first picture
            if (gFeckLibVar.currentMenu == 81) {
                if (gFrontEndMusicSource != -1) {
                    if (gFMVPs2Var.mp.frameCount > 0) {
                        SndPlay(gFrontEndMusicSource, 0);
                    }
                }
            } else if (gFeckLibVar.nextMenu == 81) {
                u32 tries = 250;

                gScriptVar.pGameVarStruct->MusicGenre = 0;

                while (tries--) {
                    if (tries == 0) {
                        if (!VehicleFETerm()) {
                            printf("VehicleFETerm timeout!!!!!!!!!!!\n\n");
                        }
                    } else {
                        if (VehicleFETerm()) {
                            break;
                        }

                        XSwapBuffers();
                    }
                }

                strcpy(FeckLibGetMenuTag(81)->pFMV, gpPitCrews[vehicleLookup[pG->gameData.campaignVehicleType][pG->gameData.campaignVehicleSelect]]);

                SndStop(gFrontEndMusicSource);
                SndDestroySource(gFrontEndMusicSource, 1);
                gFrontEndMusicSource = -1;
                SoundUpdate(1);

                SndKickTheIOP(1);

                gFrontEndMusicSource = SndCreateSource(255, 99);
            }

            if (gFeckLibVar.currentMenu == 2 || gFeckLibVar.currentMenu == 19) {
                gb2ndScene = false;
                gbDoneScene = false;
                gbSceneCounter = 0;
            }

            if (gFeckLibVar.previousMenu != 7) {
                if (gFeckLibVar.currentMenu == 66 && gb2ndScene && gbSceneCounter < 2) {
                    if (FEPlayCutScene()) {
                        gFeckLibVar.nextMenu = 93;
                        gFeckLibVar.currentMenu = 93;
                        gFeckLibVar.previousMenu = 0;
                        FeckLibSwitchMenuPtr(FeckLibGetMenuTag(93));
                    }
                }

                if (gFeckLibVar.currentMenu == 93) {
                    if (!gbDoneScene) {
                        FEPlayCutScene();
                    }

                    if (gFrontEndMusicSource != -1) {
                        if (gFMVPs2Var.mp.frameCount > 0) {
                            SndPlay(gFrontEndMusicSource, 0);
                        }
                    }
                } else if (gFeckLibVar.nextMenu == 93) {
                    if (!FEPlayCutScene()) {
                        gFeckLibVar.nextMenu = 66;
                    }
                }
            }

            if (gFeckLibVar.currentMenu == 61) {
                FESetProfileToDefaults();
            }

            if (gFeckLibVar.currentMenu == 6 || gFeckLibVar.currentMenu == 81) {
                XEnable(X_HALF_FRAME_RATE);
            } else {
                XDisable(X_HALF_FRAME_RATE);
            }

            if (gFeckLibVar.currentMenu == 20) {
                gScriptVar.pGameVarStruct->GameMode = 0;
            }

            // half a minute without a button starts the demo
            if (gFeckLibVar.currentMenu == 30 || gFeckLibVar.currentMenu == 85) {
                s32 ms;

                ms = gFeckLibVar.menuFrac * gFeckLibResVar.pFeckProject->m_menuFade;
                if (InputPadIsAnyButtonHit(0)) {
                    gFeckLibVar.menuFrac = 1.0f;
                }
                if (ms > 30000) {
                    pG->bExit = true;

                    gScriptVar.pGameVarStruct->GameMode = 6;
                }
            }

            if (gFeckLibVar.nextMenu == 2 && gFeckLibVar.currentMenu == 2) {
                FeckLibInputSetLinkMode(0);

                gScriptVar.pGameVarStruct->ReplaySaveMode = 0;
            }

            if (gFeckLibVar.currentMenu == 3) {
                if (gScriptVar.pGameVarStruct->bCampaignStarted == 0) {
                    FrontEndCampaignTimeMSReset();
                }
            }

            if (gFrontEndMusicSource == -1) {
                bool bStartIt = false;

                // the menus with films are without the music, and the title waits for the start button
                if (gFeckLibVar.currentMenu < 80 || gFeckLibVar.currentMenu > 87) {
                    if (gFeckLibVar.currentMenu == 30) {
                        if (FEInputPadIsButtonHit(0, PAD_START)) {
                            bStartIt = true;
                        }
                    } else {
                        bStartIt = gFeckLibVar.currentMenu != 0;
                    }

                    if (bStartIt) {
                        gFrontEndMusicSource = SndCreateSource(255, 1);

                        SndPlay(gFrontEndMusicSource, 0);
                    }
                }
            }
        }
    }

    StringTableSetLanguage(ScriptGetGameVar(SCRIPT_GAMEVAR_LANGUAGE));

    // which players had a wheel before goes 5 bits up, which have one now goes to the bottom
    if ((gScriptVar.pGameVarStruct->bWheelMode & 3) == 3) {
        gScriptVar.pGameVarStruct->bWheelMode = 96;
    } else if (gScriptVar.pGameVarStruct->bWheelMode & 1) {
        gScriptVar.pGameVarStruct->bWheelMode = 32;
    } else if (gScriptVar.pGameVarStruct->bWheelMode & 2) {
        gScriptVar.pGameVarStruct->bWheelMode = 64;
    }

    if (InputPadGetCaps(2) & 0x40) {
        gScriptVar.pGameVarStruct->bWheelMode |= 1;
    }
    if (InputPadGetCaps(3) & 0x40) {
        gScriptVar.pGameVarStruct->bWheelMode |= 2;
    }
    if (InputPadGetCaps(2) & 0x80) {
        gScriptVar.pGameVarStruct->bWheelMode |= 4;
    }
    if (InputPadGetCaps(3) & 0x80) {
        gScriptVar.pGameVarStruct->bWheelMode |= 8;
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

    if (!pG->bInitialised) {
        FrontEndInit();
    }

    if (pG->state == FE_STATE_LOADED) {
        XVideoAdjust(ScriptGetGameVar(SCRIPT_GAMEVAR_SCREENOFFSETXTEMP), ScriptGetGameVar(SCRIPT_GAMEVAR_SCREENOFFSETYTEMP));

        FMVPlayBackgroundUpdate();

        FontSetDefaults();
        FontSetColour(0x03030303);
        FontPrint(0.0f, 0.0f, true, ".");

        FeckLibProcess();

        if (gCardSlotVar.pSlotData) {
            gScriptVar.pGameVarStruct->PosL1 = ((sFrontEndConfig *) gCardSlotVar.pSlotData)->lastSavedProfile;
        }
    }

    if (pG->state == FE_STATE_NOT_LOADED) {
        FrontEndLoad();

        FMVChDir("movies\\");
    }
}

static char *VehicleStats[22][3] = {
    { "5,400cc", "1,800kg", "5" },
    { "4,200cc", "2,115kg", "5" },
    { "3,500cc", "1,750kg", "6" },
    { "3,500cc", "1,750kg", "6" },
    { "3,500cc", "1,750kg", "6" },
    { "3,500cc", "1,750kg", "6" },
    { "4,500cc", "1,680kg", "5" },
    { "3,300cc", "2,100kg", "5" },
    { "397cc", "150kg", "5" },
    { "651cc", "155kg", "5" },
    { "942cc", "198kg", "6" },
    { "900cc", "190kg", "6" },
    { "700cc", "168kg", "5" },
    { "651cc", "153kg", "5" },
    { "5,313cc", "9,000kg", "8" },
    { "9,000cc", "13,000kg", "9" },
    { "7,961cc", "7,000kg", "7" },
    { "8,000cc", "11,000kg", "8" }
};

/*
================
FrontEndRender

Draws the menus. The menu with the results gets its table, and the vehicle menu the data of the vehicle, if the player has it. Ends the front end when
it is time
================
*/
void FrontEndRender(void)
{
    sFrontEndClass *pG = &gFrontEndVar;
    sVehicleSelect *pV = &pG->vehicleSelect;
    s32 currentType, currentLookup;
    s32 player;

    player = gScriptVar.pGameVarStruct->CurrentPad;
    currentType = pV->currentType[player];
    currentLookup = vehicleLookup[currentType][pV->currentSelect[player][currentType]];

    if (pG->state == FE_STATE_LOADED) {
        GameResetStates();
        FontSetDefaults();
        FontSetColour(0x03030303);
        FontPrint(0.0f, 0.0f, true, ".");

        FeckLibRender();

        if (gFeckLibVar.currentMenu == 21 && pG->pFeckDataDat->activeFrontEnd == 0) {
            FEDisplayResults(192.0f, 5, 10, false);
        }

        if (gFeckLibVar.currentMenu == 6 && gFrontEndVar.pFeckDataDat->activeFrontEnd == 0) {
            if (gScriptVar.pGameVarStruct->bCheat1Active || gbAvailVehicles[currentType][pV->currentSelect[player][currentType]]) {
                s32 y = 332;

                FontSetDefaults();
                FontSetResidentFont(0);
                FontSetColour(0xB6F9CC8A);
                FontSetJustify(FONT_JUSTIFY_NONE, FONT_V_TOP);

                y += FontPrintf(108.0f, y, true, "%s: %s", StringTableGetString(1361), VehicleStats[currentLookup][0]);
                y += FontPrintf(108.0f, y, true, "%s: %s", StringTableGetString(1359), VehicleStats[currentLookup][1]);

                if (currentType == 0) {
                    FontPrintf(108.0f, y, true, "%s: %s %s", StringTableGetString(1360), VehicleStats[currentLookup][2],
                            StringTableGetString(1358));
                }
                {
                    char *pVehName;

                    FontSetColour(0xFFF5A936);
                    FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_TOP);
                    FontSetResidentFont(1);
                    FontSetZoom(0.9f);

                    // each table begins with the first vehicle of its kind
                    if (currentType == 0) {
                        if (gScriptVar.pGameVarStruct->Language != 3) {
                            pVehName = gpVehicleSelect4x4Text[currentLookup];
                        } else {
                            pVehName = gpVehicleSelect4x4TextSpanish[currentLookup];
                        }
                    } else if (currentType == 1) {
                        pVehName = gpVehicleSelectTruckText[currentLookup - 14];
                    } else if (currentType == 2) {
                        pVehName = gpVehicleSelectMotorbikeText[currentLookup - 8];
                    }

                    FontPrint(0.0f, 410.0f, true, pVehName);
                }
            }
        }

        if (pG->bReload) {
            FrontEndTerm();
        } else if (gFrontEndVar.bExit) {
            FrontEndTerm();
        }
    }
}

/*
================
FrontEndUseRes

Selects the next front end index to load and returns the active one
================
*/
u32 FrontEndUseRes(u32 fekIdx)
{
    sFrontEndClass *pG = &gFrontEndVar;
    u32 prevIdx;

    if (pG->pFeckDataDat) {
        prevIdx = pG->pFeckDataDat->activeFrontEnd;
        pG->nextFrontEnd = fekIdx;
    }

    // BUG: prevIdx is uninitialised when pFeckDataDat is NULL
    return prevIdx;
}

/*
================
FrontEndVehicleSelectInit

Resets both players' vehicle selections and copies the counts of cars, trucks and bikes from the vehicle data
================
*/
void FrontEndVehicleSelectInit(void)
{
    sVehicleSelect *pG = &gFrontEndVar.vehicleSelect;
    u32 i;
    u32 player;

    for (player = 0; player < 2; player++) {
        pG->currentType[player] = 0;

        pG->vehicleCount[0] = gVehicleVar.pAllVehData->num4x4;
        pG->vehicleCount[1] = gVehicleVar.pAllVehData->numTruck;
        pG->vehicleCount[2] = gVehicleVar.pAllVehData->numBike;

        for (i = 0; i < 3; i++) {
            pG->currentSelect[player][i] = 0;
        }
    }

    DebugPrintf(4, "\n** Vehicle Select -->\n");
    DebugPrintf(4, "NumCars   = %d\n", pG->vehicleCount[0]);
    DebugPrintf(4, "NumTrucks = %d\n", pG->vehicleCount[1]);
    DebugPrintf(4, "NumBikes  = %d\n", pG->vehicleCount[2]);
    DebugPrintf(4, "<-- Vehicle Select **\n\n");
}

/*
================
ScriptFnFEGetSaveInfo

Script function: reads what is saved in a slot of the memory card, and returns a text about it: the name of the profile, or what the player has
reached
================
*/
u32 ScriptFnFEGetSaveInfo(sScriptParameters *pParams)
{
    static char pFEScriptBuf[256];
    sFrontEndClass *pG = &gFrontEndVar;
    s32 infoCode = pParams->uParameters.scInt[2];

    CardSlotGetSaveInfo(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1], (char *) &pG->saveInfoData);

    switch (infoCode) {
    case 0:
        if (pG->saveInfoData.profileName[0]) {
            strcpy(pFEScriptBuf, pG->saveInfoData.profileName);
        } else {
            strcpy(pFEScriptBuf, "-");
        }
        break;
    case 1:
        if (pG->saveInfoData.profileName[0]) {
            char buf[256];
            s32 campStage;
            s32 arcadeTracks, multiplayerTracks;
            s32 cars, trucks, bikes;
            s32 i;

            arcadeTracks = MIN(pG->saveInfoData.scriptVars.TracksEasyArcade, 12);
            multiplayerTracks = MIN(MAX(pG->saveInfoData.scriptVars.TracksEasyCamp, pG->saveInfoData.scriptVars.TracksEasyArcade), 12);

            cars = 0;
            trucks = 0;
            bikes = 0;

            for (i = 0; i < 8; i++) {
                cars += gbAvailVehicles[0][i];
            }
            for (i = 0; i < 4; i++) {
                trucks += gbAvailVehicles[1][i];
            }
            for (i = 0; i < 6; i++) {
                bikes += gbAvailVehicles[2][i];
            }

            sprintf(buf, "%s: %s %d - %s %d\n%s: %d  %s: %d  %s: %d\n", StringTableGetString(1147), StringTableGetString(1006), arcadeTracks,
                    StringTableGetString(1008), multiplayerTracks, StringTableGetString(1027), cars, StringTableGetString(1028), trucks,
                    StringTableGetString(1029), bikes);

            strcpy(pFEScriptBuf, buf);

            if (pG->saveInfoData.scriptVars.bCampaignStarted) {
                char **ppVehicleModels;

                if (gScriptVar.pGameVarStruct->Language != 3) {
                    ppVehicleModels = gpPlayerVehicleModels;
                } else {
                    ppVehicleModels = gpPlayerVehicleModelsSpanish;
                }

                if (pG->saveInfoData.scriptVars.bReverseMode & 2) {
                    campStage = 12 - pG->saveInfoData.scriptVars.CurrentStage;
                    sprintf(buf, "%s: %s %d\n(%s%s%s)\n\n", StringTableGetString(1369),
                            StringTableGetString(1017 + pG->saveInfoData.campaignDifficulty), campStage,
                            gpPlayerVehicleMakes[vehicleLookup[pG->saveInfoData.campaignVehicleType][pG->saveInfoData.campaignVehicleSelect]],
                            pG->saveInfoData.campaignVehicleType == 1 ? "" : " ",
                            ppVehicleModels[vehicleLookup[pG->saveInfoData.campaignVehicleType][pG->saveInfoData.campaignVehicleSelect]]);
                } else {
                    campStage = pG->saveInfoData.scriptVars.CurrentStage + 1;
                    sprintf(buf, "%s: %s %d\n(%s%s%s)\n\n", StringTableGetString(1368),
                            StringTableGetString(1017 + pG->saveInfoData.campaignDifficulty), campStage,
                            gpPlayerVehicleMakes[vehicleLookup[pG->saveInfoData.campaignVehicleType][pG->saveInfoData.campaignVehicleSelect]],
                            pG->saveInfoData.campaignVehicleType == 1 ? "" : " ",
                            ppVehicleModels[vehicleLookup[pG->saveInfoData.campaignVehicleType][pG->saveInfoData.campaignVehicleSelect]]);
                }

                strcat(pFEScriptBuf, buf);
            }
        } else {
            strcpy(pFEScriptBuf, " ");
        }
        break;
    }

    return (u32) pFEScriptBuf;
}

/*
================
ScriptFnFEPrepareSave

Script function: carries the profile over between the menus' variables and the data that is saved.
0 takes the variables from the loaded data, 1 puts them into the data to save, 2 loads the profile that was saved last and takes only the settings
from it
================
*/
void ScriptFnFEPrepareSave(sScriptParameters *pParams)
{
    sFrontEndClass *pG = &gFrontEndVar;
    s32 type, vehicle;
    s32 bForSave = pParams->uParameters.scInt[0];
    s32 profileLocation = pParams->uParameters.scInt[1];

    switch (bForSave) {
    case 0: {
        u32 dontLoad[18];

        strncpy(pG->nameEntryText, pG->gameData.profileName, sizeof(pG->gameData.profileName) - 1);
        pG->nameEntryText[sizeof(pG->gameData.profileName) - 1] = 0;

        for (type = 0; type < 3; type++) {
            for (vehicle = 0; vehicle < 10; vehicle++) {
                gbAvailVehicles[type][vehicle] = pG->gameData.gbAvailVehicles[type][vehicle];
            }
        }

        // the animated positions of the menus go on as they are
        memcpy(dontLoad, &gScriptVar.pGameVarStruct->RotateAngle1, sizeof(dontLoad));
        memcpy(gScriptVar.pGameVarStruct, &pG->gameData.scriptVars, sizeof(sScriptGameVars));
        memcpy(&gScriptVar.pGameVarStruct->RotateAngle1, dontLoad, sizeof(dontLoad));

        ScriptSetGameVar(SCRIPT_GAMEVAR_PGAMEDATA, (u32) &gFrontEndVar.gameData);
        ScriptSetGameVar(SCRIPT_GAMEVAR_PNAMETEXT, (u32) gFrontEndVar.nameEntryText);
        ScriptSetGameVar(SCRIPT_GAMEVAR_PNAMETEXT2, (u32) gFrontEndVar.nameEntryText2);
        ScriptSetGameVar(SCRIPT_GAMEVAR_PCHEATCODETEXT, (u32) gFrontEndVar.cheatCodeText);
        ScriptSetGameVar(SCRIPT_GAMEVAR_PSAVEINFODATA, (u32) &gFrontEndVar.saveInfoData);
        gScriptVar.pGameVarStruct->pConfigData = (int) &pG->config;
        break;
    }
    case 1:
        strncpy(pG->gameData.profileName, pG->nameEntryText, sizeof(pG->gameData.profileName) - 1);
        pG->gameData.profileName[sizeof(pG->gameData.profileName) - 1] = 0;

        if (gScriptVar.pGameVarStruct->CheckNum == 0) {
            RandomSetSeed2(GetTimeMS());
            gScriptVar.pGameVarStruct->CheckNum = pG->gameData.CheckNum = RandomGet2();
        }

        pG->config.language = gScriptVar.pGameVarStruct->Language;
        pG->config.lastSavedProfile = profileLocation;

        for (type = 0; type < 3; type++) {
            for (vehicle = 0; vehicle < 10; vehicle++) {
                pG->gameData.gbAvailVehicles[type][vehicle] = gbAvailVehicles[type][vehicle];
            }
        }
        memcpy(&pG->gameData.scriptVars, gScriptVar.pGameVarStruct, sizeof(sScriptGameVars));

        // cheats aren't saved
        pG->gameData.scriptVars.bCheat1Active = pG->gameData.scriptVars.bCheat2Active = pG->gameData.scriptVars.bCheat3Active = 0;
        break;
    case 2:
        CardSlotLoadGame(gScriptVar.pGameVarStruct->CardSelectedCard, pG->config.lastSavedProfile, (char *) &pG->saveInfoData);
        if (pG->saveInfoData.CheckNum) {
            // BUG: the profile was loaded into saveInfoData, but these are the vehicles of gameData
            for (type = 0; type < 3; type++) {
                for (vehicle = 0; vehicle < 10; vehicle++) {
                    gbAvailVehicles[type][vehicle] |= pG->gameData.gbAvailVehicles[type][vehicle];
                }
            }

            ScriptSetGameVarF(SCRIPT_GAMEVAR_COPILOTVOL, pG->saveInfoData.scriptVars.CoPilotVol);
            ScriptSetGameVarF(SCRIPT_GAMEVAR_COPILOTVOLTEMP, pG->saveInfoData.scriptVars.CoPilotVolTemp);
            ScriptSetGameVarF(SCRIPT_GAMEVAR_SFXVOL, pG->saveInfoData.scriptVars.SfxVol);
            ScriptSetGameVarF(SCRIPT_GAMEVAR_SFXVOLTEMP, pG->saveInfoData.scriptVars.SfxVolTemp);
            ScriptSetGameVarF(SCRIPT_GAMEVAR_MUSICVOL, pG->saveInfoData.scriptVars.MusicVol);
            ScriptSetGameVarF(SCRIPT_GAMEVAR_MUSICVOLTEMP, pG->saveInfoData.scriptVars.MusicVolTemp);

            gScriptVar.pGameVarStruct->Speaker = gScriptVar.pGameVarStruct->SpeakerTemp = pG->saveInfoData.scriptVars.Speaker;
            gScriptVar.pGameVarStruct->bCommentator = gScriptVar.pGameVarStruct->bCommentatorTemp = pG->saveInfoData.scriptVars.bCommentator;

            gScriptVar.pGameVarStruct->Vibration1 = pG->saveInfoData.scriptVars.Vibration1;
            gScriptVar.pGameVarStruct->Vibration1Temp = pG->saveInfoData.scriptVars.Vibration1;
            gScriptVar.pGameVarStruct->Vibration2 = pG->saveInfoData.scriptVars.Vibration2;
            gScriptVar.pGameVarStruct->Vibration2Temp = pG->saveInfoData.scriptVars.Vibration2;

            gScriptVar.pGameVarStruct->ScreenMode = gScriptVar.pGameVarStruct->ScreenModeTemp = pG->saveInfoData.scriptVars.ScreenMode;

            gScriptVar.pGameVarStruct->ScreenOffsetX = gScriptVar.pGameVarStruct->ScreenOffsetXTemp = pG->saveInfoData.scriptVars.ScreenOffsetX;
            gScriptVar.pGameVarStruct->ScreenOffsetY = gScriptVar.pGameVarStruct->ScreenOffsetYTemp = pG->saveInfoData.scriptVars.ScreenOffsetY;

            gScriptVar.pGameVarStruct->HudSpeedo = gScriptVar.pGameVarStruct->HudSpeedoTemp = pG->saveInfoData.scriptVars.HudSpeedo;
            gScriptVar.pGameVarStruct->HudMap = gScriptVar.pGameVarStruct->HudMapTemp = pG->saveInfoData.scriptVars.HudMap;
            gScriptVar.pGameVarStruct->HudArrows = gScriptVar.pGameVarStruct->HudArrowsTemp = pG->saveInfoData.scriptVars.HudArrows;
            gScriptVar.pGameVarStruct->HudCompass = gScriptVar.pGameVarStruct->HudCompassTemp = pG->saveInfoData.scriptVars.HudCompass;
            gScriptVar.pGameVarStruct->Widescreen = gScriptVar.pGameVarStruct->WidescreenTemp = pG->saveInfoData.scriptVars.Widescreen;

            SoundSetLevels();
        }
        break;
    }
}

/*
================
ScriptFnVehicleSelect

Script function: chooses a vehicle, and draws it. With parameter 0 it reads the buttons and keeps the chosen vehicles and their neighbours loaded, one
load at a time; then it draws the vehicle upside down as its reflection. With another value it only draws the vehicle itself, and turns it on
================
*/
void ScriptFnVehicleSelect(sScriptParameters *pParams)
{
    static s32 vehicleRot = 0;
    bool bLeft = false, bRight = false;
    u32 type;
    u8 pad;
    u8 player = gScriptVar.pGameVarStruct->CurrentPad;
    u8 newSelLeft, newSelRight;
    s32 numChecked;
    s32 bRender = pParams->uParameters.scInt[0];
    s32 currentType, currentSelect;
    sVehicleSelect *pG = &gFrontEndVar.vehicleSelect;    // our name

    pad = player;
    if (!InputPadIsPresent(pad)) {
        pad = 0;
    }

    pG->currentType[player] = FeckLibGetCurrentOption();

    currentType = pG->currentType[player];
    currentSelect = pG->currentSelect[player][currentType];

    if (!bRender) {
        bLeft = FEInputPadIsButtonHit(pad, PAD_DPAD_LEFT) || FEInputPadIsButtonHit(pad, PAD_STICK1_LEFT);
        bRight = FEInputPadIsButtonHit(pad, PAD_DPAD_RIGHT) || FEInputPadIsButtonHit(pad, PAD_STICK1_RIGHT);

        // goes once round all vehicles and ends where it began, and so do the three loops below
        numChecked = 0;
        newSelLeft = (currentSelect + pG->vehicleCount[currentType] - 1) % pG->vehicleCount[currentType];
        while (numChecked < pG->vehicleCount[currentType]) {
            newSelLeft = (newSelLeft + pG->vehicleCount[currentType] - 1) % pG->vehicleCount[currentType];
            numChecked++;
        }

        ScriptSetGameVar(SCRIPT_GAMEVAR_BSELECTORLEFT, VehicleFEIsLoaded(vehicleLookup[currentType][newSelLeft]));
        if (bLeft) {
            if (VehicleFEIsLoaded(vehicleLookup[currentType][newSelLeft])) {
                pG->currentSelect[player][currentType] = newSelLeft;
                currentSelect = newSelLeft;

                DebugPrintf(4, "\n>> Vehicle Selected: %d of Type: %d<<\n\n", currentSelect, currentType);
                SoundFeckSound(0);
            } else {
                SoundFeckSound(4);
            }
            InputPadClearHitsAllPads();
        }

        numChecked = 0;
        newSelRight = (currentSelect + pG->vehicleCount[currentType] + 1) % pG->vehicleCount[currentType];
        while (numChecked < pG->vehicleCount[currentType]) {
            newSelRight = (newSelRight + pG->vehicleCount[currentType] + 1) % pG->vehicleCount[currentType];
            numChecked++;
        }

        ScriptSetGameVar(SCRIPT_GAMEVAR_BSELECTORRIGHT, VehicleFEIsLoaded(vehicleLookup[currentType][newSelRight]));
        if (bRight) {
            if (VehicleFEIsLoaded(vehicleLookup[currentType][newSelRight])) {
                pG->currentSelect[player][currentType] = newSelRight;
                currentSelect = newSelRight;

                DebugPrintf(4, "\n>> Vehicle Selected: %d of Type: %d<<\n\n", currentSelect, currentType);
                SoundFeckSound(1);
            } else {
                SoundFeckSound(4);
            }

            InputPadClearHitsAllPads();
        }

        // the neighbours of the new choice
        if (bLeft || bRight) {
            numChecked = 0;
            newSelLeft = (currentSelect + pG->vehicleCount[currentType] - 1) % pG->vehicleCount[currentType];
            while (numChecked < pG->vehicleCount[currentType]) {
                newSelLeft = (newSelLeft + pG->vehicleCount[currentType] - 1) % pG->vehicleCount[currentType];
                numChecked++;
            }

            numChecked = 0;
            newSelRight = (currentSelect + pG->vehicleCount[currentType] + 1) % pG->vehicleCount[currentType];
            while (numChecked < pG->vehicleCount[currentType]) {
                newSelRight = (newSelRight + pG->vehicleCount[currentType] + 1) % pG->vehicleCount[currentType];
                numChecked++;
            }
        }

        // free the vehicles that are no longer needed
        for (type = 0; type < 3; type++) {
            u32 veh;

            for (veh = 0; veh < pG->vehicleCount[type]; veh++) {
                if (!(currentType == type && (veh == newSelLeft || veh == newSelRight))
                        && veh != pG->currentSelect[player][type]) {
                    if (gLoadingVehicle < 0) {
                        if (VehicleFEIsLoaded(vehicleLookup[type][veh])) {
                            VehicleFETermVehicle(vehicleLookup[type][veh]);
                            DebugPrintf(4, "\n>> Vehicle Freed : %d of Type: %d<<\n\n", veh, type);
                        }
                    }
                }
            }
        }

        if (gLoadingVehicle >= 0) {
            if (VehicleFEStreamLoad(gLoadingVehicle)) {
                gLoadingVehicle = -1;
                DebugPrintf(4, "] OK\n");
            }
        }

        // and load the next one that is
        if (gLoadingVehicle < 0) {
            for (type = 0; type < 3; type++) {
                u32 veh;

                for (veh = 0; veh < pG->vehicleCount[type]; veh++) {
                    if ((currentType != type && veh == pG->currentSelect[player][type])
                            || (currentType == type && (veh == newSelLeft || veh == newSelRight
                            || veh == pG->currentSelect[player][currentType]))) {
                        if (!VehicleFEIsLoaded(vehicleLookup[type][veh])) {
                            DebugPrintf(4, "\n>> Vehicle Loading : %d of Type: %d\n[", veh, type);

                            gLoadingVehicle = vehicleLookup[type][veh];

                            if (VehicleFEStreamLoad(gLoadingVehicle)) {
                                gLoadingVehicle = -1;
                            }
                            goto loading;
                        }
                    }
                }
            }
        }
    loading:

        ScriptSetGameVar(SCRIPT_GAMEVAR_VEHICLESELECTED, currentSelect);
        ScriptSetGameVar(SCRIPT_GAMEVAR_VEHICLETYPE, currentType);

        if (gScriptVar.pGameVarStruct->GameMode == 2) {
            gFrontEndVar.gameData.campaignVehicleType = currentType;
            gFrontEndVar.gameData.campaignVehicleSelect = currentSelect;
        }
    }

    {
        sVec3 vehPos;
        sMat33 vehMat, vehMatReflect;
        sMat33 viewMat;

        XEnable(X_DEPTH_TEST);
        XDepthMask(true);

        XProjection(55.0f, 1.25f, feckZNear, 1000.0f);

        XMatrixMode(X_VIEW);

        if (currentType == 0) {
            Mat33_SetRotXFloat(&viewMat, -0.2f);
            Vec3_Set(&vehPos, 0.25f, -2.2f, 7.4f);
        } else if (currentType == 1) {
            Mat33_SetRotXFloat(&viewMat, -0.1f);
            Vec3_Set(&vehPos, 0.29f, -2.3f, 10.0f);
        } else {
            Mat33_SetRotXFloat(&viewMat, -0.21f);
            Vec3_Set(&vehPos, 0.16f, -1.5f, 4.3f);
        }

        XLoadMatrix33(&viewMat);

        XMatrixMode(X_MODEL);
        XLoadIdentity();

        XBlendFunc(0, X_BLEND_NONE);
        XDisable(X_BLEND);

        XEnable(X_LIGHTING);
        XLightingMode(X_LIGHT_DIRECTIONAL);

        // a vehicle that the player doesn't have yet is black
        if (!gScriptVar.pGameVarStruct->bCheat1Active && !gbAvailVehicles[currentType][currentSelect]) {
            XFog(X_FOGTYPE_LINEAR, 0.95f, 0.0f, 0.1f, 0, 0, 0);
            XEnable(X_FOG);

            gScriptVar.pGameVarStruct->bVehicleLocked = 1;
        } else {
            XFog(X_FOGTYPE_LINEAR, 0.0f, 0.0f, 0.1f, 0, 0, 0);
            XEnable(X_FOG);
            gScriptVar.pGameVarStruct->bVehicleLocked = 0;
        }

        Mat33_SetRotY(&vehMat, vehicleRot);

        if (bRender) {
            vehicleRot += 100;
            XLight(X_LIGHT_AMBIENT, 10000.0f, 1.0f, 1.0f, 1.0f, 20, 20, 20);
            XEnable(X_LIGHT_0);
            XLight(X_LIGHT0, 10000.0f, 0.0f, -0.3f, 0.6f, 200, 200, 200);
            XEnable(X_LIGHT_1);
            XLight(X_LIGHT1, 10000.0f, 0.0f, -0.8f, -0.2f, 100, 100, 100);
            XEnable(X_LIGHT_2);
            XLight(X_LIGHT2, 10000.0f, 0.4f, -0.5f, 0.2f, 100, 100, 100);
            VehilceFERender(&vehPos, &vehMat);
        } else {
            sMat33 flipper;

            XLight(X_LIGHT_AMBIENT, 10000.0f, 1.0f, 1.0f, 1.0f, 20, 20, 20);
            XEnable(X_LIGHT_0);
            XLight(X_LIGHT0, 10000.0f, 0.0f, 0.3f, 0.6f, 200, 200, 200);
            XEnable(X_LIGHT_1);
            XLight(X_LIGHT1, 10000.0f, 0.0f, 0.8f, -0.2f, 100, 100, 100);
            XEnable(X_LIGHT_2);
            XLight(X_LIGHT2, 10000.0f, 0.4f, 0.5f, 0.2f, 100, 100, 100);

            Mat33_Set(&flipper, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
            Mat33_Mul(&vehMatReflect, &vehMat, &flipper);
            VehilceFERender(&vehPos, &vehMatReflect);
        }

        XDisable(X_FOG);
        XDisable(X_LIGHTING);

        XDrawOffset(0, 0);

        XDepthMask(false);
        XDisable(X_DEPTH_TEST);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);
        XEnable(X_BLEND);
    }
}

/*
================
ScriptFnNameEntryFunc

Script function: enters a name or a cheat code letter by letter. Up and right go on to the next letter, down and left go back; cross adds a letter,
triangle takes one away, and with none left it leaves the menu. The options below the text accept it and start it anew
================
*/
u32 ScriptFnNameEntryFunc(sScriptParameters *pParams)
{
    static s32 upTime = 0;
    static u32 downTime = 0;
    static u32 debounce = 700;
    char *pBuf = (char *) pParams->uParameters.scInt[0];
    s32 bufLen = pParams->uParameters.scInt[1];
    s32 pad = gScriptVar.pGameVarStruct->CurrentPad;
    s32 minChar = '@';
    s32 maxChar = 'Z';    // our name
    s32 len;
    char *pChar;
    s32 option = 0;

    if (!InputPadIsPresent(pad)) {
        pad = 0;
    }

    len = strlen(pBuf);

    // the last sign may be '@', which ends the text; the first one may not
    if (len <= 1) {
        minChar = 'A';
    }

    pChar = pBuf + len - 1;

    if (len <= 1 && *pChar == 'A') {
        gScriptVar.pGameVarStruct->bLastChar = 1;
    } else {
        gScriptVar.pGameVarStruct->bLastChar = 0;
    }

    // a new press counts at once
    if (InputPadIsButtonReleased(pad, PAD_DPAD_UP) || InputPadIsButtonReleased(pad, PAD_STICK1_UP)
            || InputPadIsButtonReleased(pad, PAD_DPAD_DOWN) || InputPadIsButtonReleased(pad, PAD_STICK1_DOWN)
            || InputPadIsButtonReleased(pad, PAD_DPAD_LEFT) || InputPadIsButtonReleased(pad, PAD_STICK1_LEFT)
            || InputPadIsButtonReleased(pad, PAD_DPAD_RIGHT) || InputPadIsButtonReleased(pad, PAD_STICK1_RIGHT)) {
        debounce = 0;
    }

    if (gFeckLibVar.pCurrentMenu && gFeckLibVar.pCurrentMenu->pCurrentLayer) {
        if (gFeckLibVar.pCurrentMenu->pCurrentLayer->layerOptions.numOptions) {
            option = gFeckLibVar.pCurrentMenu->pCurrentLayer->layerOptions.currentOption;
        }
    }

    if (option == 0) {
        gScriptVar.pGameVarStruct->bCheat4Active = 0;

        if (FEInputPadIsButtonHeld(pad, PAD_DPAD_RIGHT) || FEInputPadIsButtonHeld(pad, PAD_STICK1_RIGHT)
                || FEInputPadIsButtonHeld(pad, PAD_DPAD_UP) || FEInputPadIsButtonHeld(pad, PAD_STICK1_UP)) {
            if (upTime + debounce < GetTimeMS()) {
                debounce = 150;
                upTime = GetTimeMS();
                (*pChar)++;

                if (*pChar < minChar) {
                    *pChar = minChar;
                } else if (*pChar > maxChar) {
                    *pChar = ' ';
                }
                SoundFeckSound(0);
            }
            InputPadClearHitsAllPads();
        } else if (FEInputPadIsButtonHeld(pad, PAD_DPAD_DOWN) || FEInputPadIsButtonHeld(pad, PAD_STICK1_DOWN)
                || FEInputPadIsButtonHeld(pad, PAD_DPAD_LEFT) || FEInputPadIsButtonHeld(pad, PAD_STICK1_LEFT)) {
            if (downTime + debounce < GetTimeMS()) {
                debounce = 150;
                downTime = GetTimeMS();
                (*pChar)--;

                if (*pChar < ' ') {
                    *pChar = maxChar;
                } else if (*pChar < minChar) {
                    *pChar = ' ';
                }
                SoundFeckSound(1);
            }
            InputPadClearHitsAllPads();
        } else if (FEInputPadIsButtonHit(pad, PAD_TRIANGLE)) {
            if (len > 1) {
                *pChar = 0;

                SoundFeckSound(3);
            } else {
                SoundFeckSound(3);

                if (*pChar != 'A') {
                    *pChar = 'A';
                } else if (pBuf == gFrontEndVar.cheatCodeText) {
                    FeckLibSwitchMenuTag(20);
                } else if (pBuf == gFrontEndVar.nameEntryText) {
                    FeckLibSwitchMenuTag(61);
                } else if (pBuf == gFrontEndVar.nameEntryText2) {
                    gScriptVar.pGameVarStruct->CurrentPad = 0;
                    FeckLibInputSetActivePad(0);
                    FeckLibSwitchMenuTag(7);
                } else {
                    FeckLibSwitchMenuTag(19);
                }
            }
            InputPadClearHitsAllPads();
        } else if (FEInputPadIsButtonHit(pad, PAD_CROSS)) {
            if (*pChar == '@') {
                *pChar = 0;
                SoundFeckSound(2);
                FeckLibSetCurrentOption(1, true);
            } else if (len < bufLen) {
                strcat(pBuf, "@");

                SoundFeckSound(2);
            } else if (len == bufLen) {
                SoundFeckSound(2);
                FeckLibSetCurrentOption(1, true);
            } else {
                SoundFeckSound(4);
            }
            InputPadClearHitsAllPads();
        }
    } else if (option == 1) {
        if (FEInputPadIsButtonHit(pad, PAD_CROSS)) {
            if (pBuf == gFrontEndVar.cheatCodeText) {
                if (FrontEndCheckCheatCode(pBuf)) {
                    SoundFeckSound(2);
                    FeckLibSetCurrentOption(2, true);
                } else {
                    SoundFeckSound(4);
                }
            } else if (pBuf == gFrontEndVar.nameEntryText) {
                SoundFeckSound(2);
                FeckLibSwitchMenuTag(66);
            } else {
                SoundFeckSound(2);
                FeckLibSwitchMenuTag(6);
            }
            InputPadClearHitsAllPads();
        } else if (FEInputPadIsButtonHit(pad, PAD_TRIANGLE)) {
            SoundFeckSound(3);
            FeckLibSetCurrentOption(0, true);
        } else if (pBuf == gFrontEndVar.cheatCodeText) {
            if (FEInputPadIsButtonHit(pad, PAD_DPAD_LEFT) || FEInputPadIsButtonHit(pad, PAD_STICK1_LEFT)
                    || FEInputPadIsButtonHit(pad, PAD_DPAD_UP) || FEInputPadIsButtonHit(pad, PAD_STICK1_UP)) {
                InputPadClearHitsAllPads();
            }
        } else {
            if (FEInputPadIsButtonHit(pad, PAD_DPAD_RIGHT) || FEInputPadIsButtonHit(pad, PAD_STICK1_RIGHT)
                    || FEInputPadIsButtonHit(pad, PAD_DPAD_LEFT) || FEInputPadIsButtonHit(pad, PAD_STICK1_LEFT)
                    || FEInputPadIsButtonHit(pad, PAD_DPAD_DOWN) || FEInputPadIsButtonHit(pad, PAD_STICK1_DOWN)
                    || FEInputPadIsButtonHit(pad, PAD_DPAD_UP) || FEInputPadIsButtonHit(pad, PAD_STICK1_UP)) {
                InputPadClearHitsAllPads();
            }
        }
    } else {
        if (FEInputPadIsButtonHit(pad, PAD_DPAD_RIGHT) || FEInputPadIsButtonHit(pad, PAD_STICK1_RIGHT)
                || FEInputPadIsButtonHit(pad, PAD_DPAD_DOWN) || FEInputPadIsButtonHit(pad, PAD_STICK1_DOWN)) {
            InputPadClearHitsAllPads();
        }
        if (FEInputPadIsButtonHit(pad, PAD_TRIANGLE)) {
            SoundFeckSound(3);
            FeckLibSetCurrentOption(0, true);
        }
        if (FEInputPadIsButtonHit(pad, PAD_CROSS)) {
            if (pBuf == gFrontEndVar.cheatCodeText) {
                strcpy(gFrontEndVar.cheatCodeText, "A");
            }
        }
    }

    return 1;
}

/*
================
ScriptFnGetPlayerPos

Script function: returns the player's placing in the stage results
================
*/
u32 ScriptFnGetPlayerPos(sScriptParameters *pParams)
{
    return VehicleAIResultPlayerRow(0, 48);
}

/*
================
FrontEndGetNumericSub

Returns the English ordinal suffix for a number
================
*/
char *FrontEndGetNumericSub(s32 num)
{
    static char *pSubST = "st";
    static char *pSubND = "nd";
    static char *pSubRD = "rd";
    static char *pSubTH = "th";

    num %= 100;

    if (num >= 4 && num <= 20) {
        return pSubTH;
    }

    num %= 10;
    switch (num) {
    case 1:
        return pSubST;

    case 2:
        return pSubND;

    case 3:
        return pSubRD;

    default:
        return pSubTH;
    }
}

/*
================
FrontEndPlayerQualified

Whether the player finished a campaign stage within the qualifying time
================
*/
bool FrontEndPlayerQualified(void)
{
    s32 vehTypeCBT = gScriptVar.pGameVarStruct->VehicleType;

    if (gGameVar.bRaceCompleted) {
        if (gScriptVar.pGameVarStruct->GameMode == 2) {
            if (vehTypeCBT == 1) {
                vehTypeCBT = 2;
            } else if (vehTypeCBT == 2) {
                vehTypeCBT = 1;
            }

            return VehicleAI_GetQualifyTarget(gGameVar.real_level, gGameVar.difficulty, vehTypeCBT)
                    >= gaVehicleAI_Challenge[0].timeStage;
        }
    }

    return false;
}

/*
================
ScriptFnGetInfoString

Script function: returns a text for a row of a menu. From 1000 on infoType is a saved replay; below that it is a piece of data:
8 what was unlocked, 15 the results and records of the race, 123 the record of the track, 124 the time to qualify, others a column of the results
================
*/
u32 ScriptFnGetInfoString(sScriptParameters *pParams)
{
    s32 position = pParams->uParameters.scInt[0];
    s32 infoType = pParams->uParameters.scInt[1];
    char tempBuf[256];    // unused in the original; the debug info lists it
    s32 columnBase = 48;
    s32 vehTypeCBT = gScriptVar.pGameVarStruct->VehicleType;

    if (vehTypeCBT == 1) {
        vehTypeCBT = 2;
    } else if (vehTypeCBT == 2) {
        vehTypeCBT = 1;
    }

    if (gFeckLibVar.currentMenu == 20) {
        columnBase = 64;
    }

    if (infoType >= 1000) {
        infoType -= 1000;

        if (pReplaySaveVar) {
            if (infoType >= pReplaySaveVar->savesAvailable) {
                strcpy(gInfoBuffer, "-");
            } else {
                s32 track = pReplaySaveVar->savesInfo[infoType].trackNum;

                // two of the levels aren't tracks
                if (track >= 3) {
                    track++;
                }
                if (track >= 9) {
                    track++;
                }

                sprintf(gInfoBuffer, "%d.%d. %s\n", infoType + 1, pReplaySaveVar->savesInfo[infoType].uniqueKey, StringTableGetString(1102 + track));

                switch (pReplaySaveVar->savesInfo[infoType].gameType) {
                case 0:
                    strcat(gInfoBuffer, StringTableGetString(1006));
                    break;
                case 1:
                    strcat(gInfoBuffer, StringTableGetString(1014));
                    break;
                case 2:
                    strcat(gInfoBuffer, StringTableGetString(1007));
                    break;
                }

                strcat(gInfoBuffer, "  -  ");

                if (pReplaySaveVar->savesInfo[infoType].gameType == 3) {
                    strcat(gInfoBuffer, StringTableGetString(1048 + pReplaySaveVar->savesInfo[infoType].numPlayers));
                } else {
                    strcat(gInfoBuffer, gpPlayerVehicleMakes[pReplaySaveVar->savesInfo[infoType].vehicleLookedUp]);
                    strcat(gInfoBuffer, " ");

                    if (gScriptVar.pGameVarStruct->Language != 3) {
                        strcat(gInfoBuffer, gpPlayerVehicleModels[pReplaySaveVar->savesInfo[infoType].vehicleLookedUp]);
                    } else {
                        strcat(gInfoBuffer, gpPlayerVehicleModelsSpanish[pReplaySaveVar->savesInfo[infoType].vehicleLookedUp]);
                    }
                }

                strcat(gInfoBuffer, "\n");
            }
        }
    } else if (infoType == 124) {
        s32 level;

        level = gScriptVar.pGameVarStruct->TrackNum + 1;
        if (level >= 4) {
            level++;
        }
        if (level >= 10) {
            level++;
        }
        level = VehicleAI_GetQualifyTarget(level, gScriptVar.pGameVarStruct->Difficulty, vehTypeCBT);

        return (u32) VehicleAI_MsTimeToString(level);
    } else if (infoType == 123) {
        s32 recordMode;    // our name
        sRecord *pRec;

        recordMode = gScriptVar.pGameVarStruct->GameMode == 1;
        if (gGameVar.reverse_mode) {
            recordMode += 2;
        }

        pRec = &gFrontEndVar.config.RaceRecords.recordMode[recordMode][vehTypeCBT].track[gScriptVar.pGameVarStruct->TrackNum].record[0];

        return (u32) VehicleAI_MsTimeToString(pRec->minutes * 60000 + pRec->seconds * 1000 + pRec->hundredths * 10);
    } else if (infoType == 8) {
        strcpy(gInfoBuffer, StringTableGetString(1107 + GameCheckUnlocks()));
    } else if (infoType == 15) {
        if (position < 5) {
            strcpy(gInfoBuffer, VehicleAIResult(position + 1, 247));
        } else {
            s32 recordMode;    // our name
            s32 recordTrackNum;
            sRecord *pRec;

            recordMode = gScriptVar.pGameVarStruct->GameMode == 1;
            recordTrackNum = gScriptVar.pGameVarStruct->TrackNum;
            if (gGameVar.reverse_mode) {
                recordMode += 2;
            }

            // BUG: the records go by vehTypeCBT. With VehicleType a truck gets the record of the motorcycles, and a motorcycle that of the trucks
            pRec = &gFrontEndVar.config.RaceRecords.recordMode[recordMode][gScriptVar.pGameVarStruct->VehicleType].track[recordTrackNum].record[0];

            return (u32) VehicleAI_MsTimeToString(pRec->minutes * 60000 + pRec->seconds * 1000 + pRec->hundredths * 10);
        }
    } else {
        strcpy(gInfoBuffer, VehicleAIResult(position, columnBase + infoType));
    }

    return (u32) gInfoBuffer;
}

/*
================
FEGetRecordTime

Returns a track record time in milliseconds for the given 1-based rank, player vehicle class, mode and track
================
*/
s32 FEGetRecordTime(s32 position1to10, s32 player)
{
    sRecordSet *pRecSet;
    sRecord *pRecord;
    s32 currentMode;
    s32 currentTrack;
    s32 vehTypeCBT;

    currentMode = (gScriptVar.pGameVarStruct->GameMode == 1) ? 1 : 0;

    if (gGameVar.reverse_mode) {
        currentMode += 2;
    }

    currentTrack = gScriptVar.pGameVarStruct->TrackNum;
    vehTypeCBT = gFrontEndVar.vehicleSelect.currentType[player];

    if (vehTypeCBT == 1) {
        vehTypeCBT = 2;
    } else if (vehTypeCBT == 2) {
        vehTypeCBT = 1;
    }

    pRecSet = &gFrontEndVar.config.RaceRecords.recordMode[currentMode][vehTypeCBT].track[currentTrack];
    pRecord = &pRecSet->record[position1to10 - 1];

    return pRecord->minutes * 60000 + pRecord->seconds * 1000 + pRecord->hundredths * 10;
}

/*
================
FEDisplayResults

Draws a table of results from y on, in pages: the results of the race, or the records of the track. Two lines for each: the driver and the vehicle,
the team and the type.
Its buttons turn the pages
================
*/
void FEDisplayResults(f32 y, s32 pageSize, s32 numResults, bool bRaceResults)
{
    f32 x[4] = { 75.0f, 140.0f, 340.0f, 500.0f };
    f32 y2;
    s32 pos;
    s32 currentMode, currentTrack, vehTypeCBT;
    sRecordSet *pRecSet;
    s32 columnBase = 48;

    if (pageSize >= numResults) {
        startPos = 1;
    }

    if (gFeckLibVar.currentMenu == 20) {
        columnBase = 64;
    }

    currentMode = gScriptVar.pGameVarStruct->GameMode;
    currentTrack = gScriptVar.pGameVarStruct->TrackNum;
    vehTypeCBT = gScriptVar.pGameVarStruct->VehicleType;

    if (vehTypeCBT == 1) {
        vehTypeCBT = 2;
    } else if (vehTypeCBT == 2) {
        vehTypeCBT = 1;
    }

    pRecSet = &gFrontEndVar.config.RaceRecords.recordMode[currentMode][vehTypeCBT].track[currentTrack];

    FontSetDefaults();
    FontSetResidentFont(0);
    FontSetJustify(FONT_JUSTIFY_NONE, FONT_V_TOP);

    // the heads of the columns
    FontSetZoom(0.8f);
    FontSetColour(0xFFF5A936);
    FontPrint(x[0], y, true, StringTableGetString(1131));
    FontPrint(x[1], y, true, StringTableGetString(1133));
    FontPrint(x[2], y, true, StringTableGetString(1134));
    y += FontPrint(x[3] + 18.0f, y, true, StringTableGetString(1135)) + 10.0f;

    for (pos = startPos; pos < MIN(startPos + MIN((s32) (gFeckLibVar.menuFrac * 1.2f), pageSize), numResults + 1); pos++) {
        sVehicleAI_Driver *pDriver = NULL;
        sRecord *pRecord = &pRecSet->record[pos - 1];

        // a record without a name is one of the computer's drivers
        if (pRecSet->record[pos - 1].playerName[0] == 0) {
            switch (vehTypeCBT) {
            case 0:
                pDriver = &gpVehicleAIStatistics->pChallengeDat->p4x4[pRecord->pilotOrVehicleNumber];
                break;
            case 1:
                pDriver = &gpVehicleAIStatistics->pChallengeDat->pBike[pRecord->pilotOrVehicleNumber];
                break;
            case 2:
                pDriver = &gpVehicleAIStatistics->pChallengeDat->pTruck[pRecord->pilotOrVehicleNumber];
                break;
            }
        }

        FontSetColour(0xA6F9CC8A);
        FontSetResidentFont(1);
        FontSetZoom(0.9f);
        if (bRaceResults) {
            FontPrint(x[0], y, true, VehicleAIResult(pos, columnBase));
        } else {
            FontPrintf(x[0], y, true, "%d", pos);
        }

        FontSetZoom(0.9f);
        FontSetResidentFont(0);
        FontSetColour(0xFFF5A936);
        if (bRaceResults) {
            y2 = y + FontPrint(x[1], y, true, VehicleAIResult(pos, columnBase + 1));
            FontPrintf(x[2], y, true, VehicleAIResult(pos, columnBase + 2));
        } else {
            char *pName;
            char *pMake;

            if (pDriver) {
                pName = pDriver->pPilot1;
                pMake = gpVehicleAIStatistics->pChallengeDat->ppMake[pDriver->Make];
            } else {
                pName = pRecord->playerName;
                pMake = gpPlayerVehicleMakes[pRecord->pilotOrVehicleNumber];
                FontSetWidthScale(1.1f);
            }

            y2 = y + FontPrintf(x[1], y, true, pName);

            FontSetWidthScale(1.0f);
            FontSetColour(0xFFF5A936);

            if (pMake && *pMake) {
                FontPrintf(x[2], y, true, pMake);
            }
        }

        if (bRaceResults) {
            FontPrint(x[3], y, true, VehicleAIResult(pos, columnBase + 7));
        } else {
            FontSetNonProportional(true);
            FontSetHorizSpacing(-5);
            if (!pDriver) {
                FontSetColour(0xFF33EE33);
            }
            FontPrintf(x[3], y, true, "%2d", pRecord->minutes);
            FontPrintf(x[3] + 25.0f, y, true, ":");
            FontPrintf(x[3] + 35.0f, y, true, "%02d", pRecord->seconds);
            FontPrintf(x[3] + 60.0f, y, true, ".");
            FontPrintf(x[3] + 71.0f, y, true, "%02d", pRecord->hundredths);

            FontSetColour(0xFFF5A936);
        }

        // the second line
        FontSetNonProportional(false);
        FontSetHorizSpacing(2);
        FontSetZoom(0.8f);
        FontSetColour(0xA6F9CC8A);
        if (bRaceResults) {
            char *pTeam;

            pTeam = VehicleAIResult(pos, columnBase + 5);

            if (*pTeam) {
                y = y2 + FontPrintf(x[1], y2, true, pTeam);
            } else {
                y = y2 + FontPrintf(x[1], y2, true, StringTableGetString(1301));
            }

            FontPrintf(x[2], y2, true, VehicleAIResult(pos, columnBase + 3));

            if (pos != 1) {
                FontPrintf(x[3], y2, true, VehicleAIResult(pos, columnBase + 10));
            }

            y += 10.0f;
        } else {
            char *pTeam;
            char *pType;

            if (pDriver) {
                pTeam = gpVehicleAIStatistics->pChallengeDat->ppTeam[pDriver->Team];
                pType = gpVehicleAIStatistics->pChallengeDat->ppType[pDriver->Type];
            } else {
                pTeam = NULL;
                if (gScriptVar.pGameVarStruct->Language != 3) {
                    pType = gpPlayerVehicleModels[pRecord->pilotOrVehicleNumber];
                } else {
                    pType = gpPlayerVehicleModelsSpanish[pRecord->pilotOrVehicleNumber];
                }
            }

            if (pTeam && *pTeam) {
                y = y2 + FontPrintf(x[1], y2, true, pTeam);
            } else {
                y = y2 + FontPrintf(x[1], y2, true, StringTableGetString(1301));
            }
            if (pType && *pType) {
                FontPrintf(x[2], y2, true, pType);
            }

            y += 8.0f;
        }
    }

    if (bRaceResults) {
        if (FEInputPadIsButtonHit(gScriptVar.pGameVarStruct->CurrentPad, PAD_STICK2_UP)
                || (gFrontEndVar.pFeckDataDat->activeFrontEnd == 1
                && (FEInputPadIsButtonHit(gScriptVar.pGameVarStruct->CurrentPad, PAD_STICK1_UP)
                || FEInputPadIsButtonHit(gScriptVar.pGameVarStruct->CurrentPad, PAD_DPAD_UP)))) {
            if (startPos > 1) {
                startPos -= pageSize;
                gFeckLibVar.menuFrac = 1.0f;
            }
        } else if (FEInputPadIsButtonHit(gScriptVar.pGameVarStruct->CurrentPad, PAD_STICK2_DOWN)
                || (gFrontEndVar.pFeckDataDat->activeFrontEnd == 1
                && (FEInputPadIsButtonHit(gScriptVar.pGameVarStruct->CurrentPad, PAD_STICK1_DOWN)
                || FEInputPadIsButtonHit(gScriptVar.pGameVarStruct->CurrentPad, PAD_DPAD_DOWN)))) {
            if (startPos < 1 + numResults - pageSize) {
                startPos += pageSize;
                gFeckLibVar.menuFrac = 1.0f;
            }
        }

        if (FEInputPadIsButtonHit(gScriptVar.pGameVarStruct->CurrentPad, PAD_CROSS)
                || FEInputPadIsButtonHit(gScriptVar.pGameVarStruct->CurrentPad, PAD_TRIANGLE)) {
            startPos = 1;
        }
    } else {
        if (FEInputPadIsButtonHit(gScriptVar.pGameVarStruct->CurrentPad, PAD_CROSS)) {
            if (startPos > 1) {
                startPos -= pageSize;
                gFeckLibVar.menuFrac = 1.0f;
            } else if (startPos < 1 + numResults - pageSize) {
                startPos += pageSize;
                gFeckLibVar.menuFrac = 1.0f;
            }
        }

        if (FEInputPadIsButtonHit(gScriptVar.pGameVarStruct->CurrentPad, PAD_TRIANGLE)) {
            startPos = 1;
        }
    }
}

/*
================
ScriptFnRestartRace

Script function: restarts the current race
================
*/
void ScriptFnRestartRace(sScriptParameters *pParams)
{
    gGameVar.mode = GAME_MODE_RESTART;
}

/*
================
ScriptFnLoadLevel

Script function: loads the level a step at a time, with a frame of the loading screen each time, and returns 1 when all of it is there
================
*/
s32 ScriptFnLoadLevel(sScriptParameters *pParams)
{
    static u32 levelLoadState = 0;
    s32 level;

    if (levelLoadState == 0) {
        printf("Back into ScriptFnLoadLevel\n");
    }

    MainDisplayLoading(0, true);

    XSwapBuffers();

    if (!(levelLoadState & 4) && !FeckOff) {
        // the front end's vehicle has to go first
        if (!VehicleFETerm()) {
            return 0;
        }

        levelLoadState |= 4;
        return 0;
    }

    if (!(levelLoadState & 1)) {
        if (!FeckOff) {
            GameInitFrontEndSettings(false);
        }

        level = gGameVar.level;
        if (gGameVar.reverse_mode) {
            level += 50;
        }

        gGameVar.real_level = level;
        LevelLoad(level);
        SoundLvlLoad();
        levelLoadState |= 1;
        return 0;
    }

    if (!(levelLoadState & 8)) {
        if (!ResIsStreamLoaded(&gLevelVar.pLevelRes->pWorldInfo)) {
            ResStreamLoad(gLevelVar.pLevelRes, (void **) &gLevelVar.pLevelRes->pWorldInfo, NULL);
            return 0;
        }
        levelLoadState |= 8;
        return 0;
    } else {
        // the light comes from the sun
        sVec3 *pDir = &gLvlLights[1][1].direction;

        Vec3_Set(pDir, 0.0f, 0.0f, 0.0f);
        Vec3_SubEq(pDir, &gLevelVar.pLevelRes->pWorldInfo->sunPosition);
        Vec3_Norm(pDir);
    }

    if (!(levelLoadState & 2)) {
        s32 vr[8];
        s32 i;

        for (i = 0; i < gGameVar.numPlayers; i++) {
            vr[i] = gGameVar.playerVehicles[i];
        }
        VehicleAI_GetInitialChallengerShapes(&vr[i], gGameVar.numAIPlayers);
        i += gGameVar.numAIPlayers;

        for (; i < sizeof(vr) / sizeof(vr[0]); i++) {
            vr[i] = 0;
        }
        VehicleLvlLoad(gGameVar.numPlayers, vr);
        VehicleAILvlLoad(gGameVar.numAIPlayers, vr);
        levelLoadState |= 2;
        return 0;
    }

    if (!(levelLoadState & 16)) {
        if (!VehicleIsLvlStreamed()) {
            return 0;
        }

        levelLoadState |= 16;
        return 0;
    }

    if (!(levelLoadState & 32)) {
        if (!SndAreAllBanksLoaded()) {
            return 0;
        }

        levelLoadState |= 32;
        return 0;
    }

    levelLoadState = 0;

    printf("Finally ScriptFnLoadLevel leaves successfully\n");

    return 1;
}

/*
================
ScriptFnFeckTerm

Script function: leaves the front end
================
*/
void ScriptFnFeckTerm(sScriptParameters *pParams)
{
    gFrontEndVar.bExit = true;
}

/*
================
FrontEndCheckCheatCode

Does what a cheat code asks for:
BONZER   the second cheat: takes the locks off the options of menu 19
SWEETAS  the first cheat: all vehicles
STROOTH  the third cheat
Anything else is a wrong code, which the script hears of through bCheat4Active. Returns whether the code was a right one
================
*/
bool FrontEndCheckCheatCode(char *pCheatCode)
{
    bool bValidCheat = false;

    DebugPrintf(0xDFFFFFFF, "** Check Cheat Table for: ** \"%s\" **\n", pCheatCode);

    if (strcmp(pCheatCode, "BONZER") == 0) {
        sFeckMenu *pMenu;
        s32 i;

        gScriptVar.pGameVarStruct->bCheat4Active = 0;
        gScriptVar.pGameVarStruct->bCheat2Active = 1;

        pMenu = FeckLibGetMenuTag(19);
        for (i = 0; i < pMenu->pCurrentLayer->layerOptions.numOptions; i++) {
            pMenu->pCurrentLayer->layerOptions.options[i].optionFlags &= ~4;
            pMenu->pCurrentLayer->layerOptions.options[i].optionFlags &= ~1;
            pMenu->pCurrentLayer->layerOptions.options[i].optionFlags &= ~2;
        }

        bValidCheat = true;
    } else if (strcmp(pCheatCode, "SWEETAS") == 0) {
        gScriptVar.pGameVarStruct->bCheat1Active = 1;
        gScriptVar.pGameVarStruct->bCheat4Active = 0;
        bValidCheat = true;
    } else if (strcmp(pCheatCode, "STROOTH") == 0) {
        gScriptVar.pGameVarStruct->bCheat3Active = 1;
        gScriptVar.pGameVarStruct->bCheat4Active = 0;
        bValidCheat = true;
    } else {
        gScriptVar.pGameVarStruct->bCheat4Active = 1;
    }

    if (bValidCheat) {
        FeckLibSetCurrentOption(2, true);
    }

    return bValidCheat;
}

/*
================
FrontEndRegisterScriptFunctions

Registers the front-end save functions with the script system
================
*/
void FrontEndRegisterScriptFunctions(void)
{
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FEGETSAVEINFO, ScriptFnFEGetSaveInfo);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FEPREPARESAVE, ScriptFnFEPrepareSave);
}

/*
================
FrontEndCampaignTimeMSReset

Clears the recorded campaign stage times for all entrants
================
*/
void FrontEndCampaignTimeMSReset(void)
{
    memset(gFrontEndVar.gameData.campaignTimeMS, 0, sizeof(gFrontEndVar.gameData.campaignTimeMS));
}

/*
================
FrontEndCampaignTimeMSAdd

Adds the latest stage times to the campaign totals
================
*/
void FrontEndCampaignTimeMSAdd(void)
{
    VehicleAI_AddStageTimeToCampaignTimeMS(gFrontEndVar.gameData.campaignTimeMS);
}

/*
================
ScriptFnPlayerQualifiedScr

Script function: whether the player qualified in the latest campaign stage
================
*/
u32 ScriptFnPlayerQualifiedScr(sScriptParameters *pParams)
{
    return FrontEndPlayerQualified();
}
