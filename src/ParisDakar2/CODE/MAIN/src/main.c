// main.c -- starts the game: the video modes, the loading screen, the films of the beginning and the command line

#include "common.h"
#include "res/inc/res.h"

bool gbLoadingHelpShown = false;
sResConstructor gMainResConstructTable[] = { { "MLT", 0, (fnResConstructDaemon *) MLTConstructDaemon } };
eStreamSource gDefaultStreamSource = STREAM_CD;
eStreamSource gDefaultIRXSource = STREAM_CD;
bool gEnableIOPReboot = true;
sPartSysClass gPSys;
sMainClass gMainVar;

static void SetSprite(sXSprite *TheSprite, int XPos, int YPos, int Width, int Height);

/*
================
DirectPrint

Prints a text. A % in it is taken for a format
================
*/
void DirectPrint(char *pString)
{
    printf(pString);
}

/*
================
MainInitVideoSettings

Sets the resolution and the frame rate of each part of the game: the menus have 512 lines, the races 512 pixels a line
and half the frame rate
================
*/
void MainInitVideoSettings(void)
{
    gMainVar.wideScreen = 0;
    gMainVar.resolutionX = 0;
    gMainVar.resolutionY = 0;
    gMainVar.bHalfFrameRate = false;
    gMainVar.currentVideoMode = MAIN_VIDEO_MAX;

    gMainVar.videoSettings[MAIN_VIDEO_INTRO_FMV].resolutionX = 640;
    gMainVar.videoSettings[MAIN_VIDEO_INTRO_FMV].resolutionY = 256;
    gMainVar.videoSettings[MAIN_VIDEO_INTRO_FMV].bHalfFrameRate = true;

    gMainVar.videoSettings[MAIN_VIDEO_CUTSCENES].resolutionX = 640;
    gMainVar.videoSettings[MAIN_VIDEO_CUTSCENES].resolutionY = 512;
    gMainVar.videoSettings[MAIN_VIDEO_CUTSCENES].bHalfFrameRate = false;

    gMainVar.videoSettings[MAIN_VIDEO_FRONTEND].resolutionX = 640;
    gMainVar.videoSettings[MAIN_VIDEO_FRONTEND].resolutionY = 512;
    gMainVar.videoSettings[MAIN_VIDEO_FRONTEND].bHalfFrameRate = false;

    gMainVar.videoSettings[MAIN_VIDEO_ARCADE].resolutionX = 512;
    gMainVar.videoSettings[MAIN_VIDEO_ARCADE].resolutionY = 512;
    gMainVar.videoSettings[MAIN_VIDEO_ARCADE].bHalfFrameRate = true;

    gMainVar.videoSettings[MAIN_VIDEO_TIMETRIAL].resolutionX = 512;
    gMainVar.videoSettings[MAIN_VIDEO_TIMETRIAL].resolutionY = 512;
    gMainVar.videoSettings[MAIN_VIDEO_TIMETRIAL].bHalfFrameRate = true;

    gMainVar.videoSettings[MAIN_VIDEO_CAMPAIGN].resolutionX = 512;
    gMainVar.videoSettings[MAIN_VIDEO_CAMPAIGN].resolutionY = 512;
    gMainVar.videoSettings[MAIN_VIDEO_CAMPAIGN].bHalfFrameRate = true;

    gMainVar.videoSettings[MAIN_VIDEO_MULTIPLAYER].resolutionX = 512;
    gMainVar.videoSettings[MAIN_VIDEO_MULTIPLAYER].resolutionY = 512;
    gMainVar.videoSettings[MAIN_VIDEO_MULTIPLAYER].bHalfFrameRate = true;
}

/*
================
MainGetVideoMode

Which part of the game the video mode is for
================
*/
eMainVideoMode MainGetVideoMode(void)
{
    return gMainVar.currentVideoMode;
}

/*
================
MainGetVideoResolutionX

The width of the screen in pixels
================
*/
s32 MainGetVideoResolutionX(void)
{
    return gMainVar.resolutionX;
}

/*
================
MainGetVideoResolutionY

Its height
================
*/
s32 MainGetVideoResolutionY(void)
{
    return gMainVar.resolutionY;
}

/*
================
MainSetVideoMode

Switches to the resolution and the frame rate of a part of the game. Does nothing if they are the same as before,
unless bForceAndClear is set
================
*/
void MainSetVideoMode(eMainVideoMode mode, bool bForceAndClear)
{
    if (!bForceAndClear && gMainVar.currentVideoMode == mode) {
        return;
    }

    if (bForceAndClear || gMainVar.resolutionX != gMainVar.videoSettings[mode].resolutionX
            || gMainVar.resolutionY != gMainVar.videoSettings[mode].resolutionY) {
        gMainVar.currentVideoMode = mode;
        gMainVar.resolutionX = gMainVar.videoSettings[mode].resolutionX;
        gMainVar.resolutionY = gMainVar.videoSettings[mode].resolutionY;

        if (gMainVar.resolutionY <= 256) {
            gMainVar.videoMode = X_PAL_INTERLACED;
        } else {
            gMainVar.videoMode = X_PAL_NON_INTERLACED;
        }
        XBlendCopy(1);

        XVideoMode(gMainVar.videoMode, X_32BIT, X_32BIT, gMainVar.resolutionX, gMainVar.resolutionY);
        SetGameVideoMode(gMainVar.resolutionX, gMainVar.resolutionY);

        MainSetSpriteScales();

        XScissor(0, 0, gMainVar.resolutionX, gMainVar.resolutionY);
        XClearColor(0, 0, 0, 0);
        XClear(3);
        XSwapBuffers();
        XClear(3);
        XSwapBuffers();
    }

    if (bForceAndClear || gMainVar.bHalfFrameRate != gMainVar.videoSettings[mode].bHalfFrameRate) {
        gMainVar.bHalfFrameRate = gMainVar.videoSettings[mode].bHalfFrameRate;
        if (gMainVar.bHalfFrameRate) {
            XEnable(X_HALF_FRAME_RATE);
        } else {
            XDisable(X_HALF_FRAME_RATE);
        }
    }
}

char *pStringLoading[] = { "Loading", "Chargement en cours", "Lade", "Cargando", "Caricamento" };

/*
================
MainDisplayLoading

Shows the loading screen: fades it in, draws one frame of it, or fades it out. Before a level it can be a picture
that explains the controls, once only
================
*/
void MainDisplayLoading(s32 fadeIn0_normal1_fadeOut2, bool bLevelLoad)
{
    char mdlbuffer[16];    // unused in the original as well
    sLoadingRes *pLoadingRes = gMainVar.pLoadingRes;
    sXSprite spr;
    static f32 alphaMDL = 0.0f;
    static f32 deltaMDL = 0.0f;
    static f32 dirMDL = 1.0f;
    static s32 blackNessMDL = 255;
    bool bHelpLoading = false;
    s32 language;
    s32 readPos;

    if (fadeIn0_normal1_fadeOut2 == 2 && blackNessMDL == 255) {
        return;
    }

    if (fadeIn0_normal1_fadeOut2 == 0 && blackNessMDL == 0) {
        fadeIn0_normal1_fadeOut2 = 1;
    }

    if (bLevelLoad && !gbLoadingHelpShown && gScriptVar.pGameVarStruct->GameMode < 5) {
        bHelpLoading = true;
    }

    do {
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);
        XDrawOffset(0, 0);

        SetSprite(&spr, 0, 0, gMainVar.resolutionX, gMainVar.resolutionY);
        if (bHelpLoading) {
            XSetTexture(0, pLoadingRes->Tex1[2]);
        } else {
            XSetTexture(0, pLoadingRes->Tex1[0]);
        }
        XSprite(&spr);

        if (!bHelpLoading && pLoadingRes->Tex1[1]) {
            // the part of the picture that pulsates
            SetSprite(&spr, pLoadingRes->overlayX, pLoadingRes->overlayY, pLoadingRes->overlayWidth, pLoadingRes->overlayHeight);
            spr.a = (u8) alphaMDL;
            XSetTexture(0, pLoadingRes->Tex1[1]);
            XSprite(&spr);
        }

        alphaMDL += deltaMDL * dirMDL;
        deltaMDL = alphaMDL / 15.0f + 1.0f;
        if (alphaMDL > 255.0f) {
            alphaMDL = 255.0f;
            dirMDL = -1.0f;
        }
        if (alphaMDL < 0.0f) {
            alphaMDL = 0.0f;
            dirMDL = 1.0f;
        }

        FontSetDefaults();
        FontSetResidentFont(2);
        FontSetJustify(FONT_JUSTIFY_CENTRE, 0);

        if (gFrontEndVar.pFeckDataDat) {
            language = ScriptGetGameVar(SCRIPT_GAMEVAR_LANGUAGE);
        } else {
            // the menus aren't there yet: the language of the console
            ScfGetSystemSettings();
            switch (gScfSettingsVar.language) {
            case SCF_FRENCH_LANGUAGE:
                language = 1;
                break;
            case SCF_SPANISH_LANGUAGE:
                language = 3;
                break;
            case SCF_GERMAN_LANGUAGE:
                language = 2;
                break;
            case SCF_ITALIAN_LANGUAGE:
                language = 4;
                break;
            case SCF_DUTCH_LANGUAGE:
                language = 0;
                break;
            case SCF_PORTUGUESE_LANGUAGE:
                language = 0;
                break;
            default:
                language = 0;
                break;
            }
        }

        switch (language) {
        case 0:
            readPos = 0;
            break;
        case 1:
            readPos = 1;
            break;
        case 2:
            readPos = 2;
            break;
        case 3:
            readPos = 3;
            break;
        case 4:
            readPos = 4;
            break;
        default:
            readPos = 0;
            break;
        }

        FontSetColour(0xE6000000);
        FontPrint(2.0f, 432.0f, true, pStringLoading[readPos]);
        FontSetColour(0xE6F9CC8A);
        FontPrint(0.0f, 430.0f, true, pStringLoading[readPos]);

        SetSprite(&spr, 0, 0, gMainVar.resolutionX, gMainVar.resolutionY);
        XSetTexture(0, NULL);
        spr.r = spr.g = spr.b = 0;
        spr.a = blackNessMDL;
        XSprite(&spr);

        if (fadeIn0_normal1_fadeOut2 == 0) {
            if (blackNessMDL > 200) {
                blackNessMDL -= 4;
            } else if (blackNessMDL > 100) {
                blackNessMDL -= 6;
            } else {
                blackNessMDL -= 8;
            }
        } else if (fadeIn0_normal1_fadeOut2 == 2) {
            if (blackNessMDL < 100) {
                blackNessMDL += 6;
            } else if (blackNessMDL < 200) {
                blackNessMDL += 8;
            } else {
                blackNessMDL += 12;
            }
        }

        if (blackNessMDL < 0) {
            blackNessMDL = 0;
            fadeIn0_normal1_fadeOut2 = 1;
        }
        if (blackNessMDL > 255) {
            blackNessMDL = 255;
            fadeIn0_normal1_fadeOut2 = 1;

            if (bHelpLoading) {
                if (ResIsStreamLoaded(&gMainVar.pLoadingRes->Tex1[2])) {
                    ResStreamFree(gMainVar.pLoadingRes, (void **) &gMainVar.pLoadingRes->Tex1[2]);
                }
                gbLoadingHelpShown = true;
            }
        }

        XSwapBuffers();
    } while (fadeIn0_normal1_fadeOut2 != 1);
}

/*
================
MainInit

Starts all libraries and parts of the game, and loads the loading screen
================
*/
s32 MainInit(void)
{
    MainInitVideoSettings();

    PlatformInit();

    InputPadInit(0);

    StreamInit(15, 15, gDefaultStreamSource, 384 * 1024);
    StreamCreateStream(0, 0, 384 * 1024, STREAM_FILE);

    FMInit(0);

    XGrabInit();

    gXDmaChannelTags[0] = 1024;
    gXDmaChannelTags[1] = 32 * 1024;
    gXDmaChannelTags[2] = 1024;
    gXMemSpace = 2 * 1024 * 1024;

    ResInit(RES_PLATFORM_PS2, "\\Res\\");
    ResRegisterConstructDaemons(gMainResConstructTable, sizeof(gMainResConstructTable) / sizeof(gMainResConstructTable[0]));

    XInit();

    FontInit();
    FontLoadResidentFontsFromC(FEFONTSData);

    MainSetVideoMode(MAIN_VIDEO_FRONTEND, true);

    ResLoad("Loading.SCR", (void **) &gMainVar.pLoadingRes, 12);

    ResStreamLoad(gMainVar.pLoadingRes, (void **) &gMainVar.pLoadingRes->Tex1[2], NULL);
    while (!ResIsStreamLoaded(&gMainVar.pLoadingRes->Tex1[2])) {
        XClear(3);
        XSwapBuffers();
        ResStreamLoad(gMainVar.pLoadingRes, (void **) &gMainVar.pLoadingRes->Tex1[2], NULL);
    }

    ScriptInit(2);
    ScriptLevelInit();
    ScriptExecInit();

    HudInit();

    TerrInit();

    ResLoad("DEBUGFNT.FTG", (void **) &gpConsoleFontGroup, 0xFFFFFFFF);

    return 1;
}

/*
================
MainTerm

Frees the loading screen and the console's font, and ends all that MainInit has started
================
*/
void MainTerm(void)
{
    ResFree((void **) &gMainVar.pLoadingRes);

    SoundTerm();
    TerrTerm();
    XTerm();
    ScriptLevelTerm();
    ScriptTerm();
    ResTerm();
    FMTerm();
    FontTerm();

    ResFree((void **) &gpConsoleFontGroup);

    PlatformTerm();
}

/*
================
MainDisplayIntroMovies

Plays the two films of the companies, and the introduction in the console's language. Returns 0
================
*/
int MainDisplayIntroMovies(void)
{
    s32 language;
    char movieFilename[64];

    ScfGetSystemSettings();

    switch (gScfSettingsVar.language) {
    case SCF_FRENCH_LANGUAGE:
        language = 1;
        break;
    case SCF_SPANISH_LANGUAGE:
        language = 3;
        break;
    case SCF_GERMAN_LANGUAGE:
        language = 2;
        break;
    case SCF_ITALIAN_LANGUAGE:
        language = 4;
        break;
    default:
        language = 0;
        break;
    }

    if (gDefaultStreamSource == STREAM_NET) {
        mpegStrPlay("host0:x:\\dvd\\movies\\ps2\\Acclaim.pss", 1, 1000);
        mpegStrPlay("host0:x:\\dvd\\movies\\ps2\\Logo.pss", 1, 0);
        sprintf(movieFilename, "host0:x:\\dvd\\movies\\ps2\\Intro%d.pss", language);
        mpegStrPlay(movieFilename, 1, 0);
    } else {
        mpegStrPlay("cdrom0:\\movies\\ps2\\Acclaim.pss", 1, 5000);
        mpegStrPlay("cdrom0:\\movies\\ps2\\Logo.pss", 1, 0);
        sprintf(movieFilename, "cdrom0:\\movies\\ps2\\Intro%d.pss", language);
        mpegStrPlay(movieFilename, 1, 0);
    }

    return 0;
}

/*
================
main

Starts the game, reads the command line and runs the game's loop
================
*/
int main(int argc, char **argv)
{
    DebugInit();

    gGameVar.mode = GAME_MODE_DONE;
    gGameVar.gameType = GAME_TYPE_ARCADE;

    MainInit();
    MainSetVideoMode(MAIN_VIDEO_FRONTEND, true);
    MainDisplayLoading(0, false);
    XSwapBuffers();
    SoundInit();

    gGameVar.mode = GAME_MODE_RACE;
    gGameVar.level = 9;
    gGameVar.playerVehicles[0] = GAME_4X4_MITSUB_PAJERO_EVO;
    gGameVar.numAIPlayers = 0;
    gGameVar.difficulty = GAME_DIFFICULTY_EASY;

    if (!ParseCommandLine(argc, argv)) {
        DebugPrintf(0xDFFFFFFF, "Error parsing Commandline");
        return 0;
    }

    GameMainLoop();
    MainTerm();

    return 0;
}

/*
================
SetSprite

Puts a white sprite of Width by Height pixels on the screen, with a picture of the same size
================
*/
static void SetSprite(sXSprite *TheSprite, int XPos, int YPos, int Width, int Height)
{
    TheSprite->r = TheSprite->g = TheSprite->b = TheSprite->a = 255;

    TheSprite->pos[0].x = XPos;
    TheSprite->pos[0].y = YPos;
    TheSprite->pos[0].z = 0.0f;

    TheSprite->pos[1].x = XPos + Width;
    TheSprite->pos[1].y = YPos;
    TheSprite->pos[1].z = 0.0f;

    TheSprite->pos[3].x = XPos;
    TheSprite->pos[3].y = YPos + Height;
    TheSprite->pos[3].z = 0.0f;

    TheSprite->pos[2].x = XPos + Width;
    TheSprite->pos[2].y = YPos + Height;
    TheSprite->pos[2].z = 0.0f;

    TheSprite->texture[0].x = 0.0f;
    TheSprite->texture[0].y = Height;

    TheSprite->texture[1].x = Width;
    TheSprite->texture[1].y = Height;

    TheSprite->texture[3].x = 0.0f;
    TheSprite->texture[3].y = 0.0f;

    TheSprite->texture[2].x = Width;
    TheSprite->texture[2].y = 0.0f;
}

/*
================
ParseCommandLine

Reads the arguments of the program: which level and vehicle to begin with, and tests of the other drivers. Returns 0
if there is no such vehicle
================
*/
s32 ParseCommandLine(int argc, char **argv)
{
    sGameClass *pGameVar = &gGameVar;
    s32 i;

    for (i = 1; i < argc; i++) {
        strlwr(argv[i]);

        if (!strncmp(argv[i], "/nomenu", 5)) {
            gGameVar.mode = GAME_MODE_RACE;
        } else if (!strncmp(argv[i], "/level=", 7)) {
            gGameVar.level = atoi(argv[i] + 7);
            if (gGameVar.level >= 50) {
                gGameVar.level -= 50;
                gGameVar.reverse_mode = 1;
            }
        } else if (!strncmp(argv[i], "/vehicle=", 9)) {
            s32 vehIdx;

            vehIdx = VehicleGetEnum(argv[i] + 9);
            if (vehIdx != -1) {
                pGameVar->vehicle = vehIdx;
                pGameVar->playerVehicles[0] = vehIdx;
            } else {
                return 0;
            }
        } else if (!strncmp(argv[i], "/testai=", 8)) {
            gVehicleAI_Test = 1;
            gVehicleAI_path_choice = atoi(argv[i] + 8);
        } else if (!strncmp(argv[i], "/testaifrom=", 12)) {
            gVehicleAI_Test = 1;
            gVehicleAI_TestFrom = atof(argv[i] + 12);
        } else if (!strncmp(argv[i], "/reverse", 8)) {
            gGameVar.reverse_mode = 1;
        } else if (!strncmp(argv[i], "/testcam=", 9)) {
            gVehicleAI_Test = 2;
            // BUG: one character too few, so the text begins with the = and the number is always 0
            gVehicleAI_path_choice = atoi(argv[i] + 8);
        }
    }

    return 1;
}

/*
================
MainSetSpriteScales

Scales all sprites from 640 by 512, for which they are made, to the resolution of the video mode
================
*/
void MainSetSpriteScales(void)
{
    if (XGetInteger(X_INTEGER_WIDTH) == 512) {
        if (gMainVar.videoMode == X_PAL_NON_INTERLACED) {
            XSpriteTransform(0.0f, 0.0f, 0.8f, 1.0f);
        } else {
            XSpriteTransform(0.0f, 0.0f, 0.8f, 0.5f);
        }
    } else {
        if (gMainVar.videoMode == X_PAL_NON_INTERLACED) {
            XSpriteTransform(0.0f, 0.0f, 1.0f, 1.0f);
        } else {
            XSpriteTransform(0.0f, 0.0f, 1.0f, 0.5f);
        }
    }
}

f32 gWideRatio = 0.8f;

/*
================
MainSetSpriteScalesWideScreen

The same for a wide screen, on which sprites are narrower
================
*/
void MainSetSpriteScalesWideScreen(void)
{
    if (XGetInteger(X_INTEGER_WIDTH) == 512) {
        if (gMainVar.videoMode == X_PAL_NON_INTERLACED) {
            XSpriteTransform(0.0f, 0.0f, gWideRatio * 0.8f, 1.0f);
        } else {
            XSpriteTransform(0.0f, 0.0f, gWideRatio * 0.8f, 0.5f);
        }
    } else {
        if (gMainVar.videoMode == X_PAL_NON_INTERLACED) {
            XSpriteTransform(0.0f, 0.0f, gWideRatio, 1.0f);
        } else {
            XSpriteTransform(0.0f, 0.0f, gWideRatio, 0.5f);
        }
    }
}
