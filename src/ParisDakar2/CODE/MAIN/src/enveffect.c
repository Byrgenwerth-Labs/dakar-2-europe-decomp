// enveffect.c -- the effects of a level: the helicopter's lights, bushes, the moon, fires, fog and the sun

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "vehicle.h"
#include "dakpart.h"

sPartSysClass gPSys;
sEnvEffectRes gEnvEffectRes;
sFogBit *foglvl[16];
sMoonRes *moonLvl[16];
s32 *sunLvl[16];
sFogBit debugFog;
sXTexture *gFlareTexStack[20];

/*
================
HeliLightsLvlInit

Gives the helicopter's flashing lights their places and their resources
================
*/
void HeliLightsLvlInit(sEnvEffect *pEnv)
{
    u32 i;
    sCarEffectPositions *pVP;
    sEnvEffectRes *pEnvR;
    sFlashy *pF;    // our name

    pVP = gCameraVar.helicopter.pEffectPos;
    pEnvR = &gEnvEffectRes;

    if (pVP) {
        for (i = 0; i < pVP->numPos; i++) {
            if (VehicleIsEffectPosOn(&pVP->pPos[i])) {
                pF = &pEnv->helif[i];
                pF->pRes = pEnvR->bit->helilight[i];
                pF->st = 1;
                pF->pos = pVP->pPos[i].pos;
            }
        }
    }
}

/*
================
HeliLightsUpdate

Would let the helicopter's lights flash: each is on and off in turn, by its resource's speed td
================
*/
void HeliLightsUpdate(sEnvEffect *pEnv, f32 t)
{
    u32 i;
    sCarEffectPositions *pVP;
    sFlashy *pF;

    pVP = gCameraVar.helicopter.pEffectPos;

    if (pVP) {
        for (i = 0; i < pVP->numPos; i++) {
            if (VehicleIsEffectPosOn(&pVP->pPos[i])) {
                // BUG: pF is never set, so this writes to an address by chance
                pF->pos = pVP->pPos[i].pos;
                pF->tc += pF->pRes->td * t;
                if (pF->tc >= 1.0f) {
                    pF->tc = 0.0f;
                    pF->st = 1 - pF->st;
                }
            }
        }
    }
}

/*
================
HeliLightsRender

Draws the helicopter's flashing lights
================
*/
void HeliLightsRender(sEnvEffect *pEnv)
{
    u32 i;
    sCarEffectPositions *pVP;

    pVP = gCameraVar.helicopter.pEffectPos;

    if (pVP) {
        for (i = 0; i < pVP->numPos; i++) {
            if (VehicleIsEffectPosOn(&pVP->pPos[i])) {
                FlashyLight(&pEnv->helif[i]);
            }
        }
    }
}

/*
================
FlashyLight

Draws one flashing light. It does nothing in this game
================
*/
void FlashyLight(sFlashy *pF)
{
}

f32 bushmodspeed = 0.2f;

/*
================
BushEffect_Trigger

Plays the sound of a bush that a vehicle drives through, unless the vehicle is still within 5 units of the last one
================
*/
void BushEffect_Trigger(sEnvEffect *pEnvEffect, sVec3 *pPos, sVehiclePhysics *pV)
{
    s32 count[2];         // unused in the original as well, like nrm, bounding and tv: the debug info and the stack frame have them
    sCarEffect *pCfx;
    sVec3 nrm;            // unused in the original as well
    sVec2 bounding[4];    // unused in the original as well
    sVec2 c;
    sVec2 p2d;
    sVec2 tv;             // unused in the original as well

    pCfx = &((sVehicle *) ((u8 *) pV - (u32) &((sVehicle *) 0)->vehPhysics))->carEffect;

    p2d.x = pV->Body.vPosition.x;
    p2d.y = pV->Body.vPosition.z;
    c.x = pCfx->cbPos.x;
    c.y = pCfx->cbPos.z;
    if (p2d.x < c.x + 5.0f && p2d.x > c.x - 5.0f && p2d.y < c.y + 5.0f && p2d.y > c.y - 5.0f) {
        return;
    }

    pCfx->cbPos = pV->Body.vPosition;
    pCfx->cbPos.y += 0.5f;
    SoundBushHit(&pV->Body.vPosition);
}

sVec3 moonpos = { 1000.0f, 500.0f, 1000.0f };

/*
================
MoonRender

Draws the moon of the level as a sprite at its place on the screen
================
*/
void MoonRender(sEnvEffect *pEnvEffect)
{
    sMoonRes *pMoon;
    sXSprite sprite;
    f32 r;
    f32 size;
    sXTexture *pTexture;
    sVec2 screenpos;
    sVec2 line;    // unused in the original as well: the debug info and the stack frame have it
    sVec3 pos3d;
    sCameraClass *pCameraVar = &gCameraVar;    // our name

    pMoon = moonLvl[gGameVar.level];
    if (!pMoon) {
        return;
    }
    pTexture = (sXTexture *) pMoon->moonTexture;
    if (!pTexture) {
        return;
    }

    pos3d = moonpos;
    Vec3_Add(&pos3d, &pos3d, &pCameraVar->pCamera->pos);
    GetScreen(&pos3d, &screenpos);

    size = pMoon->size;
    if (screenpos.x > screenwidth || screenpos.y > screenheight || screenpos.x < 0.0f || screenpos.y < 0.0f) {
        return;
    }

    r = pMoon->intensity * 255.0f;
    sprite.r = r;
    sprite.g = r;
    sprite.b = r;
    sprite.a = 255;

    sprite.pos[0].x = size + screenpos.x;
    sprite.pos[0].y = size + screenpos.y;
    sprite.pos[0].z = 6000.0f;

    sprite.pos[1].x = -size + screenpos.x;
    sprite.pos[1].y = size + screenpos.y;
    sprite.pos[1].z = 6000.0f;

    sprite.pos[2].x = -size + screenpos.x;
    sprite.pos[2].y = -size + screenpos.y;
    sprite.pos[2].z = 6000.0f;

    sprite.pos[3].x = size + screenpos.x;
    sprite.pos[3].y = -size + screenpos.y;
    sprite.pos[3].z = 6000.0f;

    sprite.texture[0].x = 0.0f;
    sprite.texture[0].y = 0.0f;

    sprite.texture[1].x = pTexture->width;
    sprite.texture[1].y = 0.0f;

    sprite.texture[2].x = pTexture->width;
    sprite.texture[2].y = pTexture->height;

    sprite.texture[3].x = 0.0f;
    sprite.texture[3].y = pTexture->height;

    XEnable(X_DEPTH_TEST);
    XDepthMask(false);
    XEnable(X_TEXTURE_PASS_0);
    XEnable(X_BLEND);
    XDisable(X_LIGHTING);
    XBlendFunc(0, X_BLEND_ADDITIVE);
    XSetTexture(0, pTexture);

    XSprite(&sprite);

    XBlendFunc(0, X_BLEND_NONE);
    XDisable(X_TEXTURE_PASS_0);
    XDisable(X_BLEND);
    XEnable(X_DEPTH_TEST);
    XDepthMask(true);
}

/*
================
PointInArea

Whether a point is within 300 units of the camera
================
*/
u32 PointInArea(sVec3 *pPos)
{
    sVec3 vec;
    sVec3 *pCamPos;

    pCamPos = &gCameraVar.pCamera->pos;

    Vec3_Set(&vec, pPos->x - pCamPos->x, pPos->y - pCamPos->y, pPos->z - pCamPos->z);

    if (Vec3_Len(&vec) > 300.0f) {
        return 0;
    }

    return 1;
}

/*
================
FireInit

No fire burns yet
================
*/
void FireInit(sEnvEffect *pEnvEffect)
{
    pEnvEffect->fireRes = (s32 *) gEnvEffectRes.bit->fire[0];

    memset(pEnvEffect->fire, 0, sizeof(pEnvEffect->fire));
}

/*
================
FireUpdate

Lets the camp fires burn that are in the world's list of effects: it ends those that have left the list, and starts those that are new. There is room
for ten
================
*/
void FireUpdate(sEnvEffect *pEnvEffect, f32 time)
{
    s32 i;
    s32 j;
    s32 c;
    sVec3 smokepos;
    sVec3 up;
    sWorldClass *pG;
    sVFXobj *pVfx;
    sFire *pFire;
    sFirePit *pFirePit;

    Vec3_Set(&up, 0.0f, 1.0f, 0.0f);

    pG = &gWorldVar;
    pFire = pEnvEffect->fire;
    pFirePit = (sFirePit *) pEnvEffect->fireRes;

    for (j = 0; j < 10; j++) {
        c = 0;

        for (i = 0; i < pG->vfxStore.pos; i++) {
            pVfx = ((sVFXobj **) pG->vfxStore.pData)[i];

            if (pVfx->type == VFX_POINT_CAMPFIRE && pVfx->id == pFire[j].id) {
                c = 1;
                break;
            }
        }

        if (!c && pFire[j].state) {
            if (pFire[j].fire) {
                DakPStop(pFire[j].fire, 1);
                pFire[j].fire = NULL;
            }
            if (pFire[j].smoke) {
                DakPStop(pFire[j].smoke, 1);
                pFire[j].smoke = NULL;
            }

            pFire[j].fire = NULL;
            pFire[j].smoke = NULL;
            pFire[j].spark = NULL;
            pFire[j].id = 0;
            pFire[j].state = 0;
        }
    }

    for (i = 0; i < pG->vfxStore.pos; i++) {
        pVfx = ((sVFXobj **) pG->vfxStore.pData)[i];

        if (pVfx->type == VFX_POINT_CAMPFIRE) {
            c = -1;

            for (j = 0; j < 10; j++) {
                if (pVfx->id == pFire[j].id) {
                    c = 0;
                }
            }

            if (c) {
                for (j = 0; j < 10; j++) {
                    if (!pFire[j].state) {
                        break;
                    }
                }

                // BUG: when all ten burn j is 10, and the new one goes behind the list
                smokepos = pVfx->pos;
                smokepos.y += 0.5f;

                pFire[j].fire = DakPAdd(pFirePit->fire, &pVfx->pos, &up, pFirePit->fire->maxParticles);
                pFire[j].smoke = DakPAdd(pFirePit->smoke, &smokepos, &up, pFirePit->smoke->maxParticles);

                pFire[j].id = pVfx->id;
                pFire[j].state = 1;
            }
        }
    }
}

/*
================
FogInit

Makes the list of the levels' fogs, and sets this level's
================
*/
void FogInit(sEnvEffect *pEnvEffect)
{
    s32 i;
    sFogPit *pit;

    pit = gEnvEffectRes.bit->fog[0];

    memset(foglvl, 0, sizeof(foglvl));

    for (i = 0; i < pit->amount; i++) {
        s32 lvl;

        lvl = pit->pit[i].level;
        foglvl[lvl] = &pit->pit[i];
    }

    FogReset(pEnvEffect);
}

/*
================
FogReset

Sets the fog of this level. One without a fog gets debugFog, which is all 0
================
*/
void FogReset(sEnvEffect *pEnvEffect)
{
    pEnvEffect->currentFog = NULL;

    if (foglvl[gGameVar.level - 1]) {
        pEnvEffect->currentFog = foglvl[gGameVar.level - 1];
        XEnable(X_FOG);
    } else {
        memset(&debugFog, 0, sizeof(debugFog));
        debugFog.level = gGameVar.level - 1;
        pEnvEffect->currentFog = &debugFog;
        XEnable(X_FOG);
    }
}

/*
================
FogTerm

Switches the fog off
================
*/
void FogTerm(sEnvEffect *pEnvEffect)
{
    XDisable(X_FOG);
}

/*
================
FogRender

Hands the fog to the renderer
================
*/
void FogRender(sEnvEffect *pEnvEffect)
{
    sFogBit *fog;

    fog = pEnvEffect->currentFog;

    if (!fog) {
        return;
    }

    XFog(X_FOGTYPE_EXP2, fog->density, fog->start, fog->end, fog->color[0], fog->color[1], fog->color[2]);
}

/*
================
EnvEffect_Init

Loads the effects, takes over the textures of the sun's flares, and makes the list of the levels' suns
================
*/
void EnvEffect_Init(void)
{
    sEnvEffectRes *rez;
    u32 i;
    sSunRes2 *pPit;

    rez = &gEnvEffectRes;
    ResLoad("envfx.vfx", (void **) rez, 0xFFFFFFFF);

    memcpy(gFlareTexStack, gEnvEffectRes.bit->pTextureStack->pTexture, sizeof(gFlareTexStack));

    memset(sunLvl, 0, sizeof(sunLvl));

    for (i = 0; i < rez->bit->sun[0]->amount; i++) {
        pPit = &rez->bit->sun[0]->pit[i];
        sunLvl[pPit->level] = pPit->thesun;
    }
}

/*
================
EnvEffect_LvlInit

Starts the effects of a level. In level 7 the vehicles have their lights on
================
*/
void EnvEffect_LvlInit(sEnvEffect *pEnvEffect)
{
    s32 i;
    s32 level;
    sEnvEffectRes *rez;    // our name

    FogInit(pEnvEffect);

    Sun_Init();

    Sun_Create(&pEnvEffect->sun, &gLevelVar.pLevelRes->pWorldInfo->sunPosition, sunLvl[gGameVar.level]);

    FireInit(pEnvEffect);

    rez = &gEnvEffectRes;
    for (i = 0; i < rez->bit->moon[0]->amount; i++) {
        level = rez->bit->moon[0]->pit[i].level;
        moonLvl[level] = rez->bit->moon[0]->pit[i].bit;
    }

    if (gGameVar.level == 7) {
        pEnvEffect->carLights = 1;
    } else {
        pEnvEffect->carLights = 0;
    }
}

/*
================
EnvEffect_Term

Frees the effects
================
*/
void EnvEffect_Term(void)
{
    sEnvEffectRes *rez;    // our name

    rez = &gEnvEffectRes;
    ResFree((void **) rez);
}

/*
================
EnvEffect_LvlTerm

Would end the effects of a level. It does nothing in this game
================
*/
void EnvEffect_LvlTerm(sEnvEffect *pEnvEffect)
{
}

/*
================
EnvEffect_Update

Moves the sun and its flares on
================
*/
void EnvEffect_Update(sEnvEffect *pEnvEffect, f32 time)
{
    sSun *pSun;    // our name

    pSun = &pEnvEffect->sun;
    Sun_Update(pSun, time);
}

/*
================
EnvEffect_Render

Moves the fires on, sets the fog, and draws the moon
================
*/
void EnvEffect_Render(sEnvEffect *pEnvEffect)
{
    FireUpdate(pEnvEffect, 0.0f);
    FogRender(pEnvEffect);
    MoonRender(pEnvEffect);
}

/*
================
EnvEffect_FlareRender

Draws the sun and its flares
================
*/
void EnvEffect_FlareRender(sEnvEffect *pEnvEffect)
{
    Sun_Render(&pEnvEffect->sun);
}
