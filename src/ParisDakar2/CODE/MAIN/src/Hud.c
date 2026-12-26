// Hud.c -- the display during a race: speedometer, revs, gear, damage, map, times, positions and the navigator's signs

// RULE-EXCEPTION: R25, the original called MainSetSpriteScales without a prototype: its result's register isn't free behind the call in HudRender.
// functions.h has it, so it gets another name while the headers are read
#define MainSetSpriteScales MainSetSpriteScales_with_prototype
#include "common.h"
#undef MainSetSpriteScales
#include "maths/inc/maths.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
#include "utility.h"
#include "hud.h"

s32 gHudOff = 0;
sNaviconv hudNaviConv[] = {
    { HUD_NAVI_ARROW_20, 0.0f, 1.0f },
    { HUD_NAVI_ARROW_20, 1.0f, -1.0f },
    { HUD_NAVI_ARROW_45, 0.0f, 1.0f },
    { HUD_NAVI_ARROW_45, 1.0f, -1.0f },
    { HUD_NAVI_ARROW_90, 0.0f, 1.0f },
    { HUD_NAVI_ARROW_90, 1.0f, -1.0f },
    { HUD_NAVI_ARROW_180, 0.0f, 1.0f },
    { HUD_NAVI_ARROW_180, 1.0f, -1.0f },
    { HUD_NAVI_ARROW_SBEND, 0.0f, 1.0f },
    { HUD_NAVI_ARROW_SBEND, 1.0f, -1.0f },
    { HUD_NAVI_FORK, 0.0f, 1.0f },
    { HUD_NAVI_HAZZARD, 0.0f, 1.0f },
    { HUD_NAVI_LANDSLIDE, 0.0f, 1.0f },
    { HUD_NAVI_NARROWS, 0.0f, 1.0f },
    { HUD_NAVI_SPUR, 0.0f, 1.0f },
    { HUD_NAVI_SPUR, 1.0f, -1.0f },
    { HUD_NAVI_TJUNC, 0.0f, 1.0f },
    { HUD_NAVI_WRONGWAY, 0.0f, 1.0f },
    { HUD_NAVI_BLANK, 0.0f, 0.0f }
};
sShapeDef carShapesSingle[] = {
    { HUD_SHAPE_SPEEDO, "Speedo", 490.0f, 276.0f, 128.0f, 128.0f, HudDrawSpeedo, 0 },
    { HUD_SHAPE_SPEEDOTEXT, "Speedo text", 537.0f, 432.0f, 32.0f, 32.0f, HudDrawSpeedoText, 0 },
    { HUD_SHAPE_REVSDIAL, "Speedo dail", 553.0f, 404.0f, -12.0f, 3.0f, HudDrawRevsDial, 0 },
    { HUD_SHAPE_GEAR, "Speedo gear", 575.0f, 399.0f, 13.0f, 24.0f, HudDrawSpeedoGear, 0 },
    { HUD_SHAPE_MAP, "Map", 26.0f, 340.5f, 128.0f, 128.0f, HudDrawMap, 0 },
    { HUD_SHAPE_POSITION, "Position", 35.0f, 24.0f, 32.0f, 22.0f, HudDrawPosition, 0 },
    { HUD_SHAPE_TIME_RACE, "Time total", 524.0f, 24.0f, 110.0f, 26.0f, HudDrawTimeRace, 0 },
    { HUD_SHAPE_NAVI, "Navigator", 300.0f, 104.0f, 40.0f, 40.0f, HudDrawNavi, 0 },
    { HUD_SHAPE_DAM_ENGINE, "Engine Dam", 494.0f, 319.0f, 32.0f, 32.0f, HudDrawEngineDam, 0 },
    { HUD_SHAPE_DAM_TYRE, "Tyre Dam", 523.0f, 307.0f, 32.0f, 32.0f, HudDrawTyreDam, 0 },
    { HUD_SHAPE_DAM_SHOCK, "Shock Dam", 554.0f, 307.0f, 32.0f, 32.0f, HudDrawShockDam, 0 },
    { HUD_SHAPE_DAM_STEERING, "Steering Dam", 583.0f, 319.0f, 32.0f, 32.0f, HudDrawSteeringDam, 0 },
    { HUD_SHAPE_DAM_GEARCHANGE, "Gear Change", 582.0f, 396.0f, 20.0f, 20.0f, HudDrawGearChange, 0 },
    { HUD_SHAPE_DAM_GEARREVERSE, "Reverse Gear", 517.0f, 433.0f, 20.0f, 20.0f, HudDrawGearReverse, 0 },
    { HUD_SHAPE_MAP_PROGRESS, "Progress Bar", 26.5f, 304.5f, 128.0f, 64.0f, HudDrawProgress, 0 },
    { HUD_SHAPE_321GO, "321 GO!", 270.0f, 100.0f, 100.0f, 0.0f, HudDraw321GO, 0 },
    { HUD_SHAPE_REPAIR, "Repairing", 0.0f, 200.0f, 32.0f, 22.0f, HudDrawRepairRecover, 0 },
    { HUD_SHAPE_TIMEUP, "Time up\t", 0.0f, 200.0f, 32.0f, 22.0f, HudDrawTimeUp, 0 },
    { HUD_SHAPE_DAM_REVLIMITER, "Rev Limiter", 583.2f, 366.0f, 20.0f, 20.0f, HudDrawRevLimiter, 0 },
    { HUD_SHAPE_MAX, " ", 0.0f, 0.0f, 0.0f, 0.0f, NULL, 0 }
};
sShapeDef carShapes2Vert[] = {
    { HUD_SHAPE_SPEEDO_4P, "Speedo 4P", 174.0f, 344.0f, 128.0f, 128.0f, HudDrawSpeedo4P, 0 },
    { HUD_SHAPE_SPEEDOTEXT, "Speedo text", 220.0f, 433.0f, 32.0f, 32.0f, HudDrawSpeedoText, 0 },
    { HUD_SHAPE_GEAR, "Speedo gear", 244.0f, 404.0f, 13.0f, 24.0f, HudDrawSpeedoGear, 0 },
    { HUD_SHAPE_MAP, "Map", 19.5f, 402.5f, 70.0f, 70.0f, HudDrawMap, 0 },
    { HUD_SHAPE_POSITION, "Position", 24.0f, 24.0f, 32.0f, 16.0f, HudDrawPosition, 0 },
    { HUD_SHAPE_TIME_RACE, "Time total", 224.0f, 24.0f, 64.0f, 20.0f, HudDrawTimeRace, 0 },
    { HUD_SHAPE_DAM_ENGINE, "Engine Dam", 253.0f, 348.0f, 24.0f, 24.0f, HudDrawEngineDam, 0 },
    { HUD_SHAPE_DAM_TYRE, "Tyre Dam", 277.0f, 348.0f, 24.0f, 24.0f, HudDrawTyreDam, 0 },
    { HUD_SHAPE_DAM_SHOCK, "Shock Dam", 253.0f, 373.0f, 24.0f, 24.0f, HudDrawShockDam, 0 },
    { HUD_SHAPE_DAM_STEERING, "Steering Dam", 277.0f, 373.0f, 24.0f, 24.0f, HudDrawSteeringDam, 0 },
    { HUD_SHAPE_DAM_GEARCHANGE, "Gear Change", 266.0f, 401.0f, 20.0f, 20.0f, HudDrawGearChange, 0 },
    { HUD_SHAPE_DAM_GEARREVERSE, "Reverse Gear", 224.0f, 414.0f, 20.0f, 20.0f, HudDrawGearReverse, 0 },
    { HUD_SHAPE_321GO, "321 GO!", 110.0f, 100.0f, 100.0f, 0.0f, HudDraw321GO, 0 },
    { HUD_SHAPE_REPAIR, "Repairing", -160.0f, 200.0f, 32.0f, 22.0f, HudDrawRepairRecover, 0 },
    { HUD_SHAPE_TIMEUP, "Time up\t", -160.0f, 200.0f, 32.0f, 22.0f, HudDrawTimeUp, 0 },
    { HUD_SHAPE_DAM_REVLIMITER, "Rev Limiter", 275.0f, 401.0f, 20.0f, 20.0f, HudDrawRevLimiter, 0 },
    { HUD_SHAPE_MAX, " ", 0.0f, 0.0f, 0.0f, 0.0f, NULL, 0 }
};
sShapeDef carShapes2Hori[] = {
    { HUD_SHAPE_SPEEDO_4P, "Speedo 4P", 492.0f, 104.0f, 128.0f, 128.0f, HudDrawSpeedo4P, 0 },
    { HUD_SHAPE_SPEEDOTEXT, "Speedo text", 538.0f, 193.0f, 32.0f, 32.0f, HudDrawSpeedoText, 0 },
    { HUD_SHAPE_GEAR, "Speedo gear", 562.0f, 164.0f, 13.0f, 24.0f, HudDrawSpeedoGear, 0 },
    { HUD_SHAPE_MAP, "Map", 19.5f, 162.5f, 70.0f, 70.0f, HudDrawMap, 0 },
    { HUD_SHAPE_POSITION, "Position", 24.0f, 24.0f, 32.0f, 16.0f, HudDrawPosition, 0 },
    { HUD_SHAPE_TIME_RACE, "Time total", 544.0f, 24.0f, 64.0f, 20.0f, HudDrawTimeRace, 0 },
    { HUD_SHAPE_DAM_ENGINE, "Engine Dam", 571.0f, 108.0f, 24.0f, 24.0f, HudDrawEngineDam, 0 },
    { HUD_SHAPE_DAM_TYRE, "Tyre Dam", 595.0f, 108.0f, 24.0f, 24.0f, HudDrawTyreDam, 0 },
    { HUD_SHAPE_DAM_SHOCK, "Shock Dam", 571.0f, 133.0f, 24.0f, 24.0f, HudDrawShockDam, 0 },
    { HUD_SHAPE_DAM_STEERING, "Steering Dam", 595.0f, 133.0f, 24.0f, 24.0f, HudDrawSteeringDam, 0 },
    { HUD_SHAPE_DAM_GEARCHANGE, "Gear Change", 584.0f, 161.0f, 20.0f, 20.0f, HudDrawGearChange, 0 },
    { HUD_SHAPE_DAM_GEARREVERSE, "Reverse Gear", 542.0f, 174.0f, 20.0f, 20.0f, HudDrawGearReverse, 0 },
    { HUD_SHAPE_321GO, "321 GO!", 270.0f, 50.0f, 100.0f, 0.0f, HudDraw321GO, 0 },
    { HUD_SHAPE_REPAIR, "Repairing", 0.0f, 100.0f, 32.0f, 22.0f, HudDrawRepairRecover, 0 },
    { HUD_SHAPE_TIMEUP, "Time up\t", 0.0f, 100.0f, 32.0f, 22.0f, HudDrawTimeUp, 0 },
    { HUD_SHAPE_DAM_REVLIMITER, "Rev Limiter", 593.0f, 161.0f, 20.0f, 20.0f, HudDrawRevLimiter, 0 },
    { HUD_SHAPE_MAX, " ", 0.0f, 0.0f, 0.0f, 0.0f, NULL, 0 }
};
f32 gWideX = 151.0f;
sHudClass gHudVar;
f32 gHudMapZoom;
s32 gNaviInactive;

/*
================
HudInit

Registers the display's script function and fills the table of sines, a whole turn in 4096 steps
================
*/
void HudInit(void)
{
    sHudClass *pG = &gHudVar;
    s32 i;
    f32 f;

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_HUDNAVISYMBOL, ScriptFnHudNaviSymbol);
    pG->goFadeAmount = 4.0f;
    for (i = 0; i < 4096; i++) {
        f = i / 2048.0f;
        f = sinf(f * PI);
        pG->sineTable[i] = f;
    }
}

/*
================
HudTerm

Has nothing to free
================
*/
void HudTerm(void)
{
}

/*
================
HudLvlInit

Takes the shapes for one player or for two, moves them for a wide screen, and sets the colours
================
*/
void HudLvlInit(void)
{
    sHudClass *pG = &gHudVar;
    sShapeDef *pSH;
    s32 i = 0;

    pG->scrResult = 1320.0f;
    pG->scrResultDir = 0;
    pG->timeupCounter = 0;

    if (gCameraVar.numCamerasActive > 1) {
        if (gScriptVar.pGameVarStruct->SplitMode == 0) {
            pSH = carShapes2Vert;
        } else {
            pSH = carShapes2Hori;
        }

        pG->currFont = 7;
    } else {
        pSH = carShapesSingle;
        pG->currFont = 6;
    }

    while (pSH->type != HUD_SHAPE_MAX) {
        strcpy(pG->shapes[0][i].name, pSH->name);
        pG->shapes[0][i].topLeft.x = pSH->topLeftX + 0.5f;
        pG->shapes[0][i].topLeft.y = pSH->topLeftY + 0.5f;

        if (gCameraVar.numCamerasActive > 1 && gScriptVar.pGameVarStruct->SplitMode == 0) {
            if (pG->shapes[0][i].topLeft.y > 64.0f) {
                pG->shapes[0][i].topLeft.y += 24.0f;
            }
            if (gMainVar.wideScreen) {
                pG->shapes[0][i].topLeft.x += 0.5f;
                if (pG->shapes[0][i].topLeft.x > 111.0f) {
                    pG->shapes[0][i].topLeft.x += gWideX * 0.5f;
                } else if (pSH->type == HUD_SHAPE_321GO) {
                    pG->shapes[0][i].topLeft.x += gWideX * 0.25f;
                }
            }
        } else {
            if (pG->shapes[0][i].topLeft.y > 256.0f) {
                pG->shapes[0][i].topLeft.y += 24.0f;
            }
            if (gMainVar.wideScreen) {
                pG->shapes[0][i].topLeft.x += 0.5f;
                if (pG->shapes[0][i].topLeft.x > 302.0f) {
                    pG->shapes[0][i].topLeft.x += gWideX;
                } else if (pSH->type == HUD_SHAPE_321GO || pSH->type == HUD_SHAPE_NAVI) {
                    pG->shapes[0][i].topLeft.x += gWideX * 0.5f;
                }
            }
        }

        pG->shapes[0][i].size.x = pSH->sizeX;
        pG->shapes[0][i].size.y = pSH->sizeY;
        pG->shapes[0][i].HudShapeDraw = pSH->HudShapeDraw;
        pG->shapes[0][i].vehicle = pSH->vehicle;

        pG->shapes[1][i].topLeft.x = pG->shapes[0][i].topLeft.x;
        pG->shapes[1][i].topLeft.y = pG->shapes[0][i].topLeft.y;
        pG->shapes[1][i].size.x = pG->shapes[0][i].size.x;
        pG->shapes[1][i].size.y = pG->shapes[0][i].size.y;
        pG->shapes[1][i].HudShapeDraw = pG->shapes[0][i].HudShapeDraw;
        pG->shapes[1][i].vehicle = pG->shapes[0][i].vehicle;

        pSH++;
        i++;
    }

    pG->shapeMax = i;
    pG->mapOffset.x = 16.0f;
    pG->mapOffset.y = 148.0f;
    pG->textColour = 0xFFE0C000;
    pG->textHighlight = 0xFFE0C080;
    pG->textRed = 0xFFE01030;
    pG->textGreen = 0xFF20C030;
    pG->textHighlight = 0xFFE0C080;    // a second time
    pG->textAlpha = 0xFF00000F;
    pG->dailColour = 0xFF0060FF;
    pG->textShadOff.x = 2.0f;
    pG->textShadOff.y = 2.0f;
    pG->textBoxHigh = 0x80202830;
    pG->textBoxLow = 0;

    pG->pMapRes = gLevelVar.pLevelRes->pMapRes;
}

/*
================
HudLvlTerm

Has nothing to free
================
*/
void HudLvlTerm(void)
{
}

/*
================
HudDrawSpeedo

Draws the dial of the speedometer, which has two pictures, one above the other
================
*/
void HudDrawSpeedo(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;

    if (pG->bSpeedo) {
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);
        XTexClamp(X_CLAMP_CLAMP);
        HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_SPEEDO_UPPER], pSH->topLeft.x, pSH->topLeft.y,
                pSH->size.x, pSH->size.y * 0.5f, 0.001f, 255, 255, 255, 255);
        HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_SPEEDO_LOWER], pSH->topLeft.x, pSH->topLeft.y + 64.0f,
                pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, 255);
    }
}

/*
================
HudDrawSpeedo4P

Draws the small speedometer for two players
================
*/
void HudDrawSpeedo4P(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;

    if (pG->bSpeedo) {
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);
        XTexClamp(X_CLAMP_CLAMP);
        HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_4PLAYER_SPEEDO], pSH->topLeft.x, pSH->topLeft.y,
                pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, 255);
    }
}

/*
================
HudNormText

Writes a text with its shadow
================
*/
void HudNormText(f32 x, f32 y, char *buff, u32 col)
{
    sHudClass *pG = &gHudVar;

    FontSetColour(pG->textAlpha);
    FontPrintAsc(x + pG->textShadOff.x, y + pG->textShadOff.y, true, buff);
    FontSetColour(col);
    FontPrintAsc(x, y, true, buff);
}

/*
================
HudDrawSpeedoText

Draws the speed with three digits, in miles an hour
================
*/
void HudDrawSpeedoText(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;

    if (pG->bSpeedo) {
        char buff[32];    // unused in the original; the debug info lists it
        s32 s;

        s = fabsf(pVeh->vehPhysics.Body.fSpeedVis) * 3.6f / 1.6093f;
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);

        HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_SPEEDO00 + s / 100 % 10], pSH->topLeft.x, pSH->topLeft.y,
                pSH->size.x, pSH->size.y, 0.001f, pG->textColour >> 16, pG->textColour >> 8, pG->textColour, 255);
        HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_SPEEDO00 + s / 10 % 10], pSH->topLeft.x + 21.0f, pSH->topLeft.y,
                pSH->size.x, pSH->size.y, 0.001f, pG->textColour >> 16, pG->textColour >> 8, pG->textColour, 255);
        HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_SPEEDO00 + s % 10], pSH->topLeft.x + 42.0f, pSH->topLeft.y,
                pSH->size.x, pSH->size.y, 0.001f, pG->textColour >> 16, pG->textColour >> 8, pG->textColour, 255);
    }
}

f32 bogey1 = 44.0f;
f32 bogey2 = 44.0f;
f32 bogey3 = 1.95f;

/*
================
HudDrawRevsDial

Draws the hand of the rev counter
================
*/
void HudDrawRevsDial(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;

    if (pG->bSpeedo) {
        sXTexture *tex;
        f32 s;
        f32 c;
        f32 x;
        f32 speed;
        s32 i;    // our name
        sXSprite spr;
        f32 u;
        f32 v;
        f32 z = 0.001f;

        tex = gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DIAL];
        spr.pos[1].x = 52.0f;
        spr.pos[2].x = 52.0f;
        spr.pos[1].y = pSH->size.y;
        spr.pos[2].y = -pSH->size.y;
        spr.pos[3].x = pSH->size.x;
        spr.pos[3].y = -pSH->size.y;
        spr.pos[0].x = pSH->size.x;
        spr.pos[0].y = pSH->size.y;

        speed = pVeh->vehPhysics.enginerpm * 180.0f / 10000.0f * ONE_DEGREE;
        speed = fabsf(speed);
        s = HudSin((speed + -1.25f * PI) * (2048.0f / PI));
        c = HudCos((speed + -1.25f * PI) * (2048.0f / PI));

        for (i = 0; i < 4; i++) {
            x = spr.pos[i].x * c + spr.pos[i].y * s;
            spr.pos[i].y = spr.pos[i].x * s - spr.pos[i].y * c;

            spr.pos[i].x = x + pSH->topLeft.x;
            spr.pos[i].y += pSH->topLeft.y;
        }

        u = tex->width;
        v = tex->height;

        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);

        spr.r = pG->dailColour & 0xFF;
        spr.g = (pG->dailColour >> 8) & 0xFF;
        spr.b = (pG->dailColour >> 16) & 0xFF;
        spr.a = (pG->dailColour >> 24) & 0xFF;
        spr.pos[0].z = z;
        spr.texture[0].x = u;
        spr.texture[0].y = 0.0f;
        spr.pos[1].z = z;
        spr.texture[1].x = u;
        spr.texture[1].y = v;
        spr.pos[2].z = z;
        spr.texture[2].x = 0.0f;
        spr.texture[2].y = v;
        spr.pos[3].z = z;
        spr.texture[3].x = 0.0f;
        spr.texture[3].y = 0.0f;
        XDisable(X_LIGHTING);
        XSetTexture(0, tex);
        XSprite(&spr);
        XSetTexture(0, NULL);
    }
}

/*
================
HudDrawSpeedoGear

Draws the gear, and whether the gears are changed by hand
================
*/
void HudDrawSpeedoGear(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;

    if (pG->bSpeedo) {
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);
        if (pVeh->vehPhysics.gear == -1) {
            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_GEAR_R], pSH->topLeft.x, pSH->topLeft.y,
                    pSH->size.x, pSH->size.y, 0.001f, pG->textColour >> 16, pG->textColour >> 8, pG->textColour, 255);
        } else if (pVeh->vehPhysics.gear == 0) {
            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_GEAR_N], pSH->topLeft.x, pSH->topLeft.y,
                    pSH->size.x, pSH->size.y, 0.001f, pG->textColour >> 16, pG->textColour >> 8, pG->textColour, 255);
        } else {
            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_GEAR00 + pVeh->vehPhysics.gear], pSH->topLeft.x, pSH->topLeft.y,
                    pSH->size.x, pSH->size.y, 0.001f, pG->textColour >> 16, pG->textColour >> 8, pG->textColour, 255);
        }
        if (pVeh->vehPhysics.engine.uGearing == 0) {
            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_AT], pSH->topLeft.x + 14.0f, pSH->topLeft.y + 9.0f,
                    16.0f, 16.0f, 0.001f, pG->textColour >> 16, pG->textColour >> 8, pG->textColour, 255);
        } else {
            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_MT], pSH->topLeft.x + 14.0f, pSH->topLeft.y + 9.0f,
                    16.0f, 16.0f, 0.001f, pG->textColour >> 16, pG->textColour >> 8, pG->textColour, 255);
        }
    }
}

/*
================
HudDrawGearChange

Lets a blue glow fade after a change of gear
================
*/
void HudDrawGearChange(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    s32 a;    // our name

    if (pG->bSpeedo) {
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);
        if (pVeh->vehPhysics.gearFxCount) {
            a = pVeh->vehPhysics.gearFxCount * 3;
            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_GLOW_BLUE], pSH->topLeft.x, pSH->topLeft.y,
                    pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, a);
        }
    }
}

/*
================
HudDrawGearReverse

Draws a white glow, the light for the reverse gear
================
*/
void HudDrawGearReverse(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;

    if (pG->bSpeedo) {
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);

        if (pVeh->vehPhysics.gear == -1) {
            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_GLOW_WHITE], pSH->topLeft.x, pSH->topLeft.y,
                    pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, 128);
        }
    }
}

/*
================
HudDrawRevLimiter

Lets a red glow fade after the engine has turned too fast
================
*/
void HudDrawRevLimiter(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    s32 a;    // our name

    if (pG->bSpeedo) {
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);

        if (pVeh->vehPhysics.revFxCount) {
            a = pVeh->vehPhysics.revFxCount * 3;
            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_GLOW_RED], pSH->topLeft.x, pSH->topLeft.y,
                    pSH->size.x, pSH->size.y, 0.001f, 200, 200, 200, a);
        }
    }
}

/*
================
HudSprite

Draws a texture on a rectangle, with a colour
================
*/
void HudSprite(sXTexture *tex, f32 x, f32 y, f32 w, f32 h, f32 z, u8 r, u8 g, u8 b, u8 a)
{
    sXSprite spr;
    f32 u, v;

    u = tex->width;
    v = tex->height;

    spr.r = r;
    spr.g = g;
    spr.b = b;
    spr.a = a;
    spr.pos[0].x = x;
    spr.pos[0].y = y + h;
    spr.pos[0].z = z;
    spr.texture[0].x = 0.0f;
    spr.texture[0].y = 0.0f;
    spr.pos[1].x = x + w;
    spr.pos[1].y = y + h;
    spr.pos[1].z = z;
    spr.texture[1].x = u;
    spr.texture[1].y = 0.0f;
    spr.pos[2].x = x + w;
    spr.pos[2].y = y;
    spr.pos[2].z = z;
    spr.texture[2].x = u;
    spr.texture[2].y = v;
    spr.pos[3].x = x;
    spr.pos[3].y = y;
    spr.pos[3].z = z;
    spr.texture[3].x = 0.0f;
    spr.texture[3].y = v;
    XDisable(X_LIGHTING);
    XSetTexture(0, tex);
    XSprite(&spr);
    XSetTexture(0, NULL);
}

/*
================
HudDrawShadingBox

Draws a rectangle behind a text, which goes from one colour on the left to another on the right
================
*/
void HudDrawShadingBox(f32 x1, f32 y1, f32 x2, f32 y2, u32 textBoxLow, u32 textBoxHigh)
{
    sXSprite spr;
    f32 z = 0.02f;
    f32 u, v, u2, v2;
    u32 rgba[4];

    u = gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_03]->width * 0.5f;
    v = gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_03]->height * 0.5f;

    u2 = u + 0.1f;
    v2 = v + 0.1f;

    spr.pos[0].x = x1;
    spr.pos[0].y = y1;
    spr.pos[0].z = z;
    spr.texture[0].x = u;
    spr.texture[0].y = v;
    spr.pos[1].x = x2;
    spr.pos[1].y = y1;
    spr.pos[1].z = z;
    spr.texture[1].x = u2;
    spr.texture[1].y = v;
    spr.pos[2].x = x2;
    spr.pos[2].y = y2;
    spr.pos[2].z = z;
    spr.texture[2].x = u2;
    spr.texture[2].y = v2;
    spr.pos[3].x = x1;
    spr.pos[3].y = y2;
    spr.pos[3].z = z;
    spr.texture[3].x = u;
    spr.texture[3].y = v2;
    XEnable(X_BLEND);
    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XDepthMask(false);
    XDisable(X_DEPTH_TEST);
    XSetTexture(0, gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_03]);
    rgba[0] = textBoxHigh;
    rgba[1] = textBoxLow;
    rgba[2] = textBoxLow;
    rgba[3] = textBoxHigh;
    XSprite2(&spr, rgba);
}

f32 poe = 4.712389f;

/*
================
HudDrawMap

Draws the piece of the map around the player, turned the way the player drives, with a blob for each vehicle that is near. In levels 6 and 8 the
next check point is marked, too, with a pulsing glow and a hand that points at it
================
*/
void HudDrawMap(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;

    if (pG->bMap) {
        sXTexture *tex;
        s32 i;
        f32 s, c, x, y;
        f32 angle;
        f32 scale;
        f32 xo, yo;
        sXSprite spr;
        f32 u = 1.0f, v = 1.0f, z = 0.4f;
        u32 tag;
        sVec3 *pPos;
        sVec3 pos;    // unused in the original; the debug info lists it
        f32 l;
        s32 alpha;

        if (pG->pMapRes && pG->pMapRes->pMapTexture) {
            XEnable(X_BLEND);

            // where the background picture is opaque it goes into the depth buffer in front of everything, so that the map isn't drawn there
            XEnable(X_DEPTH_TEST);
            XDepthMask(true);

            XEnable(X_ALPHA_TEST);
            XAlphaFunc(X_COMP_GREATER, 1);

            XBlendFunc(0, X_BLEND_ALPHACHANNEL);

            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_MAP_BACKGROUND], pSH->topLeft.x, pSH->topLeft.y,
                    pSH->size.x, pSH->size.y, 0.001f, 0, 0, 0, 1);
            XDisable(X_ALPHA_TEST);

            xo = pG->pMapRes->offsetX / 512.0f;
            yo = 1.0f - pG->pMapRes->offsetY / 512.0f;
            angle = -4.712389f - atan2f(pVeh->vehPhysics.Body.mOrientation.Zx, pVeh->vehPhysics.Body.mOrientation.Zz);
            xo += (pVeh->vehPhysics.Body.vPosition.x - pG->pMapRes->offsetRealX) / pG->pMapRes->scale;
            yo += (pVeh->vehPhysics.Body.vPosition.z - pG->pMapRes->offsetRealY) / pG->pMapRes->scale;

            scale = gHudMapZoom / pG->pMapRes->scale;
            spr.texture[0].x = -scale;
            spr.texture[0].y = -scale;
            spr.texture[1].x = -scale;
            spr.texture[1].y = scale;
            spr.texture[2].x = scale;
            spr.texture[2].y = scale;
            spr.texture[3].x = scale;
            spr.texture[3].y = -scale;

            s = HudSin(angle * (2048.0f / PI));
            c = HudCos(angle * (2048.0f / PI));

            tag = 0;
            for (i = 0; i < 4; i++) {
                x = spr.texture[i].x * c + spr.texture[i].y * s;
                spr.texture[i].y = spr.texture[i].x * s - spr.texture[i].y * c;

                spr.texture[i].x = x + xo;
                spr.texture[i].y += yo;
                if (spr.texture[i].x < 0.0f) {
                    tag |= 1;
                }
                if (spr.texture[i].y < 0.0f) {
                    tag |= 2;
                }
                spr.texture[i].x *= pG->pMapRes->pMapTexture->width;
                spr.texture[i].y *= pG->pMapRes->pMapTexture->height;
            }

            // no coordinate may be less than 0
            for (i = 0; i < 4; i++) {
                if (tag & 1) {
                    spr.texture[i].x += pG->pMapRes->pMapTexture->width;
                }
                if (tag & 2) {
                    spr.texture[i].y += pG->pMapRes->pMapTexture->height;
                }
            }

            XEnable(X_BLEND);
            XBlendFunc(0, X_BLEND_ALPHACHANNEL);
            XTexClamp(X_CLAMP_REPEAT);

            spr.r = 255;
            spr.g = 255;
            spr.b = 255;

            if (gLevelVar.pLevelRes->pDuneLevel) {
                spr.a = 192;
            } else {
                spr.a = 100;
            }
            spr.pos[0].x = pSH->topLeft.x;
            spr.pos[0].y = pSH->topLeft.y + pSH->size.x;    // the map is a square
            spr.pos[0].z = z;
            spr.pos[1].x = pSH->topLeft.x + pSH->size.x;
            spr.pos[1].y = pSH->topLeft.y + pSH->size.y;
            spr.pos[1].z = z;
            spr.pos[2].x = pSH->topLeft.x + pSH->size.x;
            spr.pos[2].y = pSH->topLeft.y;
            spr.pos[2].z = z;
            spr.pos[3].x = pSH->topLeft.x;
            spr.pos[3].y = pSH->topLeft.y;
            spr.pos[3].z = z;
            XSetTexture(0, pG->pMapRes->pMapTexture);

            XSprite(&spr);

            XDepthMask(false);

            XBlendFunc(0, X_BLEND_ALPHACHANNEL);
            XDisable(X_DEPTH_TEST);
            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_MAPSHADER], pSH->topLeft.x - 1.0f, pSH->topLeft.y - 0.5f,
                    pSH->size.x + 2.0f, pSH->size.y + 1.0f, z * 0.5f, 0, 0, 0, 255);
            XEnable(X_DEPTH_TEST);

            for (i = 0; i < gVehicleVar.vehicleNumActive; i++) {
                sVehicle *pVehicle = &gVehicleVar.Vehicle[i];
                sVehiclePhysics *pV = &pVehicle->vehPhysics;

                if (i != pG->camNum) {
                    s = HudSin((angle + poe) * (2048.0f / PI));
                    c = HudCos((angle + poe) * (2048.0f / PI));

                    xo = pV->Body.vPosition.x - pVeh->vehPhysics.Body.vPosition.x;
                    yo = pV->Body.vPosition.z - pVeh->vehPhysics.Body.vPosition.z;
                    x = (xo * c + yo * s) * pSH->size.x / (gHudMapZoom * 2.0f);
                    y = (xo * s - yo * c) * pSH->size.x / (gHudMapZoom * 2.0f);
                    l = sqrtf(x * x + y * y);
                    l = pSH->size.x * 0.7f - pSH->size.x * 0.25f - l;

                    if (l > 0.0f) {
                        // it fades towards the edge
                        alpha = l * 32.0f;
                        if (alpha > 255) {
                            alpha = 255;
                        }
                        HudSprite(pG->pMapRes->pMapBlob, pSH->topLeft.x + x + pSH->size.x * 0.5f - pSH->size.x * 0.0625f,
                                pSH->topLeft.y + y + pSH->size.y * 0.5f - pSH->size.y * 0.0625f, pSH->size.x * 0.125f, pSH->size.y * 0.125f,
                                0.4f, 0, 32, 224, alpha);
                    }
                }
            }

            HudSprite(pG->pMapRes->pMapBlob, pSH->topLeft.x + pSH->size.x * 0.5f - pSH->size.x * 0.0625f,
                    pSH->topLeft.y + pSH->size.y * 0.5f - pSH->size.y * 0.0625f, pSH->size.x * 0.125f, pSH->size.y * 0.125f,
                    0.4f, 255, 224, 32, 255);

            if ((gGameVar.level == 6 || gGameVar.level == 8) && pVeh->pCheckPointTrigger) {
                f32 si, uv, minX, minY, maxX, maxY;

                pPos = TriggerGetPos(pVeh->pCheckPointTrigger);

                yo = pPos->x - pVeh->vehPhysics.Body.vPosition.x;
                xo = -(pPos->z - pVeh->vehPhysics.Body.vPosition.z);
                s = HudSin(angle * (2048.0f / PI));
                c = HudCos(angle * (2048.0f / PI));

                x = (xo * c + yo * s) * pSH->size.x / (gHudMapZoom * 2.0f);
                y = (xo * s - yo * c) * pSH->size.x / (gHudMapZoom * 2.0f);
                l = sqrtf(x * x + y * y);
                l = pSH->size.x * 0.45f - l;

                // the glow grows and fades, and is cut off at the edges of the map
                si = (pG->blinker & 63) * 2;
                x += pSH->size.x * 0.5f;
                y += pSH->size.y * 0.5f;
                uv = 16.0f;
                alpha = 255 - (pG->blinker & 63) * 4;

                XTexClamp(X_CLAMP_CLAMP);

                minX = pSH->topLeft.x;
                minY = pSH->topLeft.y;
                maxX = pSH->topLeft.x + pSH->size.x;
                maxY = pSH->topLeft.y + pSH->size.y;

                spr.r = 255;
                spr.g = 255;
                spr.b = 255;
                spr.a = alpha;
                spr.pos[0].x = pSH->topLeft.x + x - si;
                spr.pos[0].y = pSH->topLeft.y + y - si;
                spr.pos[0].z = z;
                spr.texture[0].x = 0.0f;
                spr.texture[0].y = 0.0f;
                spr.pos[1].x = pSH->topLeft.x + x + si;
                spr.pos[1].y = pSH->topLeft.y + y - si;
                spr.pos[1].z = z;
                spr.texture[1].x = uv;
                spr.texture[1].y = 0.0f;
                spr.pos[2].x = pSH->topLeft.x + x + si;
                spr.pos[2].y = pSH->topLeft.y + y + si;
                spr.pos[2].z = z;
                spr.texture[2].x = uv;
                spr.texture[2].y = uv;
                spr.pos[3].x = pSH->topLeft.x + x - si;
                spr.pos[3].y = pSH->topLeft.y + y + si;
                spr.pos[3].z = z;
                spr.texture[3].x = 0.0f;
                spr.texture[3].y = uv;

                if (spr.pos[0].x > maxX) {
                    goto noGlow;
                }
                if (spr.pos[0].y > maxY) {
                    goto noGlow;
                }
                if (spr.pos[2].x < minX) {
                    goto noGlow;
                }
                if (spr.pos[2].y < minY) {
                    goto noGlow;
                }

                if (spr.pos[2].x > maxX) {
                    maxX = spr.pos[2].x - maxX;
                    spr.pos[2].x = spr.pos[1].x = spr.pos[2].x - maxX;
                    spr.texture[2].x = spr.texture[1].x = spr.texture[2].x - maxX * (128.0f / si * (1.0f / uv));
                }
                if (spr.pos[2].y > maxY) {
                    maxY = spr.pos[2].y - maxY;
                    spr.pos[3].y = spr.pos[2].y = spr.pos[2].y - maxY;
                    spr.texture[3].y = spr.texture[2].y = spr.texture[2].y - maxY * (128.0f / si * (1.0f / uv));
                }

                if (spr.pos[0].x < minX) {
                    minX = minX - spr.pos[0].x;
                    spr.pos[3].x = spr.pos[0].x = spr.pos[0].x + minX;
                    spr.texture[3].x = spr.texture[0].x = spr.texture[0].x + minX * (128.0f / si * (1.0f / uv));
                }

                if (spr.pos[0].y < minY) {
                    minY = minY - spr.pos[0].y;
                    spr.pos[1].y = spr.pos[0].y = spr.pos[0].y + minY;
                    spr.texture[1].y = spr.texture[0].y = spr.texture[0].y + minY * (128.0f / si * (1.0f / uv));
                }
                XSetTexture(0, gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_GLOW_RED]);
                XSprite(&spr);
            noGlow:

                if (l > 0.0f) {
                    HudSprite(pG->pMapRes->pMapBlob, pSH->topLeft.x + x - pSH->size.x / 24.0f, pSH->topLeft.y + y - pSH->size.y / 24.0f,
                            pSH->size.x / 12.0f, pSH->size.y / 12.0f, 0.4f, 224, 224, 224, alpha >> 1);
                }

                // the hand
                if (gCameraVar.numCamerasActive == 1) {
                    spr.pos[1].x = 63.0f;
                    spr.pos[2].x = 63.0f;
                    spr.pos[1].y = 8.0f;
                    spr.pos[2].y = -8.0f;
                    spr.pos[3].x = 44.0f;
                    spr.pos[3].y = -8.0f;
                    spr.pos[0].x = 44.0f;
                    spr.pos[0].y = 8.0f;
                } else {
                    spr.pos[1].x = 35.0f;
                    spr.pos[2].x = 35.0f;
                    spr.pos[1].y = 4.0f;
                    spr.pos[2].y = -4.0f;
                    spr.pos[3].x = 24.0f;
                    spr.pos[3].y = -4.0f;
                    spr.pos[0].x = 24.0f;
                    spr.pos[0].y = 4.0f;
                }

                xo = PI - atan2f(pPos->x - pVeh->vehPhysics.Body.vPosition.x, pPos->z - pVeh->vehPhysics.Body.vPosition.z);
                s = HudSin((angle - xo) * (2048.0f / PI));
                c = HudCos((angle - xo) * (2048.0f / PI));

                for (i = 0; i < 4; i++) {
                    x = spr.pos[i].x * c + spr.pos[i].y * s;
                    spr.pos[i].y = spr.pos[i].x * s - spr.pos[i].y * c;

                    spr.pos[i].x = x + pSH->topLeft.x + pSH->size.x * 0.5f;
                    spr.pos[i].y += pSH->topLeft.y + pSH->size.y * 0.5f;
                }

                tex = gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DIAL];

                u = tex->width;
                v = tex->height;

                XTexClamp(X_CLAMP_CLAMP);
                XEnable(X_BLEND);
                XBlendFunc(0, X_BLEND_ALPHACHANNEL);

                z = 0.001f;
                spr.r = pG->dailColour & 0xFF;
                spr.g = (pG->dailColour >> 8) & 0xFF;
                spr.b = (pG->dailColour >> 16) & 0xFF;
                spr.a = (pG->dailColour >> 24) & 0xFF;
                spr.pos[0].z = z;
                spr.texture[0].x = u;
                spr.texture[0].y = 0.0f;
                spr.pos[1].z = z;
                spr.texture[1].x = u;
                spr.texture[1].y = v;
                spr.pos[2].z = z;
                spr.texture[2].x = 0.0f;
                spr.texture[2].y = v;
                spr.pos[3].z = z;
                spr.texture[3].x = 0.0f;
                spr.texture[3].y = 0.0f;
                XSetTexture(0, tex);
                XSprite(&spr);
            }

            // the player's own blob, once more
            HudSprite(pG->pMapRes->pMapBlob, pSH->topLeft.x + pSH->size.x * 0.5f - pSH->size.x * 0.0625f,
                    pSH->topLeft.y + pSH->size.y * 0.5f - pSH->size.y * 0.0625f, pSH->size.x * 0.125f, pSH->size.y * 0.125f,
                    z, 255, 224, 32, 255);
        }
    }
}

/*
================
HudCalcDam

The colour of a damage: green, then yellow, then red. Nothing is coloured when all is damaged
================
*/
void HudCalcDam(f32 dam, s32 *r, s32 *g)
{
    if (dam >= 1.0f) {
        *r = 0;
        *g = 0;
        return;
    }
    *r = dam * 512.0f;
    if (*r > 255) {
        *r = 255;
    }
    *g = (1.0f - dam) * 512.0f;
    if (*g > 255) {
        *g = 255;
    } else if (*g < 0) {
        *g = 0;
    }
}

s32 gDamGlob = 255;

/*
================
HudDrawEngineDam

Draws the engine's symbol in the colour of its damage. It blinks when the damage is complete
================
*/
void HudDrawEngineDam(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    if (pG->bSpeedo) {
        s32 v;

        v = pVeh->vehPhysics.damLevelEngine * 4.0f;
        if (v != 0) {
            if (v == 4) {
                XEnable(X_BLEND);
                XBlendFunc(0, X_BLEND_ALPHACHANNEL);
                if (pG->blinker & 16) {
                    HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_ENG_RED], pSH->topLeft.x, pSH->topLeft.y,
                            pSH->size.x, pSH->size.y, 0.001f, 0, 0, 0, gDamGlob);
                } else {
                    HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_ENG_RED], pSH->topLeft.x, pSH->topLeft.y,
                            pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, gDamGlob);
                }
            } else {
                XEnable(X_BLEND);
                XBlendFunc(0, X_BLEND_ALPHACHANNEL);
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_ENG_GRA + v], pSH->topLeft.x, pSH->topLeft.y,
                        pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, gDamGlob);
            }
        }
    }
}

/*
================
HudDrawSteeringDam

The same for the steering
================
*/
void HudDrawSteeringDam(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    if (pG->bSpeedo) {
        s32 v;

        v = pVeh->vehPhysics.damLevelSteering * 4.0f;
        if (v != 0) {
            if (v == 4) {
                XEnable(X_BLEND);
                XBlendFunc(0, X_BLEND_ALPHACHANNEL);
                if (pG->blinker & 16) {
                    HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_STE_RED], pSH->topLeft.x, pSH->topLeft.y,
                            pSH->size.x, pSH->size.y, 0.001f, 0, 0, 0, gDamGlob);
                } else {
                    HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_STE_RED], pSH->topLeft.x, pSH->topLeft.y,
                            pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, gDamGlob);
                }
            } else {
                XEnable(X_BLEND);
                XBlendFunc(0, X_BLEND_ALPHACHANNEL);
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_STE_GRA + v], pSH->topLeft.x, pSH->topLeft.y,
                        pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, gDamGlob);
            }
        }
    }
}

/*
================
HudDrawShockDam

The same for the shock absorbers
================
*/
void HudDrawShockDam(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    if (pG->bSpeedo) {
        s32 v;

        v = pVeh->vehPhysics.damLevelShocks * 4.0f;
        if (v != 0) {
            if (v == 4) {
                XEnable(X_BLEND);
                XBlendFunc(0, X_BLEND_ALPHACHANNEL);
                if (pG->blinker & 16) {
                    HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_SHO_RED], pSH->topLeft.x, pSH->topLeft.y,
                            pSH->size.x, pSH->size.y, 0.001f, 0, 0, 0, gDamGlob);
                } else {
                    HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_SHO_RED], pSH->topLeft.x, pSH->topLeft.y,
                            pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, gDamGlob);
                }
            } else {
                XEnable(X_BLEND);
                XBlendFunc(0, X_BLEND_ALPHACHANNEL);
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_SHO_GRA + v], pSH->topLeft.x, pSH->topLeft.y,
                        pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, gDamGlob);
            }
        }
    }
}

/*
================
HudDrawTyreDam

The same for the tyres
================
*/
void HudDrawTyreDam(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    if (pG->bSpeedo) {
        s32 v;

        v = pVeh->vehPhysics.damLevelTyres * 4.0f;

        if (v != 0) {
            if (v == 4) {
                XEnable(X_BLEND);
                XBlendFunc(0, X_BLEND_ALPHACHANNEL);
                if (pG->blinker & 16) {
                    HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_TYR_RED], pSH->topLeft.x, pSH->topLeft.y,
                            pSH->size.x, pSH->size.y, 0.001f, 0, 0, 0, gDamGlob >> 1);
                } else {
                    HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_TYR_RED], pSH->topLeft.x, pSH->topLeft.y,
                            pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, gDamGlob);
                }
            } else {
                XEnable(X_BLEND);
                XBlendFunc(0, X_BLEND_ALPHACHANNEL);
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_DAM_TYR_GRA + v], pSH->topLeft.x, pSH->topLeft.y,
                        pSH->size.x, pSH->size.y, 0.001f, 255, 255, 255, gDamGlob);
            }
        }
    }
}

/*
================
HudDrawTimeCheckPoint

Writes a fixed time. No table of shapes has it
================
*/
void HudDrawTimeCheckPoint(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    char buff[32];

    FontSetGroupFont(gpConsoleFontGroup, pG->currFont);

    FontSetColour(pG->textColour);
    FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y, true, "time left:");

    sprintf(buff, "01:02:93");
    FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y + pSH->size.y, true, buff);
}

/*
================
HudDrawTimeRace

Writes the player's times, each on a box of its own: in a time trial and in the campaign the whole time, in a race and for several players those of
the laps
================
*/
void HudDrawTimeRace(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    char buff[32];
    s32 lap;
    s32 max;
    s32 time;    // our name

    FontSetGroupFont(gpConsoleFontGroup, pG->currFont);

    switch (gGameVar.gameType) {
    case GAME_TYPE_TIMETRIAL:
        HudDrawShadingBox(pSH->topLeft.x - 4.0f, pSH->topLeft.y, pSH->topLeft.x + pSH->size.x, pSH->topLeft.y + pSH->size.y - 2.0f,
                pG->textBoxLow, pG->textBoxHigh);

        strcpy(buff, VehicleAIResult(VehicleAIResultPlayerRow(0, 7), 7));
        HudNormText(pSH->topLeft.x, pSH->topLeft.y, buff, pG->textColour);
        break;

    case GAME_TYPE_CAMPAIGN:
        strcpy(buff, VehicleAIResult(VehicleAIResultPlayerRow(0, 7), 7));

        HudDrawShadingBox(pSH->topLeft.x - 4.0f, pSH->topLeft.y, pSH->topLeft.x + pSH->size.x, pSH->topLeft.y + pSH->size.y - 2.0f,
                pG->textBoxLow, pG->textBoxHigh);
        HudNormText(pSH->topLeft.x, pSH->topLeft.y, buff, pG->textColour);

        HudDrawShadingBox(pSH->topLeft.x - 18.0f, pSH->topLeft.y + 32.0f, pSH->topLeft.x + pSH->size.x,
                pSH->topLeft.y + pSH->size.y - 2.0f + 32.0f, pG->textBoxLow, pG->textBoxHigh);

        strcpy(buff, VehicleAIResult(VehicleAIResultPlayerRow(0, 12), 12));
        HudNormText(pSH->topLeft.x - 16.0f, pSH->topLeft.y + 32.0f, buff, buff[0] == '-' ? pG->textGreen : pG->textRed);

        if (gCameraVar.pCamera->mode == CAMERA_MODE_ANIM && (pG->blinker & 32)) {
            time = gGameVar.campaignQualify / 10;
            sprintf(buff, "Qualify: %.2u:%.2u.%.2u", time / 6000 % 60, time / 100 % 60, time % 100);
            HudNormText(pSH->topLeft.x - 220.0f, pSH->topLeft.y + 32.0f, buff, pG->textColour);
        }

        if (gGameVar.maxLaps > 1) {
            for (lap = 0; lap < gGameVar.maxLaps - 1; lap++) {
                HudDrawShadingBox(pSH->topLeft.x - 4.0f, pSH->topLeft.y + 80.0f + lap * pSH->size.y, pSH->topLeft.x + pSH->size.x,
                        pSH->topLeft.y + 80.0f + lap * pSH->size.y + pSH->size.y - 2.0f, pG->textBoxLow, pG->textBoxHigh);
            }
        }
        if (pVeh->progress.lap_count != 0) {
            max = pVeh->progress.lap_count;
            if (max > gGameVar.maxLaps - 1) {
                max = gGameVar.maxLaps - 1;
            }

            for (lap = 0; lap < max; lap++) {
                strcpy(buff, VehicleAIResult(lap * 5 + 5 + VehicleAIResultPlayerRow(pVeh->idx, 250), 250));

                HudNormText(pSH->topLeft.x, pSH->topLeft.y + 80.0f + lap * pSH->size.y, buff, pG->textColour);
            }
        }
        break;

    case GAME_TYPE_ARCADE:
    case GAME_TYPE_MULTIPLAYER:
        max = pVeh->progress.lap_count;
        if (max > gGameVar.maxLaps - 1) {
            max = gGameVar.maxLaps - 1;
        }

        strcpy(buff, VehicleAIResult(max * 5 + 5 + VehicleAIResultPlayerRow(pVeh->idx, 250), 250));

        HudDrawShadingBox(pSH->topLeft.x - 4.0f, pSH->topLeft.y, pSH->topLeft.x + pSH->size.x, pSH->topLeft.y + pSH->size.y - 2.0f,
                pG->textBoxLow, pG->textBoxHigh);
        HudNormText(pSH->topLeft.x, pSH->topLeft.y, buff, pG->textColour);

        if (gGameVar.maxLaps > 1) {
            for (lap = 0; lap < gGameVar.maxLaps - 1; lap++) {
                HudDrawShadingBox(pSH->topLeft.x - 4.0f, pSH->topLeft.y + 32.0f + lap * pSH->size.y, pSH->topLeft.x + pSH->size.x,
                        pSH->topLeft.y + 32.0f + lap * pSH->size.y + pSH->size.y - 2.0f, pG->textBoxLow, pG->textBoxHigh);
            }
            if (pVeh->progress.lap_count != 0) {
                max = pVeh->progress.lap_count;
                if (max > gGameVar.maxLaps - 1) {
                    max = gGameVar.maxLaps - 1;
                }

                for (lap = 0; lap < max; lap++) {
                    strcpy(buff, VehicleAIResult(lap * 5 + 5 + VehicleAIResultPlayerRow(pVeh->idx, 250), 250));
                    HudNormText(pSH->topLeft.x, pSH->topLeft.y + 32.0f + lap * pSH->size.y, buff, pG->textColour);
                }
            }
        }
        break;
    }
}

/*
================
HudDrawPosition

Writes a table with the player's place in it. In a time trial it has the times of the lap, in a race and for several players only the player's own
row, and in the campaign the rows around the player's, which come in from the left and leave again
================
*/
void HudDrawPosition(sShapeInfo *pSH, sVehicle *pVeh)
{
    char buff[128];

    // where the four columns stand, how far apart the rows are (the fifth number of ayo), and which result each column has
    static const s32 axo_a[4] = { 25, 34, 52, 52 };
    static const s32 axo_c[4] = { 25, 52, 52, 102 };
    static const s32 ayo_c[5] = { 5, 0, 14, 0, 37 };
    static const s32 axo_tt[4] = { 0, 26, 102, 300 };
    static const s32 ayo_tt[5] = { 0, 0, 0, 0, 18 };
    const s32 *ayo = ayo_c;
    const s32 *axo = axo_c;
    static const s32 acol_c[4] = { 22, -1, 17, 23 };
    static const s32 acol_a1[4] = { 6, -1, 1, 11 };
    static const s32 acol_a2[4] = { 6, -1, 1, 7 };
    static const s32 acol_tt[4] = { 240, 247, 251, -1 };
    const int *acol = acol_c;

    s32 cn = 3;
    s32 col, row, playerPos;
    sHudClass *pG = &gHudVar;    // our name
    s32 xp = pSH->topLeft.x, sx = xp + pG->textShadOff.x, xn;
    s32 yp = pSH->topLeft.y, sy = yp + pG->textShadOff.y;

    FontSetGroupFont(gpConsoleFontGroup, 7);
    if (gGameVar.gameType == GAME_TYPE_TIMETRIAL) {
        int lap_count = MIN(gGameVar.maxLaps - 1, pVeh->progress.lap_count);
        lap_count = MAX(lap_count, 0);

        axo = axo_tt;
        ayo = ayo_tt;
        acol = acol_tt;

        cn = 5;
        row = lap_count * 5 + 5;

        HudDrawShadingBox(xp + 183.0f, yp - 2.0f, xp, yp + ayo[4] * cn + 3.0f, pG->textBoxLow, pG->textBoxHigh);

        yp += ayo[4] * 4;
    } else if (gGameVar.gameType == GAME_TYPE_ARCADE || gGameVar.gameType == GAME_TYPE_MULTIPLAYER) {
        s32 player = pG->camNum;    // our name

        acol = acol_a1;
        playerPos = row = VehicleAIResultPlayerRow(player, acol[0]);
        if (gGameVar.gameType == GAME_TYPE_MULTIPLAYER && gGameVar.bRaceCompleted) {
            acol = acol_a2;
        }
        axo = axo_a;
        cn = 1;
    } else {
        s32 player = 0;    // our name

        playerPos = row = VehicleAIResultPlayerRow(player, acol[0]);
        VehicleAIResult(row, 27);
        xp -= (s32) pG->scrResult;

        axo = axo_a;

        row = MAX(row, 3);

        yp += ayo[4] * MIN(row, 2);

        if (pG->scrResultDir > 0) {
            pG->scrResult *= 0.9f;
            if (pG->scrResult < 0.00000001f) {
                pG->scrResultDir = -1;
            }
        } else if (pG->scrResultDir < 0) {
            pG->scrResult /= 0.9f;
            if (pG->scrResult > 1000.0f) {
                pG->scrResultDir = 0;
            }
        }
    }

    if (pG->scrResultDir != 0 || gGameVar.gameType != GAME_TYPE_CAMPAIGN) {
        FontSetGroupFont(gpConsoleFontGroup, 7);
        FontSetColour(pG->textColour);

        sx = xp + pG->textShadOff.x;
        sy = yp + pG->textShadOff.y;

        while (cn-- && row > 0) {
            char last_c = ' ';

            for (col = 0; col < 4; col++) {
                int xo = axo[col], yo = ayo[col];
                char *result = acol[col] != -1 ? VehicleAIResult(row, acol[col]) : " ";
                u32 colour = pG->textColour;
                if ((acol[col] & 15) == 11) {
                    last_c = *result;

                    if (gGameVar.gameType == GAME_TYPE_ARCADE && (last_c == '+' || last_c == '-')) {
                        result++;
                    }
                }

                switch (last_c) {
                case '-':
                    colour = 0xFF20C030;
                    break;
                case '+':
                    colour = 0xFFA01030;
                    break;
                }

                if (gGameVar.gameType == GAME_TYPE_CAMPAIGN || gGameVar.gameType == GAME_TYPE_ARCADE || gGameVar.gameType == GAME_TYPE_MULTIPLAYER) {
                    if (col == 0) {
                        // the number of the place in a large font, and the two letters behind it in a small one
                        HudDrawShadingBox(xp + 191.0f, yp - 1.0f, xp, yp + ayo[4] - 3.0f, pG->textBoxLow, pG->textBoxHigh);
                        FontSetGroupFont(gpConsoleFontGroup, 6);
                        strcpy(buff, result);
                        buff[strlen(result) - 2] = 0;

                        xn = sx + xo - strlen(buff) * 13 - 2;
                        FontSetColour(pG->textAlpha);
                        FontPrintAsc(xn, sy + yo, true, buff);
                        if (row == playerPos && gGameVar.gameType == GAME_TYPE_CAMPAIGN) {
                            colour = pG->textHighlight;
                        }
                        xn = xp + xo - strlen(buff) * 13 - 2;
                        FontSetColour(colour);
                        FontPrintAsc(xn, yp + yo, true, buff);

                        result += strlen(result) - 2;

                        FontSetGroupFont(gpConsoleFontGroup, 7);
                    } else {
                        FontSetGroupFont(gpConsoleFontGroup, 7);
                    }
                    FontSetColour(pG->textAlpha);
                    FontPrintAsc(sx + xo, sy + yo, true, result);
                    if (row == playerPos && gGameVar.gameType == GAME_TYPE_CAMPAIGN) {
                        colour = pG->textHighlight;
                    }
                    FontSetColour(colour);
                    FontPrintAsc(xp + xo, yp + yo, true, result);
                } else {
                    FontSetColour(pG->textAlpha);
                    FontPrintAsc(sx + xo, sy + yo, true, result);
                    FontSetColour(colour);
                    FontPrintAsc(xp + xo, yp + yo, true, result);
                }
            }

            yp -= ayo[4];
            sy -= ayo[4];
            row--;
        }
    }
}

/*
================
HudDrawBestLap

Writes a heading. No table of shapes has it, nor the three that follow
================
*/
void HudDrawBestLap(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    char buff[32];    // unused in the original; the debug info lists it

    if (!(gGameVar.gameType & GAME_TYPE_TIMETRIAL)) {
        if (gGameVar.level < 4 || gGameVar.level == 14) {
            FontSetGroupFont(gpConsoleFontGroup, pG->currFont);
            FontSetColour(pG->textAlpha);
            FontPrintAsc(pSH->topLeft.x + pG->textShadOff.x, pSH->topLeft.y + pG->textShadOff.y, true, "Best lap");
            FontSetColour(pG->textColour);
            FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y, true, "Best lap");
        }
    }
}

/*
================
HudDrawLastLap

Writes a heading and a fixed time below it
================
*/
void HudDrawLastLap(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    char buff[32];

    if (!(gGameVar.gameType & GAME_TYPE_TIMETRIAL)) {
        if (gGameVar.level < 4 || gGameVar.level == 14) {
            FontSetGroupFont(gpConsoleFontGroup, pG->currFont);
            FontSetColour(pG->textAlpha);
            FontPrintAsc(pSH->topLeft.x + pG->textShadOff.x, pSH->topLeft.y + pG->textShadOff.y, true, "Last lap");
            FontSetColour(pG->textColour);
            FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y, true, "Last lap");

            sprintf(buff, "11:39:37");
            FontSetColour(pG->textAlpha);
            FontPrintAsc(pSH->topLeft.x + pG->textShadOff.x, pSH->topLeft.y + pSH->size.y + pG->textShadOff.y, true, buff);
            FontSetColour(pG->textColour);
            FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y + pSH->size.y, true, buff);
        }
    }
}

/*
================
HudDrawCurrentLap

Writes the number of the player's lap, out of three
================
*/
void HudDrawCurrentLap(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    char buff[32];
    int lap;

    if (!(gGameVar.gameType & GAME_TYPE_TIMETRIAL)) {
        if (gGameVar.level < 4 || gGameVar.level == 14) {
            lap = pVeh->progress.lap_count + 1;
            if (lap > 3) {
                lap = 3;
            }
            FontSetGroupFont(gpConsoleFontGroup, pG->currFont);

            sprintf(buff, "Lap: %d/3", lap);

            FontSetColour(pG->textAlpha);
            FontPrintAsc(pSH->topLeft.x + pG->textShadOff.x, pSH->topLeft.y + pG->textShadOff.y, true, buff);
            FontSetColour(pG->textColour);
            FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y, true, buff);
        }
    }
}

/*
================
HudDrawThisLap

Writes a heading and a fixed time below it
================
*/
void HudDrawThisLap(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    char buff[32];

    if (!(gGameVar.gameType & GAME_TYPE_TIMETRIAL)) {
        if (gGameVar.level < 4 || gGameVar.level == 14) {
            FontSetGroupFont(gpConsoleFontGroup, pG->currFont);
            FontSetColour(pG->textAlpha);
            FontPrintAsc(pSH->topLeft.x + pG->textShadOff.x, pSH->topLeft.y + pG->textShadOff.y, true, "This lap");
            FontSetColour(pG->textColour);
            FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y, true, "This lap");

            sprintf(buff, "11:39:37");
            FontSetColour(pG->textAlpha);
            FontPrintAsc(pSH->topLeft.x + pG->textShadOff.x, pSH->topLeft.y + pSH->size.y + pG->textShadOff.y, true, buff);
            FontSetColour(pG->textColour);
            FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y + pSH->size.y, true, buff);
        }
    }
}

/*
================
HudDrawTimeUp

Writes a text while the counter runs down, and ends the race at 0
================
*/
void HudDrawTimeUp(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    char *pStr;

    if (pG->timeupCounter) {
        pG->timeupCounter--;
        if (pG->timeupCounter == 0) {
            gGameVar.race_finished = 1;
        }
        pStr = StringTableGetString(1159);
        FontSetGroupFont(gpConsoleFontGroup, pG->currFont);
        FontSetColour(pG->textAlpha);
        FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_TOP);
        FontPrintAsc(pSH->topLeft.x + pG->textShadOff.x, pSH->topLeft.y + pG->textShadOff.y, true, pStr);
        FontSetColour(pG->textColour);
        FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y, true, pStr);
    }
}

static sShapeInfo *gpRepairShape = NULL;

/*
================
HudDrawRepairRecover

Remembers its shape for HudDrawRepairRecoverDelayed
================
*/
void HudDrawRepairRecover(sShapeInfo *pSH, sVehicle *pVeh)
{
    gpRepairShape = pSH;
}

/*
================
HudDrawRepairRecoverDelayed

Writes that the vehicle is recovered or repaired
================
*/
void HudDrawRepairRecoverDelayed(sVehicle *pVeh)
{
    sShapeInfo *pSH;
    char *pStr;
    sHudClass *pG = &gHudVar;

    pSH = gpRepairShape;

    if (pSH) {
        if (pVeh->repState == 0) {
            pStr = StringTableGetString(1105);
            FontSetGroupFont(gpConsoleFontGroup, pG->currFont);
            FontSetColour(pG->textAlpha);
            FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_TOP);
            FontPrintAsc(pSH->topLeft.x + pG->textShadOff.x, pSH->topLeft.y + pG->textShadOff.y, true, pStr);
            FontSetColour(pG->textColour);
            FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y, true, pStr);
        } else if (pVeh->repState == 1) {
            pStr = StringTableGetString(1104);
            FontSetGroupFont(gpConsoleFontGroup, pG->currFont);
            FontSetColour(pG->textAlpha);
            FontSetJustify(FONT_JUSTIFY_CENTRE, FONT_V_TOP);
            FontPrintAsc(pSH->topLeft.x + pG->textShadOff.x, pSH->topLeft.y + pG->textShadOff.y, true, pStr);
            FontSetColour(pG->textColour);
            FontPrintAsc(pSH->topLeft.x, pSH->topLeft.y, true, pStr);
        }
    }
}

/*
================
HudDrawNavi

Draws the navigator's signs, which slide upwards: the newest one, and above it the two before it, which fade. Levels 6 and 8 have none
================
*/
void HudDrawNavi(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    if (pG->bArrows) {
        f32 y;
        f32 a;
        f32 r;
        s32 i;
        s32 s;
        s32 n;

        if (gGameVar.level != 6 && gGameVar.level != 8) {
            XEnable(X_BLEND);
            XBlendFunc(0, X_BLEND_ALPHACHANNEL);

            if (pVeh->naviSymbols.slideTime) {
                pVeh->naviSymbols.slideTime--;
                if (pVeh->naviSymbols.slideTime) {
                    pVeh->naviSymbols.slideTime--;
                }
            }

            if (pVeh->naviSymbols.pending[1] == 0) {
                gNaviInactive++;
                if (gNaviInactive > 160) {
                    pVeh->naviSymbols.pending[1] = HUD_NAVIREF_BLANK;
                }
            }

            if (pVeh->naviSymbols.pending[1] && pVeh->naviSymbols.slideTime == 0) {
                pVeh->naviSymbols.listType[1] = pVeh->naviSymbols.listType[0];
                pVeh->naviSymbols.listType[0] = pVeh->naviSymbols.pending[0];
                pVeh->naviSymbols.pending[0] = pVeh->naviSymbols.pending[1];
                pVeh->naviSymbols.pending[1] = pVeh->naviSymbols.pending[2];
                pVeh->naviSymbols.pending[2] = pVeh->naviSymbols.pending[3];
                pVeh->naviSymbols.pending[3] = 0;
                pVeh->naviSymbols.slideTime = 44;
            }
            y = 44 - pVeh->naviSymbols.slideTime - pVeh->naviSymbols.scroll;

            if (pVeh->naviSymbols.pending[0] && pVeh->naviSymbols.pending[0] != HUD_NAVIREF_BLANK) {
                n = pVeh->naviSymbols.pending[0] - 1;
                s = hudNaviConv[n].value;
                a = hudNaviConv[n].addVal;
                r = hudNaviConv[n].revVal;

                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[s], pSH->topLeft.x + pSH->size.x * a, pSH->topLeft.y - y,
                        pSH->size.x * r, pSH->size.y, 0.001f, 255, 255, 255, 255);
            }

            if (pVeh->naviSymbols.listType[0] && pVeh->naviSymbols.listType[0] != HUD_NAVIREF_BLANK) {
                i = 255.0f - (44 - pVeh->naviSymbols.slideTime) * 2.9f;
                if (i < 0) {
                    i = 0;
                }
                n = pVeh->naviSymbols.listType[0] - 1;
                s = hudNaviConv[n].value;
                a = hudNaviConv[n].addVal;
                r = hudNaviConv[n].revVal;

                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[s], pSH->topLeft.x + pSH->size.x * a, pSH->topLeft.y - y - 44.0f,
                        pSH->size.x * r, pSH->size.y, 0.001f, 255, 255, 255, i);
            }

            if (pVeh->naviSymbols.listType[1] && pVeh->naviSymbols.listType[1] != HUD_NAVIREF_BLANK) {
                i = 128.0f - (44 - pVeh->naviSymbols.slideTime) * 2.9f;
                if (i < 0) {
                    i = 0;
                }
                n = pVeh->naviSymbols.listType[1] - 1;
                s = hudNaviConv[n].value;
                a = hudNaviConv[n].addVal;
                r = hudNaviConv[n].revVal;

                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[s], pSH->topLeft.x + pSH->size.x * a, pSH->topLeft.y - y - 88.0f,
                        pSH->size.x * r, pSH->size.y, 0.001f, 255, 255, 255, i);
            }
        }
    }
}

/*
================
HudAddNavi

Puts a sign into the first free place of a vehicle's waiting signs, or into the last one
================
*/
void HudAddNavi(sVehicle *pVeh, s32 symbol)
{
    gNaviInactive = 0;

    if (pVeh->naviSymbols.pending[0] == 0 || pVeh->naviSymbols.pending[0] == HUD_NAVIREF_BLANK) {
        pVeh->naviSymbols.pending[0] = symbol;
        return;
    }
    if (pVeh->naviSymbols.pending[1] == 0 || pVeh->naviSymbols.pending[1] == HUD_NAVIREF_BLANK) {
        pVeh->naviSymbols.pending[1] = symbol;
        return;
    }
    if (pVeh->naviSymbols.pending[2] == 0 || pVeh->naviSymbols.pending[2] == HUD_NAVIREF_BLANK) {
        pVeh->naviSymbols.pending[2] = symbol;
        return;
    }
    if (pVeh->naviSymbols.pending[3] == 0 || pVeh->naviSymbols.pending[3] == HUD_NAVIREF_BLANK) {
        pVeh->naviSymbols.pending[3] = symbol;
    }
}

/*
================
ScriptFnHudNaviSymbol

Script function: shows the first player a sign
================
*/
void ScriptFnHudNaviSymbol(sScriptParameters *pParams)
{
    HudAddNavi(&gVehicleVar.Vehicle[0], pParams->uParameters.scInt[0] + 1);
}

/*
================
HudTestNavi

Shows a random sign, about once in 80 calls
================
*/
void HudTestNavi(void)
{
    if (RandomGetNDRange2(0, 80) == 0) {
        HudAddNavi(gVehicleVar.pVehicle, RandomGetNDRange2(0, 3));
    }
}

sVec2 gHudTweakBar[9] = {
    { 10.5f, 19.0f },
    { 28.8f, 13.0f },
    { 49.0f, 12.6f },
    { 100.5f, 13.0f },
    { 118.0f, 19.0f },
    { 16.0f, 0.0f },
    { 96.0f, 0.0f },
    { 96.0f, -24.0f },
    { 16.0f, -24.0f }
};
u32 gHudTweakBarAlpha = 150;
f32 globGlob = 0.0f;
f32 globPI = -2.214f;
f32 globMulty = 0.265f;

/*
================
HudDrawProgress

Draws the way from check point to check point: a coloured part for each that is behind the player, and a dark one for the part that the player is
on. A rectangle that turns with the progress is drawn into the depth buffer only, and hides what is still ahead of it
================
*/
void HudDrawProgress(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    s32 sta;
    f32 prog;
    f32 z = 0.4f;
    f32 s, c, x;
    f32 u = 0.5f;
    f32 v = 0.5f;
    s32 i;    // our name
    sXSprite spr;
    sXTexture *tex;
    u8 passed[32];
    u8 flash = gGameVar.gameLevelTimeMS >> 1;    // our name
    u8 ar[3] = { 0, 255, flash };
    u8 ag[3] = { 255, 0, flash >> 1 };
    u8 ab[3] = { 0, 0, 0 };

    if (gGameVar.gameType != GAME_TYPE_ARCADE) {
        if (pG->bMap) {
            XEnable(X_BLEND);
            XBlendFunc(0, X_BLEND_ALPHACHANNEL);
            XTexClamp(X_CLAMP_CLAMP);

            prog = VehicleAI_CheckpointProgress(pVeh, passed);

            XDisable(X_DEPTH_TEST);
            XDepthMask(true);
            HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BACKGROUND], pSH->topLeft.x, pSH->topLeft.y,
                    pSH->size.x, pSH->size.y, z, 255, 255, 255, 255);

            sta = prog;

            if (sta > 0) {
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_01], pSH->topLeft.x + gHudTweakBar[0].x,
                        pSH->topLeft.y + gHudTweakBar[0].y, 32.0f, 32.0f, z, ar[passed[0]], ag[passed[0]], ab[passed[0]], gHudTweakBarAlpha);
            }
            if (sta > 1) {
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_02], pSH->topLeft.x + gHudTweakBar[1].x,
                        pSH->topLeft.y + gHudTweakBar[1].y, 32.0f, 32.0f, z, ar[passed[1]], ag[passed[1]], ab[passed[1]], gHudTweakBarAlpha);
            }
            if (sta > 2) {
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_03], pSH->topLeft.x + gHudTweakBar[2].x,
                        pSH->topLeft.y + gHudTweakBar[2].y, 32.0f, 32.0f, z, ar[passed[2]], ag[passed[2]], ab[passed[2]], gHudTweakBarAlpha);
            }
            if (sta > 3) {
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_02], pSH->topLeft.x + gHudTweakBar[3].x,
                        pSH->topLeft.y + gHudTweakBar[3].y, -32.0f, 32.0f, z, ar[passed[3]], ag[passed[3]], ab[passed[3]], gHudTweakBarAlpha);
            }
            if (sta > 4) {
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_01], pSH->topLeft.x + gHudTweakBar[4].x,
                        pSH->topLeft.y + gHudTweakBar[4].y, -32.0f, 32.0f, z, ar[passed[4]], ag[passed[4]], ab[passed[4]], gHudTweakBarAlpha);
            }

            prog = prog * globMulty;
            tex = gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_03];
            spr.pos[0].x = gHudTweakBar[5].x;
            spr.pos[0].y = gHudTweakBar[5].y;
            spr.pos[1].x = gHudTweakBar[6].x;
            spr.pos[1].y = gHudTweakBar[6].y;
            spr.pos[2].x = gHudTweakBar[7].x;
            spr.pos[2].y = gHudTweakBar[7].y;
            spr.pos[3].x = gHudTweakBar[8].x;
            spr.pos[3].y = gHudTweakBar[8].y;

            s = HudSin((prog + globPI) * (2048.0f / PI));
            c = HudCos((prog + globPI) * (2048.0f / PI));

            for (i = 0; i < 4; i++) {
                x = spr.pos[i].x * c + spr.pos[i].y * s;
                spr.pos[i].y = spr.pos[i].x * s - spr.pos[i].y * c;

                spr.pos[i].x = x + pSH->topLeft.x + 64.0f;
                spr.pos[i].y += pSH->topLeft.y + 36.0f + 64.0f;
            }

            u *= tex->width;
            v *= tex->height;

            XEnable(X_BLEND);
            XDepthMask(true);
            XBlendFunc(0, X_BLEND_ALPHACHANNEL);

            spr.r = 255;
            spr.g = 255;
            spr.b = 255;
            spr.a = 0;
            spr.pos[0].z = z * 0.5f;
            spr.texture[0].x = u;
            spr.texture[0].y = v;
            spr.pos[1].z = z * 0.5f;
            spr.texture[1].x = u;
            spr.texture[1].y = v;
            spr.pos[2].z = z * 0.5f;
            spr.texture[2].x = u;
            spr.texture[2].y = v;
            spr.pos[3].z = z * 0.5f;
            spr.texture[3].x = u;
            spr.texture[3].y = v;
            XSetTexture(0, tex);
            XSprite(&spr);

            XDepthMask(false);
            XEnable(X_DEPTH_TEST);

            if (sta == 0) {
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_01], pSH->topLeft.x + gHudTweakBar[0].x,
                        pSH->topLeft.y + gHudTweakBar[0].y, 32.0f, 32.0f, z * 0.8f, 0, 0, 88, gHudTweakBarAlpha);
            } else if (sta == 1) {
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_02], pSH->topLeft.x + gHudTweakBar[1].x,
                        pSH->topLeft.y + gHudTweakBar[1].y, 32.0f, 32.0f, z * 0.8f, 0, 0, 88, gHudTweakBarAlpha);
            } else if (sta == 2) {
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_03], pSH->topLeft.x + gHudTweakBar[2].x,
                        pSH->topLeft.y + gHudTweakBar[2].y, 32.0f, 32.0f, z * 0.8f, 0, 0, 88, gHudTweakBarAlpha);
            } else if (sta == 3) {
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_02], pSH->topLeft.x + gHudTweakBar[3].x,
                        pSH->topLeft.y + gHudTweakBar[3].y, -32.0f, 32.0f, z * 0.8f, 0, 0, 88, gHudTweakBarAlpha);
            } else if (sta == 4) {
                HudSprite(gLevelVar.pLevelRes->pHudRes->spriteList[HUD_PROGRESS_BLOCK_01], pSH->topLeft.x + gHudTweakBar[4].x,
                        pSH->topLeft.y + gHudTweakBar[4].y, -32.0f, 32.0f, z * 0.8f, 0, 0, 88, gHudTweakBarAlpha);
            }
            XDisable(X_DEPTH_TEST);
        }
    }
}

/*
================
HudDraw321GO

Draws a number of the countdown, or GO, and lets it fade
================
*/
void HudDraw321GO(sShapeInfo *pSH, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    sXTexture *s;
    f32 x = 0.0f;

    if (pG->goFade > 0.0f) {
        XEnable(X_BLEND);
        XBlendFunc(0, X_BLEND_ALPHACHANNEL);

        switch (pG->goChar) {
        case 2:
            s = gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_START_03];
            break;
        case 1:
            s = gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_START_02];
            break;
        case 0:
            s = gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_START_01];
            break;
        case 3:
            s = gLevelVar.pLevelRes->pHudRes->spriteList[HUD_SPRITE_START_GO];
            x = -32.0f;
            break;
        }

        HudSprite(s, pSH->topLeft.x + x + pG->textShadOff.x, pSH->topLeft.y + pG->textShadOff.x + pG->textShadOff.x,
                pSH->size.x - x * 2.0f, pSH->size.x, 0.1f, pG->textAlpha >> 16, pG->textAlpha >> 8, pG->textAlpha, pG->goFade * 0.5f);
        HudSprite(s, pSH->topLeft.x + x, pSH->topLeft.y, pSH->size.x - x * 2.0f, pSH->size.x, 0.1f,
                pG->textColour >> 16, pG->textColour >> 8, pG->textColour, pG->goFade);

        pG->goFade -= pG->goFadeAmount;
        if (pG->goFade < 0.0f) {
            pG->goFade = 0.0f;
        }
    }
}

s32 physEditPos = 0;
s32 physEditRep = 0;
s32 physEditNum = 0;

/*
================
HudRender

Draws all shapes of a player's display. The scripts can switch off the speedometer, the map, the arrows and the compass; in a dune level the
compass' switch is the map's
================
*/
void HudRender(s32 screen, sVehicle *pVeh)
{
    sHudClass *pG = &gHudVar;
    s32 i;

    pG->pVp = gCameraVar.camera[screen].pViewPort;
    pG->camNum = screen;

    if (gMainVar.wideScreen) {
        MainSetSpriteScalesWideScreen();
    } else {
        MainSetSpriteScales();
    }

    if (gLevelVar.pLevelRes->pDuneLevel) {
        gHudMapZoom = 256.0f;
    } else {
        gHudMapZoom = 160.0f;
    }

    if (FeckOff) {
        gHudVar.bSpeedo = true;
        gHudVar.bMap = true;
        gHudVar.bArrows = true;
        gHudVar.bCompass = true;
    } else {
        gHudVar.bSpeedo = ScriptGetGameVar(SCRIPT_GAMEVAR_HUDSPEEDO);
        gHudVar.bArrows = ScriptGetGameVar(SCRIPT_GAMEVAR_HUDARROWS);

        if (gLevelVar.pLevelRes->pDuneLevel) {
            gHudVar.bMap = ScriptGetGameVar(SCRIPT_GAMEVAR_HUDCOMPASS);
        } else {
            gHudVar.bMap = ScriptGetGameVar(SCRIPT_GAMEVAR_HUDMAP);
        }

        gHudVar.bCompass = ScriptGetGameVar(SCRIPT_GAMEVAR_HUDCOMPASS);
    }

    XDisable(X_CLIPPING);
    XDepthMask(false);
    XDisable(X_DEPTH_TEST);
    FontSetJustify(FONT_JUSTIFY_NONE, FONT_V_TOP);

    if (gMenuCollisionMatToggle.value == 0) {
        if (gHudOff == 0) {
            for (i = 0; i < pG->shapeMax; i++) {
                pG->shapes[screen][i].HudShapeDraw(&pG->shapes[0][i], pVeh);
            }
        }

        XDisable(X_BLEND);
        XDisable(X_CLIPPING);
        XEnable(X_DEPTH_TEST);
        XDepthMask(true);

        MainSetSpriteScales();

        pG->blinker++;
    }
}
