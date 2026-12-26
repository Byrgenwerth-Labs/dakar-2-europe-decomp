// Sound.c -- the sound of the race and the front end: engines, collisions, triggers, music and the navigator

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "input/inc/input.h"
#include "snd/inc/snd.h"
#include "utility.h"
#include "maths/inc/plane.h"

char *sndBankFilenames[] = {
    "\\Sounds\\PD2PS200.BNK", "\\Sounds\\PD2PS201.BNK", "\\Sounds\\PD2PS202.BNK", "\\Sounds\\PD2PS203.BNK",
    "\\Sounds\\PD2PS204.BNK", "\\Sounds\\PD2PS205.BNK", "\\Sounds\\PD2PS206.BNK", "\\Sounds\\PD2PS207.BNK",
    "\\Sounds\\PD2PS208.BNK", "\\Sounds\\PD2PS209.BNK", "\\Sounds\\PD2PS210.BNK", "\\Sounds\\PD2PS211.BNK",
    "\\Sounds\\PD2PS212.BNK", "\\Sounds\\PD2PS213.BNK", "\\Sounds\\PD2PS214.BNK", "\\Sounds\\PD2PS215.BNK",
    "\\Sounds\\PD2PS216.BNK", "\\Sounds\\PD2PS217.BNK", "\\Sounds\\PD2PS218.BNK", "\\Sounds\\PD2PS219.BNK",
    "\\Sounds\\PD2PS220.BNK", "\\Sounds\\PD2PS221.BNK", "\\Sounds\\PD2PS222.BNK", "\\Sounds\\PD2PS223.BNK",
    "\\Sounds\\PD2PS224.BNK", "\\Sounds\\PD2PS225.BNK", "\\Sounds\\PD2PS226.BNK", "\\Sounds\\PD2PS227.BNK",
    "\\Sounds\\PD2PS228.BNK", "\\Sounds\\PD2PS229.BNK", "\\Sounds\\PD2PS230.BNK", "\\Sounds\\PD2PS231.BNK",
    "\\Sounds\\PD2PS232.BNK", "\\Sounds\\PD2PS233.BNK", "\\Sounds\\PD2PS234.BNK", "\\Sounds\\PD2PS235.BNK",
    "\\Sounds\\PD2PS236.BNK", "\\Sounds\\PD2PS237.BNK", "\\Sounds\\PD2PS238.BNK", "\\Sounds\\PD2PS239.BNK",
    "\\Sounds\\PD2PS240.BNK", "\\Sounds\\PD2PS241.BNK", "\\Sounds\\PD2PS242.BNK", "\\Sounds\\PD2PS243.BNK",
    "\\Sounds\\PD2PS244.BNK", "\\Sounds\\PD2PS245.BNK", "\\Sounds\\PD2PS246.BNK", "\\Sounds\\PD2PS247.BNK",
    "\\Sounds\\PD2PS248.BNK", "\\Sounds\\PD2PS249.BNK", "\\Sounds\\PD2PS250.BNK", ""
};
char sndStreamFilename[21] = "\\Sounds\\PD2STRMS.PS2";
char gSndStreamsPathRoot[9] = "\\Sounds\\";
static s16 navigatorLookup[][73] = {
    {
        0, 2, 12, 19, 28, 38, 46, 47, 51, 52, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14, -1, 15, 16, 17, -1, 18, -1,
        -1, -1, -1, 20, 21, 22, 23, 24, 25, 26, 27, 29, 30, 31, 32, 33, 34, 35, 36, 37, -1, -1, -1, -1, 39, 40, 41,
        42, 43, 44, 45, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 48, 49, 50
    },
    {
        0, 1, 12, 19, 28, 38, 46, 47, 51, 52, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14, -1, 15, 16, 17, -1, 18, -1,
        -1, -1, -1, 20, 21, 22, 23, 24, 25, 26, 27, 29, 30, 31, 32, 33, 34, 35, 36, 37, -1, -1, -1, -1, 39, 40, 41,
        42, 43, 44, 45, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 48, 49, 50
    },
    {
        0, 1, 12, 19, 28, 38, 46, 47, 51, 52, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14, -1, 15, 16, 17, -1, 18, -1,
        -1, -1, -1, 20, 21, 22, 23, 24, 25, 26, 27, 29, 30, 31, 32, 33, 34, 35, 36, 37, -1, -1, -1, -1, 39, 40, 41,
        42, 43, 44, 45, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 48, 49, 50
    },
    {
        0, 1, 12, 19, 28, 38, 46, 47, 51, 52, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14, -1, 15, 16, 17, -1, 18, -1,
        -1, -1, -1, 20, 21, 22, 23, 24, 25, 26, 27, 29, 30, 31, 32, 33, 34, 35, 36, 37, -1, -1, -1, -1, 39, 40, 41,
        42, 43, 44, 45, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 48, 49, 50
    },
    {
        0, 1, 12, 19, 28, 38, 46, 47, 51, 52, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14, -1, 15, 16, 17, -1, 18, -1,
        -1, -1, -1, 20, 21, 22, 23, 24, 25, 26, 27, 29, 30, 31, 32, 33, 34, 35, 36, 37, -1, -1, -1, -1, 39, 40, 41,
        42, 43, 44, 45, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 48, 49, 50
    }
};
f32 SOUND_COLLISION_SPEED_THRESHOLD = 50000.0f;
f32 SOUND_COLLISION_LITE_SPEED_THRESHOLD = 400000.0f;
f32 SOUND_COLLISION_MED_SPEED_THRESHOLD = 800000.0f;
f32 SOUND_COLLISION_SPEED_MAX = 1000000.0f;
s32 gSoundNavigatorWrongWayList[] = { 35, 38, 47, 41, 46, 39, 40 };
s32 gDamageRandRange = 40;
sPartSysClass gPSys;
sSoundClass gSoundVar;
sSoundEngineClass gSoundEngineVar;

/*
================
SoundInit

Starts the sound library, loads the banks that are always there and the engines, and registers the scripts' functions
================
*/
void SoundInit(void)
{
    sSoundClass *pSound = &gSoundVar;

    pSound->commentatorBank = -1;
    pSound->commentatorSource = -1;
    pSound->eSoundMusicOn = MUSIC_STATE_OFF;
    pSound->gameMusicSource = -1;
    pSound->gameplayBank = -1;
    pSound->introStreamSource = -1;
    pSound->introStreamVol = 100;
    pSound->lastMusicTrackPlayed = -1;
    pSound->navigatorLastSpeechtime = 0;
    pSound->navigatorNum = -1;
    pSound->navigatorSource = -1;
    pSound->preferredMusicPlayed = 0;
    pSound->rainSource = -1;
    pSound->rainVol = 0;
    pSound->soundNavigatorLastWrongWayPhrase = -1;

    SndInit();

    SndLoadBank(0, 1);
    SndLoadBank(4, 1);
    SndLoadBank(3, 1);
    SndLoadBank(2, 1);
    SndLoadBank(6, 1);
    SndLoadBank(15, 1);

    SoundInitEngines();

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_PARISDAKARSPACE, ScriptFnMikePTest);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDLOADBANK, ScriptFnSndLoadBank);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDUNLOADBANK, ScriptFnSndUnloadBank);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDCREATESOURCE, ScriptFnSndCreateSource);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDCREATESOUNDCUESOURCE, ScriptFnSndCreateSoundCueSource);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDONESHOTCUESOURCE, ScriptFnSndOneShotCueSource);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDQUEUENEXTSOURCE, ScriptFnSndQueueNextSource);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDPLAY, ScriptFnSndPlay);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDSTOP, ScriptFnSndStop);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDDESTROYSOURCE, ScriptFnSndDestroySource);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDFECKSOUND, ScriptFnSndFeckSound);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDPAUSEALL, ScriptFnSndPauseAll);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SNDUNPAUSEALL, ScriptFnSndUnpauseAll);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_SOUNDSETLEVELS, ScriptFnSoundSetLevels);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_NAVIGATORSAY, ScriptFnNavigatorSpeech);

    SoundUpdate(1);
}

/*
================
SoundFrontEndInit

Empty in this game
================
*/
void SoundFrontEndInit(void)
{
}

/*
================
SoundFrontEndTerm

Empty in this game
================
*/
void SoundFrontEndTerm(void)
{
}

/*
================
ScriptFnSoundSetLevels

SoundSetLevels for the scripts
================
*/
void ScriptFnSoundSetLevels(sScriptParameters *pParams)
{
    SoundSetLevels();
}

/*
================
SoundSetLevels

Sets the volumes of the groups, and stereo or mono, from the options. Group 2 is the co-pilot, group 4 the music
================
*/
void SoundSetLevels(void)
{
    f32 sfxLevel;
    f32 navigatorLevel;
    f32 musicLevel;

    musicLevel = ScriptGetGameVarF(SCRIPT_GAMEVAR_MUSICVOLTEMP);
    sfxLevel = ScriptGetGameVarF(SCRIPT_GAMEVAR_SFXVOLTEMP);
    navigatorLevel = ScriptGetGameVarF(SCRIPT_GAMEVAR_COPILOTVOLTEMP);
    if (ScriptGetGameVar(SCRIPT_GAMEVAR_SPEAKER) == 0) {
        SndSetMode(2);
    } else {
        SndSetMode(0);
    }

    SndSetGroupVol(0, sfxLevel * 9.5f);
    SndSetGroupVol(2, navigatorLevel * 11.2f);
    SndSetGroupVol(1, sfxLevel * 9.5f);
    SndSetGroupVol(3, sfxLevel * 9.5f);
    SndSetGroupVol(4, musicLevel * 8.0f);
}

/*
================
SoundLvlLoad

Loads the banks of a level: the sounds of the race in the language of the options, and the surroundings. Turns the triggers
that have a sound into the game's units
================
*/
void SoundLvlLoad(void)
{
    sSoundClass *pSound = &gSoundVar;

    pSound->eSoundMusicOn = MUSIC_STATE_OFF;
    gScriptVar.pGameVarStruct->MusicTrack = 0;
    gScriptVar.pGameVarStruct->MusicTrackTemp = 0;

    switch (ScriptGetGameVar(SCRIPT_GAMEVAR_LANGUAGE)) {
    case 0:
        pSound->gameplayBank = 9;
        break;
    case 1:
        pSound->gameplayBank = 22;
        break;
    case 2:
        pSound->gameplayBank = 29;
        break;
    case 4:
        pSound->gameplayBank = 36;
        break;
    case 3:
        pSound->gameplayBank = 43;
        break;
    }
    SndLoadBank(pSound->gameplayBank, 0);

    if (gLevelVar.pLevelRes->pSoundLvlRes->ambientBankNo != -1) {
        SndLoadBank(gLevelVar.pLevelRes->pSoundLvlRes->ambientBankNo, 0);
    }

    if (gLevelVar.pLevelRes->pSTriggerData) {
        s32 n;
        sSoundTriggerRes *pTriggerData = gLevelVar.pLevelRes->pSTriggerData;    // our name

        for (n = 0; n < pTriggerData->nNodes; n++) {
            sTrigger *pTrigger = pTriggerData->apSTriggers[n];

            switch (pTrigger->triggerType) {
            case TRIGGER_TYPE_AABOX:
                Vec3_Scale(&pTrigger->shape.aabb.pos, affScale);
                Vec3_Scale(&pTrigger->shape.aabb.h, affScale);
                break;
            case TRIGGER_TYPE_BOX:
                Vec3_Scale(&pTrigger->shape.obb.pos, affScale);
                Vec3_Scale(&pTrigger->shape.obb.h, affScale);
                break;
            case TRIGGER_TYPE_SPHERE:
                Vec3_Scale(&pTrigger->shape.sphere.pos, affScale);
                pTrigger->shape.sphere.r *= affScale;
                break;
            case TRIGGER_TYPE_POINT:
                Vec3_Scale(&pTrigger->shape.point, affScale);
                break;
            case TRIGGER_TYPE_QUAD:
                Vec3_Scale(&pTrigger->shape.plane.v[0], affScale);
                Vec3_Scale(&pTrigger->shape.plane.v[1], affScale);
                Vec3_Scale(&pTrigger->shape.plane.v[2], affScale);
                Vec3_Scale(&pTrigger->shape.plane.v[3], affScale);
                break;
            }

            Vec3_Scale(&pTrigger->pSoundData->subTrgOffset, affScale);
            Vec3_Scale(&pTrigger->pSoundData->subTrgScale, affScale);
        }
    }
}

/*
================
SoundTriggerLvlTerm

Ends the sounds of all triggers, and the echo
================
*/
void SoundTriggerLvlTerm(void)
{
    s32 i;
    sLevelClass *pLevelVar = &gLevelVar;

    if (pLevelVar->pLevelRes->pSTriggerData) {
        for (i = 0; i < pLevelVar->pLevelRes->pSTriggerData->nNodes; i++) {
            sTrigger *pTrigger = pLevelVar->pLevelRes->pSTriggerData->apSTriggers[i];

            if (pTrigger->pSoundData->sourceNum != -1) {
                SndStop(pTrigger->pSoundData->sourceNum);
                SndDestroySource(pTrigger->pSoundData->sourceNum, SND_DESTROY_NOW);
                pTrigger->pSoundData->sourceNum = -1;
            }
        }
    }

    SndSetListenerReverbLevel(0, 0);
}

/*
================
SoundLvlInit

One listener for each camera, the normal pitch, and no music chosen yet
================
*/
void SoundLvlInit(void)
{
    SndSetNumListeners(gCameraVar.numCamerasActive);
    SndSetGroupPitch(1, 100);
    SndSetGroupPitch(3, 100);
    gScriptVar.pGameVarStruct->MusicTrack = 0;
}

/*
================
SoundLvlTerm

The end of a round: ends the music, the rain, the sounds of the triggers and the co-pilot
================
*/
void SoundLvlTerm(void)
{
    sSoundClass *pSound = &gSoundVar;

    pSound->eSoundMusicOn = MUSIC_STATE_OFF;
    gScriptVar.pGameVarStruct->MusicTrack = 0;
    gScriptVar.pGameVarStruct->MusicTrackTemp = 0;

    SoundTriggerLvlTerm();
    SoundSetRainingLevel(0);

    if (pSound->gameMusicSource != -1) {
        SndStop(pSound->gameMusicSource);
        SndDestroySource(pSound->gameMusicSource, SND_DESTROY_NOW);
        pSound->gameMusicSource = -1;
    }

    if (pSound->navigatorSource != -1) {
        SndStop(pSound->navigatorSource);
        SndDestroySource(pSound->navigatorSource, SND_DESTROY_NOW);
        pSound->navigatorSource = -1;
    }

    gScriptVar.pGameVarStruct->MusicTrack = 0;
    gScriptVar.pGameVarStruct->MusicTrackTemp = 0;
    SndUpdateDone();
}

/*
================
SoundLvlUnload

Unloads the banks of the level, of the commentator and of the co-pilot
================
*/
void SoundLvlUnload(void)
{
    sSoundClass *pSound = &gSoundVar;

    SoundKillRain();

    if (pSound->commentatorBank >= 0) {
        SndUnloadBank(pSound->commentatorBank);
        pSound->commentatorBank = -1;
    }

    if (pSound->navigatorNum >= 0) {
        SndUnregisterCueBank(0);
        SndUnloadBank(pSound->navigatorNum);
        pSound->navigatorNum = -1;
    }

    SndUnloadFlaggedBanks();

    if (gLevelVar.pLevelRes->pSoundLvlRes->ambientBankNo != -1) {
        SndUnloadBank(gLevelVar.pLevelRes->pSoundLvlRes->ambientBankNo);
    }

    SndUnloadBank(pSound->gameplayBank);
    pSound->gameplayBank = -1;
    SndUpdateDone();
}

/*
================
SoundBeginIntroFlyby

Plays the speech about the level in the language of the options while the camera flies over it, and silences the effects
================
*/
void SoundBeginIntroFlyby(void)
{
    sSoundClass *pSound = &gSoundVar;
    s32 introNum;    // our name

    if (gScriptVar.pGameVarStruct->bCommentator || FeckOff) {
        introNum = gGameVar.level + ScriptGetGameVar(SCRIPT_GAMEVAR_LANGUAGE) * 14 + 21;
        pSound->introStreamSource = SndCreateSource(255, introNum);
        pSound->introStreamVol = 100;
        SndOverrideVol(pSound->introStreamSource, pSound->introStreamVol);
        SndPlay(pSound->introStreamSource, 0);

        SndSetGroupVol(1, 0);
        SndSetGroupVol(3, 0);
    }
}

/*
================
SoundEndIntroFlyby

The flight over the level is over: its speech begins to fade, the rain stops and the effects are back
================
*/
void SoundEndIntroFlyby(void)
{
    sSoundClass *pSound = &gSoundVar;

    pSound->introStreamVol--;
    SoundSetRainingLevel(0);
    SoundSetLevels();
}

/*
================
SoundKillIntroFlyby

Ends the speech of the flight over the level at once
================
*/
void SoundKillIntroFlyby(void)
{
    sSoundClass *pSound = &gSoundVar;

    if (pSound->introStreamSource != -1) {
        SndStop(pSound->introStreamSource);
        SndDestroySource(pSound->introStreamSource, SND_DESTROY_NOW);
        SoundSetLevels();
        SndKickTheIOP(1);
        pSound->introStreamSource = -1;
    }
}

/*
================
SoundAnimSound

Empty in this game
================
*/
void SoundAnimSound(s32 anim, s32 sound)
{
}

/*
================
SoundStartLevelMusic

SoundUpdate plays the music from now on. mode is a SoundMusicState
================
*/
void SoundStartLevelMusic(s32 mode)
{
    sSoundClass *pSound = &gSoundVar;

    pSound->eSoundMusicOn = mode;
}

/*
================
SoundUpdate

The sound of a frame: fades the speech of the flight over the level, moves the listeners with the cameras, plays the sounds
of the triggers, chooses the next piece of music, and sets the rain. With bNoListener only speech and music. Always returns 0
================
*/
s32 SoundUpdate(u8 bNoListener)
{
    sSoundClass *pSound = &gSoundVar;
    sVec3 cameraVel;
    sCameraClass *pCameraVar = &gCameraVar;

    if (pSound->introStreamSource != -1) {
        // SoundEndIntroFlyby has started this by making it 99
        if (pSound->introStreamVol < 100) {
            pSound->introStreamVol -= 2;
            if (pSound->introStreamVol > 5) {
                SndOverrideVol(pSound->introStreamSource, pSound->introStreamVol);
            } else {
                SoundKillIntroFlyby();
            }
        }
    }

    if (!bNoListener) {
        s32 n;

        for (n = 0; n < pCameraVar->numCamerasActive; n++) {
            cameraVel = pCameraVar->camera[n].vel;
            SndSetListenerPos(n, &pCameraVar->camera[n].pos);
            SndSetListenerMat(n, &pCameraVar->camera[n].mat);
            SndSetListenerVel(n, &cameraVel);
        }
        SoundDoSoundTriggers();
    }

    // the player has chosen another piece
    if (gScriptVar.pGameVarStruct->bMusicUnlock) {
        if (gScriptVar.pGameVarStruct->MusicTrack != pSound->lastMusicTrackPlayed && gScriptVar.pGameVarStruct->MusicTrack != 0) {
            if (pSound->gameMusicSource != -1) {
                SndStop(pSound->gameMusicSource);
                SndDestroySource(pSound->gameMusicSource, SND_DESTROY_NOW);
                pSound->gameMusicSource = -1;
            }
        }
    }

    if (pSound->gameMusicSource == -1) {
        s32 trackNum;

        if (pSound->eSoundMusicOn != MUSIC_STATE_OFF) {
            if (gScriptVar.pGameVarStruct->MusicTrack != pSound->lastMusicTrackPlayed && gScriptVar.pGameVarStruct->MusicTrack != 0) {
                trackNum = gScriptVar.pGameVarStruct->MusicTrack;
            } else if (pSound->eSoundMusicOn == MUSIC_STATE_RACING) {
                // first the level's own piece, then any of its others, but never the same twice
                if (pSound->preferredMusicPlayed & (1 << gGameVar.level)) {
                    if (gLevelVar.pLevelRes->pSoundLvlRes->numMusicTracks > 1) {
                        do {
                            trackNum = gLevelVar.pLevelRes->pSoundLvlRes
                                    ->musicTracks[RandomGetNDRange2(0, gLevelVar.pLevelRes->pSoundLvlRes->numMusicTracks - 1)];
                        } while (trackNum == pSound->lastMusicTrackPlayed);
                    } else {
                        trackNum = gLevelVar.pLevelRes->pSoundLvlRes->musicTracks[0];
                    }
                } else {
                    pSound->preferredMusicPlayed |= 1 << gGameVar.level;
                    trackNum = gLevelVar.pLevelRes->pSoundLvlRes->musicTracks[0];
                }
            } else {
                // a replay
                do {
                    trackNum = RandomGetNDRange2(0, 2);
                    switch (trackNum) {
                    case 0:
                        trackNum = 16;
                        break;
                    case 2:
                        trackNum = 5;
                        break;
                    case 1:
                        trackNum = 17;
                        break;
                    }
                } while (trackNum == pSound->lastMusicTrackPlayed);
            }

            pSound->lastMusicTrackPlayed = trackNum;
            gScriptVar.pGameVarStruct->MusicTrack = trackNum;
            gScriptVar.pGameVarStruct->MusicTrackTemp = trackNum;
            SndCreateSourceWithNumPointer(255, trackNum, &pSound->gameMusicSource);
            if (pSound->gameMusicSource != -1) {
                SndPlay(pSound->gameMusicSource, 1);
                SndDestroySource(pSound->gameMusicSource, SND_DESTROY_AT_END);
            }
        }
    }

    if (!bNoListener) {
        s32 rainLevel = 0;
        u8 n;

        for (n = 0; n < pCameraVar->numCamerasActive; n++) {
            rainLevel += gWeatherVar.rain[n].raining;
        }
        if (pCameraVar->numCamerasActive != 0) {
            rainLevel /= pCameraVar->numCamerasActive;
        }
        SoundSetRainingLevel(rainLevel);
    } else {
        SoundSetRainingLevel(0);
    }

    SndUpdateDone();
    return 0;
}

/*
================
SoundKillRain

Ends the sound of the rain
================
*/
void SoundKillRain(void)
{
    sSoundClass *pSound = &gSoundVar;

    if (pSound->rainSource != -1) {
        SndStop(pSound->rainSource);
        SndDestroySource(pSound->rainSource, SND_DESTROY_NOW);
        pSound->rainSource = -1;
    }
    pSound->rainVol = 0;
}

/*
================
SoundSetRainingLevel

Starts or ends the sound of the rain, and brings its volume nearer to half of level, by 5 in a frame. In levels 2 and 12
it is there without rain, too
================
*/
void SoundSetRainingLevel(s32 level)
{
    sSoundClass *pSound = &gSoundVar;

    if (level > 0 || ((gGameVar.level == 2 || gGameVar.level == 12) && bYesIAmInTheFuckingGameLvlLoop)) {
        if (pSound->rainSource == -1) {
            SndCreateSourceWithNumPointer(255, 21, &pSound->rainSource);
            SndOverrideVol(pSound->rainSource, 0);
            SndPlay(pSound->rainSource, 0);
            SndDestroySource(pSound->rainSource, SND_DESTROY_AT_END);
        }
    } else if (pSound->rainSource != -1 && pSound->rainVol == 0) {
        SndStop(pSound->rainSource);
        SndDestroySource(pSound->rainSource, SND_DESTROY_NOW);
        pSound->rainSource = -1;
    }

    if (pSound->rainSource != -1) {
        s32 vol;

        vol = level / 2;
        vol = MIN(vol, 100);
        if (pSound->rainVol + 5 < vol) {
            pSound->rainVol += 5;
        } else if (pSound->rainVol - 5 > vol) {
            pSound->rainVol -= 5;
        } else {
            pSound->rainVol = vol;
        }
        SndOverrideVol(pSound->rainSource, pSound->rainVol);
    }
}

/*
================
SoundInitEngines

Loads the models of all engines
================
*/
void SoundInitEngines(void)
{
    SoundLoadEngines(0);
}

/*
================
SoundCreateEngine

Creates an engine: one sound for each of its four layers, silent at first. Returns its number, or -1 if there are 16 already
================
*/
s32 SoundCreateEngine(s32 modelNum)
{
    s32 n;
    sSoundEngine *pEngine;
    sSoundEngineClass *pEngineVar;

    pEngineVar = &gSoundEngineVar;

    for (n = 0; n < 16; n++) {
        if (pEngineVar->engine[n].Allocated == 0) {
            break;
        }
    }
    if (n == 16) {
        n = -1;
    } else {
        s32 layerNum;

        pEngine = &pEngineVar->engine[n];
        pEngine->Allocated = 1;
        pEngine->pModel = &pEngineVar->model[modelNum];

        for (layerNum = 0; layerNum < 4; layerNum++) {
            pEngine->sourceNum[layerNum] =
                    SndCreateSource(pEngine->pModel->layer[layerNum].bankNo, pEngine->pModel->layer[layerNum].sampleNo);
            SndOverrideVol(pEngine->sourceNum[layerNum], 0);
            SndPlay(pEngine->sourceNum[layerNum], 0);
        }
    }

    return n;
}

/*
================
SoundLoadVehicle

Loads the co-pilot's speech for the player's vehicle, in the language of the options: the voice that belongs to the vehicle,
or any of the three
================
*/
void SoundLoadVehicle(sVehicle *pVehicle)
{
    sSoundClass *pSound = &gSoundVar;

    if (pSound->navigatorNum < 0) {
        if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER
                && (gGameVar.gameType == GAME_TYPE_CAMPAIGN || gGameVar.gameType == GAME_TYPE_ARCADE || gGameVar.gameType == GAME_TYPE_TIMETRIAL)
                && pVehicle->pVehRes->pSoundPositions->navigatorNum != -2 && pVehicle->idx == 0) {
            u32 bankNo = pVehicle->pVehRes->pSoundPositions->navigatorNum;

            if (bankNo == -1) {
                bankNo = RandomGetNDRange2(0, 4);
                bankNo = MIN(bankNo, 2);
            }

            switch (ScriptGetGameVar(SCRIPT_GAMEVAR_LANGUAGE)) {
            case 0:
                pSound->navigatorNum = bankNo + 10;
                break;
            case 1:
                pSound->navigatorNum = bankNo + 23;
                break;
            case 2:
                pSound->navigatorNum = bankNo + 30;
                break;
            case 4:
                pSound->navigatorNum = bankNo + 37;
                break;
            case 3:
                pSound->navigatorNum = bankNo + 44;
                break;
            }

            SndLoadBank(pSound->navigatorNum, 0);
            SndRegisterCueBank(pSound->navigatorNum, 0, navigatorLookup[bankNo], 73);
        }
    }
}

/*
================
SoundRestartLevel

A race starts again: without the commentator's bank, and with the co-pilot's
================
*/
void SoundRestartLevel(void)
{
    sSoundClass *pSound = &gSoundVar;

    if (pSound->commentatorBank != -1) {
        SndUnloadBank(pSound->commentatorBank);
        pSound->commentatorBank = -1;
    }
    if (gGameVar.gameType != GAME_TYPE_MULTIPLAYER) {
        SoundLoadVehicle(&gVehicleVar.Vehicle[0]);
    }
}

/*
================
SoundCrossedFinishLine

The end of a stage of the campaign: loads the commentator's speech in the language of the options in the place of the co-pilot's
================
*/
void SoundCrossedFinishLine(void)
{
    sSoundClass *pSound = &gSoundVar;

    if (gGameVar.gameType != GAME_TYPE_CAMPAIGN) {
        return;
    }

    if (pSound->navigatorNum >= 0) {
        SndUnregisterCueBank(0);
        SndUnloadBank(pSound->navigatorNum);
        pSound->navigatorNum = -1;
    }

    if (pSound->commentatorBank != -1) {
        return;
    }

    switch (ScriptGetGameVar(SCRIPT_GAMEVAR_LANGUAGE)) {
    case 0:
        pSound->commentatorBank = 8;
        break;
    case 1:
        pSound->commentatorBank = 21;
        break;
    case 4:
        pSound->commentatorBank = 35;
        break;
    case 3:
        pSound->commentatorBank = 42;
        break;
    case 2:
        pSound->commentatorBank = 28;
        break;
    default:
        pSound->commentatorBank = -1;
        break;
    }

    SndLoadBank(pSound->commentatorBank, 0);
    pSound->navigatorNum = -2;
}

/*
================
SoundUnloadVehicle

Unloads the co-pilot's speech when the player's vehicle goes
================
*/
void SoundUnloadVehicle(sVehicle *pVehicle)
{
    sSoundClass *pSound = &gSoundVar;

    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
        if (pSound->navigatorNum >= 0) {
            SndUnregisterCueBank(0);
            // BUG: navigatorNum is the bank itself already (SoundLoadVehicle), so this unloads another one
            SndUnloadBank(pSound->navigatorNum + 10);
        }
        pSound->navigatorNum = -1;
    }
}

/*
================
SoundInitVehicle

Creates a vehicle's engine. It has no other sounds yet
================
*/
void SoundInitVehicle(sVehicle *pVehicle)
{
    pVehicle->engineSoundNum = SoundCreateEngine(pVehicle->engineModelNum);
    pVehicle->surfaceSource = -1;
    pVehicle->skidSource = -1;
    pVehicle->skidSound = -1;
    pVehicle->surfaceSound = -1;
    pVehicle->surfaceVol = 0;
    pVehicle->rumbleSource = -1;
    pVehicle->hornSource = -1;
    pVehicle->gearChangeSource = -1;
    pVehicle->skidVol = 0;
    pVehicle->brakeSquealSource = -1;

    pVehicle->vehPhysics.uBodyCollisionSoundTime = 0;
}

/*
================
SoundTermVehicle

Ends all sounds of a vehicle
================
*/
void SoundTermVehicle(sVehicle *pVehicle)
{
    if (pVehicle->engineSoundNum != -1) {
        SoundDestroyEngine(pVehicle->engineSoundNum);
        pVehicle->engineSoundNum = -1;
    }
    if (pVehicle->surfaceSource != -1) {
        SndStop(pVehicle->surfaceSource);
        SndDestroySource(pVehicle->surfaceSource, SND_DESTROY_NOW);
        pVehicle->surfaceSource = -1;
    }
    if (pVehicle->skidSource != -1) {
        SndStop(pVehicle->skidSource);
        SndDestroySource(pVehicle->skidSource, SND_DESTROY_NOW);
        pVehicle->skidSource = -1;
    }
    if (pVehicle->rumbleSource != -1) {
        SndStop(pVehicle->rumbleSource);
        SndDestroySource(pVehicle->rumbleSource, SND_DESTROY_NOW);
        pVehicle->rumbleSource = -1;
    }
    if (pVehicle->brakeSquealSource != -1) {
        SndStop(pVehicle->brakeSquealSource);
        SndDestroySource(pVehicle->brakeSquealSource, SND_DESTROY_NOW);
        pVehicle->brakeSquealSource = -1;
    }
    if (pVehicle->hornSource != -1) {
        SndStop(pVehicle->hornSource);
        SndDestroySource(pVehicle->hornSource, SND_DESTROY_NOW);
        pVehicle->hornSource = -1;
    }
    if (pVehicle->repSndSrc != -1) {
        SndStop(pVehicle->repSndSrc);
        SndDestroySource(pVehicle->repSndSrc, SND_DESTROY_NOW);
        pVehicle->repSndSrc = -1;
    }
}

/*
================
SoundPrepareForFMV

Empty in this game
================
*/
void SoundPrepareForFMV(void)
{
}

/*
================
SoundRecoverFromFMV

Sets all volumes again after a film
================
*/
void SoundRecoverFromFMV(void)
{
    SndResetVols();
}

/*
================
SoundTerm

Unloads the banks that SoundInit has loaded, and ends the sound library
================
*/
void SoundTerm(void)
{
    SndUnloadBank(15);
    SndUnloadBank(6);
    SndUnloadBank(2);
    SndUnloadBank(3);
    SndUnloadBank(4);
    SndUnloadBank(0);

    SoundUpdate(1);
    SndKickTheIOP(1);
    SndTerm();
}

/*
================
SoundPlaySoundFromSkelNode

Plays a sound of bank 4 once at a part of a vehicle
================
*/
void SoundPlaySoundFromSkelNode(sVehicle *pVehicle, sSkeletonNode *pSkelNode, s32 requiredSound, s32 vol)
{
    s32 sourceNum;
    Snd_3DProps props;

    props.position = pSkelNode->pos;
    Vec3_Zero(&props.velocity);
    sourceNum = SndCreateSource(4, requiredSound);
    if (sourceNum != -1) {
        SndSet3Dprops(sourceNum, &props);
        SndOverrideVol(sourceNum, vol);
        SndPlay(sourceNum, 0);
        SndDestroySource(sourceNum, SND_DESTROY_AT_END);
    }
}

/*
================
SoundCarDamaged

Empty in this game
================
*/
void SoundCarDamaged(sVehicle *pVehicle, sSkeletonNode *pSkelNode, f32 pow)
{
}

/*
================
SoundCarEffectDamaged

A part of a vehicle breaks that one can see or hear: index says which
================
*/
void SoundCarEffectDamaged(sVehicle *pVehicle, struct _sSkeletonNode *pSkelNode, u8 index)
{
    s32 requiredSound = -1;

    if (index < 2) {
        requiredSound = 10;
    } else if (index >= 7 && index <= 28) {
        requiredSound = 9;
    }

    if (requiredSound != -1) {
        SoundPlaySoundFromSkelNode(pVehicle, pSkelNode, requiredSound, 100);
    }
}

/*
================
SoundCarPartSlam

A loose part of a vehicle, such as the bonnet, falls against it: oldPhi is its angle before
================
*/
void SoundCarPartSlam(sVehicle *pVehicle, sSkeletonNode *pSkelNode, f32 oldPhi)
{
    sSkelNodeShake *pShake = &pSkelNode->shake;
    sSkelNodeShakeParam *pParam = pSkelNode->pShakeParam;
    s32 vol = 0;
    s32 requiredSound = -1;

    if (fabsf(pShake->fPhiVel) < 0.3f) {
        return;
    }
    if (pParam->fMaxPhi - pParam->fMinPhi < 0.05f) {
        return;
    }

    if (pShake->fPhi - pParam->fMinPhi * 2.0f > pParam->fMaxPhi - pParam->fMinPhi) {
        if (oldPhi != pParam->fMaxPhi) {
            switch (pSkelNode->tag) {
            case 28:
                vol = (fabsf(pShake->fPhiVel) - 0.3f) * 150.0f;
                requiredSound = 5;
                break;
            case 29:
                requiredSound = 11;
                vol = (fabsf(pShake->fPhiVel) - 0.3f) * 300.0f;
                break;
            case 30:
                break;
            }

            if (requiredSound != -1) {
                SoundPlaySoundFromSkelNode(pVehicle, pSkelNode, requiredSound, MIN(vol, 100));
            }
        }
    }
}

/*
================
SoundPickSurfaceSound

The sounds of rolling and skidding on a surface, -1 for none, and how much it counts when the wheels are on several
================
*/
void SoundPickSurfaceSound(s32 *pRequiredSurface, s32 *pScore, s32 *pSkidSound, u8 surface)
{
    *pSkidSound = -1;
    switch (surface) {
    case COLMAT_MUD_BOG:
    case COLMAT_CONCRETE_WET:
    case COLMAT_CONCRETE_SUBMERGED:
    case COLMAT_GRASS_BOGGY:
    case COLMAT_BRIDGE_BROKENUP:
    case COLMAT_BRIDGE_WATERY:
    case COLMAT_COBBLE_WET:
    case COLMAT_COBBLE_WATERY:
        *pRequiredSurface = 11;
        *pScore = 28;
        break;
    case COLMAT_TARMAC_WET:
    case COLMAT_TARMAC_WATERY:
        *pRequiredSurface = 11;
        *pSkidSound = 13;
        *pScore = 27;
        break;
    case COLMAT_GRAVEL_SMOOTH:
    case COLMAT_GRAVEL_GRADED:
    case COLMAT_GRAVEL_NONGRADED:
    case COLMAT_GRAVEL_COARSE:
        *pRequiredSurface = 4;
        *pSkidSound = 15;
        *pScore = 26;
        break;
    case COLMAT_COBBLE_DRY:
    case COLMAT_COBBLE_LOOSE:
        *pRequiredSurface = 0;
        *pScore = 24;
        break;
    case COLMAT_ROCKY_LIGHT:
    case COLMAT_ROCKY_MEDIUM:
    case COLMAT_ROCKY_HEAVY:
    case COLMAT_ROCKY_BOUDLERS:
        *pRequiredSurface = 7;
        *pSkidSound = 15;
        *pScore = 22;
        break;
    case COLMAT_TARMAC_DRY:
    case COLMAT_TARMAC_BROKENUP:
        *pRequiredSurface = 9;
        *pSkidSound = 13;
        *pScore = 20;
        break;
    case COLMAT_BRIDGE_DRY:
    case COLMAT_BRIDGE_WET:
        *pRequiredSurface = 12;
        *pScore = 18;
        break;
    case COLMAT_CONCRETE_DRY:
    case COLMAT_CONCRETE_BROKEN:
        *pRequiredSurface = 2;
        *pSkidSound = 13;
        *pScore = 16;
        break;
    case COLMAT_UNDERG_LEAVESROOTS:
    case COLMAT_UNDERG_LIGHTSCRUB:
    case COLMAT_UNDERG_MOSSY:
    case COLMAT_UNDERG_HEAVYSCRUB:
        *pRequiredSurface = 10;
        *pScore = 14;
        break;
    case COLMAT_DIRT_HARDNAKE:
    case COLMAT_DIRT_MEDBAKE:
    case COLMAT_DIRT_DRY:
    case COLMAT_DIRT_DUSTY:
        *pRequiredSurface = 1;
        *pSkidSound = 16;
        *pScore = 12;
        break;
    case COLMAT_SAND_COMPACT:
    case COLMAT_SAND_BEACH:
    case COLMAT_SAND_SHIFTING:
    case COLMAT_SAND_SOFT:
        *pRequiredSurface = 8;
        *pScore = 10;
        break;
    case COLMAT_MUD_SHALLOW:
    case COLMAT_MUD_MEDIUM:
    case COLMAT_MUD_SLIPPERY:
        *pRequiredSurface = 5;
        *pScore = 8;
        break;
    case COLMAT_GRASS_DRY:
    case COLMAT_GRASS_GREEN:
    case COLMAT_GRASS_WET:
        *pRequiredSurface = 3;
        *pScore = 6;
        break;
    default:
        *pRequiredSurface = -1;
        *pScore = -1;
        *pSkidSound = -1;
        break;
    }
}

static s32 gSurfacePitchHackBaseFreq = 20050;
static f32 gSurfacePitchHackSkidMult = 1.0f;
static f32 gSurfacePitchHackSpeedMult = 120.0f;

/*
================
SoundUpdateVehicle

All sounds of a vehicle in a frame: the engine, the skidding and the rolling of the wheels for the surface, their rumble, the
brakes, the horn and the change of the gear
================
*/
void SoundUpdateVehicle(sVehicle *pVehicle)
{
    sVec3 enginePos;
    sVec3 exhaustPos;
    sSoundEngineProps SndProps;

    if (pVehicle->engineSoundNum >= 0) {
        f32 wobble;
        s32 n;
        sVec3 enignePosTemp;
        sVec3 exhaustPosTemp;

        enignePosTemp = pVehicle->pSoundPositions->enginePos;
        exhaustPosTemp = pVehicle->pSoundPositions->exhaustPos;
        SndProps.rpm = pVehicle->vehPhysics.enginerpm;
        SndProps.gearNum = pVehicle->vehPhysics.gear;
        SndProps.torque = 0.0f;
        SndProps.speed = pVehicle->vehPhysics.Body.vVelocityBody.z * 3600.0f / 1000.0f;

        Vec3_MulMat(&enginePos, &enignePosTemp, &pVehicle->vehPhysics.Body.mOrientation);
        Vec3_MulMat(&exhaustPos, &exhaustPosTemp, &pVehicle->vehPhysics.Body.mOrientation);
        Vec3_Add(&SndProps.pos, &enginePos, &pVehicle->vehPhysics.Body.vPosition);
        Vec3_Add(&SndProps.exhaustPos, &exhaustPos, &pVehicle->vehPhysics.Body.vPosition);
        SndProps.damage = pVehicle->vehPhysics.damLevelEngine;
        SndProps.vel = pVehicle->vehPhysics.Body.vVelocity;
        SndProps.gasPedal = pVehicle->vehPhysics.acceleration;

        if (pVehicle->vehPhysics.engine.uGearing == 0) {
            if (SndProps.gearNum == -1) {
                SndProps.gasPedal = -SndProps.gasPedal;
            }
        }
        if (SndProps.gasPedal < 0.0f) {
            SndProps.gasPedal = 0.0f;
        }

        // the springs shake the engine
        wobble = 0.0f;
        for (n = 0; n < (s32) pVehicle->vehPhysics.noOfWheels; n++) {
            wobble += fabsf(pVehicle->vehPhysics.wheel[n].sSus.fBodySpring);
        }
        wobble *= 2000.0f;
        SndProps.wobbleOffset = (s32) wobble / pVehicle->vehPhysics.noOfWheels;
        if (SndProps.wobbleOffset > 100) {
            SndProps.wobbleOffset = 100;
        } else if (SndProps.wobbleOffset < -100) {
            SndProps.wobbleOffset = -100;
        }

        SoundSetEngineProps(pVehicle->engineSoundNum, &SndProps);
    }

    {
        s32 score = -1;
        s32 requiredSurface = -1;
        s32 skidSound = -1;
        s32 surfaceVol = 0;
        s32 surfaceVolSkidBoost = 0;
        f32 surfaceFreqSkidBoost = 0.0f;
        s32 skidVol;
        s32 rumbleVol = 0;
        f32 totalSkid = 0.0f;
        Snd_3DProps props;
        u32 n;

        props.position = pVehicle->vehPhysics.Body.vPosition;
        props.velocity = pVehicle->vehPhysics.Body.vVelocity;

        for (n = 0; n < pVehicle->vehPhysics.noOfWheels; n++) {
            s32 wheelReqdSurface;
            s32 wheelScore;
            s32 wheelSkidSound;

            // BUG: always the first wheel
            SoundPickSurfaceSound(&wheelReqdSurface, &wheelScore, &wheelSkidSound, pVehicle->vehPhysics.wheel[0].MaterialType);
            if (wheelScore > score) {
                requiredSurface = wheelReqdSurface;
                score = wheelScore;
                skidSound = wheelSkidSound;
            }
        }

        for (n = 0; n < pVehicle->vehPhysics.noOfWheels; n++) {
            if (pVehicle->vehPhysics.wheel[n].ground) {
                totalSkid += pVehicle->vehPhysics.wheel[n].fSkidiness;
            }
        }
        totalSkid /= pVehicle->vehPhysics.noOfWheels;

        if (pVehicle->vehType == VEHICLE_TYPE_BIKE) {
            totalSkid *= 0.3f;
        } else {
            totalSkid *= 0.7f;
        }
        if (totalSkid < 1.0f) {
            skidSound = -1;
        }

        // skidding: the old sound fades before a new one starts
        if (skidSound != pVehicle->skidSound) {
            if (pVehicle->skidVol - 20 > 0) {
                if (pVehicle->skidSource != -1) {
                    pVehicle->skidVol -= 20;
                    SndSet3Dprops(pVehicle->skidSource, &props);
                    SndOverrideVol(pVehicle->skidSource, pVehicle->skidVol);
                }
            } else {
                pVehicle->skidVol = 0;
                if (pVehicle->skidSource != -1) {
                    SndStop(pVehicle->skidSource);
                    SndDestroySource(pVehicle->skidSource, SND_DESTROY_NOW);
                }
                pVehicle->skidSound = -1;
                pVehicle->skidSource = -1;
                if (skidSound != -1) {
                    pVehicle->skidSource = SndCreateSource(2, skidSound);
                    if (pVehicle->skidSource != -1) {
                        pVehicle->skidSound = skidSound;
                        SndOverrideVol(pVehicle->skidSource, 0);
                        SndSet3Dprops(pVehicle->skidSource, &props);
                        SndPlay(pVehicle->skidSource, 0);
                    }
                }
            }
        } else if (pVehicle->skidSource != -1) {
            skidVol = totalSkid * 20.0f;
            if (skidVol < 0) {
                skidVol = -skidVol;
            }
            if (skidVol > 100) {
                skidVol = 100;
            }
            if (pVehicle->skidVol - 20 > skidVol) {
                pVehicle->skidVol -= 20;
            } else if (pVehicle->skidVol + 20 < skidVol) {
                pVehicle->skidVol += 20;
            } else {
                pVehicle->skidVol = skidVol;
            }

            if (totalSkid < 3.0f) {
                f32 freq;

                freq = (totalSkid - 1.0f) * 5000.0f;
                if (skidSound == 15 || skidSound == 16) {
                    freq *= 0.5f;
                }
                freq += 22050.0f;
                SndOverrideFreq(pVehicle->skidSource, (s32) freq);
            }
            SndOverrideVol(pVehicle->skidSource, pVehicle->skidVol);
            SndSet3Dprops(pVehicle->skidSource, &props);
        }

        // where skidding has no sound of its own, rolling becomes louder and higher
        if (skidSound == -1 && totalSkid >= 1.0f) {
            if (totalSkid < 4.0f) {
                surfaceFreqSkidBoost = (totalSkid - 1.0f) * 3330.0f;
            }
            surfaceVolSkidBoost = totalSkid * 25.0f;
        }

        // rolling, in the same way
        if (requiredSurface != pVehicle->surfaceSound) {
            if (pVehicle->surfaceVol - 20 > 0) {
                if (pVehicle->surfaceSource != -1) {
                    pVehicle->surfaceVol -= 20;
                    SndOverrideVol(pVehicle->surfaceSource, pVehicle->surfaceVol);
                    SndSet3Dprops(pVehicle->surfaceSource, &props);
                }
            } else {
                pVehicle->surfaceVol = 0;
                if (pVehicle->surfaceSource != -1) {
                    SndStop(pVehicle->surfaceSource);
                    SndDestroySource(pVehicle->surfaceSource, SND_DESTROY_NOW);
                }
                pVehicle->surfaceSound = -1;
                pVehicle->surfaceSource = -1;
                if (requiredSurface != -1) {
                    pVehicle->surfaceSource = SndCreateSource(2, requiredSurface);
                    if (pVehicle->surfaceSource != -1) {
                        pVehicle->surfaceSound = requiredSurface;
                        SndOverrideVol(pVehicle->surfaceSource, 0);
                        SndSet3Dprops(pVehicle->surfaceSource, &props);
                        SndPlay(pVehicle->surfaceSource, 0);
                        if (requiredSurface == 11) {
                            s32 splash;

                            splash = SndCreateSource(4, 18);
                            SndSet3Dprops(splash, &props);
                            SndPlay(splash, 0);
                            SndDestroySource(splash, SND_DESTROY_AT_END);
                        }
                    }
                }
            }
        } else if (pVehicle->surfaceSource != -1) {
            Snd_3DProps surfaceProps;
            u32 wheelNum;
            u32 surfaceFreq;

            for (wheelNum = 0; wheelNum < pVehicle->vehPhysics.noOfWheels; wheelNum++) {
                if (pVehicle->vehPhysics.wheel[wheelNum].ground) {
                    surfaceVol += 100;
                }
            }
            surfaceVol /= pVehicle->vehPhysics.noOfWheels;
            if ((s32) (fabsf(pVehicle->vehPhysics.Body.vVelocityBody.z) * 3600.0f / 1000.0f) < 100) {
                surfaceVol *= (s32) (fabsf(pVehicle->vehPhysics.Body.vVelocityBody.z) * 3600.0f / 1000.0f);
                surfaceVol /= 100;
            }
            if (surfaceVol < 0) {
                surfaceVol = -surfaceVol;
            }
            if (pVehicle->surfaceSound == 5) {
                if (pVehicle->vehPhysics.handbrake) {
                    surfaceVolSkidBoost += 30;
                }
            }
            surfaceVol += surfaceVolSkidBoost;
            if (surfaceVol > 100) {
                surfaceVol = 100;
            }
            if (pVehicle->vehType == VEHICLE_TYPE_BIKE) {
                surfaceVol *= 3;
                surfaceVol /= 4;
            }
            if (pVehicle->surfaceVol - 20 > surfaceVol) {
                pVehicle->surfaceVol -= 20;
            } else if (pVehicle->surfaceVol + 20 < surfaceVol) {
                pVehicle->surfaceVol += 20;
            } else {
                pVehicle->surfaceVol = surfaceVol;
            }

            if (pVehicle->surfaceSound != 11) {
                surfaceFreq = gSurfacePitchHackBaseFreq
                        + (s32) (surfaceFreqSkidBoost * gSurfacePitchHackSkidMult
                                + fabsf(pVehicle->vehPhysics.Body.vVelocityBody.z) * gSurfacePitchHackSpeedMult);
            } else {
                surfaceFreq = 22050;
            }
            if (pVehicle->engineSoundNum != -1) {
                surfaceProps.position = SndProps.pos;
            } else {
                surfaceProps.position = props.position;
            }
            surfaceProps.velocity = pVehicle->vehPhysics.Body.vVelocity;
            SndOverrideVol(pVehicle->surfaceSource, pVehicle->surfaceVol);
            SndOverrideFreq(pVehicle->surfaceSource, surfaceFreq);
            SndSet3Dprops(pVehicle->surfaceSource, &surfaceProps);
        }

        // the rumble of the wheels: the faster, the louder
        if (pVehicle->rumbleSource == -1) {
            pVehicle->rumbleSource = SndCreateSource(2, 14);
            SndSet3Dprops(pVehicle->rumbleSource, &props);
            SndOverrideVol(pVehicle->rumbleSource, rumbleVol);
            SndPlay(pVehicle->rumbleSource, 0);
        }
        if (pVehicle->rumbleSource != -1) {
            s32 rumbleVol = 0;
            u32 wheelNum;
            Snd_3DProps rumbleProps;

            for (wheelNum = 0; wheelNum < pVehicle->vehPhysics.noOfWheels; wheelNum++) {
                rumbleVol += pVehicle->vehPhysics.wheel[wheelNum].ground ? 1 : 0;
            }
            rumbleVol *= (s32) (fabsf(pVehicle->vehPhysics.Body.vVelocityBody.z) * 3600.0f / 1000.0f);
            rumbleVol /= pVehicle->vehPhysics.noOfWheels;
            if (rumbleVol < 0) {
                rumbleVol = -rumbleVol;
            }
            if (rumbleVol > 100) {
                rumbleVol = 100;
            }
            if (pVehicle->vehType == VEHICLE_TYPE_BIKE) {
                rumbleVol /= 2;
            }
            if (pVehicle->engineSoundNum != -1) {
                rumbleProps.position = SndProps.pos;
            } else {
                rumbleProps.position = props.position;
            }
            rumbleProps.velocity = pVehicle->vehPhysics.Body.vVelocity;
            SndSet3Dprops(pVehicle->rumbleSource, &rumbleProps);
            SndOverrideVol(pVehicle->rumbleSource, rumbleVol);
        }

        // the brakes
        if (pVehicle->vehPhysics.bBraking) {
            s32 brakeVol;

            brakeVol = fabsf(pVehicle->vehPhysics.acceleration) * 100.0f;
            if (pVehicle->vehPhysics.Body.vVelocityBody.z * 3600.0f / 1000.0f < 20.0f) {
                // BUG: multiplies by the result of the comparison, 1, and not by the speed: below 20 km/h the brakes have a twentieth of their volume
                brakeVol *= pVehicle->vehPhysics.Body.vVelocityBody.z * 3600.0f / 1000.0f < 20.0f;
                brakeVol /= 20;
            }
            if (brakeVol > 0) {
                if (pVehicle->brakeSquealSource == -1) {
                    pVehicle->brakeSquealSource = SndCreateSource(15, 12);
                    SndOverrideVol(pVehicle->brakeSquealSource, 0);
                    SndSet3Dprops(pVehicle->brakeSquealSource, &props);
                    SndPlay(pVehicle->brakeSquealSource, 0);
                }
                if (pVehicle->brakeSquealSource != -1) {
                    SndSet3Dprops(pVehicle->brakeSquealSource, &props);
                    SndOverrideVol(pVehicle->brakeSquealSource, brakeVol);
                }
            }
        } else {
            if (pVehicle->brakeSquealSource != -1) {
                SndStop(pVehicle->brakeSquealSource);
                SndDestroySource(pVehicle->brakeSquealSource, SND_DESTROY_NOW);
                pVehicle->brakeSquealSource = -1;
            }
        }
    }

    if (GamePadIsButtonHeld(pVehicle->vehPhysics.uInputPad, GAMEPAD_HORN)) {
        bool bStarting = false;

        if (pVehicle->hornSource == -1) {
            switch (pVehicle->vehType) {
            case VEHICLE_TYPE_4X4:
                if (pVehicle->vehPhysics.wheel[0].ground || pVehicle->vehPhysics.wheel[1].ground || pVehicle->vehPhysics.wheel[2].ground
                        || pVehicle->vehPhysics.wheel[3].ground || fabsf(pVehicle->vehPhysics.Body.vVelocityBody.z) < 25.0f) {
                    bStarting = true;
                    pVehicle->hornSource = SndCreateSource(15, 13);
                } else {
                    // in a fast jump the horn plays twelve sounds, one after the other
                    s32 earlySource;
                    s32 laterSource;

                    bStarting = true;
                    earlySource = SndCreateSource(15, 10);
                    pVehicle->hornSource = earlySource;

                    laterSource = SndCreateSource(15, 11);
                    if (laterSource == -1) {
                        break;
                    }
                    SndQueueNextSource(earlySource, laterSource);
                    SndDestroySource(laterSource, SND_DESTROY_AT_END);
                    earlySource = laterSource;

                    laterSource = SndCreateSource(15, 15);
                    if (laterSource == -1) {
                        break;
                    }
                    SndQueueNextSource(earlySource, laterSource);
                    SndDestroySource(laterSource, SND_DESTROY_AT_END);
                    earlySource = laterSource;

                    laterSource = SndCreateSource(15, 16);
                    if (laterSource == -1) {
                        break;
                    }
                    SndQueueNextSource(earlySource, laterSource);
                    SndDestroySource(laterSource, SND_DESTROY_AT_END);
                    earlySource = laterSource;

                    laterSource = SndCreateSource(15, 17);
                    if (laterSource == -1) {
                        break;
                    }
                    SndDestroySource(laterSource, SND_DESTROY_AT_END);
                    SndQueueNextSource(earlySource, laterSource);
                    earlySource = laterSource;

                    laterSource = SndCreateSource(15, 18);
                    if (laterSource == -1) {
                        break;
                    }
                    SndQueueNextSource(earlySource, laterSource);
                    SndDestroySource(laterSource, SND_DESTROY_AT_END);
                    earlySource = laterSource;

                    laterSource = SndCreateSource(15, 19);
                    if (laterSource == -1) {
                        break;
                    }
                    SndQueueNextSource(earlySource, laterSource);
                    SndDestroySource(laterSource, SND_DESTROY_AT_END);
                    earlySource = laterSource;

                    laterSource = SndCreateSource(15, 20);
                    if (laterSource == -1) {
                        break;
                    }
                    SndQueueNextSource(earlySource, laterSource);
                    SndDestroySource(laterSource, SND_DESTROY_AT_END);
                    earlySource = laterSource;

                    laterSource = SndCreateSource(15, 21);
                    if (laterSource == -1) {
                        break;
                    }
                    SndQueueNextSource(earlySource, laterSource);
                    SndDestroySource(laterSource, SND_DESTROY_AT_END);
                    earlySource = laterSource;

                    laterSource = SndCreateSource(15, 22);
                    if (laterSource == -1) {
                        break;
                    }
                    SndQueueNextSource(earlySource, laterSource);
                    SndDestroySource(laterSource, SND_DESTROY_AT_END);
                    earlySource = laterSource;

                    laterSource = SndCreateSource(15, 23);
                    if (laterSource == -1) {
                        break;
                    }
                    SndQueueNextSource(earlySource, laterSource);
                    SndDestroySource(laterSource, SND_DESTROY_AT_END);
                    earlySource = laterSource;

                    laterSource = SndCreateSource(15, 24);
                    if (laterSource == -1) {
                        break;
                    }
                    SndQueueNextSource(earlySource, laterSource);

                    if (pVehicle->hornSource != -1) {
                        Snd_3DProps props;

                        props.position = pVehicle->vehPhysics.Body.vPosition;
                        props.velocity = pVehicle->vehPhysics.Body.vVelocity;
                        SndSet3Dprops(pVehicle->hornSource, &props);
                        SndPlay(pVehicle->hornSource, 0);
                        SndDestroySource(pVehicle->hornSource, SND_DESTROY_AT_END);
                    }
                    pVehicle->hornSource = laterSource;
                    bStarting = false;
                }
                break;
            case VEHICLE_TYPE_TRUCK:
                bStarting = true;
                pVehicle->hornSource = SndCreateSource(15, 14);
                break;
            case VEHICLE_TYPE_BIKE:
                bStarting = true;
                pVehicle->hornSource = SndCreateSource(15, 25);
                break;
            }
        }

        if (pVehicle->hornSource != -1) {
            Snd_3DProps props;

            props.position = pVehicle->vehPhysics.Body.vPosition;
            props.velocity = pVehicle->vehPhysics.Body.vVelocity;
            SndSet3Dprops(pVehicle->hornSource, &props);
            if (bStarting) {
                SndPlay(pVehicle->hornSource, 0);
            }
        }
    } else if (pVehicle->hornSource != -1) {
        SndStop(pVehicle->hornSource);
        SndDestroySource(pVehicle->hornSource, SND_DESTROY_NOW);
        pVehicle->hornSource = -1;
    }

    if (pVehicle->gearChangeSource != -1) {
        Snd_3DProps props;

        props.position = pVehicle->vehPhysics.Body.vPosition;
        props.velocity = pVehicle->vehPhysics.Body.vVelocity;
        SndSet3Dprops(pVehicle->gearChangeSource, &props);
    }
}

/*
================
SoundNavigatorWrongWay

The player drives the wrong way: shows the sign for it, and the co-pilot says so, each time in other words. Does this only one time in
three, and not within 1.5 seconds after the last phrase
================
*/
void SoundNavigatorWrongWay(void)
{
    s32 n;
    sSoundClass *pSound = &gSoundVar;

    if (gGameVar.mode == GAME_MODE_REPLAY) {
        return;
    }

    if (RandomGetNDRange2(0, 2)) {
        return;
    }

    if (gGameVar.gameLevelTimeMS - pSound->navigatorLastSpeechtime < 1500) {
        return;
    }

    HudAddNavi(&gVehicleVar.Vehicle[0], 18);

    if (pSound->navigatorNum < 0) {
        return;
    }

    if (pSound->soundNavigatorLastWrongWayPhrase == 6) {
        return;
    }

    pSound->soundNavigatorLastWrongWayPhrase++;
    n = gSoundNavigatorWrongWayList[pSound->soundNavigatorLastWrongWayPhrase];
    pSound->navigatorLastSpeechtime = gGameVar.gameLevelTimeMS;
    SoundNavigatorSay(n, 0);
}

/*
================
SoundNavigatorPersonalityCollision

The co-pilot may swear about a crash, after a hard one more often
================
*/
void SoundNavigatorPersonalityCollision(sSoundCollision *pCol)
{
    s32 n;
    sSoundClass *pSound = &gSoundVar;
    sVehicle *pVehicle = (sVehicle *) ((u8 *) pCol->pVehPhys - (u32) &((sVehicle *) 0)->vehPhysics);

    if (pSound->navigatorNum < 0) {
        return;
    }

    if (pVehicle->controlMode != VEHICLE_CONTROL_PLAYER) {
        return;
    }

    if (gGameVar.gameLevelTimeMS - pSound->navigatorLastSpeechtime < 1500) {
        return;
    }

    if (pCol->speed > SOUND_COLLISION_MED_SPEED_THRESHOLD) {
        n = RandomGetNDRange2(0, 5);
        if (n < 3) {
            n += 36;
        } else {
            n = -1;
        }
    } else {
        n = RandomGetNDRange2(0, 16);
        if (n < 4) {
            n += 54;
        } else {
            n = -1;
        }
    }

    if (n == -1) {
        return;
    }

    pSound->navigatorLastSpeechtime = gGameVar.gameLevelTimeMS;
    SoundNavigatorSay(n, 1);
}

/*
================
SoundCollision

Plays the crash of a vehicle's body, at the place that was hit: speed says which sound and how loud
================
*/
void SoundCollision(sSoundCollision *pCol)
{
    if (pCol->speed > SOUND_COLLISION_SPEED_THRESHOLD) {
        s32 collisionSource;
        s32 collisionSound;

        if (pCol->speed > SOUND_COLLISION_LITE_SPEED_THRESHOLD) {
            if (gGameVar.gameLevelTimeMS - 100 < pCol->pVehPhys->uBodyCollisionSoundTime) {
                return;
            }
            pCol->pVehPhys->uBodyCollisionSoundTime = gGameVar.gameLevelTimeMS;

            SoundNavigatorPersonalityCollision(pCol);

            // the speed serves as a random number
            if (pCol->speed > SOUND_COLLISION_MED_SPEED_THRESHOLD) {
                if ((s32) pCol->speed & 1) {
                    collisionSound = 0;
                } else {
                    collisionSound = 1;
                }
            } else {
                if ((s32) pCol->speed & 2) {
                    collisionSound = 4;
                } else if ((s32) pCol->speed & 1) {
                    collisionSound = 17;
                } else {
                    collisionSound = 12;
                }
            }
        } else {
            if ((s32) pCol->speed & 1) {
                collisionSound = 2;
            } else {
                collisionSound = 3;
            }
        }

        // always true: each arm has chosen a sound
        if (collisionSound != -1) {
            collisionSource = SndCreateSource(4, collisionSound);
        }

        if (collisionSource != -1) {
            s32 collisionVol;
            Snd_3DProps props3d;

            Vec3_Zero(&props3d.velocity);
            Vec3_MulMat(&props3d.position, &pCol->pos, &pCol->pVehPhys->Body.mOrientation);
            Vec3_AddEq(&props3d.position, &pCol->pVehPhys->Body.vPosition);

            collisionVol = 30.0f / (SOUND_COLLISION_SPEED_MAX - SOUND_COLLISION_SPEED_THRESHOLD) * (pCol->speed - SOUND_COLLISION_SPEED_THRESHOLD);
            collisionVol += 70;
            if (collisionVol > 100) {
                collisionVol = 100;
            }
            if (collisionVol < 0) {
                collisionVol = 0;
            }
            SndOverrideVol(collisionSource, collisionVol);

            // the louder, the higher
            collisionVol = 20550 + (collisionVol - 50) * 75;
            SndOverrideFreq(collisionSource, collisionVol);

            SndSet3Dprops(collisionSource, &props3d);
            SndPlay(collisionSource, 0);
            SndDestroySource(collisionSource, SND_DESTROY_AT_END);
        }
    }
}

f32 gSOUND_SPRING_HIGH_THRESHOLD = 0.08f;
f32 gSOUND_SPRING_MED_THRESHOLD = 0.05f;
f32 gSOUND_SPRING_LOW_THRESHOLD = 0.03f;
u32 lastSpringTime = 0;
u32 minTimeBetweenClunks = 100;

/*
================
SoundSpringUpdate

Plays the clunk of a spring that is pressed together quickly, not more than one in 100 ms: heavy, middle or light, and
another one for each kind of vehicle
================
*/
void SoundSpringUpdate(f32 fOrigDist, f32 fNewDist, sRigidBody *pR, sVehiclePhysics *pV)
{
    sVehicle *pVehicle = (sVehicle *) ((u8 *) pV - (u32) &((sVehicle *) 0)->vehPhysics);
    s32 sourceNum = -1;
    f32 movement = fOrigDist - fNewDist;

    if (movement < gSOUND_SPRING_LOW_THRESHOLD) {
        return;
    }

    if (gGameVar.gameLevelTimeMS - lastSpringTime >= minTimeBetweenClunks) {
        if (movement > gSOUND_SPRING_HIGH_THRESHOLD) {
            if (pVehicle->vehType == VEHICLE_TYPE_TRUCK) {
                sourceNum = SndCreateSource(15, 3);
            } else if (pVehicle->vehType == VEHICLE_TYPE_4X4) {
                sourceNum = SndCreateSource(15, 4);
            }
        } else if (movement > gSOUND_SPRING_MED_THRESHOLD) {
            if (pVehicle->vehType == VEHICLE_TYPE_TRUCK) {
                sourceNum = SndCreateSource(15, 7);
            } else if (pVehicle->vehType == VEHICLE_TYPE_4X4) {
                sourceNum = SndCreateSource(15, 2);
            }
        } else {
            if (pVehicle->vehType == VEHICLE_TYPE_TRUCK) {
                sourceNum = SndCreateSource(15, 5);
            } else if (pVehicle->vehType == VEHICLE_TYPE_4X4) {
                sourceNum = SndCreateSource(15, 0);
            }
        }

        if (sourceNum != -1) {
            Snd_3DProps props;

            props.position = pR->vPosition;
            props.velocity = pR->vVelocity;
            SndSet3Dprops(sourceNum, &props);
            SndPlay(sourceNum, 0);
            SndDestroySource(sourceNum, SND_DESTROY_AT_END);
            lastSpringTime = gGameVar.gameLevelTimeMS;
        }
    }
}

/*
================
SoundBushHit

Plays one of the three sounds of a bush that is hit at pPos
================
*/
void SoundBushHit(sVec3 *pPos)
{
    s32 source;
    s32 soundNum;
    Snd_3DProps props;

    switch (abs((s32) pPos->x) % 3) {
    case 0:
        soundNum = 15;
        break;
    case 1:
        soundNum = 13;
        break;
    case 2:
        soundNum = 14;
        break;
    default:
        return;
    }

    source = SndCreateSource(4, soundNum);
    if (source != -1) {
        props.position.x = pPos->x;
        props.position.y = pPos->y;
        props.position.z = pPos->z;
        Vec3_Zero(&props.velocity);
        SndSet3Dprops(source, &props);
        SndPlay(source, 0);
        SndDestroySource(source, SND_DESTROY_AT_END);
    }
}

/*
================
SoundGearOut

Plays the change of the player's gear: another sound for each kind of vehicle, none for a bike
================
*/
void SoundGearOut(sVehiclePhysics *pV)
{
    sVehicle *pVehicle = (sVehicle *) ((u8 *) pV - (u32) &((sVehicle *) 0)->vehPhysics);

    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
        switch (pVehicle->vehType) {
        case VEHICLE_TYPE_4X4:
            pVehicle->gearChangeSource = SndCreateSourceWithNumPointer(15, 6, &pVehicle->gearChangeSource);
            break;
        case VEHICLE_TYPE_TRUCK:
            pVehicle->gearChangeSource = SndCreateSourceWithNumPointer(15, 1, &pVehicle->gearChangeSource);
            break;
        case VEHICLE_TYPE_BIKE:
            pVehicle->gearChangeSource = -1;
            break;
        }

        if (pVehicle->gearChangeSource != -1) {
            Snd_3DProps props;

            props.position = pV->Body.vPosition;
            props.velocity = pV->Body.vVelocity;
            SndSet3Dprops(pVehicle->gearChangeSource, &props);
            SndPlay(pVehicle->gearChangeSource, 0);
            SndDestroySource(pVehicle->gearChangeSource, SND_DESTROY_AT_END);
        }
    }
}

/*
================
SoundTrainRender

The sound of a train comes from the point of its box that is nearest to one of the cameras. Starts it the first time
================
*/
void SoundTrainRender(sTrain *pTrain)
{
    sVec3 posOfTrainSource;    // unused in the original as well
    bool bStarting = false;

    if (pTrain->soundSource == -1) {
        pTrain->soundSource = SndCreateSource(16, 4);
        bStarting = true;
    }

    if (pTrain->soundSource != -1) {
        Snd_3DProps props;
        sColOBB obb;
        u8 n;
        f32 dist;
        u8 listenerNum = 0;
        sVec3 vec;

        obb.axes = pTrain->pTrain->mat;
        Vec3_Sub(&obb.h, &pTrain->pTrain->aabbMax, &pTrain->pTrain->aabbMin);
        Vec3_Scale(&obb.h, 0.5f);
        Vec3_Sub(&obb.pos, &pTrain->pTrain->aabbMax, &obb.h);
        Vec3_MulMat(&obb.pos, &obb.pos, (sMat33 *) &pTrain->mat);
        Vec3_AddEq(&obb.pos, (sVec3 *) &pTrain->mat.Wx);

        Vec3_Sub(&vec, &obb.pos, &gCameraVar.camera[0].pos);
        dist = Vec3_LenSquared(&vec);
        if (gCameraVar.numCamerasActive > 1) {
            for (n = 1; n < gCameraVar.numCamerasActive; n++) {
                Vec3_Sub(&vec, &obb.pos, &gCameraVar.camera[n].pos);
                if (Vec3_LenSquared(&vec) < dist) {
                    dist = Vec3_LenSquared(&vec);
                    listenerNum = n;
                }
            }
        }

        Sound_nearestPtOBB(&props.position, &gCameraVar.camera[listenerNum].pos, &obb);
        props.velocity = pTrain->vel;
        SndSet3Dprops(pTrain->soundSource, &props);
        if (bStarting) {
            SndPlay(pTrain->soundSource, 0);
        }
    }
}

/*
================
SoundTrainNoRender

Ends the sound of a train that is too far away to be drawn
================
*/
void SoundTrainNoRender(sTrain *pTrain)
{
    if (pTrain->soundSource != -1) {
        SndStop(pTrain->soundSource);
        SndDestroySource(pTrain->soundSource, SND_DESTROY_NOW);
        pTrain->soundSource = -1;
    }
}

/*
================
SoundSetEngineProps

Works out the volume and the pitch of each layer from the graphs of the model: over the speed or the revs, and by the gas pedal.
Neither changes faster than the model allows. Always returns 0
================
*/
s32 SoundSetEngineProps(s32 engineNum, sSoundEngineProps *pEngineProps)
{
    s32 layerNum;
    sSoundEngineClass *pEngineVar = &gSoundEngineVar;
    sSoundEngine *pEngine = &pEngineVar->engine[engineNum];
    s32 flicker;    // our name

    // a badly damaged engine misses out layers for short times, the more often the worse it is
    flicker = ((s32) gGameVar.gameLevelTimeMS + (s32) (pEngineProps->pos.x * 100.0f)) % (gDamageRandRange - (s32) (pEngineProps->damage * 10.0f));
    pEngine->props = *pEngineProps;

    if (pEngineProps->gasPedal < 0.0f) {
        pEngineProps->gasPedal *= -1.0f;
    }
    if (pEngineProps->speed < 0.0f) {
        pEngineProps->speed *= -3.0f;    // backwards counts three times
    }
    if (pEngineProps->rpm < 0.0f) {
        pEngineProps->rpm *= -1.0f;
    }

    for (layerNum = 0; layerNum < 4; layerNum++) {
        s32 targetVol;
        s32 graphVol;
        s32 graphPitch;
        s32 targetPitch;
        Snd_3DProps props3D;
        sSoundEngineLayer *pLayer;

        pLayer = &pEngine->pModel->layer[layerNum];

        targetVol = 1000;

        if (pLayer->bVolIsSpeedGraph) {
            s8 graphPointPassed;

            for (graphPointPassed = 2; graphPointPassed > 0; graphPointPassed--) {
                if ((int) pEngineProps->speed > pLayer->volPointRevs[graphPointPassed]) {
                    break;
                }
            }

            graphVol = (pLayer->volPointVol[graphPointPassed + 1] - pLayer->volPointVol[graphPointPassed])
                    * ((int) pEngineProps->speed - pLayer->volPointRevs[graphPointPassed])
                    / (pLayer->volPointRevs[graphPointPassed + 1] - pLayer->volPointRevs[graphPointPassed]);
            graphVol += pLayer->volPointVol[graphPointPassed];
        } else {
            s8 graphPointPassed;

            for (graphPointPassed = 2; graphPointPassed > 0; graphPointPassed--) {
                if ((int) pEngineProps->rpm > pLayer->volPointRevs[graphPointPassed]) {
                    break;
                }
            }

            graphVol = (pLayer->volPointVol[graphPointPassed + 1] - pLayer->volPointVol[graphPointPassed])
                    * ((int) pEngineProps->rpm - pLayer->volPointRevs[graphPointPassed])
                    / (pLayer->volPointRevs[graphPointPassed + 1] - pLayer->volPointRevs[graphPointPassed]);
            graphVol += pLayer->volPointVol[graphPointPassed];
        }
        graphVol += pEngineProps->wobbleOffset * pLayer->volWobbliness / 100;

        if (graphVol <= 0) {
            targetVol = 0;
        } else if (graphVol <= 100) {
            targetVol *= graphVol;
            targetVol /= 100;
        }

        if (pLayer->bPitchIsSpeedGraph) {
            s8 graphPointPassed;

            for (graphPointPassed = 2; graphPointPassed > 0; graphPointPassed--) {
                if ((int) pEngineProps->speed > pLayer->pitchPointRevs[graphPointPassed]) {
                    break;
                }
            }

            graphPitch = (pLayer->pitchPointPitch[graphPointPassed + 1] - pLayer->pitchPointPitch[graphPointPassed])
                    * ((int) pEngineProps->speed - pLayer->pitchPointRevs[graphPointPassed])
                    / (pLayer->pitchPointRevs[graphPointPassed + 1] - pLayer->pitchPointRevs[graphPointPassed]);
            graphPitch += pLayer->pitchPointPitch[graphPointPassed];
        } else {
            s8 graphPointPassed;

            for (graphPointPassed = 2; graphPointPassed > 0; graphPointPassed--) {
                if ((int) pEngineProps->rpm > pLayer->pitchPointRevs[graphPointPassed]) {
                    break;
                }
            }

            graphPitch = (pLayer->pitchPointPitch[graphPointPassed + 1] - pLayer->pitchPointPitch[graphPointPassed])
                    * ((int) pEngineProps->rpm - pLayer->pitchPointRevs[graphPointPassed])
                    / (pLayer->pitchPointRevs[graphPointPassed + 1] - pLayer->pitchPointRevs[graphPointPassed]);
            graphPitch += pLayer->pitchPointPitch[graphPointPassed];
        }
        graphPitch += pEngineProps->wobbleOffset * pLayer->pitchWobbliness / 100;

        if (graphPitch < 251) {
            targetPitch = 250;
        } else {
            if (graphPitch > 100000) {
                targetPitch = 100000;
            } else {
                targetPitch = graphPitch;
            }
        }

        if (pEngineProps->gasPedal == 0.0f) {
            targetPitch += pLayer->accelOffPitchOffset;
            targetVol *= pLayer->accelOffVol;
            targetVol /= 1000;
        } else if (pEngineProps->gasPedal < 1.0f) {
            targetVol *= (s32) (pEngineProps->gasPedal * (100 - pLayer->accelOffVol)) + pLayer->accelOffVol;
            targetVol /= 1000;
        } else {
            targetVol /= 10;
        }

        props3D.position = !pLayer->bIsExhaust ? pEngineProps->pos : pEngineProps->exhaustPos;
        props3D.velocity = pEngineProps->vel;

        if (targetVol > pEngine->vol[layerNum] + pLayer->maxVolChangeUp) {
            pEngine->vol[layerNum] += pLayer->maxVolChangeUp;
        } else {
            if (pEngine->vol[layerNum] - pLayer->maxVolChangeDown > targetVol) {
                pEngine->vol[layerNum] -= pLayer->maxVolChangeDown;
            } else {
                pEngine->vol[layerNum] = targetVol;
            }
        }
        if (targetPitch < 250) {
            targetPitch = 250;
        }
        if (targetPitch > pEngine->pitch[layerNum] + pLayer->maxPitchChangeUp) {
            pEngine->pitch[layerNum] += pLayer->maxPitchChangeUp;
        } else {
            if (pEngine->pitch[layerNum] - pLayer->maxPitchChangeDown > targetPitch) {
                pEngine->pitch[layerNum] -= pLayer->maxPitchChangeDown;
            } else {
                pEngine->pitch[layerNum] = targetPitch;
            }
        }

        if (pLayer->damageThisLayer) {
            if (pEngineProps->damage > 0.75f) {
                if (flicker == 0) {
                    pEngine->vol[layerNum] = 0;
                }
            }
        }

        SndOverrideVol(pEngine->sourceNum[layerNum], pEngine->vol[layerNum]);
        SndOverrideFreq(pEngine->sourceNum[layerNum], pEngine->pitch[layerNum]);
        SndSet3Dprops(pEngine->sourceNum[layerNum], &props3D);

        if (pLayer->bIsPutt) {
            s32 puttRate;

            if (pEngineProps->rpm < pLayer->puttMaxRevs) {
                if (pEngineProps->rpm >= 0.0f) {
                    puttRate = (int) (pEngineProps->rpm * 255.0f) / pLayer->puttMaxRevs;
                } else {
                    puttRate = (int) (pEngineProps->rpm * -255.0f) / pLayer->puttMaxRevs;
                }
            } else {
                puttRate = 255;
            }

            SndSetPuttRate(pEngine->sourceNum[layerNum], (u8) puttRate, pLayer->puttRange);
        }
    }

    return 0;
}

/*
================
SoundDestroyEngine

Ends the sounds of an engine
================
*/
void SoundDestroyEngine(s32 engineNum)
{
    sSoundEngine *pEngine;
    s32 layerNum;
    sSoundEngineClass *pEngineVar = &gSoundEngineVar;

    pEngine = &pEngineVar->engine[engineNum];

    pEngine->Allocated = 0;
    for (layerNum = 0; layerNum < 4; layerNum++) {
        if (pEngine->sourceNum[layerNum] != -1) {
            SndStop(pEngine->sourceNum[layerNum]);
            SndDestroySource(pEngine->sourceNum[layerNum], SND_DESTROY_NOW);
        }
    }
}

/*
================
Sound_nearestPtAABB

The point of a box along the axes that is nearest to pPt
================
*/
void Sound_nearestPtAABB(sVec3 *pNearest, sVec3 *pPt, sColAABB *pBox)
{
    sVec3 v;

    Vec3_Sub(&v, pPt, (sVec3 *) pBox);

    if (v.x > pBox->h.x) {
        v.x = pBox->h.x;
    } else if (-pBox->h.x > v.x) {
        v.x = -pBox->h.x;
    }
    if (v.y > pBox->h.y) {
        v.y = pBox->h.y;
    } else if (-pBox->h.y > v.y) {
        v.y = -pBox->h.y;
    }
    if (v.z > pBox->h.z) {
        v.z = pBox->h.z;
    } else if (-pBox->h.z > v.z) {
        v.z = -pBox->h.z;
    }
    Vec3_Add(pNearest, &v, (sVec3 *) pBox);
}

/*
================
Sound_distPtAABB

How far a point is from a box along the axes: below 0 inside it
================
*/
f32 Sound_distPtAABB(sVec3 *pPt, sColAABB *pBox)
{
    sVec3 v;
    f32 xdist;
    f32 ydist;
    f32 zdist;

    Vec3_Sub(&v, pPt, (sVec3 *) pBox);

    xdist = Math_Fabs(v.x) - pBox->h.x;
    ydist = Math_Fabs(v.y) - pBox->h.y;
    zdist = Math_Fabs(v.z) - pBox->h.z;

    if (xdist > ydist) {
        if (xdist > zdist) {
            return xdist;
        } else {
            return zdist;
        }
    }

    if (ydist > zdist) {
        return ydist;
    } else {
        return zdist;
    }
}

/*
================
Sound_nearestPtOBB

The point of a box that is nearest to pPt
================
*/
void Sound_nearestPtOBB(sVec3 *pNearest, sVec3 *pPt, sColOBB *pBox)
{
    sVec3 v;
    f32 xdist;
    f32 ydist;
    f32 zdist;

    Vec3_Sub(&v, pPt, &pBox->pos);

    xdist = Vec3_Dot(&v, (sVec3 *) &pBox->axes.Xx);
    ydist = Vec3_Dot(&v, (sVec3 *) &pBox->axes.Yx);
    zdist = Vec3_Dot(&v, (sVec3 *) &pBox->axes.Zx);

    if (xdist > pBox->h.x) {
        xdist = pBox->h.x;
    } else {
        if (-pBox->h.x > xdist) {
            xdist = -pBox->h.x;
        }
    }
    if (ydist > pBox->h.y) {
        ydist = pBox->h.y;
    } else {
        if (-pBox->h.y > ydist) {
            ydist = -pBox->h.y;
        }
    }
    if (zdist > pBox->h.z) {
        zdist = pBox->h.z;
    } else {
        if (-pBox->h.z > zdist) {
            zdist = -pBox->h.z;
        }
    }

    *pNearest = pBox->pos;
    Vec3_ScaleAdd(pNearest, (sVec3 *) &pBox->axes.Xx, xdist);
    Vec3_ScaleAdd(pNearest, (sVec3 *) &pBox->axes.Yx, ydist);
    Vec3_ScaleAdd(pNearest, (sVec3 *) &pBox->axes.Zx, zdist);
}

/*
================
Sound_distPtOBB

How far a point is from a box: below 0 inside it
================
*/
f32 Sound_distPtOBB(sVec3 *pPt, sColOBB *pBox)
{
    sVec3 v;
    f32 xdist;
    f32 ydist;
    f32 zdist;

    Vec3_Sub(&v, pPt, (sVec3 *) pBox);

    xdist = Math_Fabs(Vec3_Dot(&v, (sVec3 *) &pBox->axes)) - pBox->h.x;
    ydist = Math_Fabs(Vec3_Dot(&v, (sVec3 *) &pBox->axes.Yx)) - pBox->h.y;
    zdist = Math_Fabs(Vec3_Dot(&v, (sVec3 *) &pBox->axes.Zx)) - pBox->h.z;

    if (xdist > ydist) {
        if (xdist > zdist) {
            return xdist;
        } else {
            return zdist;
        }
    }

    if (ydist > zdist) {
        return ydist;
    } else {
        return zdist;
    }
}

/*
================
Sound_distPtSphere

How far a point is from a sphere: below 0 inside it
================
*/
f32 Sound_distPtSphere(sVec3 *pPt, sColSphere *pSphere)
{
    sVec3 v;

    Vec3_Sub(&v, pPt, &pSphere->pos);

    return Vec3_Len(&v) - pSphere->r;
}

/*
================
SoundDistToSubTrigger

How far a point is from a trigger's inner shape: below 0 inside it
================
*/
f32 SoundDistToSubTrigger(sVec3 *pPt, sVec3 *pTrgPos, sTrigger *pTrigger)
{
    f32 distToSubTrigger = 0.0f;

    switch (pTrigger->pSoundData->subTrgStyle) {
        sColAABB aabb;
        sColOBB obb;
        sColSphere sphere;

    case TRIGGER_TYPE_AABOX:
        Vec3_Add(&aabb.pos, pTrgPos, &pTrigger->pSoundData->subTrgOffset);
        aabb.h = pTrigger->pSoundData->subTrgScale;
        distToSubTrigger = Sound_distPtAABB(pPt, &aabb);
        break;
    case TRIGGER_TYPE_BOX:
        Vec3_Add(&obb.pos, pTrgPos, &pTrigger->pSoundData->subTrgOffset);
        obb.h = pTrigger->pSoundData->subTrgScale;

        obb.axes = pTrigger->shape.obb.axes;

        // BUG: this is the distance to the trigger itself; the inner box isn't used
        distToSubTrigger = Sound_distPtOBB(pPt, &pTrigger->shape.obb);
        break;
    case TRIGGER_TYPE_SPHERE:
        Vec3_Add(&sphere.pos, pTrgPos, &pTrigger->pSoundData->subTrgOffset);
        sphere.r = pTrigger->pSoundData->subTrgScale.x;
        // BUG: the same with the inner sphere
        distToSubTrigger = Sound_distPtSphere(pPt, &pTrigger->shape.sphere);
        break;
    default:
        break;
    }

    return distToSubTrigger;
}

/*
================
SoundDoSoundTriggers

Works out which triggers the cameras are in. Some of them give the level's echo, of which all cameras get the average. The
others have a sound: it plays while a camera is in the trigger, from the point of the trigger's inner box that is nearest to the
camera, or without a place and the louder the nearer the camera is to that box
================
*/
void SoundDoSoundTriggers(void)
{
    s32 n;
    s32 reverbLevel[2];
    s32 avgReverbLevel = 0;

    if (gGameVar.mode == GAME_MODE_INTRO) {
        return;
    }

    for (n = 0; n < gCameraVar.numCamerasActive; n++) {
        reverbLevel[n] = 0;
    }

    if (!gLevelVar.pLevelRes->pSTriggerData) {
        return;
    }

    for (n = 0; n < gLevelVar.pLevelRes->pSTriggerData->nNodes; n++) {
        f32 distToReverbTrigger = 0.0f;
        sTrigger *pTrigger = gLevelVar.pLevelRes->pSTriggerData->apSTriggers[n];

        if (pTrigger->pSoundData->isReverbTrig) {
            s32 cam;

            for (cam = 0; cam < gCameraVar.numCamerasActive; cam++) {
                if (reverbLevel[cam] == 0) {
                    sVec3 listenerPos;
                    sVec3 trgPos;

                    listenerPos = gCameraVar.camera[cam].pos;
                    switch (pTrigger->triggerType) {
                    case TRIGGER_TYPE_AABOX:
                        distToReverbTrigger = Sound_distPtAABB(&listenerPos, &pTrigger->shape.aabb);
                        trgPos = pTrigger->shape.aabb.pos;
                        break;
                    case TRIGGER_TYPE_BOX:
                        distToReverbTrigger = Sound_distPtOBB(&listenerPos, &pTrigger->shape.obb);
                        trgPos = pTrigger->shape.obb.pos;
                        break;
                    case TRIGGER_TYPE_SPHERE:
                        distToReverbTrigger = Sound_distPtSphere(&listenerPos, &pTrigger->shape.sphere);
                        trgPos = pTrigger->shape.sphere.pos;
                        break;
                    }

                    if (distToReverbTrigger < 0.0f) {
                        f32 distToSubTrigger;

                        if (!(pTrigger->pSoundData->listenerInTrig & (1 << cam))) {
                            pTrigger->pSoundData->listenerInTrig |= 1 << cam;
                        }

                        distToSubTrigger = SoundDistToSubTrigger(&listenerPos, &trgPos, pTrigger);
                        if (distToSubTrigger < 0.0f) {
                            reverbLevel[cam] = pTrigger->pSoundData->subTrgLevel;
                        } else {
                            reverbLevel[cam] = (int) (pTrigger->pSoundData->subTrgLevel
                                    * (distToReverbTrigger / (distToReverbTrigger - distToSubTrigger)));
                        }
                    } else {
                        if (pTrigger->pSoundData->listenerInTrig & (1 << cam)) {
                            pTrigger->pSoundData->listenerInTrig &= ~(1 << cam);
                        }
                    }
                }
            }
        } else {
            f32 distToTrigger;
            s32 level = 0;
            s32 cam;
            sVec3 listenerPos;
            sVec3 trgPos;

            for (cam = 0; cam < gCameraVar.numCamerasActive; cam++) {
                listenerPos = gCameraVar.camera[cam].pos;
                switch (pTrigger->triggerType) {
                case TRIGGER_TYPE_AABOX:
                    distToTrigger = Sound_distPtAABB(&listenerPos, &pTrigger->shape.aabb);
                    trgPos = pTrigger->shape.aabb.pos;
                    break;
                case TRIGGER_TYPE_BOX:
                    distToTrigger = Sound_distPtOBB(&listenerPos, &pTrigger->shape.obb);
                    trgPos = pTrigger->shape.obb.pos;
                    break;
                case TRIGGER_TYPE_SPHERE:
                    distToTrigger = Sound_distPtSphere(&listenerPos, &pTrigger->shape.sphere);
                    trgPos = pTrigger->shape.sphere.pos;
                    break;
                }

                if (distToTrigger < 0.0f) {
                    u8 bStarting = 0;

                    if (!(pTrigger->pSoundData->listenerInTrig & (1 << cam))) {
                        pTrigger->pSoundData->listenerInTrig |= 1 << cam;
                    }

                    if (pTrigger->pSoundData->sourceNum == -1) {
                        pTrigger->pSoundData->sourceNum = SndCreateSource(pTrigger->pSoundData->bankNo, pTrigger->pSoundData->soundNo);
                        bStarting = 1;
                    }
                    if (pTrigger->pSoundData->sourceNum != -1) {
                        if (pTrigger->pSoundData->is3DSound) {
                            if (bStarting && pTrigger->pSoundData->subTrgStyle != TRIGGER_TYPE_BOX
                                    && pTrigger->pSoundData->subTrgStyle != TRIGGER_TYPE_AABOX) {
                                Snd_3DProps props;

                                Vec3_Add(&props.position, &trgPos, &pTrigger->pSoundData->subTrgOffset);
                                props.velocity.x = 0.0f;
                                props.velocity.y = 0.0f;
                                props.velocity.z = 0.0f;
                                SndSet3Dprops(pTrigger->pSoundData->sourceNum, &props);
                            }

                            SndOverrideVol(pTrigger->pSoundData->sourceNum, pTrigger->pSoundData->subTrgLevel);

                            switch (pTrigger->pSoundData->subTrgStyle) {
                            case TRIGGER_TYPE_AABOX: {
                                Snd_3DProps props;
                                sColAABB aabb;
                                sColOBB obb;

                                if (pTrigger->triggerType != TRIGGER_TYPE_BOX) {
                                    props.velocity.x = 0.0f;
                                    props.velocity.y = 0.0f;
                                    props.velocity.z = 0.0f;

                                    Vec3_Add(&aabb.pos, &trgPos, &pTrigger->pSoundData->subTrgOffset);
                                    aabb.h = pTrigger->pSoundData->subTrgScale;
                                    Sound_nearestPtAABB(&props.position, &listenerPos, &aabb);
                                    SndSet3Dprops(pTrigger->pSoundData->sourceNum, &props);
                                } else {
                                    props.velocity.x = 0.0f;
                                    props.velocity.y = 0.0f;
                                    props.velocity.z = 0.0f;

                                    Vec3_Add(&obb.pos, &trgPos, &pTrigger->pSoundData->subTrgOffset);
                                    obb.h = pTrigger->pSoundData->subTrgScale;
                                    obb.axes = pTrigger->shape.obb.axes;
                                    Sound_nearestPtOBB(&props.position, &listenerPos, &obb);
                                    SndSet3Dprops(pTrigger->pSoundData->sourceNum, &props);
                                }
                                break;
                            }
                            }
                        } else {
                            f32 distToSubTrigger;

                            distToSubTrigger = SoundDistToSubTrigger(&listenerPos, &trgPos, pTrigger);
                            if (distToSubTrigger > 0.0f) {
                                level += (u8) (int) (pTrigger->pSoundData->subTrgLevel * (distToTrigger / (distToTrigger - distToSubTrigger)));
                            } else {
                                level += pTrigger->pSoundData->subTrgLevel;
                            }
                            SndOverrideVol(pTrigger->pSoundData->sourceNum, level);
                        }

                        if (bStarting) {
                            SndPlay(pTrigger->pSoundData->sourceNum, 0);
                        }
                    }
                } else {
                    if (pTrigger->pSoundData->listenerInTrig & (1 << cam)) {
                        pTrigger->pSoundData->listenerInTrig &= ~(1 << cam);
                    }
                    if (pTrigger->pSoundData->listenerInTrig == 0 && pTrigger->pSoundData->sourceNum != -1) {
                        SndStop(pTrigger->pSoundData->sourceNum);
                        SndDestroySource(pTrigger->pSoundData->sourceNum, SND_DESTROY_NOW);
                        pTrigger->pSoundData->sourceNum = -1;
                    }
                }
            }
        }
    }

    for (n = 0; n < gCameraVar.numCamerasActive; n++) {
        avgReverbLevel += reverbLevel[n];
    }
    if (gCameraVar.numCamerasActive) {
        avgReverbLevel /= gCameraVar.numCamerasActive;
    } else {
        avgReverbLevel = 0;
    }
    SndSetListenerReverbLevel(0, avgReverbLevel);
}

/*
================
SwapBytesSnd

Swaps two bytes
================
*/
void SwapBytesSnd(u8 *pBytes, u8 b0, u8 b1)
{
    u8 temp;    // our name

    temp = pBytes[b0];
    pBytes[b0] = pBytes[b1];
    pBytes[b1] = temp;
}

/*
================
EndianFixU32Snd

Has nothing to do on this machine
================
*/
u32 EndianFixU32Snd(u32 value)
{
    return value;
}

/*
================
SoundLoadEngines

Loads the models of all engines with val 0, otherwise again the one that is chosen in the menu, from the PC
================
*/
void SoundLoadEngines(s32 val)
{
    u8 path[64];
    sFMFile *pFile = NULL;

    if (val == 0) {
        strcpy(path, "Sounds\\SndEngPS.dat");
        FMOpen(&pFile, path, FM_PERMISSION_READ_ONLY);
        FMRead(pFile, &gSoundEngineVar, sizeof(gSoundEngineVar.model));
        FMClose(&pFile);
    } else {
        sprintf(path, "Sounds\\SndEngPS.%d", gMenuOptionSoundEngineNum.value);
        PCFileLoadData(path, &gSoundEngineVar.model[gMenuOptionSoundEngineNum.value], sizeof(sSoundEngineModel));
    }
}

/*
================
SoundSaveEngines

Saves the model of the engine that is chosen in the menu on the PC
================
*/
void SoundSaveEngines(s32 val)
{
    u8 path[64];
    s32 m;

    m = gMenuOptionSoundEngineNum.value;
    sprintf(path, "Sounds\\SndEngPS.%d", m);
    PCFileSaveData(path, &gSoundEngineVar.model[m], sizeof(sSoundEngineModel));
}

/*
================
SoundCommentatorSay

The commentator says something about the campaign, unless they are speaking already: phrase is a number of SoundFeckSound. cut isn't used
================
*/
void SoundCommentatorSay(s32 phrase, s32 cut)
{
    s32 requiredSound;
    sSoundClass *pSound = &gSoundVar;

    if (!gScriptVar.pGameVarStruct->bCommentator) {
        return;
    }

    if (gGameVar.gameType != GAME_TYPE_CAMPAIGN) {
        return;
    }

    switch (phrase) {
    case 11:
        requiredSound = RandomGetNDRange2(0, 3);
        break;
    case 19:
        requiredSound = RandomGetNDRange2(0, 4) + 25;
        break;
    case 8:
        requiredSound = RandomGetNDRange2(0, 4) + 5;
        break;
    case 9:
        requiredSound = RandomGetNDRange2(0, 2) + 10;
        break;
    case 10:
        requiredSound = RandomGetNDRange2(0, 5) + 19;
        break;
    default:
        return;
    }

    if (pSound->commentatorSource != -1) {
        return;
    }

    SndCreateSourceWithNumPointer(pSound->commentatorBank, requiredSound, &pSound->commentatorSource);
    if (pSound->commentatorSource == -1) {
        return;
    }

    SndPlay(pSound->commentatorSource, 0);
    SndDestroySource(pSound->commentatorSource, SND_DESTROY_AT_END);
}

/*
================
ScriptFnNavigatorSpeech

The co-pilot says a phrase for a script, but not in a replay
================
*/
void ScriptFnNavigatorSpeech(sScriptParameters *pParams)
{
    sSoundClass *pSound = &gSoundVar;

    if (pSound->navigatorNum >= 0 && gGameVar.mode != GAME_MODE_REPLAY) {
        pSound->soundNavigatorLastWrongWayPhrase = -1;
        SoundNavigatorSay(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);
    }
}

/*
================
SoundNavigatorSay

The co-pilot says a phrase, after the one that is being said, or at once with cut
================
*/
void SoundNavigatorSay(s32 phrase, s32 cut)
{
    s32 newSource;
    sSoundClass *pSound = &gSoundVar;

    if (pSound->navigatorNum < 0) {
        return;
    }

    if (gGameVar.mode != GAME_MODE_RACE) {
        return;
    }

    newSource = SndCreateSoundCueSource(0, phrase);
    if (newSource == -1) {
        return;
    }

    if (pSound->navigatorSource != -1) {
        SndQueueNextSource(pSound->navigatorSource, newSource);
        if (cut > 0) {
            SndStop(pSound->navigatorSource);
        }
        SndDestroySource(pSound->navigatorSource, SND_DESTROY_AT_END);
        pSound->navigatorSource = newSource;
    } else {
        SndPlay(newSource, 1);
        pSound->navigatorSource = newSource;
    }
}

/*
================
ScriptFnSndLoadBank

Loads a bank for the scripts, which goes with the next SndUnloadFlaggedBanks
================
*/
void ScriptFnSndLoadBank(sScriptParameters *pParams)
{
    SndLoadBank(pParams->uParameters.scInt[0], 0);
    SndFlagBankForUnload(pParams->uParameters.scInt[0]);
}

/*
================
ScriptFnSndUnloadBank

SndUnloadBank for the scripts
================
*/
void ScriptFnSndUnloadBank(sScriptParameters *pParams)
{
    SndUnloadBank(pParams->uParameters.scInt[0]);
}

/*
================
ScriptFnSndCreateSource

SndCreateSource for the scripts
================
*/
s32 ScriptFnSndCreateSource(sScriptParameters *pParams)
{
    return SndCreateSource(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);
}

/*
================
ScriptFnSndCreateSoundCueSource

SndCreateSoundCueSource for the scripts
================
*/
s32 ScriptFnSndCreateSoundCueSource(sScriptParameters *pParams)
{
    return SndCreateSoundCueSource(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);
}

/*
================
ScriptFnSndOneShotCueSource

Plays a cue once for the scripts
================
*/
void ScriptFnSndOneShotCueSource(sScriptParameters *pParams)
{
    s32 source;

    source = SndCreateSoundCueSource(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);
    SndPlay(source, 0);
    SndDestroySource(source, SND_DESTROY_AT_END);
}

/*
================
ScriptFnSndQueueNextSource

SndQueueNextSource for the scripts
================
*/
void ScriptFnSndQueueNextSource(sScriptParameters *pParams)
{
    SndQueueNextSource(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);
}

/*
================
ScriptFnSndPlay

SndPlay for the scripts
================
*/
void ScriptFnSndPlay(sScriptParameters *pParams)
{
    SndPlay(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);
}

/*
================
ScriptFnSndStop

SndStop for the scripts
================
*/
void ScriptFnSndStop(sScriptParameters *pParams)
{
    SndStop(pParams->uParameters.scInt[0]);
}

/*
================
ScriptFnSndDestroySource

SndDestroySource for the scripts
================
*/
void ScriptFnSndDestroySource(sScriptParameters *pParams)
{
    SndDestroySource(pParams->uParameters.scInt[0], pParams->uParameters.scInt[1]);
}

/*
================
SoundFeckSound

Plays a sound of the menus. Some numbers are phrases of the commentator
================
*/
void SoundFeckSound(s32 soundNum)
{
    s32 soundToPlay = -1;

    switch (soundNum) {
    case 0:
    case 1:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        soundToPlay = 1;
        break;
    case 2:
        soundToPlay = 2;
        break;
    case 3:
        soundToPlay = 0;
        break;
    case 4:
        soundToPlay = 3;
        break;
    case 8:
    case 9:
    case 10:
    case 11:
    case 19:
        SoundCommentatorSay(soundNum, 1);
        break;
    case 12:
        soundToPlay = 5;
        break;
    case 13:
        soundToPlay = 4;
        break;
    }

    if (soundToPlay != -1) {
        s32 sourceNum = SndCreateSource(0, soundToPlay);

        if (sourceNum != -1) {
            SndPlay(sourceNum, 2);
            SndDestroySource(sourceNum, SND_DESTROY_AT_END);
        }
    }
}

/*
================
ScriptFnSndFeckSound

Plays a sound of the menus
================
*/
void ScriptFnSndFeckSound(sScriptParameters *pParams)
{
    SoundFeckSound(pParams->uParameters.scInt[0]);
}

/*
================
ScriptFnSndPauseAll

SndPauseAll for the scripts
================
*/
void ScriptFnSndPauseAll(sScriptParameters *pParams)
{
    SndPauseAll();
}

/*
================
ScriptFnSndUnpauseAll

SndUnpauseAll for the scripts
================
*/
void ScriptFnSndUnpauseAll(sScriptParameters *pParams)
{
    SndUnpauseAll();
}

/*
================
ScriptFnMikePTest

A test that stayed in: damages the engine of the first vehicle almost wholly, or repairs it if it was damaged by half
================
*/
void ScriptFnMikePTest(sScriptParameters *pParams)
{
    if (gVehicleVar.Vehicle[0].vehPhysics.damLevelEngine < 0.5f) {
        gVehicleVar.Vehicle[0].vehPhysics.damLevelEngine = 0.95f;
    } else {
        gVehicleVar.Vehicle[0].vehPhysics.damLevelEngine = 0.0f;
    }
}
