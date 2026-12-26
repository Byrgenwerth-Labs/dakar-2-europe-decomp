// Menu.c -- the menu in the race: pause, and the editors of the vehicles, their physics and the cameras

#include "common.h"
#include "snd/inc/snd.h"
#include "input/inc/input.h"
#include "maths/inc/mathtrig.h"
#include "maths/inc/vecmat.h"
#include "x/inc/xsimple_ps2.inl"
#include "maths/inc/qtn.h"
#include "maths/inc/maths.h"

static int MenuStartChallenge(sMenuItem *pItem, eMenuCallReason reason);
static int MenuStartArcade(sMenuItem *pItem, eMenuCallReason reason);
static int MenuGameSetDifficulty(sMenuItem *pItem, eMenuCallReason reason);
static int MenuContinue(sMenuItem *pItem, eMenuCallReason reason);
static int MenuPlayDebugSound(sMenuItem *pItem, eMenuCallReason reason);
static int MenuSetEngineParams(sMenuItem *pItem, eMenuCallReason reason);
static int MenuQuitGame(sMenuItem *pItem, eMenuCallReason reason);
static int MenuRestartGame(sMenuItem *pItem, eMenuCallReason reason);
static int MenuGameFinished(sMenuItem *pItem, eMenuCallReason reason);
static int MenuNumber(sMenuItem *pItem, eMenuCallReason reason);
static int MenuNumberWithOld(sMenuItem *pItem, eMenuCallReason reason);
static int MenuNumberWithOldAndDef(sMenuItem *pItem, eMenuCallReason reason);
static int MenuTextList(sMenuItem *pItem, eMenuCallReason reason);
static int MenuArcadeVehicleClass(sMenuItem *pItem, eMenuCallReason reason);
static int MenuArcadeVehicleSelect(sMenuItem *pItem, eMenuCallReason reason);
static int MenuPhysicsEditorLoad(sMenuItem *pItem, eMenuCallReason reason);
static int MenuPhysicsEditorSave(sMenuItem *pItem, eMenuCallReason reason);
static int MenuSuspension(sMenuItem *pItem, eMenuCallReason reason);
static int MenuCameraEditorViewDistance(sMenuItem *pItem, eMenuCallReason reason);
static int MenuFlowRate1(sMenuItem *pItem, eMenuCallReason reason);
static int MenuFlowRate2(sMenuItem *pItem, eMenuCallReason reason);
static int MenuFlowWobble(sMenuItem *pItem, eMenuCallReason reason);
static int MenuCameraSave(sMenuItem *pItem, eMenuCallReason reason);
static int MenuCameraLoad(sMenuItem *pItem, eMenuCallReason reason);
static int MenuCameraBonnetView(sMenuItem *pItem, eMenuCallReason reason);
static int MenuCameraChaseView(sMenuItem *pItem, eMenuCallReason reason);
static int MenuCameraEditor(sMenuItem *pItem, eMenuCallReason reason);
static int MenuCameraEditorBonnet(sMenuItem *pItem, eMenuCallReason reason);
static void EditorControlProcess(void);
static int SetLayerNumbers(sMenuItem *pItem, eMenuCallReason reason);
static int MenuEngineEditorLoad(sMenuItem *pItem, eMenuCallReason reason);
static int MenuEngineEditorSave(sMenuItem *pItem, eMenuCallReason reason);
static bool ResourceExists(char *pResName);
static void MenuUpdateViewMatrix(f32 fov);
static int MenuVehicleRenderUpdate(sMenuItem *pItem, eMenuCallReason reason);
static int MenuMooFogDensity(sMenuItem *pItem, eMenuCallReason reason);
static int MenuMooFogStart(sMenuItem *pItem, eMenuCallReason reason);
static int MenuMooFogEnd(sMenuItem *pItem, eMenuCallReason reason);
static int MenuMooFogRed(sMenuItem *pItem, eMenuCallReason reason);
static int MenuMooFogGreen(sMenuItem *pItem, eMenuCallReason reason);
static int MenuMooFogBlue(sMenuItem *pItem, eMenuCallReason reason);
static int MenuLightLoad(sMenuItem *pItem, eMenuCallReason reason);
static int MenuLightSave(sMenuItem *pItem, eMenuCallReason reason);
static int MenuLightEditor(sMenuItem *pItem, eMenuCallReason reason);
static int MenuLightUpdate(sMenuItem *pItem, eMenuCallReason reason);
static int MenuLightEditRender(sMenuItem *pItem, eMenuCallReason reason);
static int FreeCam(sMenuItem *pItem, eMenuCallReason reason);

static char gMenuLightText[64];
static char gMenuRenderOptionText[64];
static char gMenuPhysicsOptionText[64];
static char gMenuSoundText[32];
static char gMenuOptionText[4][32];
static char gMenuArcadeWorkshopPressureText[32];
static char gMooFogBuffah[64];
u32 gMenuExtraRender = 0;
static s32 gEngineEditorGraphPoint = 0;
static sMenuItem gFreeCamItems[] = { { 0, "Free Cam Mode", NULL, FreeCam, NULL, 0 } };
sMenuList gFreeCamList = { 1, gFreeCamItems, 200, 20, 16 };
static sMenuNumberWithOld gMenuLightParams[3][28] = {
    {
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 },
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 },
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 },
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 }
    },
    {
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 },
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 },
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 },
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 }
    },
    {
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 },
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 },
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 },
        { { "dir (LEFT-RIGHT): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (UP-DOWN): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "dir (FRONT-BACK): %d", gMenuLightText, 0, -1000, 1000, 0 }, 0 },
        { { "R : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "G : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "B : %d", gMenuLightText, 0, 0, 255, 0 }, 0 },
        { { "Power : %d ", gMenuLightText, 0, 0, 256, 0 }, 0 }
    }
};
static sMenuItem gLightElements1[] = {
    { 0, NULL, NULL, MenuNumber, gMenuLightParams, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][1], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][2], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][3], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][4], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][5], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][6], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, NULL, 0 }
};
static sMenuItem gLightElements2[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][7], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][8], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][9], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][10], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][11], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][12], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][13], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, (void *) GAME_DIFFICULTY_MEDIUM, 0 }
};
static sMenuItem gLightElements3[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][14], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][15], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][16], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][17], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][18], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][19], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][20], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, (void *) GAME_DIFFICULTY_HARD, 0 }
};
static sMenuItem gLightElements4[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][21], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][22], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][23], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][24], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][25], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][26], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[0][27], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, (void *) 0x3, 0 }
};
static sMenuItem gLightElements5[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][1], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][2], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][3], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][4], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][5], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][6], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, NULL, 0 }
};
static sMenuItem gLightElements6[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][7], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][8], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][9], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][10], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][11], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][12], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][13], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, (void *) GAME_DIFFICULTY_MEDIUM, 0 }
};
static sMenuItem gLightElements7[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][14], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][15], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][16], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][17], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][18], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][19], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][20], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, (void *) GAME_DIFFICULTY_HARD, 0 }
};
static sMenuItem gLightElements8[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][21], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][22], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][23], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][24], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][25], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][26], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[1][27], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, (void *) 0x3, 0 }
};
static sMenuItem gLightElements9[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][1], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][2], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][3], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][4], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][5], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][6], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, NULL, 0 }
};
static sMenuItem gLightElements10[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][7], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][8], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][9], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][10], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][11], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][12], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][13], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, (void *) GAME_DIFFICULTY_MEDIUM, 0 }
};
static sMenuItem gLightElements11[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][14], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][15], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][16], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][17], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][18], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][19], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][20], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, (void *) GAME_DIFFICULTY_HARD, 0 }
};
static sMenuItem gLightElements12[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][21], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][22], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][23], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][24], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][25], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][26], 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuLightParams[2][27], 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 },
    { 0, NULL, NULL, MenuLightEditRender, (void *) 0x3, 0 }
};
sMenuList gLightList1 = { 9, gLightElements1, 200, 20, 16 };
sMenuList gLightList2 = { 9, gLightElements2, 200, 20, 16 };
sMenuList gLightList3 = { 9, gLightElements3, 200, 20, 16 };
sMenuList gLightList4 = { 9, gLightElements4, 200, 20, 16 };
sMenuList gLightList5 = { 9, gLightElements5, 200, 20, 16 };
sMenuList gLightList6 = { 9, gLightElements6, 200, 20, 16 };
sMenuList gLightList7 = { 9, gLightElements7, 200, 20, 16 };
sMenuList gLightList8 = { 9, gLightElements8, 200, 20, 16 };
sMenuList gLightList9 = { 9, gLightElements9, 200, 20, 16 };
sMenuList gLightList10 = { 9, gLightElements10, 200, 20, 16 };
sMenuList gLightList11 = { 9, gLightElements11, 200, 20, 16 };
sMenuList gLightList12 = { 9, gLightElements12, 200, 20, 16 };
static sMenuItem gLightNormItems[] = {
    { 0, "Light 1", &gLightList1, NULL, NULL, 0 },
    { 0, "Light 2", &gLightList2, NULL, NULL, 0 },
    { 0, "Light 3", &gLightList3, NULL, NULL, 0 },
    { 0, "Light 4", &gLightList4, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 }
};
static sMenuItem gLight2dAnimItems[] = {
    { 0, "Light 1", &gLightList5, NULL, NULL, 0 },
    { 0, "specular", &gLightList6, NULL, NULL, 0 },
    { 0, "Light 3", &gLightList7, NULL, NULL, 0 },
    { 0, "Light 4", &gLightList8, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 }
};
static sMenuItem gLight3dAnimItems[] = {
    { 0, "Light 1", &gLightList9, NULL, NULL, 0 },
    { 0, "Light 2", &gLightList10, NULL, NULL, 0 },
    { 0, "Light 3", &gLightList11, NULL, NULL, 0 },
    { 0, "Light 4", &gLightList12, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 }
};
sMenuList gLightNormList = { 5, gLightNormItems, 200, 20, 16 };
sMenuList gLight2AnimList = { 5, gLight2dAnimItems, 200, 20, 16 };
sMenuList gLight3AnimList = { 5, gLight3dAnimItems, 200, 20, 16 };
static sMenuItem gLightEditorItems[] = {
    { 0, "Normal", &gLightNormList, NULL, NULL, 0 },
    { 0, "Anim 2d / specular", &gLight2AnimList, NULL, NULL, 0 },
    { 0, "Anim 3d", &gLight3AnimList, NULL, NULL, 0 },
    { 0, "Free Cam", &gFreeCamList, NULL, NULL, 0 },
    { 0, "Load", NULL, MenuLightLoad, NULL, 0 },
    { 0, "Save", NULL, MenuLightSave, NULL, 0 },
    { 0, NULL, NULL, MenuLightUpdate, NULL, 0 }
};
sMenuList gLightEditor = { 7, gLightEditorItems, 200, 20, 16 };
static char *gaOnOff[] = { "Vehicle: Off", "Vehicle: On" };
static char *gColSphereOnOff[] = { "Draw Spheres: Off", "Draw Spheres: On" };
static char *gaAlignedShadow[] = { "Debug Shadow: Off", "Debug Shadow: On" };
static char *gReverseOnOff[] = { "Reverse: Off", "Reverse: On" };
static char *gRaceMode[] = { "Race Mode: Time Trial", "Race Mode: Single Race" };
static char *gDebugCamOnOff[] = { "Debug Camera: Off", "Debug Camera: On" };
static char *gHudOnOff[] = { "Hud: On", "Hud: Off" };
static char *gCoordOnOff[] = { "Coord: Off", "Coord: On" };
static char *gMaterialLockOnOff[] = { "Material Lock: Off", "Material Lock: On" };
static char *gaDust[] = { "Dust Layer: Off", "Dust Layer: On" };
static char *gaLOD[] =
        { "Detail switching: On", "Detail switching: Hi", "Detail switching: Med", "Detail switching: Lo" };
sMenuNumber gMenuVehicleRenderToggle = { (char *) gaOnOff, NULL, 1, 0, 1, 1 };
sMenuNumber gMenuVehicleColSphere = { (char *) gColSphereOnOff, NULL, 0, 0, 1, 1 };
sMenuNumber gMenuReverseModeToggle = { (char *) gReverseOnOff, NULL, 0, 0, 1, 1 };
sMenuNumber gMenuRaceMode = { (char *) gRaceMode, NULL, 0, 0, 1, 0 };
sMenuNumber gDebugCamModeToggle = { (char *) gDebugCamOnOff, NULL, 0, 0, 1, 1 };
sMenuNumber gHudToggle = { (char *) gHudOnOff, NULL, 0, 0, 1, 1 };
sMenuNumber gCoordToggle = { (char *) gCoordOnOff, NULL, 0, 0, 1, 1 };
sMenuNumber gMaterialToggle = { (char *) gMaterialLockOnOff, NULL, 0, 0, 1, 1 };
sMenuNumber gMenuVehicleAShadToggle = { (char *) gaAlignedShadow, NULL, 0, 0, 1, 1 };
sMenuNumber gMenuVehicleDustToggle = { (char *) gaDust, NULL, 1, 0, 1, 1 };
sMenuNumber gMenuVehicleDetailOpt = { (char *) gaLOD, NULL, 1, 0, 3, 1 };
sMenuNumber gMenuSuspensionCheck = { "suspension check %d", gMenuRenderOptionText, 0, -1000, 20000, 0 };
static sMenuItem gMenuVehicleRenderItems[] = {
    { 0, NULL, NULL, MenuTextList, &gMenuVehicleRenderToggle, 0 },
    { 0, NULL, NULL, MenuTextList, &gMenuVehicleColSphere, 0 },
    { 0, NULL, NULL, MenuTextList, &gMenuVehicleAShadToggle, 0 },
    { 0, NULL, NULL, MenuTextList, &gMenuVehicleDustToggle, 0 },
    { 0, NULL, NULL, MenuTextList, &gMenuVehicleDetailOpt, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuSuspensionCheck, 0 },
    { 0, NULL, NULL, MenuVehicleRenderUpdate, NULL, 0 }
};
sMenuList gMenuVehicleRender = { 7, gMenuVehicleRenderItems, 200, 140, 16 };
static char *gaColMatToggle[] = { "Collision Mat: Off", "Collision Mat: On" };
sMenuNumber gMenuCollisionMatToggle = { (char *) gaColMatToggle, NULL, 0, 0, 1, 1 };
sMenuNumberWithOldAndDef gMenuPhysicsEditorWeight =
        { { "Weight %d kg (%d kg)", gMenuPhysicsOptionText, 2500, 100, 25000, 0 }, 2500, 2500 };
sMenuNumberWithOldAndDef gMenuPhysicsAirResistance =
        { { "Air Resistance %d (%d)", gMenuPhysicsOptionText, 120, 1, 10000, 0 }, 120, 120 };
sMenuNumberWithOldAndDef gMenuPhysicsBikeLean =
        { { "Bike Lean %d (%d)", gMenuPhysicsOptionText, 10000, 1, 100000, 0 }, 10000, 10000 };
sMenuNumberWithOldAndDef gMenuPhysicsNormalGravityPercent =
        { { "Gravity Scale  %d%% (%d%%)", gMenuPhysicsOptionText, 175, 1, 400, 0 }, 175, 175 };
sMenuNumberWithOldAndDef gMenuPhysicsFlightGravityPercent =
        { { "In Air G Scale %d%% (%d%%)", gMenuPhysicsOptionText, 215, 1, 400, 0 }, 215, 215 };
sMenuNumberWithOldAndDef gMenuPhysicsEditorWheels = { { "Wheels %d (%d)", gMenuPhysicsOptionText, 4, 1, 8, 0 }, 4, 4 };
sMenuNumberWithOldAndDef gMenuPhysicsEditorWidth =
        { { "Vehicle Width %d mm (%d mm)", gMenuPhysicsOptionText, 500, 500, 10000, 0 }, 500, 500 };
sMenuNumberWithOldAndDef gMenuPhysicsEditorHeight =
        { { "Vehicle Height %d mm (%d mm)", gMenuPhysicsOptionText, 500, 500, 10000, 0 }, 500, 500 };
sMenuNumberWithOldAndDef gMenuPhysicsEditorLength =
        { { "Vehicle Length %d mm (%d mm)", gMenuPhysicsOptionText, 500, 500, 10000, 0 }, 500, 500 };
sMenuNumberWithOldAndDef gMenuPhysicsEditorAxleRatio =
        { { "Axle Ratio %d (%d)", gMenuPhysicsOptionText, 300, 100, 500, 0 }, 300, 300 };
sMenuNumberWithOldAndDef gMenuPhysicsEditorTopSpeed =
        { { "TOP speed cap %d mph (%d) mph", gMenuPhysicsOptionText, 120, 1, 300, 0 }, 120, 120 };
sMenuNumberWithOldAndDef gMenuPhysicsEditorTopReverseSpeed =
        { { "TOP reverse speed cap %d mph (%d) mph", gMenuPhysicsOptionText, 30, 1, 100, 0 }, 30, 30 };
sMenuNumberWithOldAndDef gMenuPhysicsEditorBraking =
        { { "Braking Power %d (%d)", gMenuPhysicsOptionText, 50000, 1000, 200000, 0 }, 50000, 5000 };
sMenuNumberWithOldAndDef gMenuGearsEditorCount = { { "Gears: %d (%d)", gMenuPhysicsOptionText, 5, 1, 16, 0 }, 5, 5 };
sMenuNumberWithOldAndDef gMenuGearsEditorGearUp =
        { { "Automatic Gear Up: %d RPM (%d RPM)", gMenuPhysicsOptionText, 5200, 100, 10000, 0 }, 5200, 5200 };
sMenuNumberWithOldAndDef gMenuGearsEditorGearDown =
        { { "Automatic Gear Down: %d RPM (%d RPM)", gMenuPhysicsOptionText, 2600, 100, 10000, 0 }, 2600, 2600 };
sMenuNumberWithOldAndDef gMenuGearsEditorGearDamage = {
    { "Engine Damage Minimum Threshold: %d RPM (%d RPM)", gMenuPhysicsOptionText, 6000, 100, 10000, 0 }, 6000,
    6000
};
sMenuNumber gMenuSuspensionEditorFrontSoftBounce = { "Soft Bounce: %d", gMenuPhysicsOptionText, 20, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorFrontSoftDamp = { "Soft Damping: %d", gMenuPhysicsOptionText, 20, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorFrontMediumBounce = { "Medium Bounce: %d", gMenuPhysicsOptionText, 50, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorFrontMediumDamp = { "Medium Damping: %d", gMenuPhysicsOptionText, 50, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorFrontHardBounce = { "Hard Bounce: %d", gMenuPhysicsOptionText, 80, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorFrontHardDamp = { "Hard Damping: %d", gMenuPhysicsOptionText, 80, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorRearSoftBounce = { "Soft Bounce: %d", gMenuPhysicsOptionText, 20, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorRearSoftDamp = { "Soft Damping: %d", gMenuPhysicsOptionText, 20, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorRearMediumBounce = { "Medium Bounce: %d", gMenuPhysicsOptionText, 50, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorRearMediumDamp = { "Medium Damping: %d", gMenuPhysicsOptionText, 50, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorRearHardBounce = { "Hard Bounce: %d", gMenuPhysicsOptionText, 80, 1, 100, 0 };
sMenuNumber gMenuSuspensionEditorRearHardDamp = { "Hard Damping: %d", gMenuPhysicsOptionText, 80, 1, 100, 0 };
static sMenuNumberWithOldAndDef gMenuGearsEditorGears[] = {
    { { "Reverse Ratio: %d (%d)", gMenuPhysicsOptionText, -800, -1600, -1, 0 }, -800, -800 },
    { { "1st Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 300, 1, 1600, 0 }, 300, 300 },
    { { "2nd Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 220, 1, 1600, 0 }, 220, 220 },
    { { "3rd Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 180, 1, 1600, 0 }, 180, 180 },
    { { "4th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 130, 1, 1600, 0 }, 130, 130 },
    { { "5th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "6th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "7th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "8th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "9th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "10th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "11th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "12th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "13th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "14th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "15th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 },
    { { "16th Gear Ratio: %d (%d)", gMenuPhysicsOptionText, 100, 1, 1600, 0 }, 100, 100 }
};
static sMenuNumberWithOldAndDef gMenuCOGEditorXYZ[] = {
    { { "Left <-> Right: %d mm (%d mm)", gMenuPhysicsOptionText, 0, -2000, 2000, 0 }, 0, 0 },
    { { "Bottom <-> Top: %d mm (%d mm)", gMenuPhysicsOptionText, 0, -2000, 2000, 0 }, 0, 0 },
    { { "Rear <-> Front: %d mm (%d mm)", gMenuPhysicsOptionText, 0, -2000, 2000, 0 }, 0, 0 }
};
static sMenuNumberWithOldAndDef gMenuBodyEditorXYZ[] = {
    { { "Left <-> Right: %d mm (%d mm)", gMenuPhysicsOptionText, 0, -2000, 2000, 0 }, 0, 0 },
    { { "Bottom <-> Top: %d mm (%d mm)", gMenuPhysicsOptionText, 0, -2000, 2000, 0 }, 0, 0 },
    { { "Rear <-> Front: %d mm (%d mm)", gMenuPhysicsOptionText, 0, -2000, 2000, 0 }, 0, 0 }
};
static sMenuNumberWithOldAndDef gMenuCollisionEditorXYZ[] = {
    { { "Left <- : %d mm (%d mm)", gMenuPhysicsOptionText, 100, 1, 10000, 0 }, 0, 100 },
    { { "-> Right : %d mm (%d mm)", gMenuPhysicsOptionText, 100, 1, 10000, 0 }, 0, 100 },
    { { "Bottom <-: %d mm (%d mm)", gMenuPhysicsOptionText, 100, 1, 10000, 0 }, 0, 100 },
    { { "-> Top: %d mm (%d mm)", gMenuPhysicsOptionText, 100, 1, 10000, 0 }, 0, 100 },
    { { "Rear <-: %d mm (%d mm)", gMenuPhysicsOptionText, 100, 1, 10000, 0 }, 0, 100 },
    { { "-> Front: %d mm (%d mm)", gMenuPhysicsOptionText, 100, 1, 10000, 0 }, 0, 100 }
};
static sMenuNumberWithOldAndDef gMenuCollisionBox1EditorXYZ[] = {
    { { "Box1: Left   : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 },
    { { "Box1: Right  : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 },
    { { "Box1: Bottom : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 },
    { { "Box1: Top    : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 },
    { { "Box1: Back   : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 },
    { { "Box1: Front  : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 }
};
static sMenuNumberWithOldAndDef gMenuCollisionBox2EditorXYZ[] = {
    { { "Box2: Left   : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 },
    { { "Box2: Right  : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 },
    { { "Box2: Bottom : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 },
    { { "Box2: Top    : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 },
    { { "Box2: Back   : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 },
    { { "Box2: Front  : %d mm (%d mm)", gMenuPhysicsOptionText, 100, -10000, 10000, 0 }, 0, 100 }
};
static char *gaMenuPhysicsEditorDriveText[] = {
    "Drive: 4 Wheel Drive", "Drive: 4 Wheel Drive Active", "Drive: Rear Wheel Drive", "Drive: Front Wheel Drive"
};
static char *gaMenuPhysicsEditorSteerText[] =
        { "Steering: Front Steer", "Steering: Rear Steer", "Steering: All Wheels Steer", "Steering: Bike Steer" };
static char *gaMenuPhysicsEditorBrakeText[] =
        { "Braking: Front Brakes", "Braking: Rear Brakes", "Braking: All Wheels Brake" };
static char *gaMenuPhysicsEditorSuspensionFrontText[] =
        { "Front Suspension: Independent", "Front Suspension: Axle Linked" };
static char *gaMenuPhysicsEditorSuspensionRearText[] =
        { "Rear Suspension: Independent", "Rear Suspension: Axle Linked" };
static sMenuNumberWithOldAndDef gMenuSuspensionEditor2Text[] = {
    { { "cK: %d (%d)", gMenuPhysicsOptionText, 0, 0, 100000, 0 }, 0, 100 },
    { { "cL: %d (%d)", gMenuPhysicsOptionText, 0, 0, 100000, 0 }, 0, 250 },
    { { "cS: %d (%d)", gMenuPhysicsOptionText, 0, 0, 100000, 0 }, 0, 1000 },
    { { "damp: %d (%d)", gMenuPhysicsOptionText, 0, 0, 100000, 0 }, 0, 40 },
    { { "front scale: %d (%d)", gMenuPhysicsOptionText, 0, 0, 100000, 0 }, 0, 100 },
    { { "rear scale: %d (%d)", gMenuPhysicsOptionText, 0, 0, 100000, 0 }, 0, 100 },
    { { "downforce scale: %d (%d)", gMenuPhysicsOptionText, 0, 0, 100000, 0 }, 0, 80 },
    { { "front lift: %d (%d)", gMenuPhysicsOptionText, 0, -100, 100, 0 }, 0, 0 },
    { { "rear lift: %d (%d)", gMenuPhysicsOptionText, 0, -100, 100, 0 }, 0, 0 }
};
static sMenuNumberWithOldAndDef gMenuSuspensionEditor3Text[] = {
    { { "Suspension Spring Constant: %d (%d)", gMenuPhysicsOptionText, 32000, 0, 100000, 0 }, 0, 32000 },
    { { "Suspension Spring Dampening: %d (%d)", gMenuPhysicsOptionText, 1500, 0, 10000, 0 }, 0, 1500 },
    { { "Suspension Spring Length: %d (%d)", gMenuPhysicsOptionText, 80, 0, 500, 0 }, 0, 80 },
    { { "Body Render Height %d (%d)", gMenuPhysicsOptionText, 43, -500, 500, 0 }, 0, 43 },
    { { "Suspension Render Height %d (%d)", gMenuPhysicsOptionText, 22, -500, 500, 0 }, 0, 22 },
    { { "Body Roll cK (size of change) %d (%d)", gMenuPhysicsOptionText, 1000, 0, 100000, 0 }, 0, 1000 },
    { { "Body Roll cS (rate of change) %d (%d)", gMenuPhysicsOptionText, 1000, 0, 100000, 0 }, 0, 1000 },
    { { "Body Roll dampening %d (%d)", gMenuPhysicsOptionText, 500, 0, 50000, 0 }, 0, 500 },
    { { "Body Roll tilt scale %d (%d)", gMenuPhysicsOptionText, 100, 0, 1000, 0 }, 0, 100 },
    { { "Body Roll roll scale %d (%d)", gMenuPhysicsOptionText, 100, 0, 1000, 0 }, 0, 100 }
};
static sMenuNumberWithOldAndDef gMenuFrictionEditorParams[] = {
    { { "Tyre front left grip : %d (%d)", gMenuPhysicsOptionText, 100, 0, 10000, 0 }, 100, 100 },
    { { "Tyre front left inertia : %d (%d)", gMenuPhysicsOptionText, 15, 1, 1000, 0 }, 15, 15 },
    { { "Tyre front right grip : %d (%d)", gMenuPhysicsOptionText, 100, 0, 10000, 0 }, 100, 100 },
    { { "Tyre front right inertia : %d (%d)", gMenuPhysicsOptionText, 15, 1, 1000, 0 }, 15, 15 },
    { { "Tyre rear left grip : %d (%d)", gMenuPhysicsOptionText, 100, 0, 10000, 0 }, 100, 100 },
    { { "Tyre rear left inertia : %d (%d)", gMenuPhysicsOptionText, 15, 1, 1000, 0 }, 15, 15 },
    { { "Tyre rear right grip : %d (%d)", gMenuPhysicsOptionText, 100, 0, 10000, 0 }, 100, 100 },
    { { "Tyre rear right inertia : %d (%d)", gMenuPhysicsOptionText, 15, 1, 1000, 0 }, 15, 15 }
};
static sMenuNumberWithOldAndDef gMenuHPEditorXYZ[] = {
    { { "@0000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 0 },
    { { "@0000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 9 },
    { { "@1000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 71 },
    { { "@2000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 155 },
    { { "@3000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 219 },
    { { "@4000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 277 },
    { { "@5000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 320 },
    { { "@6000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 326 },
    { { "@7000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 296 },
    { { "@8000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 238 },
    { { "@9000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 157 },
    { { "@10000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 68 },
    { { "@11000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 11 },
    { { "@12000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 0 },
    { { "@13000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 0 },
    { { "@14000 RPM : %d kW (%d kW)", gMenuPhysicsOptionText, 0, 0, 2000, 0 }, 0, 0 },
    { { "Engine Efficiency %d %% (%d %%)", gMenuPhysicsOptionText, 1, 1, 100, 0 }, 0, 75 }
};
static sMenuNumberWithOldAndDef gMenuSteeringEditorData[] = {
    { { "Steering Power : %d (%d)", gMenuPhysicsOptionText, 1000, 10, 10000, 0 }, 0, 1000 },
    { { "Steering Dampening : %d (%d)", gMenuPhysicsOptionText, 25, 1, 2000, 0 }, 0, 25 },
    { { "Steering Accelerate Dampening : %d (%d)", gMenuPhysicsOptionText, 25, 1, 2000, 0 }, 0, 25 },
    { { "Steering Centering Multiply : %d (%d)", gMenuPhysicsOptionText, 30, 0, 200, 0 }, 0, 30 },
    { { "SteerCap @ 0->18 mph : %d (%d)", gMenuPhysicsOptionText, 150, 1, 20000, 0 }, 0, 150 },
    { { "SteerCap @ 18->36 mph : %d (%d)", gMenuPhysicsOptionText, 200, 1, 20000, 0 }, 0, 200 },
    { { "SteerCap @ 36->54 mph : %d (%d)", gMenuPhysicsOptionText, 300, 1, 20000, 0 }, 0, 300 },
    { { "SteerCap @ 54->72 mph : %d (%d)", gMenuPhysicsOptionText, 400, 1, 20000, 0 }, 0, 400 },
    { { "SteerCap @ 72->90 mph : %d (%d)", gMenuPhysicsOptionText, 500, 1, 20000, 0 }, 0, 500 },
    { { "SteerCap @ 90->108 mph : %d (%d)", gMenuPhysicsOptionText, 600, 1, 20000, 0 }, 0, 600 },
    { { "SteerCap @ 108->126 mph : %d (%d)", gMenuPhysicsOptionText, 700, 1, 20000, 0 }, 0, 700 },
    { { "SteerCap @ 126->144 mph : %d (%d)", gMenuPhysicsOptionText, 800, 1, 20000, 0 }, 0, 800 },
    { { "SteerCap @ 144->162 mph : %d (%d)", gMenuPhysicsOptionText, 900, 1, 20000, 0 }, 0, 900 },
    { { "SteerCap @ 162->180 mph : %d (%d)", gMenuPhysicsOptionText, 1000, 1, 20000, 0 }, 0, 1000 }
};
sMenuNumberWithOldAndDef gaMenuPhysicsEditorDrive =
        { { (char *) gaMenuPhysicsEditorDriveText, NULL, 0, 0, 3, 1 }, 0, 0 };
sMenuNumberWithOldAndDef gaMenuPhysicsEditorSteer =
        { { (char *) gaMenuPhysicsEditorSteerText, NULL, 0, 0, 3, 1 }, 0, 0 };
sMenuNumberWithOldAndDef gaMenuPhysicsEditorBrake =
        { { (char *) gaMenuPhysicsEditorBrakeText, NULL, 0, 0, 2, 1 }, 0, 0 };
sMenuNumber gMenuOptionSoundEngineNum = { "Engine %d", gMenuSoundText, 1, 0, 15, 0 };
sMenuNumber gMenuOptionSoundLayerNum = { "Layer %d", gMenuSoundText, 0, 0, 3, 0 };
sMenuNumber gMenuOptionBankNum = { "Bank %d", gMenuSoundText, 0, 0, 250, 0 };
sMenuNumber gMenuOptionSoundSampleNum = { "Sample %d", gMenuSoundText, 0, 0, 50, 0 };
sMenuNumber gMenuOptionSoundVolBasedOnSpeed = { "Vol from speed %d", gMenuSoundText, 0, 0, 1, 0 };
sMenuNumber gMenuOptionSoundPitchBasedOnSpeed = { "Pitch from speed %d", gMenuSoundText, 0, 0, 1, 0 };
sMenuNumber gMenuOptionSoundIsPutt = { "Is Putt %d", gMenuSoundText, 0, 0, 1, 0 };
sMenuNumber gMenuOptionSoundIsExhaust = { "Is Exhanust %d", gMenuSoundText, 0, 0, 1, 0 };
sMenuNumber gMenuOptionSoundPuttMaxRevs = { "Putt Max Revs %d", gMenuSoundText, 0, 0, 10000, 0 };
sMenuNumber gMenuOptionSoundPuttRange = { "Putt Range %d", gMenuSoundText, 0, 0, 10000, 0 };
sMenuNumber gMenuOptionSoundDamageThisLayer = { "Apply Damage %d", gMenuSoundText, 0, 0, 1, 0 };
sMenuNumber gMenuOptionSoundPitchWobbliness = { "Pitch Wobbliness %d", gMenuSoundText, 0, -50000, 50000, 0 };
sMenuNumber gMenuOptionSoundVolWobbliness = { "Vol Wobbliness %d", gMenuSoundText, 0, -100, 100, 0 };
sMenuNumber gMenuOptionSoundMaxVolChangeUp = { "Vol Change Up %d", gMenuSoundText, 0, 0, 100, 0 };
sMenuNumber gMenuOptionSoundMaxVolChangeDown = { "Vol Change Down %d", gMenuSoundText, 0, 0, 100, 0 };
sMenuNumber gMenuOptionSoundMaxPitchChangeUp = { "Pitch change up %d", gMenuSoundText, 0, 0, 100000, 0 };
sMenuNumber gMenuOptionSoundPitchChangeDown = { "Pitch change down %d", gMenuSoundText, 0, 0, 100000, 0 };
sMenuNumber gMenuOptionSoundAccelOffVol = { "Accel Off Vol %d", gMenuSoundText, 0, 0, 100, 0 };
sMenuNumber gMenuOptionSoundAccelOffPitch = { "Accel Off Pitch %d", gMenuSoundText, 0, -100000, 100000, 0 };
sMenuNumber gMenuOptionVolume = { "Engine Volume %d%%", gMenuOptionText[0], 100, 0, 100, 0 };
sMenuNumber gMenuOptionMusic = { "Music %d%%", gMenuOptionText[1], 30, 0, 100, 0 };
sMenuNumber gMenuOptionEffects = { "Effects %d%%", gMenuOptionText[2], 100, 0, 100, 0 };
sMenuNumber gMenuOptionCommentry = { "Commentary %d%%", gMenuOptionText[3], 60, 0, 100, 0 };
static char *mooStat[] = { "Moostat: Off", "Moostat: On" };
sMenuNumber gMenuMooStatToggle = { (char *) mooStat, NULL, 0, 0, 1, 1 };
sMenuNumber gDolbyToggle = { "Stereo %d", gMenuOptionText[3], 1, 0, 1, 0 };
sMenuNumber gMenuOptionManualGears = { "Manual Gears %d", gMenuOptionText[1], 0, 0, 1, 0 };
static sMenuItem gMenuOptionItems[] = {
    { 0, NULL, NULL, MenuNumber, &gMenuOptionVolume, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionMusic, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionEffects, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionCommentry, 0 }
};
sMenuList gMenuOption = { 4, gMenuOptionItems, 260, 160, 16 };
static sMenuItem gMenuPauseItems[] = {
    { 0, "Continue", NULL, MenuContinue, NULL, 0 },
    { 0, "Restart", NULL, MenuRestartGame, NULL, 0 },
    { 0, "Quit Game", NULL, MenuQuitGame, NULL, 0 },
    { 0, "Finish Race (cheat)", NULL, MenuGameFinished, NULL, 0 },
    { 0, NULL, NULL, MenuTextList, &gMenuMooStatToggle, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionVolume, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionMusic, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionEffects, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionCommentry, 0 },
    { 0, NULL, NULL, MenuNumber, &gDolbyToggle, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionManualGears, 0 },
    { 0, "Sound Menu", &gMenuSound, NULL, NULL, 0 },
    { 0, "Controller Setup", NULL, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuTextList, &gMenuCollisionMatToggle, 0 },
    { 0, "Camera Editor", &gMenuCameraEditor, MenuCameraEditor, NULL, 0 },
    { 0, "Vehicle Render", &gMenuVehicleRender, NULL, NULL, 0 },
    { 0, "Moofog", &gFogEditor, NULL, NULL, 0 },
    { 0, "Light Editor", &gLightEditor, MenuLightEditor, NULL, 0 },
    { 0, "Physics Editor", &gMenuPhysicsEditor, NULL, NULL, 0 }
};
sMenuList gMenuPause = { 19, gMenuPauseItems, 260, 160, 16 };
static sMenuItem gMenuSoundItems[] = {
    { 0, "Play Sound", NULL, MenuPlayDebugSound, NULL, 0 },
    { 0, NULL, NULL, SetLayerNumbers, &gMenuOptionSoundEngineNum, 0 },
    { 0, NULL, NULL, SetLayerNumbers, &gMenuOptionSoundLayerNum, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionBankNum, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundSampleNum, 0 },
    { 0, "   ", NULL, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundVolBasedOnSpeed, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundPitchBasedOnSpeed, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundIsPutt, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundIsExhaust, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundPuttMaxRevs, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundPuttRange, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundMaxVolChangeUp, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundMaxVolChangeDown, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundMaxPitchChangeUp, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundPitchWobbliness, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundDamageThisLayer, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundVolWobbliness, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundPitchChangeDown, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundAccelOffVol, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuOptionSoundAccelOffPitch, 0 },
    { 0, "Set Engine Params", NULL, MenuSetEngineParams, NULL, 0 },
    { 0, "Save Engine Params", NULL, MenuEngineEditorSave, NULL, 0 },
    { 0, "Load Engine Params", NULL, MenuEngineEditorLoad, NULL, 0 },
    { 0, NULL, NULL, NULL, (void *) GAME_DIFFICULTY_MEDIUM, 0 }
};
sMenuList gMenuSound = { 25, gMenuSoundItems, 50, 20, 16 };
static char *gaMenuArcadeWorkshopSelectSuspensionText[] =
        { "Suspension: Soft", "Suspension: Medium", "Suspension: Hard" };
sMenuNumber gMenuArcadeWorkshopSuspension = { (char *) gaMenuArcadeWorkshopSelectSuspensionText, NULL, 0, 0, 2, 1 };
static char *gaMenuArcadeWorkshopSelectTyresText[] =
        { "Tyre Compound: Soft", "Tyre Compound: Medium", "Tyre Compound: Hard" };
sMenuNumber gMenuArcadeWorkshopTyres = { (char *) gaMenuArcadeWorkshopSelectTyresText, NULL, 0, 0, 2, 1 };
static char *gaMenuArcadeWorkshopSelectGearRatioText[] = { "GearRatio: Short", "GearRatio: Medium", "GearRatio: Long" };
sMenuNumber gMenuArcadeWorkshopGearRatio = { (char *) gaMenuArcadeWorkshopSelectGearRatioText, NULL, 0, 0, 2, 1 };
sMenuNumber gMenuArcadeWorkshopPressure = { "Tyre Pressure: %d psi", gMenuOptionText[0], 30, 10, 45, 0 };
static sMenuItem gMenuArcadeWorkshopItems[] = {
    { 0, NULL, NULL, MenuTextList, &gMenuArcadeWorkshopTyres, 0 },
    { 0, NULL, NULL, MenuNumber, &gMenuArcadeWorkshopPressure, 0 },
    { 0, NULL, NULL, MenuTextList, &gMenuArcadeWorkshopGearRatio, 0 },
    { 0, NULL, NULL, MenuTextList, &gMenuArcadeWorkshopSuspension, 0 },
    { 60, "START RACE", NULL, MenuStartArcade, NULL, 0 }
};
sMenuList gMenuArcadeWorkshop = { 5, gMenuArcadeWorkshopItems, 260, 160, 16 };
static char *gaMenuArcadeTrackSelectText[] = {
    "Track  1 France: Arras", "Track  2 France: Mud bath level", "Track  3 Spain: Township",
    "Track  4 Morocco: Rabat to Atlas Mountains", "Track  5 Morocco: Atlas Mountain to desert",
    "Track  6 Sahara 1", "Track  7 Extinct Volcano", "Track  8 Sahara 2",
    "Track  9 Lake Chad (Broadsword level reworked)", "Track 10 Sahara 3", "Track 11 Senegal: desert",
    "Track 12 Senegal: Savannah", "Track 13 Senegal: Savannah", "Track 14 Senegal: Dakar beach race",
    "Track 15 Demo Track (Mud bath level)"
};
sMenuNumber gMenuArcadeTrackSelect = { (char *) gaMenuArcadeTrackSelectText, NULL, 0, 0, 14, 1 };
static sMenuItem gMenuArcadeTrackItems[] = {
    { 0, NULL, NULL, MenuTextList, &gMenuArcadeTrackSelect, 0 },
    { 0, NULL, NULL, MenuTextList, &gMenuRaceMode, 0 },
    { 0, NULL, &gMenuArcadeWorkshop, MenuTextList, &gMenuReverseModeToggle, 0 }
};
sMenuList gMenuArcadeTrack = { 3, gMenuArcadeTrackItems, 260, 160, 16 };
static char *gaMenuArcadeVehicleClassText[] = { "4 x 4", "Motorbike", "Truck" };
sMenuNumber gMenuArcadeVehicleClass = { (char *) gaMenuArcadeVehicleClassText, NULL, 0, 0, 2, 1 };
static char *gaMenuArcadeVehicleSelect4x4Text[] = {
    "Ford Ranger Protruck", "Toyota Hilux", "Mitsub L200 Strakar", "Mega Desert", "Mitsub Pajero",
    "Mitsub Pajero Evo", "Nissan Patrol GR", "Nissan Pickup"
};
static char *gaMenuArcadeVehicleSelectMotorbikeText[] = {
    "KTM 660 Rally (651cc)", "KTM LC8", "BMW 900RR (900cc)", "BMW 650", "Kawasaki KLR650 (651cc)", "Honda 400"
};
static char *gaMenuArcadeVehicleSelectTruckText[] = { "KTM", "Kamaz", "Hino", "Tatra" };
sVehicleSelect gVehicleSelect = { { 0, 8 }, { { 6, 4 } }, { 0 } };
sMenuNumber gMenuArcadeVehicleSelect[] = {
    { (char *) gaMenuArcadeVehicleSelect4x4Text, NULL, 0, 0, 7, 1 },
    { (char *) gaMenuArcadeVehicleSelectMotorbikeText, NULL, 0, 0, 5, 1 },
    { (char *) gaMenuArcadeVehicleSelectTruckText, NULL, 0, 0, 3, 1 }
};
static sMenuItem gMenuArcadeVehicleItems[] = {
    { 0, NULL, NULL, MenuArcadeVehicleClass, &gMenuArcadeVehicleClass, 0 },
    { 0, NULL, &gMenuArcadeTrack, MenuArcadeVehicleSelect, gMenuArcadeVehicleSelect, 0 }
};
sMenuList gMenuArcadeVehicle = { 2, gMenuArcadeVehicleItems, 260, 160, 16 };
static sMenuItem gMenuArcadeDifficultyItems[] = {
    { 0, "Easy", &gMenuArcadeVehicle, MenuGameSetDifficulty, (void *) GAME_DIFFICULTY_EASY, 0 },
    { 0, "Medium", &gMenuArcadeVehicle, MenuGameSetDifficulty, (void *) GAME_DIFFICULTY_MEDIUM, 0 },
    { 0, "Hard", &gMenuArcadeVehicle, MenuGameSetDifficulty, (void *) GAME_DIFFICULTY_HARD, 0 }
};
sMenuList gMenuArcadeDifficulty = { 3, gMenuArcadeDifficultyItems, 260, 160, 16 };
static sMenuItem gMenuReplayOverItems[] = { { 0, "Done", NULL, MenuContinue, NULL, 0 } };
sMenuList gMenuReplayOver = { 1, gMenuReplayOverItems, 260, 160, 16 };
static sMenuItem gMenuRaceOverItems[] = {
    { 0, "Replay", NULL, MenuContinue, NULL, 0 },
    { 0, "Quit Game", NULL, MenuQuitGame, NULL, 0 }
};
sMenuList gMenuRaceOver = { 2, gMenuRaceOverItems, 260, 400, 16 };
static sMenuItem gMenuMainItems[] = {
    { 0, "Arcade", &gMenuArcadeDifficulty, NULL, NULL, 0 },
    { 0, "Dakar Challenge", NULL, MenuStartChallenge, (void *) GAME_DIFFICULTY_MEDIUM, 0 },
    { 0, "Time Trial", NULL, NULL, NULL, 0 },
    { 0, "Cup Challenge", NULL, NULL, NULL, 0 },
    { 0, "Multi Player", NULL, NULL, NULL, 0 },
    { 0, "Bonus", NULL, NULL, NULL, 0 },
    { 0, "Options", &gMenuOption, NULL, NULL, 0 }
};
sMenuList gMenuMain = { 7, gMenuMainItems, 260, 160, 16 };
static sMenuNumberWithOld gMenuBonnetParams[] = {
    { { "pos  (LEFT-RIGHT): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "pos  (UP-DOWN)   : %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "pos  (FRONT-BACK): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "ang : %dmm (%d )", gMenuPhysicsOptionText, 0, -90, 90, 0 }, 0 },
    { { "fov  (UP-DOWN)   : %d  (%d )", gMenuPhysicsOptionText, 5, 0, 180, 0 }, 0 },
    { { "pos  (LEFT-RIGHT): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "pos  (UP-DOWN)   : %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "pos  (FRONT-BACK): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "ang : %dmm (%d )", gMenuPhysicsOptionText, 0, -90, 90, 0 }, 0 },
    { { "fov  (UP-DOWN)   : %d  (%d )", gMenuPhysicsOptionText, 5, 0, 180, 0 }, 0 },
    { { "pos  (LEFT-RIGHT): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "pos  (UP-DOWN)   : %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "pos  (FRONT-BACK): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "ang : %dmm (%d )", gMenuPhysicsOptionText, 0, -90, 90, 0 }, 0 },
    { { "fov  (UP-DOWN)   : %d  (%d )", gMenuPhysicsOptionText, 5, 0, 180, 0 }, 0 },
    { { "pos  (LEFT-RIGHT): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "pos  (UP-DOWN)   : %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "pos  (FRONT-BACK): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "ang : %dmm (%d )", gMenuPhysicsOptionText, 0, -90, 90, 0 }, 0 },
    { { "fov  (UP-DOWN)   : %d  (%d )", gMenuPhysicsOptionText, 5, 0, 180, 0 }, 0 }
};
static sMenuNumberWithOld gMenuChaseParams[] = {
    { { "pos (LEFT-RIGHT): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -16000, 16000, 0 }, 0 },
    { { "pos (UP-DOWN): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -16000, 16000, 0 }, 0 },
    { { "pos (FRONT-BACK): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -16000, 16000, 0 }, 0 },
    { { "offset (LEFT-RIGHT): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "offset (UP-DOWN): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "offset (FRONT-BACK): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "fov: %d", gMenuPhysicsOptionText, 0, 0, 180, 0 }, 0 },
    { { "angle interpolation: %d", gMenuPhysicsOptionText, 0, 0, 1000, 0 }, 0 },
    { { "position interpolation: %d", gMenuPhysicsOptionText, 0, 0, 1000, 0 }, 0 },
    { { "pos (LEFT-RIGHT): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -16000, 16000, 0 }, 0 },
    { { "pos (UP-DOWN): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -16000, 16000, 0 }, 0 },
    { { "pos (FRONT-BACK): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -16000, 16000, 0 }, 0 },
    { { "offset (LEFT-RIGHT): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "offset (UP-DOWN): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "offset (FRONT-BACK): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "fov: %d", gMenuPhysicsOptionText, 0, 0, 180, 0 }, 0 },
    { { "angle interpolation: %d", gMenuPhysicsOptionText, 0, 0, 1000, 0 }, 0 },
    { { "position interpolation: %d", gMenuPhysicsOptionText, 0, 0, 1000, 0 }, 0 },
    { { "pos (LEFT-RIGHT): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -16000, 16000, 0 }, 0 },
    { { "pos (UP-DOWN): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -16000, 16000, 0 }, 0 },
    { { "pos (FRONT-BACK): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -16000, 16000, 0 }, 0 },
    { { "offset (LEFT-RIGHT): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "offset (UP-DOWN): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "offset (FRONT-BACK): %d mm (%d mm)", gMenuPhysicsOptionText, 0, -8000, 8000, 0 }, 0 },
    { { "fov: %d", gMenuPhysicsOptionText, 0, 0, 180, 0 }, 0 },
    { { "angle interpolation: %d", gMenuPhysicsOptionText, 0, 0, 1000, 0 }, 0 },
    { { "position interpolation: %d", gMenuPhysicsOptionText, 0, 0, 1000, 0 }, 0 }
};
static sMenuItem gMenuCameraChase1Items[] = {
    { 0, NULL, NULL, MenuNumberWithOld, gMenuChaseParams, 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[3], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[4], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[5], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[6], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[7], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[8], 0 },
    { 0, "View", NULL, MenuCameraChaseView, (void *) GAME_DIFFICULTY_MEDIUM, 0 }
};
static sMenuItem gMenuCameraChase2Items[] = {
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[9], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[10], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[11], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[12], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[13], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[14], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[15], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[16], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[17], 0 },
    { 0, "View", NULL, MenuCameraChaseView, (void *) GAME_DIFFICULTY_HARD, 0 }
};
static sMenuItem gMenuCameraChase3Items[] = {
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[18], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[19], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[20], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[21], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[22], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[23], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[24], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[25], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuChaseParams[26], 0 },
    { 0, "View", NULL, MenuCameraChaseView, (void *) 0x3, 0 }
};
static sMenuItem gMenuCameraBonnetItems[] = {
    { 0, NULL, NULL, MenuNumberWithOld, gMenuBonnetParams, 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[3], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[4], 0 },
    { 0, "View", NULL, MenuCameraBonnetView, (void *) GAME_DIFFICULTY_MEDIUM, 0 }
};
static sMenuItem gMenuCameraDriverItems[] = {
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[5], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[6], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[7], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[8], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[9], 0 },
    { 0, "View", NULL, MenuCameraBonnetView, (void *) GAME_DIFFICULTY_HARD, 0 }
};
static sMenuItem gMenuCameraBonnetLBItems[] = {
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[10], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[11], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[12], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[13], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[14], 0 },
    { 0, "View", NULL, MenuCameraBonnetView, (void *) 0x3, 0 }
};
static sMenuItem gMenuCameraDriverLBItems[] = {
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[15], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[16], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[17], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[18], 0 },
    { 0, NULL, NULL, MenuNumberWithOld, &gMenuBonnetParams[19], 0 },
    { 0, "View", NULL, MenuCameraBonnetView, (void *) 0x4, 0 }
};
sMenuList gMenuCameraBonnet = { 6, gMenuCameraBonnetItems, 200, 140, 16 };
sMenuList gMenuCameraBonnetLB = { 6, gMenuCameraBonnetLBItems, 200, 140, 16 };
sMenuList gMenuCameraDriver = { 6, gMenuCameraDriverItems, 200, 140, 16 };
sMenuList gMenuCameraDriverLB = { 6, gMenuCameraDriverLBItems, 200, 140, 16 };
sMenuList gMenuCameraChase1 = { 10, gMenuCameraChase1Items, 200, 140, 16 };
sMenuList gMenuCameraChase2 = { 10, gMenuCameraChase2Items, 200, 140, 16 };
sMenuList gMenuCameraChase3 = { 10, gMenuCameraChase3Items, 200, 140, 16 };
static sMenuItem gMenuCameraVehicleCamerasItems[] = {
    { 0, "Bonnet Camera", &gMenuCameraBonnet, MenuCameraEditorBonnet, NULL, 0 },
    { 0, "Bonnet Camera Look Back", &gMenuCameraBonnetLB, MenuCameraEditorBonnet, NULL, 0 },
    { 0, "Driver Camera", &gMenuCameraDriver, MenuCameraEditorBonnet, NULL, 0 },
    { 0, "Driver Camera Look Back", &gMenuCameraDriverLB, MenuCameraEditorBonnet, NULL, 0 },
    { 0, "Chase Close ", &gMenuCameraChase1, MenuCameraEditorBonnet, NULL, 0 },
    { 0, "Chase Low ", &gMenuCameraChase2, MenuCameraEditorBonnet, NULL, 0 },
    { 0, "Chase High ", &gMenuCameraChase3, MenuCameraEditorBonnet, NULL, 0 },
    { 0, "Heli", NULL, NULL, NULL, 0 },
    { 0, "Save", NULL, MenuCameraSave, NULL, 0 },
    { 0, "Load", NULL, MenuCameraLoad, NULL, 0 }
};
sMenuList gMenuCameraVehicleCameras = { 10, gMenuCameraVehicleCamerasItems, 200, 140, 16 };
static char *gacReplayView[] = { "Replay view : Off", "Replay view : On" };
sMenuNumber gMenuReplayViewToggle = { (char *) gacReplayView, NULL, 0, 0, 1, 1 };
sMenuNumber gMenuCameraEditorViewDistance = { "View Distance: %d", gMenuPhysicsOptionText, 400, 20, 2000, 0 };
sMenuNumber gMenuWaterFlowSpeed1 = { "Flow Speed (1): %d", gMenuPhysicsOptionText, 250, 20, 2000, 0 };
sMenuNumber gMenuWaterFlowSpeed2 = { "Flow Speed (2): %d", gMenuPhysicsOptionText, 500, 20, 2000, 0 };
sMenuNumber gMenuWaterFlowWobble = { "Flow Wobble : %d", gMenuPhysicsOptionText, 500, 0, 2000, 0 };
static sMenuItem gMenuCameraEditorItems[] = {
    { 0, "Vehicle Camera", &gMenuCameraVehicleCameras, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuTextList, &gMenuReplayViewToggle, 0 },
    { 0, NULL, NULL, MenuCameraEditorViewDistance, &gMenuCameraEditorViewDistance, 0 },
    { 0, NULL, NULL, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuTextList, &gDebugCamModeToggle, 0 },
    { 0, NULL, NULL, MenuTextList, &gHudToggle, 0 },
    { 0, NULL, NULL, MenuTextList, &gCoordToggle, 0 },
    { 0, NULL, NULL, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuFlowRate1, &gMenuWaterFlowSpeed1, 0 },
    { 0, NULL, NULL, MenuFlowRate2, &gMenuWaterFlowSpeed2, 0 },
    { 0, NULL, NULL, MenuFlowWobble, &gMenuWaterFlowWobble, 0 }
};
sMenuList gMenuCameraEditor = { 11, gMenuCameraEditorItems, 200, 140, 16 };
sMenuNumber gFogEditorValoos[] = {
    { "Density: %d", gMooFogBuffah, 0, 0, 100, 0 },
    { "Start: %d", gMooFogBuffah, 0, 0, 2000, 0 },
    { "End: %d", gMooFogBuffah, 0, 0, 2000, 0 },
    { "Color (R): %d", gMooFogBuffah, 0, 0, 255, 0 },
    { "Color (G): %d", gMooFogBuffah, 0, 0, 255, 0 },
    { "Color (B): %d", gMooFogBuffah, 0, 0, 255, 0 }
};
static sMenuItem gFogEditorItems[] = {
    { 0, NULL, NULL, MenuMooFogDensity, gFogEditorValoos, 0 },
    { 0, NULL, NULL, MenuMooFogStart, &gFogEditorValoos[1], 0 },
    { 0, NULL, NULL, MenuMooFogEnd, &gFogEditorValoos[2], 0 },
    { 0, NULL, NULL, MenuMooFogRed, &gFogEditorValoos[3], 0 },
    { 0, NULL, NULL, MenuMooFogGreen, &gFogEditorValoos[4], 0 },
    { 0, NULL, NULL, MenuMooFogBlue, &gFogEditorValoos[5], 0 }
};
sMenuList gFogEditor = { 6, gFogEditorItems, 200, 140, 16 };
static sMenuItem gMenuFrontSuspensionEditorItems[] = {
    { 0, NULL, NULL, MenuNumberWithOldAndDef, gMenuSuspensionEditor3Text, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSuspensionEditor3Text[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSuspensionEditor3Text[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSuspensionEditor3Text[3], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSuspensionEditor3Text[4], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSuspensionEditor3Text[5], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSuspensionEditor3Text[6], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSuspensionEditor3Text[7], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSuspensionEditor3Text[8], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSuspensionEditor3Text[9], 0 },
    { 0, NULL, NULL, MenuSuspension, (void *) GAME_DIFFICULTY_MEDIUM, 0 }
};
sMenuList gMenuFrontSuspensionEditor = { 11, gMenuFrontSuspensionEditorItems, 200, 100, 16 };
static sMenuItem gMenuSteeringEditorItems[] = {
    { 0, NULL, NULL, MenuNumberWithOldAndDef, gMenuSteeringEditorData, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[3], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[4], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[5], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[6], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[7], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[8], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[9], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[10], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[11], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[12], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuSteeringEditorData[13], 0 },
    { 0, NULL, NULL, MenuSuspension, NULL, 0 }
};
sMenuList gMenuSteeringEditor = { 15, gMenuSteeringEditorItems, 220, 120, 16 };
static sMenuItem gMenuGearsEditorItems[] = {
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGearUp, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGearDown, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGearDamage, 0 },
    { 0, NULL, NULL, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorCount, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, gMenuGearsEditorGears, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[3], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[4], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[5], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[6], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[7], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[8], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[9], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[10], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[11], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[12], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[13], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[14], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[15], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuGearsEditorGears[16], 0 },
    { 0, NULL, NULL, MenuSuspension, NULL, 0 }
};
sMenuList gMenuGearsEditor = { 23, gMenuGearsEditorItems, 200, 120, 16 };
static sMenuItem gMenuCOGEditorItems[] = {
    { 0, NULL, NULL, MenuNumberWithOldAndDef, gMenuCOGEditorXYZ, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCOGEditorXYZ[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCOGEditorXYZ[2], 0 },
    { 0, NULL, NULL, MenuSuspension, (void *) 0x3, 0 }
};
sMenuList gMenuCOGEditor = { 4, gMenuCOGEditorItems, 220, 120, 16 };
static sMenuItem gMenuBodyEditorItems[] = {
    { 0, NULL, NULL, MenuNumberWithOldAndDef, gMenuBodyEditorXYZ, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuBodyEditorXYZ[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuBodyEditorXYZ[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsEditorWidth, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsEditorHeight, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsEditorLength, 0 },
    { 0, NULL, NULL, MenuSuspension, (void *) 0x4, 0 }
};
sMenuList gMenuBodyEditor = { 7, gMenuBodyEditorItems, 220, 40, 16 };
static sMenuItem gMenuCollisionEditorItems[] = {
    { 0, NULL, NULL, MenuNumberWithOldAndDef, gMenuCollisionEditorXYZ, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionEditorXYZ[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionEditorXYZ[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionEditorXYZ[3], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionEditorXYZ[4], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionEditorXYZ[5], 0 },
    { 0, NULL, NULL, MenuSuspension, (void *) 0x5, 0 }
};
sMenuList gMenuCollisionEditor = { 7, gMenuCollisionEditorItems, 220, 40, 16 };
static sMenuItem gMenuCollisionBoxEditorItems[] = {
    { 0, NULL, NULL, MenuNumberWithOldAndDef, gMenuCollisionBox1EditorXYZ, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionBox1EditorXYZ[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionBox1EditorXYZ[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionBox1EditorXYZ[3], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionBox1EditorXYZ[4], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionBox1EditorXYZ[5], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, gMenuCollisionBox2EditorXYZ, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionBox2EditorXYZ[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionBox2EditorXYZ[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionBox2EditorXYZ[3], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionBox2EditorXYZ[4], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuCollisionBox2EditorXYZ[5], 0 },
    { 0, NULL, NULL, MenuSuspension, (void *) 0x6, 0 }
};
sMenuList gMenuCollisionBoxEditor = { 13, gMenuCollisionBoxEditorItems, 220, 40, 16 };
static sMenuItem gMenuCollisionAllEditorItems[] = {
    { 0, "Bounding Box", &gMenuCollisionEditor, NULL, NULL, 0 },
    { 0, "Col Boxes", &gMenuCollisionBoxEditor, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuSuspension, NULL, 0 }
};
sMenuList gMenuCollisionAllEditor = { 3, gMenuCollisionAllEditorItems, 200, 140, 16 };
static sMenuItem gMenuFrictionEditorItems[] = {
    { 0, NULL, NULL, MenuNumberWithOldAndDef, gMenuFrictionEditorParams, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuFrictionEditorParams[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuFrictionEditorParams[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuFrictionEditorParams[3], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuFrictionEditorParams[4], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuFrictionEditorParams[5], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuFrictionEditorParams[6], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuFrictionEditorParams[7], 0 },
    { 0, NULL, NULL, MenuSuspension, NULL, 0 }
};
sMenuList gMenuFrictionEditor = { 9, gMenuFrictionEditorItems, 200, 120, 16 };
static sMenuItem gMenuHPEditorItems[] = {
    { 0, NULL, NULL, MenuNumberWithOldAndDef, gMenuHPEditorXYZ, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[1], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[2], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[3], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[4], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[5], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[6], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[7], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[8], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[9], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[10], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[11], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[12], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[13], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[14], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[15], 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuHPEditorXYZ[16], 0 },
    { 0, NULL, NULL, MenuSuspension, (void *) 0x7, 0 }
};
sMenuList gMenuHPEditor = { 18, gMenuHPEditorItems, 220, 120, 16 };
static sMenuItem gMenuPhysicsEditorItems[] = {
    { 0, "Load Vehicle", NULL, MenuPhysicsEditorLoad, NULL, 0 },
    { 0, "Save Vehicle", NULL, MenuPhysicsEditorSave, NULL, 0 },
    { 0, NULL, NULL, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsEditorWeight, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsEditorWheels, 0 },
    { 0, NULL, NULL, MenuTextList, &gaMenuPhysicsEditorDrive, 0 },
    { 0, NULL, NULL, MenuTextList, &gaMenuPhysicsEditorSteer, 0 },
    { 0, NULL, NULL, MenuTextList, &gaMenuPhysicsEditorBrake, 0 },
    { 0, "Centre Of Gravity Editor", &gMenuCOGEditor, NULL, NULL, 0 },
    { 0, NULL, NULL, NULL, NULL, 0 },
    { 0, "Body Dimensions Editor", &gMenuBodyEditor, NULL, NULL, 0 },
    { 0, "Collisions Editor", &gMenuCollisionAllEditor, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsNormalGravityPercent, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsFlightGravityPercent, 0 },
    { 0, NULL, NULL, MenuTextList, &gMaterialToggle, 0 },
    { 0, NULL, NULL, NULL, NULL, 0 },
    { 0, "Steering Editor", &gMenuSteeringEditor, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsEditorBraking, 0 },
    { 0, "Horse Power Editor", &gMenuHPEditor, NULL, NULL, 0 },
    { 0, "Gears Editor", &gMenuGearsEditor, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsEditorAxleRatio, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsAirResistance, 0 },
    { 0, "Suspension Editor", &gMenuFrontSuspensionEditor, NULL, NULL, 0 },
    { 0, "Friction and Traction Editor", &gMenuFrictionEditor, NULL, NULL, 0 },
    { 0, NULL, NULL, NULL, NULL, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsEditorTopSpeed, 0 },
    { 0, NULL, NULL, MenuNumberWithOldAndDef, &gMenuPhysicsEditorTopReverseSpeed, 0 },
    { 0, NULL, NULL, MenuSuspension, NULL, 0 }
};
sMenuList gMenuPhysicsEditor = { 28, gMenuPhysicsEditorItems, 200, 40, 16 };
sMenu *gpMenu = NULL;
int gMenuActive = 0;
s32 gMenuMusicSource = -1;
sMenuRes *gpMenuRes = &gMenuRes;
sMenu gaMenuStack[8];
sMenuRes gMenuRes;
u32 TempSaveVehicle[256];
u32 data[256];
u32 camData[72];
static u32 lightData[64];
u32 all_phy_data[18][256];
bool b2DModeOldZTest;

/*
================
MenuInit

Initialises the debug renderer used by the menus
================
*/
void MenuInit(void)
{
    DbgRendInit();
}

/*
================
MenuTerm

Does nothing
================
*/
void MenuTerm(void)
{
}

/*
================
MenuInitMenu

Clears the alpha of each item in a menu list and runs its initialisation callback
================
*/
void MenuInitMenu(sMenuList *pList)
{
    int items = pList->nItems;
    sMenuItem *pItem = pList->pItem;

    while (items--) {
        pItem->alpha = 0;
        if (pItem->pCallBack) {
            pItem->pCallBack(pItem, MENU_CALL_INIT);
        }
        pItem++;
    }
}

/*
================
MenuTermMenu

Runs the termination callback of each item in a menu list
================
*/
void MenuTermMenu(sMenuList *pList)
{
    int items = pList->nItems;
    sMenuItem *pItem = pList->pItem;

    while (items--) {
        if (pItem->pCallBack) {
            pItem->pCallBack(pItem, MENU_CALL_TERM);
        }
        pItem++;
    }
}

/*
================
MenuEnter

Pushes a menu list onto the menu stack, pauses game sound on the first menu,
and starts menu music or sound-menu state when entering those menus
================
*/
void MenuEnter(sMenuList *pList)
{
    InputPadClearHits(0);

    if (gMenuActive == 0) {
        SndPauseAll();
    }

    if (gMenuActive < sizeof(gaMenuStack) / sizeof(gaMenuStack[0])) {
        if (gpMenu && gpMenu->pList) {
            MenuTermMenu(gpMenu->pList);
        }

        gpMenu = &gaMenuStack[gMenuActive];
        gpMenu->Item = 0;
        gpMenu->pList = pList;
        MenuInitMenu(pList);
        gMenuActive++;

        if (gpMenu->pList == &gMenuMain) {
            gMenuMusicSource = SndCreateSource(255, 1);
            SndPlay(gMenuMusicSource, 0);
        } else if (gpMenu->pList == &gMenuSound) {
            SetLayerNumbers(NULL, MENU_CALL_SELECTED);
        }
    }
}

/*
================
MenuExit

Pops the current menu off the stack, stops main-menu music if leaving the main menu,
and resumes sound while applying pause-menu settings when leaving the last menu
================
*/
void MenuExit(void)
{
    if (gpMenu->pList == &gMenuMain) {
        SndStop(gMenuMusicSource);
        SndDestroySource(gMenuMusicSource, 1);
        gMenuMusicSource = -1;
        SoundUpdate(1);
    }

    if (gpMenu && gpMenu->pList) {
        MenuTermMenu(gpMenu->pList);
    }

    if (gMenuActive > 1) {
        gMenuActive--;
        gpMenu = &gaMenuStack[gMenuActive - 1];
        MenuInitMenu(gpMenu->pList);
    } else {
        gMenuActive = 0;
        gpMenu = NULL;
        SndUnpauseAll();
        ScriptSetGameVarF(SCRIPT_GAMEVAR_MUSICVOLTEMP, gMenuOptionMusic.value / 11.2f);
        ScriptSetGameVarF(SCRIPT_GAMEVAR_SFXVOLTEMP, gMenuOptionEffects.value / 11.2f);
        ScriptSetGameVarF(SCRIPT_GAMEVAR_COPILOTVOLTEMP, gMenuOptionCommentry.value / 11.2f);
        ScriptSetGameVarF(SCRIPT_GAMEVAR_SPEAKER, gDolbyToggle.value);
        displayStats = gMenuMooStatToggle.value;
        SoundSetLevels();
        SndSetGroupVol(1, gMenuOptionVolume.value);
        gVehicleVar.Vehicle[0].vehPhysics.engine.uGearing = gMenuOptionManualGears.value;
    }
}

/*
================
MenuExitAll

Clears pad hits and exits every active menu on the stack
================
*/
void MenuExitAll(void)
{
    InputPadClearHits(0);

    while (gpMenu) {
        MenuExit();
    }
}

/*
================
MenuProcess

Handles pad navigation, selection, exit and item alpha pulsing for the active menu
================
*/
void MenuProcess(u64 gameTime)
{
    if (!gpMenu) {
        return;
    }

    if (InputPadIsButtonHit(0, PAD_DPAD_UP) || InputPadIsButtonHit(0, PAD_STICK1_UP)) {
        SndOneShotPlay(0, 1);
        gpMenu->Item--;
        if (gpMenu->Item < 0) {
            gpMenu->Item = gpMenu->pList->nItems - 1;
        }
    }

    if (InputPadIsButtonHit(0, PAD_DPAD_DOWN) || InputPadIsButtonHit(0, PAD_STICK1_DOWN)) {
        SndOneShotPlay(0, 1);
        gpMenu->Item++;
        if (gpMenu->Item >= gpMenu->pList->nItems) {
            gpMenu->Item = 0;
        }
    }

    {
        int items = gpMenu->pList->nItems;
        sMenuItem *pItem = gpMenu->pList->pItem;

        while (items--) {
            pItem->alpha += (128 - pItem->alpha) >> 2;
            pItem++;
        }
    }

    {
        sMenuItem *pItem = &gpMenu->pList->pItem[gpMenu->Item];

        pItem->alpha = 223 + (int) (Math_Sin((gameTime >> 3) & 0xFFFF) * 32.0f);

        if (InputPadIsButtonHit(0, PAD_CROSS) || InputPadIsButtonHit(0, PAD_START)) {
            if (pItem->pCallBack) {
                SndOneShotPlay(0, 2);
                pItem->pCallBack(pItem, MENU_CALL_SELECTED);
            }

            if (pItem->pSubMenu) {
                SndOneShotPlay(0, 2);
                MenuEnter(pItem->pSubMenu);
            }

            if (!pItem->pSubMenu && !pItem->pCallBack) {
                SndOneShotPlay(0, 3);
            }
        } else {
            if (pItem->pCallBack) {
                pItem->pCallBack(pItem, MENU_CALL_ACTIVE);
            }
        }
    }

    if (InputPadIsButtonReleased(0, PAD_TRIANGLE)) {
        if (gpMenu->pList != &gMenuMain) {
            SndOneShotPlay(0, 0);
            MenuExit();
        } else {
            SndOneShotPlay(0, 3);
        }
    }

    gMenuGearsEditor.nItems = gMenuGearsEditorCount.mn.value + 6;
}

/*
================
MenuRender

Draws the active menu list and runs each item's render callback
================
*/
void MenuRender(void)
{
    if (gpMenu) {
        int xp;
        int yp;
        int yh;
        int items;
        int selected;
        sMenuItem *pItem;

        FontSetDefaults();
        FontSetJustify(FONT_JUSTIFY_NONE, FONT_V_TOP);

        xp = gpMenu->pList->xp;
        yp = gpMenu->pList->yp;
        yh = gpMenu->pList->yh;
        items = gpMenu->pList->nItems;
        selected = gpMenu->Item;
        pItem = gpMenu->pList->pItem;

        XDisable(X_DEPTH_TEST);

        FontSetGroupFont(gpConsoleFontGroup, 5);

        while (items) {
            if (selected == 0) {
                FontSetColour(0xFFFFFFFF);
                if (pItem->pCallBack) {
                    pItem->pCallBack(pItem, MENU_CALL_RENDER_ACTIVE);
                }
            } else {
                FontSetColour(0x7FFFFFFF);
                if (pItem->pCallBack) {
                    pItem->pCallBack(pItem, MENU_CALL_RENDER);
                }
            }

            if (pItem->pText && pItem->pText[0]) {
                FontPrintAsc(xp + pItem->xp, yp, true, pItem->pText);
            }

            yp += yh;
            items--;
            pItem++;
            selected--;
        }

        if (gpMenu->unavailable) {
            FontSetColour(0xFFFFFFFF);
            FontPrintAsc(10.0f, 10.0f, true, "Unavailable");
        }

        XEnable(X_DEPTH_TEST);
    }
}

/*
================
MenuStartChallenge

Starts a Dakar Challenge race with the Mitsubishi Pajero on the track given by the menu item
================
*/
static int MenuStartChallenge(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        gGameVar.vehicle = GAME_4X4_MITSUB_PAJERO;
        gMenuArcadeTrackSelect.value = (int) pItem->pCallInfo - 1;
        gGameVar.reverse_mode = gMenuReverseModeToggle.value;

        switch (gMenuRaceMode.value) {
        case 0:
            gGameVar.gameType = GAME_TYPE_TIMETRIAL;
            break;
        case 1:
            gGameVar.gameType = GAME_TYPE_ARCADE;
            break;
        }

        return MenuStartArcade(pItem, reason);
    }

    return 0;
}

/*
================
MenuStartArcade

Sets the track, reverse mode, race type and AI opponent count to begin an arcade race
================
*/
static int MenuStartArcade(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        gGameVar.track = gMenuArcadeTrackSelect.value;
        gGameVar.reverse_mode = gMenuReverseModeToggle.value;
        gGameVar.level = gMenuArcadeTrackSelect.value + 1;
        gGameVar.mode = GAME_MODE_INTRO;

        if (gVehicleAI_Test) {
            gGameVar.numAIPlayers = 1;
            gGameVar.mode = GAME_MODE_RACE;
        }

        if (gGameVar.reverse_mode) {
            gGameVar.numAIPlayers = 0;
        }

        switch (gMenuRaceMode.value) {
        case 0:
            gGameVar.gameType = GAME_TYPE_TIMETRIAL;
            gGameVar.numAIPlayers = 0;
            break;
        case 1:
            gGameVar.gameType = GAME_TYPE_ARCADE;
            gGameVar.numAIPlayers = 3;
            break;
        }
    }

    return 0;
}

/*
================
MenuGameSetDifficulty

Sets the race difficulty from the selected menu item
================
*/
static int MenuGameSetDifficulty(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        gGameVar.difficulty = (eGameDifficulty) pItem->pCallInfo;
    }

    return 0;
}

/*
================
MenuContinue

Closes all menus, and flags a restart if the race has already finished
================
*/
static int MenuContinue(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        if (gGameVar.race_finished) {
            gGameVar.restart = 1;
        }
        MenuExitAll();
    }

    return 0;
}

/*
================
MenuPlayDebugSound

Triggers the debug sound test when selected
================
*/
static int MenuPlayDebugSound(sMenuItem *pItem, eMenuCallReason reason)
{
    static s32 SourceNum = -1;

    if (reason == MENU_CALL_SELECTED) {
        ScriptFnMikePTest(NULL);
    }

    return 0;
}

/*
================
MenuSetEngineParams

Copies the sound editor menu values into the selected engine sound layer and restarts that layer's
sound source on the player's vehicle
================
*/
static int MenuSetEngineParams(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        sSoundEngineClass *pEngineClass = &gSoundEngineVar;
        sSoundEngineLayer *pLayer =
                &pEngineClass->model[gMenuOptionSoundEngineNum.value].layer[gMenuOptionSoundLayerNum.value];
        sSoundEngine *pEngine = &pEngineClass->engine[gVehicleVar.Vehicle[0].engineSoundNum];

        pLayer->bankNo = gMenuOptionBankNum.value;
        pLayer->sampleNo = gMenuOptionSoundSampleNum.value;

        pLayer->accelOffPitchOffset = gMenuOptionSoundAccelOffPitch.value;
        pLayer->accelOffVol = gMenuOptionSoundAccelOffVol.value;
        pLayer->bIsExhaust = gMenuOptionSoundIsExhaust.value;
        pLayer->bIsPutt = gMenuOptionSoundIsPutt.value;
        pLayer->bPitchIsSpeedGraph = gMenuOptionSoundPitchBasedOnSpeed.value;
        pLayer->bVolIsSpeedGraph = gMenuOptionSoundVolBasedOnSpeed.value;
        pLayer->maxVolChangeDown = gMenuOptionSoundMaxVolChangeDown.value;
        pLayer->maxVolChangeUp = gMenuOptionSoundMaxVolChangeUp.value;
        pLayer->maxVolChangeDown = gMenuOptionSoundMaxVolChangeDown.value;    // a second time
        pLayer->maxPitchChangeUp = gMenuOptionSoundMaxPitchChangeUp.value;
        pLayer->maxPitchChangeDown = gMenuOptionSoundPitchChangeDown.value;
        pLayer->puttMaxRevs = gMenuOptionSoundPuttMaxRevs.value;
        pLayer->puttRange = gMenuOptionSoundPuttRange.value;
        pLayer->pitchWobbliness = gMenuOptionSoundPitchWobbliness.value;
        pLayer->damageThisLayer = gMenuOptionSoundDamageThisLayer.value;
        pLayer->volWobbliness = gMenuOptionSoundVolWobbliness.value;

        SndStop(pEngine->sourceNum[gMenuOptionSoundLayerNum.value]);
        SndDestroySource(pEngine->sourceNum[gMenuOptionSoundLayerNum.value], 0);
        pEngine->sourceNum[gMenuOptionSoundLayerNum.value] = SndCreateSource(3, pLayer->sampleNo);
        SndPlay(pEngine->sourceNum[gMenuOptionSoundLayerNum.value], 0);
    }

    return 0;
}

/*
================
MenuQuitGame

Ends the current race and closes all menus
================
*/
static int MenuQuitGame(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        gGameVar.mode = GAME_MODE_DONE;
        MenuExitAll();
    }

    return 0;
}

/*
================
MenuRestartGame

Flags the current race to restart and closes all menus
================
*/
static int MenuRestartGame(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        gGameVar.mode = GAME_MODE_RESTART;
        MenuExitAll();
    }

    return 0;
}

/*
================
MenuGameFinished

Marks the current race as finished, flags a restart and closes all menus
================
*/
static int MenuGameFinished(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        gGameVar.race_finished = 1;
        gGameVar.restart = 1;
        MenuExitAll();
    }

    return 0;
}

/*
================
MenuLeftRightProcess

Adjusts a numeric menu entry with the pad left and right inputs, wrapping or clamping at its bounds.
When hit is zero, holding a direction accelerates the step size up to 1024
================
*/
static int MenuLeftRightProcess(sMenuNumber *pInfo, int hit)
{
    static float increment = 1.0f;

    if ((hit && (InputPadIsButtonHit(0, PAD_DPAD_LEFT) || InputPadIsButtonHit(0, PAD_STICK1_LEFT)))
            || (!hit && (InputPadIsButtonHeld(0, PAD_DPAD_LEFT) || InputPadIsButtonHeld(0, PAD_STICK1_LEFT)))) {
        if (increment > 1.0f) {
            pInfo->value -= (int) increment;
        } else {
            pInfo->value--;
        }

        if (pInfo->value < pInfo->min) {
            if (pInfo->wrap) {
                pInfo->value = pInfo->max;
            } else {
                pInfo->value = pInfo->min;
            }
        }

        if (!hit) {
            increment *= 1.1f;
            if (increment > 1024.0f) {
                increment = 1024.0f;
            }
        }
    } else if ((hit && (InputPadIsButtonHit(0, PAD_DPAD_RIGHT) || InputPadIsButtonHit(0, PAD_STICK1_RIGHT)))
            || (!hit && (InputPadIsButtonHeld(0, PAD_DPAD_RIGHT) || InputPadIsButtonHeld(0, PAD_STICK1_RIGHT)))) {
        if (increment > 1.0f) {
            pInfo->value += (int) increment;
        } else {
            pInfo->value++;
        }

        if (pInfo->value > pInfo->max) {
            if (pInfo->wrap) {
                pInfo->value = pInfo->min;
            } else {
                pInfo->value = pInfo->max;
            }
        }

        if (!hit) {
            increment *= 1.1f;
            if (increment > 1024.0f) {
                increment = 1024.0f;
            }
        }
    } else {
        increment = 0.7f;
    }

    return 0;
}

/*
================
MenuNumber

Handles a numeric menu item, advancing to the next item on selection when it has no submenu,
and formats its current value into the item's text buffer
================
*/
static int MenuNumber(sMenuItem *pItem, eMenuCallReason reason)
{
    sMenuNumber *pInfo = pItem->pCallInfo;

    pItem->pText = pInfo->pTextBuff;

    if (reason == MENU_CALL_ACTIVE) {
        MenuLeftRightProcess(pInfo, 0);
    }

    if (reason == MENU_CALL_SELECTED && pItem->pSubMenu == NULL && gpMenu->Item < gpMenu->pList->nItems - 1) {
        gpMenu->Item++;
    }

    sprintf(pItem->pText, pInfo->pTextFormat, pInfo->value);

    return 0;
}

/*
================
MenuNumberWithOld

Handles a numeric menu item that also displays a saved previous value alongside the current one
================
*/
static int MenuNumberWithOld(sMenuItem *pItem, eMenuCallReason reason)
{
    sMenuNumberWithOld *pInfo = pItem->pCallInfo;

    pItem->pText = pInfo->mn.pTextBuff;

    if (reason == MENU_CALL_ACTIVE) {
        MenuLeftRightProcess(&pInfo->mn, 0);
    }

    if (reason == MENU_CALL_SELECTED && pItem->pSubMenu == NULL && gpMenu->Item < gpMenu->pList->nItems - 1) {
        gpMenu->Item++;
    }

    sprintf(pItem->pText, pInfo->mn.pTextFormat, pInfo->mn.value, pInfo->oldvalue);

    return 0;
}

/*
================
MenuNumberWithOldAndDef

Handles a numeric menu item with previous and default values, formatting the current and previous
values into the item's text buffer
================
*/
static int MenuNumberWithOldAndDef(sMenuItem *pItem, eMenuCallReason reason)
{
    sMenuNumberWithOldAndDef *pInfo = pItem->pCallInfo;

    pItem->pText = pInfo->mn.pTextBuff;

    if (reason == MENU_CALL_ACTIVE) {
        MenuLeftRightProcess(&pInfo->mn, 0);
    }

    if (reason == MENU_CALL_SELECTED && pItem->pSubMenu == NULL && gpMenu->Item < gpMenu->pList->nItems - 1) {
        gpMenu->Item++;
    }

    sprintf(pItem->pText, pInfo->mn.pTextFormat, pInfo->mn.value, pInfo->oldvalue);

    return 0;
}

/*
================
MenuTextList

Handles a menu item that cycles through a table of strings one step per press, setting the item's
display text to the selected entry
================
*/
static int MenuTextList(sMenuItem *pItem, eMenuCallReason reason)
{
    sMenuNumber *pInfo = pItem->pCallInfo;

    if (reason == MENU_CALL_ACTIVE) {
        MenuLeftRightProcess(pInfo, 1);
    }

    if (reason == MENU_CALL_SELECTED && pItem->pSubMenu == NULL && gpMenu->Item < gpMenu->pList->nItems - 1) {
        gpMenu->Item++;
    }

    pItem->pText = ((char **) pInfo->pTextFormat)[pInfo->value];

    return 0;
}

float gTemp = 6.0f;
f32 gTempZoom = 6.0f;
f32 gVertAng = 0.0f;
f32 gMenuCarRot = 0.0f;
sVec3 gMenuCarPos = { 0.0f, -1.2f, 7.0f };

/*
================
MenuArcadeVehicleClass

Updates the vehicle selection menu item and game vehicle indices when the arcade vehicle class
changes, and sets up the preview projection and render state while rendering
================
*/
static int MenuArcadeVehicleClass(sMenuItem *pItem, eMenuCallReason reason)
{
    sVec3 poo;
    s32 player;
    int ret;

    ret = MenuTextList(pItem, reason);

    gMenuArcadeVehicleItems[1].pCallInfo = &gMenuArcadeVehicleSelect[gMenuArcadeVehicleClass.value];
    MenuTextList(&gMenuArcadeVehicleItems[1], MENU_CALL_INIT);

    switch (gMenuArcadeVehicleClass.value) {
    case 0:
        gGameVar.vehicle = GAME_VEHICLE_CLASS_4X4;
        break;
    case 1:
        gGameVar.vehicle = GAME_VEHICLE_CLASS_MOTORBIKE;
        break;
    case 2:
        gGameVar.vehicle = GAME_VEHICLE_CLASS_TRUCK;
        break;
    }

    gGameVar.vehicle += gMenuArcadeVehicleSelect[gMenuArcadeVehicleClass.value].value;
    gGameVar.playerVehicles[0] = gGameVar.vehicle;

    for (player = 0; player < 2; player++) {
        gVehicleSelect.currentType[player] = gMenuArcadeVehicleClass.value;
        gVehicleSelect.currentSelect[player][gVehicleSelect.currentType[player]] =
                gMenuArcadeVehicleSelect[gMenuArcadeVehicleClass.value].value;
    }

    // BUG: gpCameraPos keeps the address of a local. Nothing else sets it, and AlphaSortAddEntry measures distances from there
    Vec3_Set(&poo, 0.0f, 0.0f, 0.0f);
    gpCameraPos = &poo;

    if (reason == MENU_CALL_RENDER || reason == MENU_CALL_RENDER_ACTIVE) {
        sVec3 pos;    // unused in the original; the debug info lists it
        sMat33 mat;

        Mat33_SetRotXYZFloat(&mat, 0.0f, gMenuCarRot, 0.0f);
        gMenuCarRot += 0.01f;

        XProjection(60.0f, 1.25f, 0.01f, 20000.0f);

        XMatrixMode(X_VIEW);
        XLoadIdentity();

        XMatrixMode(X_MODEL);
        XLoadIdentity();

        XEnable(X_DEPTH_TEST);
        XDisable(X_CULL_FACE);
        XEnable(X_BLEND);

        XEnable(X_CULL_FACE);
        XDisable(X_DEPTH_TEST);
    }

    return ret;
}

/*
================
MenuArcadeVehicleSelect

Cycles the arcade vehicle selection, marks the menu unavailable if the vehicle resource is missing,
and clears or restores the track submenu when selected
================
*/
static int MenuArcadeVehicleSelect(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;
    static s32 oldVehicle = -1;

    ret = MenuTextList(pItem, reason);

    if (oldVehicle != gGameVar.vehicle) {
        if (!ResourceExists(gVehicleList[gGameVar.vehicle].pchrResName)) {
            gpMenu->unavailable = 1;
        } else {
            gpMenu->unavailable = 0;
        }
        oldVehicle = gGameVar.vehicle;
    }

    if (reason == MENU_CALL_SELECTED && pItem != NULL) {
        if (gpMenu->unavailable) {
            pItem->pSubMenu = NULL;
        } else {
            pItem->pSubMenu = &gMenuArcadeTrack;
        }
    }

    return ret;
}

sMenuNumberWithOldAndDef *PhysicsEditorSaveLoadList[256] = {
    &gMenuPhysicsEditorWeight, NULL, &gMenuPhysicsEditorWheels, &gaMenuPhysicsEditorDrive,
    &gaMenuPhysicsEditorSteer, &gaMenuPhysicsEditorBrake, &gMenuPhysicsEditorWidth, &gMenuPhysicsEditorHeight,
    &gMenuPhysicsEditorLength, gMenuBodyEditorXYZ, &gMenuBodyEditorXYZ[1], &gMenuBodyEditorXYZ[2],
    &gMenuPhysicsEditorAxleRatio, &gMenuGearsEditorCount, gMenuGearsEditorGears, &gMenuGearsEditorGears[1],
    &gMenuGearsEditorGears[2], &gMenuGearsEditorGears[3], &gMenuGearsEditorGears[4], &gMenuGearsEditorGears[5],
    &gMenuGearsEditorGears[6], &gMenuGearsEditorGears[7], &gMenuGearsEditorGears[8], &gMenuGearsEditorGears[9],
    &gMenuGearsEditorGears[10], &gMenuGearsEditorGears[11], &gMenuGearsEditorGears[12], &gMenuGearsEditorGears[13],
    &gMenuGearsEditorGears[14], &gMenuGearsEditorGears[15], &gMenuGearsEditorGears[16], gMenuCOGEditorXYZ,
    &gMenuCOGEditorXYZ[1], &gMenuCOGEditorXYZ[2], NULL, &gMenuPhysicsEditorBraking, gMenuCollisionEditorXYZ,
    &gMenuCollisionEditorXYZ[1], &gMenuCollisionEditorXYZ[2], &gMenuCollisionEditorXYZ[3],
    &gMenuCollisionEditorXYZ[4], &gMenuCollisionEditorXYZ[5], gMenuCollisionBox1EditorXYZ,
    &gMenuCollisionBox1EditorXYZ[1], &gMenuCollisionBox1EditorXYZ[2], &gMenuCollisionBox1EditorXYZ[3],
    &gMenuCollisionBox1EditorXYZ[4], &gMenuCollisionBox1EditorXYZ[5], gMenuCollisionBox2EditorXYZ,
    &gMenuCollisionBox2EditorXYZ[1], &gMenuCollisionBox2EditorXYZ[2], &gMenuCollisionBox2EditorXYZ[3],
    &gMenuCollisionBox2EditorXYZ[4], &gMenuCollisionBox2EditorXYZ[5], NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, gMenuHPEditorXYZ, &gMenuHPEditorXYZ[1], &gMenuHPEditorXYZ[2],
    &gMenuHPEditorXYZ[3], &gMenuHPEditorXYZ[4], &gMenuHPEditorXYZ[5], &gMenuHPEditorXYZ[6], &gMenuHPEditorXYZ[7],
    &gMenuHPEditorXYZ[8], &gMenuHPEditorXYZ[9], &gMenuHPEditorXYZ[10], &gMenuHPEditorXYZ[11],
    &gMenuHPEditorXYZ[12], &gMenuHPEditorXYZ[13], &gMenuHPEditorXYZ[14], &gMenuHPEditorXYZ[15],
    &gMenuHPEditorXYZ[16], gMenuSuspensionEditor2Text, &gMenuSuspensionEditor2Text[1],
    &gMenuSuspensionEditor2Text[2], &gMenuSuspensionEditor2Text[3], &gMenuSuspensionEditor2Text[4],
    &gMenuSuspensionEditor2Text[5], &gMenuSuspensionEditor2Text[6], gMenuSteeringEditorData,
    &gMenuSteeringEditorData[1], &gMenuSteeringEditorData[2], &gMenuSteeringEditorData[3],
    &gMenuSteeringEditorData[4], &gMenuSteeringEditorData[5], &gMenuSteeringEditorData[6],
    &gMenuSteeringEditorData[7], &gMenuSteeringEditorData[8], &gMenuSteeringEditorData[9],
    &gMenuSteeringEditorData[10], &gMenuSteeringEditorData[11], &gMenuSteeringEditorData[12],
    &gMenuSteeringEditorData[13], &gMenuGearsEditorGearUp, &gMenuGearsEditorGearDown, &gMenuGearsEditorGearDamage,
    &gMenuSuspensionEditor2Text[7], &gMenuSuspensionEditor2Text[8], &gMenuPhysicsAirResistance,
    &gMenuPhysicsBikeLean, gMenuSuspensionEditor3Text, &gMenuSuspensionEditor3Text[1],
    &gMenuSuspensionEditor3Text[2], &gMenuSuspensionEditor3Text[3], &gMenuSuspensionEditor3Text[4],
    &gMenuSuspensionEditor3Text[5], &gMenuSuspensionEditor3Text[6], &gMenuSuspensionEditor3Text[7],
    &gMenuSuspensionEditor3Text[8], &gMenuSuspensionEditor3Text[9], gMenuFrictionEditorParams,
    &gMenuFrictionEditorParams[1], &gMenuFrictionEditorParams[2], &gMenuFrictionEditorParams[3],
    &gMenuFrictionEditorParams[4], &gMenuFrictionEditorParams[5], &gMenuFrictionEditorParams[6],
    &gMenuFrictionEditorParams[7], &gMenuPhysicsEditorTopSpeed, &gMenuPhysicsEditorTopReverseSpeed
};
sVehicle *pPlayer = NULL;

/*
================
Menu2PhysicsScaleWithDef

Converts a physics editor menu entry's value to a float divided by fScale and writes it to pF
================
*/
void Menu2PhysicsScaleWithDef(sMenuNumberWithOldAndDef *pM, f32 *pF, f32 fScale)
{
    f32 fVal;

    fVal = pM->mn.value;
    fVal /= fScale;
    *pF = fVal;
}

/*
================
SwapBytes

Swaps the two bytes at offsets b0 and b1 in pBytes
================
*/
void SwapBytes(u8 *pBytes, u8 b0, u8 b1)
{
    u8 temp;    // our name

    temp = pBytes[b0];
    pBytes[b0] = pBytes[b1];
    pBytes[b1] = temp;
}

/*
================
EndianFixU32

Returns a 32-bit value unchanged
================
*/
u32 EndianFixU32(u32 value)
{
    return value;
}

/*
================
EndianFixU16

Returns a 16-bit value zero-extended to 32 bits unchanged
================
*/
u32 EndianFixU16(u16 value)
{
    return value;
}

/*
================
CollateMenuToPhysics

Converts six millimetre box-extent menu entries into half-extents and a centre offset relative to
the vehicle's centre of gravity
================
*/
void CollateMenuToPhysics(sMenuNumberWithOldAndDef *pM, sVec3 *pH, sVec3 *pV, sVehicle *pVehicle)
{
    sVec3 min;
    sVec3 max;

    min.x = -(f32) pM[0].mn.value / 1000.0f;
    max.x = pM[1].mn.value / 1000.0f;
    min.y = -(f32) pM[2].mn.value / 1000.0f;
    max.y = pM[3].mn.value / 1000.0f;
    min.z = -(f32) pM[4].mn.value / 1000.0f;
    max.z = pM[5].mn.value / 1000.0f;

    Vec3_Sub(pH, &max, &min);
    Vec3_Scale(pH, 0.5f);

    Vec3_Add(pV, &max, &min);
    Vec3_Scale(pV, 0.5f);
    Vec3_SubEq(pV, &pVehicle->vehPhysics.vCofG);
}

u32 all_phy_data_loaded = 0;

/*
================
LoadAllVehiclePhysicsSpec

Loads every vehicle's .phy specification file from \physics\ into all_phy_data and marks the cache loaded
================
*/
void LoadAllVehiclePhysicsSpec(void)
{
    u8 path[64];
    sFMFile *pFile = NULL;
    int vn;
    int i;

    for (vn = 0; vn < 18; vn++) {
        char *pchrResName = gVehicleList[vn].pchrResName;
        u32 *pData = all_phy_data[vn];    // our name

        strcpy((char *) path, "\\physics\\");

        i = strlen(pchrResName);
        i -= 4;
        if (i > 8) {
            i = 8;
        }
        strncat((char *) path, pchrResName, i);

        strcat((char *) path, ".phy");

        memset(pData, 0, sizeof(all_phy_data[vn]));

        FMOpen(&pFile, (char *) path, FM_PERMISSION_READ_ONLY);

        FMRead(pFile, pData, sizeof(all_phy_data[vn]));

        FMClose(&pFile);
    }

    all_phy_data_loaded = 1;
}

/*
================
LoadCurrentVehiclePhysicsSpec

Sets up a vehicle's physics from the editor's entries. val says where the entries get their values from first: 0 nowhere, 1 the vehicle's file on the
PC, 2 its file on the disc, 3 the data of all vehicles (or the disc if these aren't loaded), 4 what MenuPhysicsTempSaveCurrentMenuCar kept. For a
vehicle that isn't the player's the player's entries come back at the end
================
*/
void LoadCurrentVehiclePhysicsSpec(sVehicle *pVehicle, u32 val)
{
    u32 i;
    u8 path[64];
    sFMFile *pFile = NULL;
    u32 uef;

    if (val == 3 && !all_phy_data_loaded) {
        val = 2;
    }

    if (val) {
        if (val == 1) {
            strcpy((char *) path, "x:\\dvd\\physics\\");
        } else if (val != 3) {
            strcpy((char *) path, "\\physics\\");
        }

        if (val != 3) {
            i = strlen(pVehicle->pchrResName);
            i -= 4;
            if (i > 8) {
                i = 8;
            }
            strncat((char *) path, pVehicle->pchrResName, i);

            strcat((char *) path, ".phy");
        }

        memset(data, 0, sizeof(data));

        if (val == 1) {
            PCFileLoadData((char *) path, data, sizeof(data));
        } else if (val == 2) {
            FMOpen(&pFile, (char *) path, FM_PERMISSION_READ_ONLY);

            FMRead(pFile, data, sizeof(data));

            FMClose(&pFile);
        } else if (val == 3) {
            memcpy(data, all_phy_data[pVehicle->modelIdx], sizeof(data));
        } else if (val == 4) {
            memcpy(data, TempSaveVehicle, sizeof(data));
        }

        if (pVehicle->controlMode != VEHICLE_CONTROL_PLAYER) {
            MenuPhysicsTempSaveCurrentMenuCar();
        } else {
            pPlayer = pVehicle;
        }

        for (i = 0; i < 256; i++) {
            if (PhysicsEditorSaveLoadList[i]) {
                uef = EndianFixU32(data[i]);

                if (uef != 0x7F7F7F7F) {
                    PhysicsEditorSaveLoadList[i]->mn.value = uef;
                } else {
                    PhysicsEditorSaveLoadList[i]->mn.value = PhysicsEditorSaveLoadList[i]->def;
                }
                if (val) {
                    PhysicsEditorSaveLoadList[i]->oldvalue = PhysicsEditorSaveLoadList[i]->mn.value;
                }
            } else {
                data[i] = 0x7F7F7F7F;
            }
        }
    }

    pVehicle->vehPhysics.Body.fMass = gMenuPhysicsEditorWeight.mn.value;

    pVehicle->vehPhysics.noOfWheels = gMenuPhysicsEditorWheels.mn.value;

    pVehicle->vehPhysics.nWheelDrive = gaMenuPhysicsEditorDrive.mn.value;
    pVehicle->vehPhysics.nSteer = gaMenuPhysicsEditorSteer.mn.value;
    pVehicle->vehPhysics.nBrake = gaMenuPhysicsEditorBrake.mn.value;

    pVehicle->vehPhysics.Body.vDimension.x = gMenuPhysicsEditorWidth.mn.value / 1000.0f;
    pVehicle->vehPhysics.Body.vDimension.y = gMenuPhysicsEditorHeight.mn.value / 1000.0f;
    pVehicle->vehPhysics.Body.vDimension.z = gMenuPhysicsEditorLength.mn.value / 1000.0f;

    pVehicle->vehPhysics.vCofR.x = gMenuBodyEditorXYZ[0].mn.value / 1000.0f;
    pVehicle->vehPhysics.vCofR.y = gMenuBodyEditorXYZ[1].mn.value / 1000.0f;
    pVehicle->vehPhysics.vCofR.z = gMenuBodyEditorXYZ[2].mn.value / 1000.0f;

    pVehicle->vehPhysics.vCofG.x = gMenuCOGEditorXYZ[0].mn.value / 1000.0f;
    pVehicle->vehPhysics.vCofG.y = gMenuCOGEditorXYZ[1].mn.value / 1000.0f;
    pVehicle->vehPhysics.vCofG.z = gMenuCOGEditorXYZ[2].mn.value / 1000.0f;

    pVehicle->vehPhysics.rearaxleratio = gMenuPhysicsEditorAxleRatio.mn.value / 100.0f;

    pVehicle->vehPhysics.gearcount = gMenuGearsEditorCount.mn.value + 1;

    for (i = 0; i < 17; i++) {
        pVehicle->vehPhysics.gears[i] = gMenuGearsEditorGears[i].mn.value / 100.0f;
    }

    for (i = 0; i < 16; i++) {
        pVehicle->vehPhysics.engine.fHPcurve[i] = gMenuHPEditorXYZ[i].mn.value;
    }
    pVehicle->vehPhysics.gearFxCount = pVehicle->vehPhysics.revFxCount = 0;
    pVehicle->vehPhysics.engine.fEfficiency = gMenuHPEditorXYZ[i].mn.value / 100.0f;

    pVehicle->vehPhysics.braking = gMenuPhysicsEditorBraking.mn.value;
    pVehicle->vehPhysics.gearcount = gMenuGearsEditorCount.mn.value + 1;    // a second time
    Vec3_Sub(&pVehicle->vehPhysics.vCR, &pVehicle->vehPhysics.vCofR, &pVehicle->vehPhysics.vCofG);

    CollateMenuToPhysics(gMenuCollisionEditorXYZ, &pVehicle->vehPhysics.vBBoxH, &pVehicle->vehPhysics.vBBoxV, pVehicle);
    CollateMenuToPhysics(gMenuCollisionBox1EditorXYZ, &pVehicle->vehPhysics.vBoxH[0], &pVehicle->vehPhysics.vBoxV[0], pVehicle);
    CollateMenuToPhysics(gMenuCollisionBox2EditorXYZ, &pVehicle->vehPhysics.vBoxH[1], &pVehicle->vehPhysics.vBoxV[1], pVehicle);

    Menu2PhysicsScaleWithDef(&gMenuSteeringEditorData[0], &pVehicle->vehPhysics.steering, 1.0f);
    Menu2PhysicsScaleWithDef(&gMenuSteeringEditorData[1], &pVehicle->vehPhysics.filter.primary, 10000.0f);
    Menu2PhysicsScaleWithDef(&gMenuSteeringEditorData[2], &pVehicle->vehPhysics.filter.secondary, 10000.0f);
    Menu2PhysicsScaleWithDef(&gMenuSteeringEditorData[3], &pVehicle->vehPhysics.filter.central, 10.0f);
    for (i = 0; i < 10; i++) {
        Menu2PhysicsScaleWithDef(&gMenuSteeringEditorData[i + 4], &pVehicle->vehPhysics.fSpeed2SteerCap[i], 1.0f);
    }
    Menu2PhysicsScaleWithDef(&gMenuGearsEditorGearUp, &pVehicle->vehPhysics.engine.fGearUp, 1.0f);
    Menu2PhysicsScaleWithDef(&gMenuGearsEditorGearDown, &pVehicle->vehPhysics.engine.fGearDown, 1.0f);
    Menu2PhysicsScaleWithDef(&gMenuGearsEditorGearDamage, &pVehicle->vehPhysics.engine.fGearDamage, 1.0f);

    Menu2PhysicsScaleWithDef(&gMenuPhysicsAirResistance, &pVehicle->vehPhysics.Body.fAirResistance, 100.0f);
    Menu2PhysicsScaleWithDef(&gMenuPhysicsBikeLean, &pVehicle->vehPhysics.fBikeLeanForce, 1.0f);

    Menu2PhysicsUpdate(pVehicle);

    for (i = 0; i < 4; i++) {
        Menu2PhysicsScaleWithDef(&gMenuFrictionEditorParams[i * 2], &pVehicle->vehPhysics.wheel[i].fGrip, 100.0f);
        Menu2PhysicsScaleWithDef(&gMenuFrictionEditorParams[i * 2 + 1], &pVehicle->vehPhysics.wheel[i].fInertia, 1.0f);
    }

    // the menu has miles per hour
    Menu2PhysicsScaleWithDef(&gMenuPhysicsEditorTopSpeed, &pVehicle->vehPhysics.fTopSpeed, 3.6f / 1.6093f);
    Menu2PhysicsScaleWithDef(&gMenuPhysicsEditorTopReverseSpeed, &pVehicle->vehPhysics.fTopReverseSpeed, 3.6f / 1.6093f);

    CarPhysicsConfigure(&pVehicle->vehPhysics);

    gNormalGravity = gMenuPhysicsNormalGravityPercent.mn.value / 100.0f * 9.80665f;
    gFlightGravity = gMenuPhysicsFlightGravityPercent.mn.value / 100.0f * 9.80665f;

    if (gMaterialToggle.value) {
        gDakColVar.materialOveride = gVehicleVar.Vehicle[0].vehPhysics.wheel[0].MaterialType;
    } else {
        gDakColVar.materialOveride = -1;
    }

    if (pVehicle->controlMode != VEHICLE_CONTROL_PLAYER) {
        if (pPlayer) {
            // what MenuPhysicsTempSaveCurrentMenuCar kept
            LoadCurrentVehiclePhysicsSpec(pPlayer, 4);
        }
    }
}

/*
================
MenuPhysicsTempSaveCurrentMenuCar

Copies the values of the physics editor's entries into TempSaveVehicle, and 0x7F7F7F7F for the entries that don't exist
================
*/
void MenuPhysicsTempSaveCurrentMenuCar(void)
{
    u32 i;

    for (i = 0; i < 256; i++) {
        if (PhysicsEditorSaveLoadList[i]) {
            TempSaveVehicle[i] = EndianFixU32(PhysicsEditorSaveLoadList[i]->mn.value);
        } else {
            TempSaveVehicle[i] = 0x7F7F7F7F;
        }
    }
}

/*
================
MenuPhysicsEditorLoad

Loads the vehicle's file on the PC when selected, and applies the editor's values once more when the menu closes
================
*/
static int MenuPhysicsEditorLoad(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        LoadCurrentVehiclePhysicsSpec(gVehicleVar.pVehicle, 1);
    }

    if (reason == MENU_CALL_TERM) {
        LoadCurrentVehiclePhysicsSpec(gVehicleVar.pVehicle, 0);
    }

    return 0;
}

/*
================
MenuPhysicsEditorSave

Writes the values of the physics editor to the vehicle's .phy file on the PC, and keeps them as the previous values
================
*/
static int MenuPhysicsEditorSave(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        u32 data[256];
        u32 i;
        u8 path[64];

        for (i = 0; i < 256; i++) {
            if (PhysicsEditorSaveLoadList[i]) {
                data[i] = EndianFixU32(PhysicsEditorSaveLoadList[i]->mn.value);
                PhysicsEditorSaveLoadList[i]->oldvalue = PhysicsEditorSaveLoadList[i]->mn.value;
            } else {
                data[i] = 0x7F7F7F7F;
            }
        }

        strcpy((char *) path, "x:\\dvd\\physics\\");

        i = strlen(gVehicleVar.pVehicle->pchrResName);
        i -= 4;
        if (i > 8) {
            i = 8;
        }
        strncat((char *) path, gVehicleVar.pVehicle->pchrResName, i);

        strcat((char *) path, ".phy");

        PCFileSaveData((char *) path, data, sizeof(data));
    }

    return 0;
}

/*
================
MenuSuspension

Syncs the selected arcade vehicle index and, while rendering, runs editor controls and records the
extra render mode from the menu item's call info
================
*/
static int MenuSuspension(sMenuItem *pItem, eMenuCallReason reason)
{
    switch (gMenuArcadeVehicleClass.value) {
    case 0:
        gGameVar.vehicle = GAME_VEHICLE_CLASS_4X4;
        break;
    case 1:
        gGameVar.vehicle = GAME_VEHICLE_CLASS_MOTORBIKE;
        break;
    case 2:
        gGameVar.vehicle = GAME_VEHICLE_CLASS_TRUCK;
        break;
    }

    gGameVar.vehicle += gMenuArcadeVehicleSelect[gMenuArcadeVehicleClass.value].value;

    if (reason == MENU_CALL_RENDER || reason == MENU_CALL_RENDER_ACTIVE) {
        EditorControlProcess();
        gMenuExtraRender = (u32) pItem->pCallInfo;
    }

    return 0;
}

/*
================
RenderPhysicsEditorBox

Draws a box round the origin. x, y and z are its sizes to the negative sides, xx, yy and zz those to the positive ones. The sides at xx and -x have
half the brightness, top and bottom a quarter
================
*/
void RenderPhysicsEditorBox(f32 x, f32 xx, f32 y, f32 yy, f32 z, f32 zz, u8 R, u8 G, u8 B, u8 A)
{
    XBlendFunc(0, X_BLEND_NONE);
    XDisable(X_BLEND);
    XEnable(X_TEXTURE_PASS_0);

    XBegin(X_TRIANGLES);

    // back and front
    XColor(R, G, B, A);
    XVertex(-x, yy, -z);
    XVertex(xx, yy, -z);
    XVertex(-x, -y, -z);

    XVertex(-x, -y, -z);
    XVertex(xx, yy, -z);
    XVertex(xx, -y, -z);

    XVertex(-x, -y, zz);
    XVertex(xx, -y, zz);
    XVertex(xx, yy, zz);

    XVertex(-x, yy, zz);
    XVertex(-x, -y, zz);
    XVertex(xx, yy, zz);

    // right and left
    XColor(R >> 1, G >> 1, B >> 1, A);
    XVertex(xx, yy, -z);
    XVertex(xx, yy, zz);
    XVertex(xx, -y, -z);

    XVertex(xx, -y, zz);
    XVertex(xx, -y, -z);
    XVertex(xx, yy, zz);

    XVertex(-x, yy, -z);
    XVertex(-x, -y, -z);
    XVertex(-x, yy, zz);

    XVertex(-x, -y, zz);
    XVertex(-x, yy, zz);
    XVertex(-x, -y, -z);

    // top and bottom
    XColor(R >> 2, G >> 2, B >> 2, A);
    XVertex(xx, yy, -z);
    XVertex(-x, yy, -z);
    XVertex(xx, yy, zz);

    XVertex(xx, yy, zz);
    XVertex(-x, yy, -z);
    XVertex(-x, yy, zz);

    XVertex(xx, -y, -z);
    XVertex(xx, -y, zz);
    XVertex(-x, -y, -z);

    XVertex(xx, -y, zz);
    XVertex(-x, -y, zz);
    XVertex(-x, -y, -z);

    XEnd();

    XDisable(X_TEXTURE_PASS_0);
}

/*
================
DebugLine

Draws a coloured 3D debug line between two points as a thin two-triangle ribbon
================
*/
void DebugLine(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2, u8 r, u8 g, u8 b)
{
    f32 dx;
    f32 dy;
    u8 a;

    dx = x2 - x1;
    dy = y2 - y1;
    if (fabsf(dy) < fabsf(dx)) {
        dx = 0.0f;
        dy = 0.05f;
    } else {
        dx = 0.05f;
        dy = 0.0f;
    }

    a = 255;

    XEnable(X_TEXTURE_PASS_0);
    XBlendFunc(0, X_BLEND_NONE);
    XDisable(X_BLEND);

    XBegin(X_TRIANGLES);
    XColor(r, g, b, a);
    XVertex(x1 + dx, y1 + dy, z1);
    XColor(r, g, b, a);
    XVertex(x1 - dx, y1 - dy, z1);
    XColor(r, g, b, a);
    XVertex(x2 + dx, y2 + dy, z2);
    XColor(r, g, b, a);
    XVertex(x2 + dx, y2 + dy, z2);
    XColor(r, g, b, a);
    XVertex(x2 - dx, y2 - dy, z2);
    XColor(r, g, b, a);
    XVertex(x1 - dx, y1 - dy, z1);
    XEnd();

    XDisable(X_TEXTURE_PASS_0);
}

/*
================
Menu2PhysicsUpdate

Applies the suspension and body-roll editor values to a vehicle's physics and resets its suspension
springs
================
*/
void Menu2PhysicsUpdate(sVehicle *pVehicle)
{
    Menu2PhysicsScaleWithDef(&gMenuSuspensionEditor3Text[0], &pVehicle->vehPhysics.susKS, 1.0f);
    Menu2PhysicsScaleWithDef(&gMenuSuspensionEditor3Text[1], &pVehicle->vehPhysics.susKD, 1.0f);
    Menu2PhysicsScaleWithDef(&gMenuSuspensionEditor3Text[2], &pVehicle->vehPhysics.fSusLength, 100.0f);
    Menu2PhysicsScaleWithDef(&gMenuSuspensionEditor3Text[3], &pVehicle->vehPhysics.fBodyRenderHeight, 100.0f);
    Menu2PhysicsScaleWithDef(&gMenuSuspensionEditor3Text[4], &pVehicle->vehPhysics.fSuspensionRenderHeight, 100.0f);

    Menu2PhysicsScaleWithDef(&gMenuSuspensionEditor3Text[5], &pVehicle->vehPhysics.bodyRollCK, 1000.0f);
    Menu2PhysicsScaleWithDef(&gMenuSuspensionEditor3Text[6], &pVehicle->vehPhysics.bodyRollCS, 1.0f);
    Menu2PhysicsScaleWithDef(&gMenuSuspensionEditor3Text[7], &pVehicle->vehPhysics.bodyRollCD, 10.0f);
    Menu2PhysicsScaleWithDef(&gMenuSuspensionEditor3Text[8], &pVehicle->vehPhysics.bodyRollTiltScale, 100.0f);
    Menu2PhysicsScaleWithDef(&gMenuSuspensionEditor3Text[9], &pVehicle->vehPhysics.bodyRollRollScale, 100.0f);

    SpringSuspensionResets(&pVehicle->vehPhysics, 6, pVehicle->vehPhysics.susKS, pVehicle->vehPhysics.susKD);
}

/*
================
RenderCollisionBoxAndSpheres

Rebuilds the player vehicle's collision boxes and body spheres from the physics editor and draws them in world space
================
*/
static void RenderCollisionBoxAndSpheres(void)
{
    sVec3 vBoxH[2];
    sVec3 vBoxV[2];
    sDakColSphere sphereList[26];
    sVec3 topMin;
    sVec3 topMax;
    sVec3 botMin;
    sVec3 botMax;
    sVehicle *pV;
    sVec3 pos;
    int i;
    int n;

    pV = gVehicleVar.pVehicle;

    CollateMenuToPhysics(gMenuCollisionBox1EditorXYZ, &vBoxH[0], &vBoxV[0], pV);
    CollateMenuToPhysics(gMenuCollisionBox2EditorXYZ, &vBoxH[1], &vBoxV[1], pV);

    Vec3_Sub(&topMin, &vBoxV[0], &vBoxH[0]);
    Vec3_Add(&topMax, &vBoxV[0], &vBoxH[0]);
    Vec3_Sub(&botMin, &vBoxV[1], &vBoxH[1]);
    Vec3_Add(&botMax, &vBoxV[1], &vBoxH[1]);

    n = CarPhysicsInitBodySpheres(&pV->vehPhysics, sphereList, 26, &topMin, &topMax, &botMin, &botMax);

    DbgRenderSetLineZTest(true);
    DbgRenderSetLineAlpha(true);

    DbgRenderDrawBox(&topMin, &topMax, &pV->vehPhysics.Body.vPosition, &pV->vehPhysics.Body.mOrientation, 128, 16, 16);
    DbgRenderDrawBox(&botMin, &botMax, &pV->vehPhysics.Body.vPosition, &pV->vehPhysics.Body.mOrientation, 128, 16, 16);

    XBlendFunc(0, X_BLEND_ADDITIVE);
    XEnable(X_TEXTURE_PASS_0);
    XEnable(X_BLEND);
    XEnable(X_DEPTH_TEST);
    XSetTexture(0, NULL);

    for (i = 0; i < n; i++) {
        Vec3_MulMat(&pos, &sphereList[i].pos, &pV->vehPhysics.Body.mOrientation);
        Vec3_AddEq(&pos, &pV->vehPhysics.Body.vPosition);
        DbgRenderSphere(&pos, sphereList[i].r, false, 0, 128, 0);
    }
}

/*
================
MenuCOGRender

Updates the player vehicle from the active physics editor page and draws its overlay, boxes or power and torque curves
================
*/
void MenuCOGRender(void)
{
    f32 x;
    f32 y;
    f32 z;
    f32 xx;
    f32 yy;
    f32 zz;
    s32 i;

    if (gMenuExtraRender) {
        sVec3 cgPos;

        Vec3_MulMat(&cgPos, &gVehicleVar.pVehicle->vehPhysics.vCR, &gVehicleVar.pVehicle->vehPhysics.Body.mOrientation);
        Vec3_AddEq(&cgPos, &gVehicleVar.pVehicle->vehPhysics.Body.vPosition);
        SkeletonUpdate(gVehicleVar.pVehicle->pSkelCurrent, &cgPos, &gVehicleVar.pVehicle->vehPhysics.Body.mOrientation);

        XMatrixMode(X_MODEL);
        XLoadIdentity();
        XTranslate(gVehicleVar.pVehicle->vehPhysics.Body.vPosition.x,
                gVehicleVar.pVehicle->vehPhysics.Body.vPosition.y,
                gVehicleVar.pVehicle->vehPhysics.Body.vPosition.z);
        XMultMatrix33(&gVehicleVar.pVehicle->vehPhysics.Body.mOrientation);
        XTranslate(-gVehicleVar.pVehicle->vehPhysics.vCofG.x,
                -gVehicleVar.pVehicle->vehPhysics.vCofG.y,
                -gVehicleVar.pVehicle->vehPhysics.vCofG.z);
    }

    if (gMenuExtraRender == 1) {
        Menu2PhysicsUpdate(gVehicleVar.pVehicle);
    }

    if (gMenuExtraRender == 3) {
        x = gMenuCOGEditorXYZ[0].mn.value / 1000.0f;
        y = gMenuCOGEditorXYZ[1].mn.value / 1000.0f;
        z = gMenuCOGEditorXYZ[2].mn.value / 1000.0f;

        gVehicleVar.pVehicle->vehPhysics.vCofG.x = x;
        gVehicleVar.pVehicle->vehPhysics.vCofG.y = y;
        gVehicleVar.pVehicle->vehPhysics.vCofG.z = z;

        Vec3_Sub(&gVehicleVar.pVehicle->vehPhysics.vCR, &gVehicleVar.pVehicle->vehPhysics.vCofR,
                &gVehicleVar.pVehicle->vehPhysics.vCofG);

        XEnable(X_TEXTURE_PASS_0);
        XDisable(X_DEPTH_TEST);

        DebugLine(x + -0.2f, y, z, x + 0.2f, y, z, 0, 0, 255);
        DebugLine(x, y + -0.2f, z, x, y + 0.2f, z, 0, 0, 255);
        DebugLine(x, y, z + -0.2f, x, y, z + 0.2f, 0, 0, 255);
        XEnable(X_DEPTH_TEST);

        DebugLine(x + -5.0f, y, z, x + -0.2f, y, z, 255, 0, 255);
        DebugLine(x + 0.2f, y, z, x + 5.0f, y, z, 255, 0, 255);
        DebugLine(x, y + -5.0f, z, x, y + -0.2f, z, 255, 0, 255);
        DebugLine(x, y + 0.2f, z, x, y + 5.0f, z, 255, 0, 255);
        DebugLine(x, y, z + -5.0f, x, y, z + -0.2f, 255, 0, 255);
        DebugLine(x, y, z + 0.2f, x, y, z + 5.0f, 255, 0, 255);

        XDisable(X_TEXTURE_PASS_0);
    } else if (gMenuExtraRender == 4) {
        x = gMenuPhysicsEditorWidth.mn.value / 2000.0f;
        y = gMenuPhysicsEditorHeight.mn.value / 2000.0f;
        z = gMenuPhysicsEditorLength.mn.value / 2000.0f;
        xx = gMenuBodyEditorXYZ[0].mn.value / 1000.0f;
        yy = gMenuBodyEditorXYZ[1].mn.value / 1000.0f;
        zz = gMenuBodyEditorXYZ[2].mn.value / 1000.0f;

        gVehicleVar.pVehicle->vehPhysics.vCofR.x = xx;
        gVehicleVar.pVehicle->vehPhysics.vCofR.y = yy;
        gVehicleVar.pVehicle->vehPhysics.vCofR.z = zz;

        Vec3_Sub(&gVehicleVar.pVehicle->vehPhysics.vCR, &gVehicleVar.pVehicle->vehPhysics.vCofR,
                &gVehicleVar.pVehicle->vehPhysics.vCofG);

        RenderPhysicsEditorBox(x, x, y, y, z, z, 255, 255, 0, 255);
    } else if (gMenuExtraRender == 5) {
        x = gMenuCollisionEditorXYZ[0].mn.value / 1000.0f;
        xx = gMenuCollisionEditorXYZ[1].mn.value / 1000.0f;
        y = gMenuCollisionEditorXYZ[2].mn.value / 1000.0f;
        yy = gMenuCollisionEditorXYZ[3].mn.value / 1000.0f;
        z = gMenuCollisionEditorXYZ[4].mn.value / 1000.0f;
        zz = gMenuCollisionEditorXYZ[5].mn.value / 1000.0f;

        RenderPhysicsEditorBox(x, xx, y, yy, z, zz, 255, 0, 0, 128);
    } else if (gMenuExtraRender == 6) {
        RenderCollisionBoxAndSpheres();

        if ((gGameVar.time & 0x3FFFFF) <= 399999) {
            XEnable(X_DEPTH_TEST);
            x = gMenuCollisionBox1EditorXYZ[0].mn.value / 1000.0f;
            xx = gMenuCollisionBox1EditorXYZ[1].mn.value / 1000.0f;
            y = gMenuCollisionBox1EditorXYZ[2].mn.value / 1000.0f;
            yy = gMenuCollisionBox1EditorXYZ[3].mn.value / 1000.0f;
            z = gMenuCollisionBox1EditorXYZ[4].mn.value / 1000.0f;
            zz = gMenuCollisionBox1EditorXYZ[5].mn.value / 1000.0f;
            RenderPhysicsEditorBox(x, xx, y, yy, z, zz, 0, 255, 255, 128);

            x = gMenuCollisionBox2EditorXYZ[0].mn.value / 1000.0f;
            xx = gMenuCollisionBox2EditorXYZ[1].mn.value / 1000.0f;
            y = gMenuCollisionBox2EditorXYZ[2].mn.value / 1000.0f;
            yy = gMenuCollisionBox2EditorXYZ[3].mn.value / 1000.0f;
            z = gMenuCollisionBox2EditorXYZ[4].mn.value / 1000.0f;
            zz = gMenuCollisionBox2EditorXYZ[5].mn.value / 1000.0f;
            RenderPhysicsEditorBox(x, xx, y, yy, z, zz, 0, 0, 255, 128);
        }
    }

    if (gMenuExtraRender == 7) {
        XDisable(X_DEPTH_TEST);

        for (i = 0; i < 16; i++) {
            gVehicleVar.pVehicle->vehPhysics.engine.fHPcurve[i] = gMenuHPEditorXYZ[i].mn.value;
        }

        XEnable(X_TEXTURE_PASS_0);
        for (i = 0; i < 16; i++) {
            DebugLine(i - 8, 0.0f, 0.0f, i + 1 - 8, 0.0f, 0.0f, 255, 255, 255);
            DebugLine(i - 8, 0.0f, 0.0f, i - 8, 7.0f, 0.0f, 64, 64, 64);
        }

        for (i = 0; i < 30; i++) {
            DebugLine(-8.0f, i * 0.2f, 0.0f, -8.0f, (i + 1) * 0.2f, 0.0f, 255, 255, 255);
            DebugLine(-8.0f, i * 0.2f, 0.0f, 8.0f, i * 0.2f, 0.0f, 64, 64, 64);
        }

        for (i = 0; i < 28; i++) {
            y = RPM2Power(&gVehicleVar.pVehicle->vehPhysics, i * 500.0f);
            z = RPM2Power(&gVehicleVar.pVehicle->vehPhysics, (i + 1) * 500.0f);
            DebugLine(i * 0.5f - 8.0f, y / 100.0f, 0.0f, i * 0.5f + 0.5f - 8.0f, z / 100.0f, 0.0f, 255, 0, 0);

            y = Power2Torque(y, i * 500.0f);
            z = Power2Torque(z, (i + 1) * 500.0f);
            DebugLine(i * 0.5f - 8.0f, y / 100.0f, 0.0f, i * 0.5f + 0.5f - 8.0f, z / 100.0f, 0.0f, 255, 255, 0);
        }

        XDisable(X_TEXTURE_PASS_0);
        XEnable(X_DEPTH_TEST);
    }
}

/*
================
MenuCameraEditorViewDistance

Updates the world view distance from the camera editor menu item when active
================
*/
static int MenuCameraEditorViewDistance(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;

    ret = MenuNumber(pItem, reason);

    if (reason == MENU_CALL_ACTIVE) {
        gWorldVar.viewDistance = gMenuCameraEditorViewDistance.value;
    }

    return ret;
}

/*
================
MenuFlowRate1

Updates the first water flow speed from the camera editor menu item when active
================
*/
static int MenuFlowRate1(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;

    ret = MenuNumber(pItem, reason);

    if (reason == MENU_CALL_ACTIVE) {
        gWorldVar.waterFlow01 = gMenuWaterFlowSpeed1.value / 1000000.0f;
    }

    return ret;
}

/*
================
MenuFlowRate2

Updates the second water flow speed from the camera editor menu item when active
================
*/
static int MenuFlowRate2(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;

    ret = MenuNumber(pItem, reason);

    if (reason == MENU_CALL_ACTIVE) {
        gWorldVar.waterFlow02 = gMenuWaterFlowSpeed2.value / 1000000.0f;
    }

    return ret;
}

/*
================
MenuFlowWobble

Updates the wobble of the water from the camera editor menu item when active
================
*/
static int MenuFlowWobble(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;

    ret = MenuNumber(pItem, reason);

    if (reason == MENU_CALL_ACTIVE) {
        gWorldVar.waterWobble = gMenuWaterFlowWobble.value / 1000.0f;
    }

    return ret;
}

/*
================
MenuCameraSave

Writes the vehicle's camera parameters to its .cam file on the PC when selected
================
*/
static int MenuCameraSave(sMenuItem *pItem, eMenuCallReason reason)
{
    sVehicle *pVeh = gVehicleVar.pVehicle;
    s32 i;
    u32 *pData;
    char fileName[128];

    if (reason == MENU_CALL_SELECTED) {
        char path[256];

        {
            char *pC;

            strcpy(path, "physics\\");
            strcpy(fileName, pVeh->pchrResName);

            pC = strstr(fileName, ".");
            if (pC) {
                *pC = '\0';
                strcat(fileName, ".cam");
                strcat(path, fileName);
            } else {
                strcat(path, "unknown.cam");
            }
        }

        pData = (u32 *) pVeh->pCameraParams;

        for (i = 0; i < sizeof(sCameraParams) / sizeof(u32); i++) {
            camData[i] = EndianFixU32(*pData++);
        }

        PCFileSaveData(path, camData, sizeof(camData));
    }

    return 0;
}

/*
================
MenuCameraLoad

Loads the vehicle's .cam file when selected, and fills the entries of the editors for the bonnet and the chase cameras
================
*/
static int MenuCameraLoad(sMenuItem *pItem, eMenuCallReason reason)
{
    sVehicle *pVeh = gVehicleVar.pVehicle;
    s32 i;
    u32 *pData;
    char fileName[128];
    sFMFile *pFile = NULL;

    if (reason == MENU_CALL_SELECTED) {
        char path[256];

        {
            char *pC;

            strcpy(path, "physics\\");
            strcpy(fileName, pVeh->pchrResName);

            pC = strstr(fileName, ".");
            if (pC) {
                *pC = 0;
                strcat(fileName, ".cam");
                strcat(path, fileName);
            }
        }

        FMOpen(&pFile, path, FM_PERMISSION_READ_ONLY);

        // BUG: reads into data, but what goes into the parameters below is camData
        if (!FMRead(pFile, data, sizeof(data))) {
            DebugPrintf(0x100000, "Error loading camera file\n");
        }
        FMClose(&pFile);

        pData = (u32 *) pVeh->pCameraParams;

        for (i = 0; i < sizeof(sCameraParams) / sizeof(u32); i++) {
            *pData++ = EndianFixU32(camData[i]);
        }

        for (i = 0; i < 4; i++) {
            gMenuBonnetParams[i * 5 + 0].mn.value = pVeh->pCameraParams->fixedParams[i].bonCamPos.x * 1000.0f;
            gMenuBonnetParams[i * 5 + 1].mn.value = pVeh->pCameraParams->fixedParams[i].bonCamPos.y * 1000.0f;
            gMenuBonnetParams[i * 5 + 2].mn.value = pVeh->pCameraParams->fixedParams[i].bonCamPos.z * 1000.0f;
            gMenuBonnetParams[i * 5 + 3].mn.value = pVeh->pCameraParams->fixedParams[i].bonCamAngs.x / ONE_DEGREE;
            gMenuBonnetParams[i * 5 + 4].mn.value = pVeh->pCameraParams->fixedParams[i].fov;
        }

        for (i = 0; i < 3; i++) {
            gMenuChaseParams[i * 9 + 0].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleChaseOffset.x * 1000.0f;
            gMenuChaseParams[i * 9 + 1].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleChaseOffset.y * 1000.0f;
            gMenuChaseParams[i * 9 + 2].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleChaseOffset.z * 1000.0f;
            gMenuChaseParams[i * 9 + 3].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleLookatOffset.x * 1000.0f;
            gMenuChaseParams[i * 9 + 4].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleLookatOffset.y * 1000.0f;
            gMenuChaseParams[i * 9 + 5].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleLookatOffset.z * 1000.0f;
            gMenuChaseParams[i * 9 + 6].mn.value = pVeh->pCameraParams->chaseParams[i].fov;
            gMenuChaseParams[i * 9 + 7].mn.value = pVeh->pCameraParams->chaseParams[i].chaseSlerpFac * 1000.0f;
            gMenuChaseParams[i * 9 + 8].mn.value = pVeh->pCameraParams->chaseParams[i].chaseLerpFac * 1000.0f;
        }
    }

    return 0;
}

/*
================
MenuCameraBonnetView

Copies the edited fixed-camera parameters back to the current vehicle and either previews the view
through the active camera or draws a debug cone at the camera pose
================
*/
static int MenuCameraBonnetView(sMenuItem *pItem, eMenuCallReason reason)
{
    sVehicle *pVeh = gVehicleVar.pVehicle;
    sVec3 bonnetOff;
    sMat33 camMat;
    s32 bi;

    bi = (s32) pItem->pCallInfo - 1;

    bonnetOff.x = gMenuBonnetParams[bi * 5 + 0].mn.value / 1000.0f;
    bonnetOff.y = gMenuBonnetParams[bi * 5 + 1].mn.value / 1000.0f;
    bonnetOff.z = gMenuBonnetParams[bi * 5 + 2].mn.value / 1000.0f;

    pVeh->pCameraParams->fixedParams[bi].bonCamAngs.x = gMenuBonnetParams[bi * 5 + 3].mn.value * ONE_DEGREE;
    pVeh->pCameraParams->fixedParams[bi].bonCamPos = bonnetOff;
    pVeh->pCameraParams->fixedParams[bi].fov = gMenuBonnetParams[bi * 5 + 4].mn.value;

    Vec3_MulMat(&bonnetOff, &bonnetOff, &gVehicleVar.pVehicle->vehPhysics.Body.mOrientation);
    Vec3_AddEq(&bonnetOff, &gVehicleVar.pVehicle->vehPhysics.Body.vPosition);

    Mat33_SetRotXYZFloat(&camMat, pVeh->pCameraParams->fixedParams[bi].bonCamAngs.x, 0.0f, 0.0f);
    Mat33_Mul(&camMat, &camMat, &pVeh->vehPhysics.Body.mOrientation);

    if ((gpMenu->pList == &gMenuCameraBonnet || gpMenu->pList == &gMenuCameraDriver) && gpMenu->Item == 5) {
        gCameraVar.pCamera->mat = camMat;
        gCameraVar.pCamera->pos = bonnetOff;
        MenuUpdateViewMatrix(pVeh->pCameraParams->fixedParams[bi].fov);
    } else {
        XEnable(X_DEPTH_TEST);
        XMatrixMode(X_MODEL);
        XLoadIdentity();
        XTranslate(bonnetOff.x, bonnetOff.y, bonnetOff.z);
        XMultMatrix33(&camMat);
        XScale(0.2f, 0.2f, 0.4f);
        DbgRender(REND_CONE);
        XDisable(X_DEPTH_TEST);

        EditorControlProcess();
    }

    return 0;
}

/*
================
MenuCameraChaseView

Copies the edited chase-camera parameters back to the current vehicle and either previews the view
from the camera looking at the target or draws debug cones at both positions
================
*/
static int MenuCameraChaseView(sMenuItem *pItem, eMenuCallReason reason)
{
    sVehicle *pVeh = gVehicleVar.pVehicle;
    s32 ci;
    sVec3 co;
    sVec3 lookAtTarget;

    ci = (s32) pItem->pCallInfo - 1;

    co.x = gMenuChaseParams[ci * 9 + 0].mn.value / 1000.0f;
    co.y = gMenuChaseParams[ci * 9 + 1].mn.value / 1000.0f;
    co.z = gMenuChaseParams[ci * 9 + 2].mn.value / 1000.0f;

    lookAtTarget.x = gMenuChaseParams[ci * 9 + 3].mn.value / 1000.0f;
    lookAtTarget.y = gMenuChaseParams[ci * 9 + 4].mn.value / 1000.0f;
    lookAtTarget.z = gMenuChaseParams[ci * 9 + 5].mn.value / 1000.0f;

    pVeh->pCameraParams->chaseParams[ci].vehicleChaseOffset = co;
    pVeh->pCameraParams->chaseParams[ci].vehicleLookatOffset = lookAtTarget;
    pVeh->pCameraParams->chaseParams[ci].fov = gMenuChaseParams[ci * 9 + 6].mn.value;
    pVeh->pCameraParams->chaseParams[ci].chaseSlerpFac = gMenuChaseParams[ci * 9 + 7].mn.value / 1000.0f;
    pVeh->pCameraParams->chaseParams[ci].chaseLerpFac = gMenuChaseParams[ci * 9 + 8].mn.value / 1000.0f;

    Vec3_MulMat(&co, &co, &pVeh->vehPhysics.Body.mOrientation);
    Vec3_AddEq(&co, &pVeh->vehPhysics.Body.vPosition);

    Vec3_MulMat(&lookAtTarget, &lookAtTarget, &pVeh->vehPhysics.Body.mOrientation);
    Vec3_AddEq(&lookAtTarget, &pVeh->vehPhysics.Body.vPosition);

    if ((gpMenu->pList == &gMenuCameraChase1 || gpMenu->pList == &gMenuCameraChase2 || gpMenu->pList == &gMenuCameraChase3)
            && gpMenu->Item == 7) {
        gCameraVar.pCamera->pos = co;
        CameraLookAt(gCameraVar.pCamera, &lookAtTarget);
        MenuUpdateViewMatrix(pVeh->pCameraParams->chaseParams[ci].fov);
    } else {
        XEnable(X_DEPTH_TEST);
        XMatrixMode(X_MODEL);

        XLoadIdentity();
        XTranslate(co.x, co.y + 0.2f, co.z);
        XMultMatrix33(&gVehicleVar.pVehicle->vehPhysics.Body.mOrientation);
        XScale(0.2f, 0.2f, 0.4f);
        DbgRender(REND_CONE);

        XLoadIdentity();
        XTranslate(lookAtTarget.x, lookAtTarget.y, lookAtTarget.z);
        XMultMatrix33(&gVehicleVar.pVehicle->vehPhysics.Body.mOrientation);
        XScale(0.2f, 0.2f, 0.4f);
        DbgRender(REND_CONE);

        XDisable(X_DEPTH_TEST);

        EditorControlProcess();
    }

    return 0;
}

/*
================
MenuCameraEditor

Populates the bonnet and chase camera editor entries on init, syncs debug camera and HUD toggles,
and suspends rain while replay view mode is active
================
*/
static int MenuCameraEditor(sMenuItem *pItem, eMenuCallReason reason)
{
    sVehicle *pVeh = gVehicleVar.pVehicle;
    s32 i;
    static s32 staticRainVal;

    if (reason == MENU_CALL_INIT) {
        for (i = 0; i < 4; i++) {
            gMenuBonnetParams[i * 5 + 0].mn.value = pVeh->pCameraParams->fixedParams[i].bonCamPos.x * 1000.0f;
            gMenuBonnetParams[i * 5 + 1].mn.value = pVeh->pCameraParams->fixedParams[i].bonCamPos.y * 1000.0f;
            gMenuBonnetParams[i * 5 + 2].mn.value = pVeh->pCameraParams->fixedParams[i].bonCamPos.z * 1000.0f;
            gMenuBonnetParams[i * 5 + 3].mn.value = pVeh->pCameraParams->fixedParams[i].bonCamAngs.x / ONE_DEGREE;
            gMenuBonnetParams[i * 5 + 4].mn.value = pVeh->pCameraParams->fixedParams[i].fov;
        }

        for (i = 0; i < 3; i++) {
            gMenuChaseParams[i * 9 + 0].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleChaseOffset.x * 1000.0f;
            gMenuChaseParams[i * 9 + 1].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleChaseOffset.y * 1000.0f;
            gMenuChaseParams[i * 9 + 2].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleChaseOffset.z * 1000.0f;
            gMenuChaseParams[i * 9 + 3].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleLookatOffset.x * 1000.0f;
            gMenuChaseParams[i * 9 + 4].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleLookatOffset.y * 1000.0f;
            gMenuChaseParams[i * 9 + 5].mn.value = pVeh->pCameraParams->chaseParams[i].vehicleLookatOffset.z * 1000.0f;
            gMenuChaseParams[i * 9 + 6].mn.value = pVeh->pCameraParams->chaseParams[i].fov;
            gMenuChaseParams[i * 9 + 7].mn.value = pVeh->pCameraParams->chaseParams[i].chaseSlerpFac * 1000.0f;
            gMenuChaseParams[i * 9 + 8].mn.value = pVeh->pCameraParams->chaseParams[i].chaseLerpFac * 1000.0f;
        }
    }

    gCameraVar.numCamerasActive = gMenuReplayViewToggle.value + 1;
    gCameraVar.replayDebug = gMenuReplayViewToggle.value;
    gCameraVar.version = gDebugCamModeToggle.value;
    gHudOff = gHudToggle.value;
    gGameVar.displayCoords = gCoordToggle.value;

    // BUG: while the toggle is on, every call but the first keeps the 0 that the one before has set, so the rain doesn't come back. And as long as
    // the toggle was never on, staticRainVal is 0, which stops the rain as well
    if (gMenuReplayViewToggle.value) {
        staticRainVal = gWeatherVar.rain[0].raining;
        gWeatherVar.rain[0].raining = 0;
        gWeatherVar.rain[1].raining = 0;
    } else {
        gWeatherVar.rain[0].raining = staticRainVal;
    }

    return 0;
}

/*
================
MenuCameraEditorBonnet

Runs the camera editor controls while a vehicle camera submenu item is rendered
================
*/
static int MenuCameraEditorBonnet(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_RENDER || reason == MENU_CALL_RENDER_ACTIVE) {
        EditorControlProcess();
    }

    return 0;
}

/*
================
EditorControlProcess

Orbits and zooms the editor camera around the player's vehicle using the right stick and L1/R1
================
*/
static void EditorControlProcess(void)
{
    f32 x;
    f32 y;
    f32 z;
    f32 angy;
    f32 dir;
    f32 zoom;

    gCameraVar.pCamera->pos = gVehicleVar.pVehicle->vehPhysics.Body.vPosition;

    dir = InputPadGetStick2X(0);
    zoom = InputPadGetStick2Y(0);

    if (InputPadIsButtonHeld(0, PAD_L1)) {
        gVertAng -= 0.01f;
    } else if (InputPadIsButtonHeld(0, PAD_R1)) {
        gVertAng += 0.01f;
    }

    if (fabsf(dir) < 40.0f) {
        dir = 0.0f;
    }
    if (fabsf(zoom) < 40.0f) {
        zoom = 0.0f;
    }
    gTemp += dir / 1000.0f;
    gTempZoom -= zoom / 300.0f;
    if (gTempZoom < 0.5f) {
        gTempZoom = 0.5f;
    }
    x = cosf(gTemp) * gTempZoom;
    y = sinf(gTemp) * gTempZoom;
    z = gVertAng;

    angy = atan2f(-x, -y);

    gCameraVar.pCamera->pos.x += x;
    gCameraVar.pCamera->pos.z += y;
    gCameraVar.pCamera->pos.y += z;

    Qtn_FromEuler(&gCameraVar.pCamera->qtn, 0.0f, angy, 0.0f);
    Qtn_ToMat(&gCameraVar.pCamera->mat, &gCameraVar.pCamera->qtn);
}

/*
================
LoadCurrentVehicleEngineSounds

Initialises all four sound layers of the given engine sound model with default volume, pitch and sample parameters. val isn't used
================
*/
void LoadCurrentVehicleEngineSounds(u32 val, s32 modelNum)
{
    sSoundEngineClass *pEngineVar = &gSoundEngineVar;

    pEngineVar->model[modelNum].layer[0].accelOffPitchOffset = 0;
    pEngineVar->model[modelNum].layer[0].accelOffVol = 50;
    pEngineVar->model[modelNum].layer[0].bIsExhaust = 0;
    pEngineVar->model[modelNum].layer[0].bIsPutt = 0;
    pEngineVar->model[modelNum].layer[0].bPitchIsSpeedGraph = 0;
    pEngineVar->model[modelNum].layer[0].bVolIsSpeedGraph = 0;
    pEngineVar->model[modelNum].layer[0].maxPitchChangeDown = 5000;
    pEngineVar->model[modelNum].layer[0].maxPitchChangeUp = 5000;
    pEngineVar->model[modelNum].layer[0].maxVolChangeDown = 10;
    pEngineVar->model[modelNum].layer[0].maxVolChangeUp = 10;
    pEngineVar->model[modelNum].layer[0].pitchPointPitch[0] = 35000;
    pEngineVar->model[modelNum].layer[0].pitchPointPitch[1] = 35000;
    pEngineVar->model[modelNum].layer[0].pitchPointPitch[2] = 35000;
    pEngineVar->model[modelNum].layer[0].pitchPointPitch[3] = 35000;
    pEngineVar->model[modelNum].layer[0].pitchPointRevs[0] = 0;
    pEngineVar->model[modelNum].layer[0].pitchPointRevs[1] = 2000;
    pEngineVar->model[modelNum].layer[0].pitchPointRevs[2] = 4000;
    pEngineVar->model[modelNum].layer[0].pitchPointRevs[3] = 8000;
    pEngineVar->model[modelNum].layer[0].puttMaxRevs = 8000;
    pEngineVar->model[modelNum].layer[0].puttRange = 3500;
    pEngineVar->model[modelNum].layer[0].volPointRevs[0] = 0;
    pEngineVar->model[modelNum].layer[0].volPointRevs[1] = 2000;
    pEngineVar->model[modelNum].layer[0].volPointRevs[2] = 4000;
    pEngineVar->model[modelNum].layer[0].volPointRevs[3] = 8000;
    pEngineVar->model[modelNum].layer[0].volPointVol[0] = 0;
    pEngineVar->model[modelNum].layer[0].volPointVol[1] = 25;
    pEngineVar->model[modelNum].layer[0].volPointVol[2] = 75;
    pEngineVar->model[modelNum].layer[0].volPointVol[3] = 100;
    pEngineVar->model[modelNum].layer[0].bankNo = 3;
    pEngineVar->model[modelNum].layer[0].sampleNo = 0;
    pEngineVar->model[modelNum].layer[0].damageThisLayer = 0;

    pEngineVar->model[modelNum].layer[1].accelOffPitchOffset = 0;
    pEngineVar->model[modelNum].layer[1].accelOffVol = 50;
    pEngineVar->model[modelNum].layer[1].bIsExhaust = 0;
    pEngineVar->model[modelNum].layer[1].bIsPutt = 0;
    pEngineVar->model[modelNum].layer[1].bPitchIsSpeedGraph = 0;
    pEngineVar->model[modelNum].layer[1].bVolIsSpeedGraph = 0;
    pEngineVar->model[modelNum].layer[1].maxPitchChangeDown = 5000;
    pEngineVar->model[modelNum].layer[1].maxPitchChangeUp = 5000;
    pEngineVar->model[modelNum].layer[1].maxVolChangeDown = 10;
    pEngineVar->model[modelNum].layer[1].maxVolChangeUp = 10;
    pEngineVar->model[modelNum].layer[1].pitchPointPitch[0] = 35000;
    pEngineVar->model[modelNum].layer[1].pitchPointPitch[1] = 35000;
    pEngineVar->model[modelNum].layer[1].pitchPointPitch[2] = 35000;
    pEngineVar->model[modelNum].layer[1].pitchPointPitch[3] = 35000;
    pEngineVar->model[modelNum].layer[1].pitchPointRevs[0] = 0;
    pEngineVar->model[modelNum].layer[1].pitchPointRevs[1] = 2000;
    pEngineVar->model[modelNum].layer[1].pitchPointRevs[2] = 4000;
    pEngineVar->model[modelNum].layer[1].pitchPointRevs[3] = 8000;
    pEngineVar->model[modelNum].layer[1].puttMaxRevs = 8000;
    pEngineVar->model[modelNum].layer[1].puttRange = 3500;
    pEngineVar->model[modelNum].layer[1].volPointRevs[0] = 0;
    pEngineVar->model[modelNum].layer[1].volPointRevs[1] = 2000;
    pEngineVar->model[modelNum].layer[1].volPointRevs[2] = 4000;
    pEngineVar->model[modelNum].layer[1].volPointRevs[3] = 8000;
    pEngineVar->model[modelNum].layer[1].volPointVol[0] = 0;
    pEngineVar->model[modelNum].layer[1].volPointVol[1] = 25;
    pEngineVar->model[modelNum].layer[1].volPointVol[2] = 75;
    pEngineVar->model[modelNum].layer[1].volPointVol[3] = 100;
    pEngineVar->model[modelNum].layer[1].bankNo = 3;
    pEngineVar->model[modelNum].layer[1].sampleNo = 1;
    pEngineVar->model[modelNum].layer[1].damageThisLayer = 0;

    pEngineVar->model[modelNum].layer[2].accelOffPitchOffset = 0;
    pEngineVar->model[modelNum].layer[2].accelOffVol = 50;
    pEngineVar->model[modelNum].layer[2].bIsExhaust = 0;
    pEngineVar->model[modelNum].layer[2].bIsPutt = 0;
    pEngineVar->model[modelNum].layer[2].bPitchIsSpeedGraph = 0;
    pEngineVar->model[modelNum].layer[2].bVolIsSpeedGraph = 0;
    pEngineVar->model[modelNum].layer[2].maxPitchChangeDown = 5000;
    pEngineVar->model[modelNum].layer[2].maxPitchChangeUp = 5000;
    pEngineVar->model[modelNum].layer[2].maxVolChangeDown = 10;
    pEngineVar->model[modelNum].layer[2].maxVolChangeUp = 10;
    pEngineVar->model[modelNum].layer[2].pitchPointPitch[0] = 35000;
    pEngineVar->model[modelNum].layer[2].pitchPointPitch[1] = 35000;
    pEngineVar->model[modelNum].layer[2].pitchPointPitch[2] = 35000;
    pEngineVar->model[modelNum].layer[2].pitchPointPitch[3] = 35000;
    pEngineVar->model[modelNum].layer[2].pitchPointRevs[0] = 0;
    pEngineVar->model[modelNum].layer[2].pitchPointRevs[1] = 2000;
    pEngineVar->model[modelNum].layer[2].pitchPointRevs[2] = 4000;
    pEngineVar->model[modelNum].layer[2].pitchPointRevs[3] = 8000;
    pEngineVar->model[modelNum].layer[2].puttMaxRevs = 8000;
    pEngineVar->model[modelNum].layer[2].puttRange = 3500;
    pEngineVar->model[modelNum].layer[2].volPointRevs[0] = 0;
    pEngineVar->model[modelNum].layer[2].volPointRevs[1] = 2000;
    pEngineVar->model[modelNum].layer[2].volPointRevs[2] = 4000;
    pEngineVar->model[modelNum].layer[2].volPointRevs[3] = 8000;
    pEngineVar->model[modelNum].layer[2].volPointVol[0] = 0;
    pEngineVar->model[modelNum].layer[2].volPointVol[1] = 25;
    pEngineVar->model[modelNum].layer[2].volPointVol[2] = 75;
    pEngineVar->model[modelNum].layer[2].volPointVol[3] = 100;
    pEngineVar->model[modelNum].layer[2].bankNo = 3;
    pEngineVar->model[modelNum].layer[2].sampleNo = 2;
    pEngineVar->model[modelNum].layer[2].damageThisLayer = 0;

    pEngineVar->model[modelNum].layer[3].accelOffPitchOffset = 0;
    pEngineVar->model[modelNum].layer[3].accelOffVol = 50;
    pEngineVar->model[modelNum].layer[3].bIsExhaust = 0;
    pEngineVar->model[modelNum].layer[3].bIsPutt = 0;
    pEngineVar->model[modelNum].layer[3].bPitchIsSpeedGraph = 0;
    pEngineVar->model[modelNum].layer[3].bVolIsSpeedGraph = 0;
    pEngineVar->model[modelNum].layer[3].maxPitchChangeDown = 5000;
    pEngineVar->model[modelNum].layer[3].maxPitchChangeUp = 5000;
    pEngineVar->model[modelNum].layer[3].maxVolChangeDown = 10;
    pEngineVar->model[modelNum].layer[3].maxVolChangeUp = 10;
    pEngineVar->model[modelNum].layer[3].pitchPointPitch[0] = 35000;
    pEngineVar->model[modelNum].layer[3].pitchPointPitch[1] = 35000;
    pEngineVar->model[modelNum].layer[3].pitchPointPitch[2] = 35000;
    pEngineVar->model[modelNum].layer[3].pitchPointPitch[3] = 35000;
    pEngineVar->model[modelNum].layer[3].pitchPointRevs[0] = 0;
    pEngineVar->model[modelNum].layer[3].pitchPointRevs[1] = 2000;
    pEngineVar->model[modelNum].layer[3].pitchPointRevs[2] = 4000;
    pEngineVar->model[modelNum].layer[3].pitchPointRevs[3] = 8000;
    pEngineVar->model[modelNum].layer[3].puttMaxRevs = 8000;
    pEngineVar->model[modelNum].layer[3].puttRange = 3500;
    pEngineVar->model[modelNum].layer[3].volPointRevs[0] = 0;
    pEngineVar->model[modelNum].layer[3].volPointRevs[1] = 2000;
    pEngineVar->model[modelNum].layer[3].volPointRevs[2] = 4000;
    pEngineVar->model[modelNum].layer[3].volPointRevs[3] = 8000;
    pEngineVar->model[modelNum].layer[3].volPointVol[0] = 0;
    pEngineVar->model[modelNum].layer[3].volPointVol[1] = 25;
    pEngineVar->model[modelNum].layer[3].volPointVol[2] = 75;
    pEngineVar->model[modelNum].layer[3].volPointVol[3] = 100;
    pEngineVar->model[modelNum].layer[3].bankNo = 3;
    pEngineVar->model[modelNum].layer[3].sampleNo = 3;
    pEngineVar->model[modelNum].layer[3].damageThisLayer = 0;
}

/*
================
Enter2DMode

Clears the matrices for drawing on the screen. Returns the depth at which one unit is one pixel
================
*/
float Enter2DMode(void)
{
    float pixelZ;

    XMatrixMode(X_VIEW);
    XPushMatrix();
    XLoadIdentity();
    XMatrixMode(X_MODEL);
    XPushMatrix();
    XLoadIdentity();

    pixelZ = XGetInteger(X_INTEGER_WIDTH) / 2 / tanf(XGetFloat(X_FLOAT_FOV) / 2.0f * ONE_DEGREE);
    b2DModeOldZTest = XIsEnabled(X_DEPTH_TEST);

    XDisable(X_DEPTH_TEST);
    return pixelZ;
}

/*
================
Exit2DMode

Restores what Enter2DMode has changed
================
*/
void Exit2DMode(void)
{
    XMatrixMode(X_MODEL);
    XPopMatrix();
    XMatrixMode(X_VIEW);
    XPopMatrix();
    if (b2DModeOldZTest) {
        XEnable(X_DEPTH_TEST);
    }
}

/*
================
SetLayerNumbers

Handles the engine and layer selector menu items and copies the chosen engine sound layer's
settings into the sound editor menu entries
================
*/
static int SetLayerNumbers(sMenuItem *pItem, eMenuCallReason reason)
{
    sSoundEngineClass *pEngineClass = &gSoundEngineVar;
    sSoundEngineModel *pEngine = &pEngineClass->model[gMenuOptionSoundEngineNum.value];
    sSoundEngineLayer *pLayer = &pEngine->layer[gMenuOptionSoundLayerNum.value];

    if (pItem) {
        MenuNumber(pItem, reason);
    }

    if (reason == MENU_CALL_ACTIVE || reason == MENU_CALL_SELECTED) {
        gMenuOptionBankNum.value = pLayer->bankNo;
        gMenuOptionSoundSampleNum.value = pLayer->sampleNo;
        gMenuOptionSoundVolBasedOnSpeed.value = pLayer->bVolIsSpeedGraph;
        gMenuOptionSoundPitchBasedOnSpeed.value = pLayer->bPitchIsSpeedGraph;
        gMenuOptionSoundIsPutt.value = pLayer->bIsPutt;
        gMenuOptionSoundIsExhaust.value = pLayer->bIsExhaust;
        gMenuOptionSoundPuttMaxRevs.value = pLayer->puttMaxRevs;
        gMenuOptionSoundPuttRange.value = pLayer->puttRange;
        gMenuOptionSoundPitchWobbliness.value = pLayer->pitchWobbliness;
        gMenuOptionSoundDamageThisLayer.value = pLayer->damageThisLayer;
        gMenuOptionSoundVolWobbliness.value = pLayer->volWobbliness;
        gMenuOptionSoundMaxVolChangeUp.value = pLayer->maxVolChangeUp;
        gMenuOptionSoundMaxVolChangeDown.value = pLayer->maxVolChangeDown;
        gMenuOptionSoundMaxPitchChangeUp.value = pLayer->maxPitchChangeUp;
        gMenuOptionSoundPitchChangeDown.value = pLayer->maxPitchChangeDown;
        gMenuOptionSoundAccelOffVol.value = pLayer->accelOffVol;
        gMenuOptionSoundAccelOffPitch.value = pLayer->accelOffPitchOffset;
    }

    return 0;
}

/*
================
DrawEngineGraphs

Draws the graphs of an engine's layer, the volume and the pitch over the revs, and lets the second pad change them: R1 and L1 choose a point, the
cross pad moves it
================
*/
int DrawEngineGraphs(sMenuItem *pItem, eMenuCallReason reason)
{
    f32 z;

    if (reason == MENU_CALL_RENDER || reason == MENU_CALL_RENDER_ACTIVE) {
        char buffer[32];
        f32 volVerts[32];
        f32 pitchVerts[32];
        u8 volColours[32];
        u8 pitchColours[32];
        s32 increment;
        sSoundEngineClass *pEngineClass = &gSoundEngineVar;    // our name
        sSoundEngineLayer *pLayer = &pEngineClass->model[gMenuOptionSoundEngineNum.value].layer[gMenuOptionSoundLayerNum.value];
        s32 n;
        u8 volAxesColours[16] = {
            0, 0, 0, 255,
            0, 0, 0, 255,
            0, 0, 0, 255
        };
        f32 volAxesVerts[16] = { 0.0f, -25.0f, 0.0f, 0.0f, 0.0f, -125.0f, 0.0f, 0.0f, 160.0f, -125.0f };
        u8 pitchAxesColours[16] = {
            0, 0, 0, 255,
            0, 0, 0, 255,
            0, 0, 0, 255
        };
        f32 pitchAxesVerts[16] = { 0.0f, 175.0f, 0.0f, 0.0f, 0.0f, 75.0f, 0.0f, 0.0f, 160.0f, 75.0f };
        u8 byteArray[8] = { 1, 0, 0, 0, 0, 0, 0, 0 };

        z = Enter2DMode();
        XEnable(X_TEXTURE_PASS_0);
        XDisable(X_TEXTURE_PASS_1);

        pitchAxesVerts[2] = z;
        pitchAxesVerts[6] = z;
        pitchAxesVerts[10] = z;

        volAxesVerts[2] = z;
        volAxesVerts[6] = z;
        volAxesVerts[10] = z;

        // the volume's graph begins at (0, -125) and the pitch's at (0, 75)
        for (n = 0; n < 8; n++) {
            volVerts[n * 4] = pLayer->volPointRevs[n / 2] * (pLayer->bVolIsSpeedGraph ? 2.0f : 0.02f);
            volVerts[n * 4 + 1] = n % 2 ? pLayer->volPointVol[n / 2] - 125 : -125.0f;
            volVerts[n * 4 + 2] = z;
            volVerts[n * 4 + 3] = 0.0f;

            pitchVerts[n * 4] = pLayer->pitchPointRevs[n / 2] * (pLayer->bPitchIsSpeedGraph ? 2.0f : 0.02f);
            pitchVerts[n * 4 + 1] = n % 2 ? pLayer->pitchPointPitch[n / 2] * 0.003f + 75.0f : 75.0f;
            pitchVerts[n * 4 + 2] = z;
            pitchVerts[n * 4 + 3] = 0.0f;

            pitchColours[n * 4] = 0;
            pitchColours[n * 4 + 1] = 255;
            pitchColours[n * 4 + 2] = 0;
            pitchColours[n * 4 + 3] = 125;

            volColours[n * 4] = 255;
            volColours[n * 4 + 1] = 0;
            volColours[n * 4 + 2] = 0;
            volColours[n * 4 + 3] = 125;
        }

        // the chosen point has another colour
        if (gEngineEditorGraphPoint >= 4) {
            volColours[(gEngineEditorGraphPoint - 4) * 8 + 6] = 255;
        } else {
            pitchColours[gEngineEditorGraphPoint * 8 + 6] = 255;
        }

        XSetTexture(0, NULL);
        XEdgeFlagPointer((s8 *) byteArray, 1);

        XVertexPointer(volVerts, 16);
        XColorPointer(volColours, 4);

        XDrawArrays(X_TRIANGLE_STRIP, 0, 8);

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);

        XSetTexture(0, NULL);
        XEdgeFlagPointer((s8 *) byteArray, 1);

        XVertexPointer(pitchVerts, 16);
        XColorPointer(pitchColours, 4);

        XDrawArrays(X_TRIANGLE_STRIP, 0, 8);

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);

        XColorPointer(volAxesColours, 4);
        XVertexPointer(volAxesVerts, 16);

        XDrawArrays(X_LINE_STRIP, 0, 4);

        XColorPointer(NULL, 0);
        XVertexPointer(NULL, 0);

        XColorPointer(pitchAxesColours, 4);
        XVertexPointer(pitchAxesVerts, 16);

        XDrawArrays(X_LINE_STRIP, 0, 4);

        XColorPointer(NULL, 0);
        XVertexPointer(NULL, 0);

        // BUG: both texts have at least 38 characters, and buffer has room for 32. They run into volVerts, which is no longer needed
        if (gEngineEditorGraphPoint >= 4) {
            sprintf(buffer, "Vol Graph point: %2d. %s %d , Vol: %d", gEngineEditorGraphPoint - 3,
                    pLayer->bVolIsSpeedGraph ? "Speed: " : "Revs: ", pLayer->volPointRevs[gEngineEditorGraphPoint - 4],
                    pLayer->volPointVol[gEngineEditorGraphPoint - 4]);
        } else {
            sprintf(buffer, "Pitch Graph point: %2d %s %d , Pitch: %d", gEngineEditorGraphPoint,
                    pLayer->bPitchIsSpeedGraph ? "Speed: " : "Revs: ", pLayer->pitchPointRevs[gEngineEditorGraphPoint],
                    pLayer->pitchPointPitch[gEngineEditorGraphPoint]);
        }

        XDisable(X_DEPTH_TEST);
        FontSetGroupFont(gpConsoleFontGroup, 5);
        FontSetColour(0x7FFFFFFF);
        FontPrint(30.0f, 420.0f, true, buffer);

        Exit2DMode();

        // cross makes the steps larger
        if (InputPadIsButtonHeld(1, PAD_CROSS)) {
            increment = 10;
        } else {
            increment = 1;
        }

        if (InputPadIsButtonHit(1, PAD_R1)) {
            gEngineEditorGraphPoint++;
        } else if (InputPadIsButtonHit(1, PAD_L1)) {
            gEngineEditorGraphPoint--;
        }
        if (gEngineEditorGraphPoint < 0) {
            gEngineEditorGraphPoint = 7;
        }
        if (gEngineEditorGraphPoint >= 8) {
            gEngineEditorGraphPoint = 0;
        }

        if (gEngineEditorGraphPoint >= 4) {
            if (InputPadIsButtonHeld(1, PAD_DPAD_UP)) {
                if (pLayer->volPointVol[gEngineEditorGraphPoint - 4] < 100) {
                    pLayer->volPointVol[gEngineEditorGraphPoint - 4]++;
                }
            } else if (InputPadIsButtonHeld(1, PAD_DPAD_DOWN)) {
                if (pLayer->volPointVol[gEngineEditorGraphPoint - 4] > 0) {
                    pLayer->volPointVol[gEngineEditorGraphPoint - 4]--;
                }
            } else if (InputPadIsButtonHeld(1, PAD_DPAD_LEFT)) {
                if (pLayer->volPointRevs[gEngineEditorGraphPoint - 4] > 0) {
                    pLayer->volPointRevs[gEngineEditorGraphPoint - 4] -= increment;
                }
            } else if (InputPadIsButtonHeld(1, PAD_DPAD_RIGHT)) {
                pLayer->volPointRevs[gEngineEditorGraphPoint - 4] += increment;
            }
        } else {
            if (InputPadIsButtonHeld(1, PAD_DPAD_UP)) {
                if (pLayer->pitchPointPitch[gEngineEditorGraphPoint] < 100000) {
                    pLayer->pitchPointPitch[gEngineEditorGraphPoint] += increment * 8;
                }
            } else if (InputPadIsButtonHeld(1, PAD_DPAD_DOWN)) {
                if (pLayer->pitchPointPitch[gEngineEditorGraphPoint] > 1000) {
                    pLayer->pitchPointPitch[gEngineEditorGraphPoint] -= increment * 8;
                }
            } else if (InputPadIsButtonHeld(1, PAD_DPAD_LEFT)) {
                if (pLayer->pitchPointRevs[gEngineEditorGraphPoint] > 0) {
                    pLayer->pitchPointRevs[gEngineEditorGraphPoint] -= increment;
                }
            } else if (InputPadIsButtonHeld(1, PAD_DPAD_RIGHT)) {
                pLayer->pitchPointRevs[gEngineEditorGraphPoint] += increment;
            }
        }

        pEngineClass->engine[0].pModel = &pEngineClass->model[gMenuOptionSoundEngineNum.value];
    }

    return 0;
}

/*
================
MenuEngineEditorLoad

Reloads the engine sound definitions when selected and restarts all four engine sound layers on the
player's vehicle
================
*/
static int MenuEngineEditorLoad(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        s32 n;

        SoundLoadEngines(1);

        for (n = 0; n < 4; n++) {
            sSoundEngineClass *pEngineClass = &gSoundEngineVar;
            sSoundEngineLayer *pLayer = &pEngineClass->model[gMenuOptionSoundEngineNum.value].layer[n];
            sSoundEngine *pEngine = &pEngineClass->engine[gVehicleVar.Vehicle[0].engineSoundNum];

            SndStop(pEngine->sourceNum[n]);
            SndDestroySource(pEngine->sourceNum[n], 0);
            pEngine->sourceNum[n] = SndCreateSource((u8) pLayer->bankNo, pLayer->sampleNo);
            SndPlay(pEngine->sourceNum[n], 0);
        }
    }

    return 0;
}

/*
================
MenuEngineEditorSave

Saves the edited engine sound definitions when selected
================
*/
static int MenuEngineEditorSave(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        SoundSaveEngines(1);
    }

    return 0;
}

/*
================
ResourceExists

Always reports that the named resource exists
================
*/
static bool ResourceExists(char *pResName)
{
    char respath[256];    // unused in the original; the debug info lists it
    char resfile[128];    // unused in the original; the debug info lists it

    return true;
}

/*
================
MenuUpdateViewMatrix

Builds the view matrix from the active camera's pose and updates the projection when fov changes
================
*/
static void MenuUpdateViewMatrix(f32 fov)
{
    sCamera *pCamera = gCameraVar.pCamera;

    XMatrixMode(X_VIEW);
    XLoadIdentity();

    pCamera->invMat = pCamera->mat;
    Mat33_Transpose(&pCamera->invMat);

    XMultMatrix33(&pCamera->invMat);
    XTranslate(-pCamera->pos.x, -pCamera->pos.y, -pCamera->pos.z);

    XMatrixMode(X_MODEL);

    {
        f32 aspect = XGetFloat(X_FLOAT_ASPECT_RATIO);

        if (!Math_IsZero(fov - XGetFloat(X_FLOAT_FOV))) {
            XProjection(fov, aspect, 0.01f, 20000.0f);
        }
    }
}

/*
================
MenuVehicleRenderUpdate

Applies the vehicle render debug menu toggles, suspension check offset and forced detail level to
gVehicleVar while rendering
================
*/
static int MenuVehicleRenderUpdate(sMenuItem *pItem, eMenuCallReason reason)
{
    sVehicleClass *pVehVar = &gVehicleVar;

    if (reason == MENU_CALL_RENDER) {
        pVehVar->renderCar = gMenuVehicleRenderToggle.value;
        pVehVar->renderDbgSpheres = gMenuVehicleColSphere.value;
        pVehVar->renderDbgShadow = gMenuVehicleAShadToggle.value;
        pVehVar->renderDust = gMenuVehicleDustToggle.value;
        pVehVar->susHack = gMenuSuspensionCheck.value / 1000.0f;
        pVehVar->renderDetailFlag = gMenuVehicleDetailOpt.value;
        pVehVar->Vehicle[0].forceLod = gMenuVehicleDetailOpt.value;
    }

    return 0;
}

/*
================
MenuMooFogDensity

Reads the current fog density on init and writes edits back to the current fog when active
================
*/
static int MenuMooFogDensity(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;

    ret = MenuNumber(pItem, reason);

    if (reason == MENU_CALL_INIT) {
        gFogEditorValoos[0].value = gEnvEffect.currentFog->density * 100.0f;
    }

    if (reason == MENU_CALL_ACTIVE) {
        gEnvEffect.currentFog->density = gFogEditorValoos[0].value / 100.0f;
    }

    return ret;
}

/*
================
MenuMooFogStart

Reads the current fog start distance on init and writes edits back when active
================
*/
static int MenuMooFogStart(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;

    ret = MenuNumber(pItem, reason);

    if (reason == MENU_CALL_INIT) {
        gFogEditorValoos[1].value = gEnvEffect.currentFog->start;
    }

    if (reason == MENU_CALL_ACTIVE) {
        gEnvEffect.currentFog->start = gFogEditorValoos[1].value;
    }

    return ret;
}

/*
================
MenuMooFogEnd

Reads the current fog end distance on init and writes edits back when active
================
*/
static int MenuMooFogEnd(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;

    ret = MenuNumber(pItem, reason);

    if (reason == MENU_CALL_INIT) {
        gFogEditorValoos[2].value = gEnvEffect.currentFog->end;
    }

    if (reason == MENU_CALL_ACTIVE) {
        gEnvEffect.currentFog->end = gFogEditorValoos[2].value;
    }

    return ret;
}

/*
================
MenuMooFogRed

Reads the current fog red channel on init and writes edits back when active
================
*/
static int MenuMooFogRed(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;

    ret = MenuNumber(pItem, reason);

    if (reason == MENU_CALL_INIT) {
        gFogEditorValoos[3].value = gEnvEffect.currentFog->color[0];
    }

    if (reason == MENU_CALL_ACTIVE) {
        gEnvEffect.currentFog->color[0] = gFogEditorValoos[3].value;
    }

    return ret;
}

/*
================
MenuMooFogGreen

Reads the current fog green channel on init and writes edits back when active
================
*/
static int MenuMooFogGreen(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;

    ret = MenuNumber(pItem, reason);

    if (reason == MENU_CALL_INIT) {
        gFogEditorValoos[4].value = gEnvEffect.currentFog->color[1];
    }

    if (reason == MENU_CALL_ACTIVE) {
        gEnvEffect.currentFog->color[1] = gFogEditorValoos[4].value;
    }

    return ret;
}

/*
================
MenuMooFogBlue

Reads the current fog blue channel on init and writes edits back when active
================
*/
static int MenuMooFogBlue(sMenuItem *pItem, eMenuCallReason reason)
{
    int ret;

    ret = MenuNumber(pItem, reason);

    if (reason == MENU_CALL_INIT) {
        gFogEditorValoos[5].value = gEnvEffect.currentFog->color[2];
    }

    if (reason == MENU_CALL_ACTIVE) {
        gEnvEffect.currentFog->color[2] = gFogEditorValoos[5].value;
    }

    return ret;
}

/*
================
MenuLightLoad

Reloads the level's lights from file and updates the light editor values when selected
================
*/
static int MenuLightLoad(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        LevelLoadLights();
        MenuLightEditor(NULL, MENU_CALL_INIT);
    }

    return 0;
}

/*
================
MenuLightSave

Saves the current level's lights to its .LGT file in the physics folder when selected
================
*/
static int MenuLightSave(sMenuItem *pItem, eMenuCallReason reason)
{
    if (reason == MENU_CALL_SELECTED) {
        char path[256];
        char fileName[256];
        s32 i;
        u32 *pData;

        strcpy(path, "physics\\");

        sprintf(fileName, "Level_%i.LGT", gGameVar.level);
        strcat(path, fileName);

        pData = (u32 *) gLvlLights;

        for (i = 0; i < sizeof(gLvlLights) / sizeof(u32); i++) {
            lightData[i] = EndianFixU32(*pData++);
        }

        PCFileSaveData(path, lightData, sizeof(lightData));
    }

    return 0;
}

/*
================
MenuLightEditor

Loads the three sets of four level lights into the light editor menu entries on init
================
*/
static int MenuLightEditor(sMenuItem *pItem, eMenuCallReason reason)
{
    s32 i;
    s32 j;

    if (reason == MENU_CALL_INIT) {
        for (j = 0; j < 3; j++) {
            for (i = 0; i < 4; i++) {
                gMenuLightParams[j][i * 7 + 0].mn.value = gLvlLights[j][i].direction.x * 1000.0f;
                gMenuLightParams[j][i * 7 + 1].mn.value = gLvlLights[j][i].direction.y * 1000.0f;
                gMenuLightParams[j][i * 7 + 2].mn.value = gLvlLights[j][i].direction.z * 1000.0f;
                gMenuLightParams[j][i * 7 + 3].mn.value = gLvlLights[j][i].r;
                gMenuLightParams[j][i * 7 + 4].mn.value = gLvlLights[j][i].g;
                gMenuLightParams[j][i * 7 + 5].mn.value = gLvlLights[j][i].b;
                gMenuLightParams[j][i * 7 + 6].mn.value = gLvlLights[j][i].power;
            }
        }
    }

    return 0;
}

/*
================
MenuLightUpdate

Copies the light editor's values into the level's lights and normalises each light direction when rendering
================
*/
static int MenuLightUpdate(sMenuItem *pItem, eMenuCallReason reason)
{
    s32 i;
    s32 j;

    if (reason == MENU_CALL_RENDER) {
        for (j = 0; j < 3; j++) {
            for (i = 0; i < 4; i++) {
                gLvlLights[j][i].direction.x = gMenuLightParams[j][i * 7 + 0].mn.value / 1000.0f;
                gLvlLights[j][i].direction.y = gMenuLightParams[j][i * 7 + 1].mn.value / 1000.0f;
                gLvlLights[j][i].direction.z = gMenuLightParams[j][i * 7 + 2].mn.value / 1000.0f;
                gLvlLights[j][i].r = gMenuLightParams[j][i * 7 + 3].mn.value;
                gLvlLights[j][i].g = gMenuLightParams[j][i * 7 + 4].mn.value;
                gLvlLights[j][i].b = gMenuLightParams[j][i * 7 + 5].mn.value;
                gLvlLights[j][i].power = gMenuLightParams[j][i * 7 + 6].mn.value;
                Vec3_Norm(&gLvlLights[j][i].direction);
            }
        }
    }

    return 0;
}

/*
================
MenuLightEditRender

Sets the active matrix stack to the model matrix
================
*/
static int MenuLightEditRender(sMenuItem *pItem, eMenuCallReason reason)
{
    XMatrixMode(X_MODEL);
    return 0;
}

/*
================
FreeCam

Runs the free camera mode using the current microsecond time
================
*/
static int FreeCam(sMenuItem *pItem, eMenuCallReason reason)
{
    CameraModeFree(gCameraVar.pCamera, GetTimeUS());
    return 0;
}
