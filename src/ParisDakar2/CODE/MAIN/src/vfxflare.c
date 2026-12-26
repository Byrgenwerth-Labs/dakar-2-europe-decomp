// vfxflare.c -- the sun and its flares on the lens, what hides the sun, and the light sprites of the vehicles

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"
#include "dakpart.h"
#include "hud.h"

s32 screenwidth;
s32 screenheight;
s32 screenwidth_half;
s32 screenheight_half;
s32 bisecLength;
u32 zstore[64][64];
sOcclusionTest gOccTest[4];

/*
================
ReadZBuffer

Reads the depth buffer at the place that each camera's OcclusionTest was asked for, and notes whether something hides it: it does when something was
drawn at all ten points that are looked at. A depth of 0 is the farthest
================
*/
void ReadZBuffer(void)
{
    u32 i;
    sCameraClass *pCameraVar;
    s32 x;
    s32 y;
    sOcclusionTest *pOccTest;

    pCameraVar = &gCameraVar;

    for (i = 0; i < pCameraVar->numCamerasActive; i++) {
        sXClass *pXClass;

        pOccTest = &gOccTest[i];
        x = pOccTest->position.x;
        y = pOccTest->position.y;

        pXClass = &gXClass;
        if (!XGetInteger(X_INTEGER_HIGHRES)) {
            y >>= 1;
        }
        if (XGetInteger(X_INTEGER_WIDTH) == 512) {
            StoreTextureVIF1((u_long128 *) zstore, pXClass->currDepthPointer << 5, SCE_GS_PSMZ32, x * 512 / 640, y, 64, 64);
        } else {
            StoreTextureVIF1((u_long128 *) zstore, pXClass->currDepthPointer << 5, SCE_GS_PSMZ32, x, y, 64, 64);
        }

        if (zstore[0][0] > 0x800 && zstore[1][0] > 0x800 && zstore[0][1] > 0x800 && zstore[1][1] > 0x800 && zstore[2][1] > 0x800
                && zstore[1][2] > 0x800 && zstore[2][2] > 0x800 && zstore[3][2] > 0x800 && zstore[2][3] > 0x800 && zstore[3][3] > 0x800) {
            pOccTest->test = 1;
        } else {
            pOccTest->test = 0;
        }
    }
}

/*
================
LightRender

Draws the layers of a light as squares that face the camera, brighter with intensity, whatever its sign. The vertices are made in the scratchpad
================
*/
void LightRender(sVec3 *pPos, sFxLight *pLight, f32 intensity)
{
    s32 i;
    sBill bill;
    sLightLayer *pLayer;
    sVec4 *pVerts;
    u32 *pCols;    // our name
    sVec2 *pUVs;    // our name

    pVerts = (sVec4 *) 0x70000000;
    pCols = (u32 *) 0x70000040;
    pUVs = (sVec2 *) 0x70000050;

    if (intensity < 0.0f) {
        intensity = -intensity;
    }

    for (i = 0; i < pLight->amount; i++) {
        pLayer = &pLight->layers[i];

        bill.pos = *pPos;
        bill.cam = gCameraVar.pCamera->pos;
        bill.width = pLayer->width;
        bill.height = pLayer->height;
        Vec3_Set(&bill.up, 0.0f, 1.0f, 0.0f);
        bill.coslu = 1.0f;
        bill.sinlu = 0.0f;
        DakBillToVerts(&bill, pVerts);

        Vec2_Set(&pUVs[0], 1.0f, 1.0f);
        Vec2_Set(&pUVs[1], 0.0f, 1.0f);
        Vec2_Set(&pUVs[2], 1.0f, 0.0f);
        Vec2_Set(&pUVs[3], 0.0f, 0.0f);

        pCols[0] = (s32) (intensity * pLayer->intensity * (pLayer->color & 0xFF))
                | (s32) (intensity * pLayer->intensity * ((pLayer->color & 0xFF00) >> 8)) << 8
                | (s32) (intensity * pLayer->intensity * ((pLayer->color & 0xFF0000) >> 16)) << 16
                | (s32) (intensity * pLayer->intensity * ((pLayer->color & 0xFF000000) >> 24)) << 24;
        pCols[1] = pCols[0];
        pCols[2] = pCols[0];
        pCols[3] = pCols[0];

        XMatrixMode(X_MODEL);
        XPushMatrix();

        XEnable(X_TEXTURE_PASS_0);
        XSetTexture(0, pLayer->pTex);
        XBlendFunc(0, X_BLEND_ADDITIVE);

        XVertexPointer((f32 *) pVerts, sizeof(sVec4));
        XColorPointer((u8 *) pCols, sizeof(u32));
        XTexCoordPointer(0, (f32 *) pUVs, sizeof(sVec2));

        XDrawArrays(X_TRIANGLE_STRIP, 0, 4);

        XSetTexture(0, NULL);
        XBlendFunc(0, X_BLEND_ADDITIVE);
        XDisable(X_TEXTURE_PASS_0);

        XVertexPointer(NULL, 0);
        XColorPointer(NULL, 0);
        XTexCoordPointer(0, NULL, 0);

        XPopMatrix();
    }
}

/*
================
StoreTextureVIF1

Copies a rectangle of the GS's memory back to main memory, through VIF1: like Sony's sceGsExecStoreImage, but with the width of the picture that is
shown. start_addr counts in blocks of 64 words, x and y are the corner in the picture. Waits until the picture is there
================
*/
void StoreTextureVIF1(u_long128 *base_addr, short start_addr, short pixel_mode, short x, short y, short width, short height)
{
    static u_int enable_path3[4] = { SCE_VIF1_SET_MSKPATH3(0, 0), SCE_VIF1_SET_NOP(0), SCE_VIF1_SET_NOP(0), SCE_VIF1_SET_NOP(0) };
    int texture_qwc;
    sceVif1Packet vif1_pkt;
    u_long128 settup_base[10];
    u_long prev_imr;

    if (pixel_mode == SCE_GS_PSMCT32 || pixel_mode == SCE_GS_PSMZ32) {
        texture_qwc = width * height * 32 >> 7;
    } else if (pixel_mode == SCE_GS_PSMCT24 || pixel_mode == SCE_GS_PSMZ24) {
        texture_qwc = width * height * 24 >> 7;
    } else if (pixel_mode == SCE_GS_PSMCT16) {
        texture_qwc = width * height * 16 >> 7;
    } else if (pixel_mode == SCE_GS_PSMT8) {
        texture_qwc = width * height * 8 >> 7;
    } else {
        texture_qwc = width * height * 4 >> 7;
    }

    sceVif1PkInit(&vif1_pkt, settup_base);
    sceVif1PkReset(&vif1_pkt);

    sceVif1PkAddCode(&vif1_pkt, SCE_VIF1_SET_NOP(0));
    sceVif1PkAddCode(&vif1_pkt, SCE_VIF1_SET_MSKPATH3(0x8000, 0));    // closes the third way to the GS
    sceVif1PkAddCode(&vif1_pkt, SCE_VIF1_SET_FLUSHA(0));
    sceVif1PkAddCode(&vif1_pkt, SCE_VIF1_SET_DIRECT(6, 0));           // six quadwords for the GS

    sceVif1PkAddGsData(&vif1_pkt, SCE_GIF_SET_TAG(5, 1, 0, 0, 0, 1));
    sceVif1PkAddGsData(&vif1_pkt, SCE_GIF_PACKED_AD);

    if (XGetInteger(X_INTEGER_WIDTH) == 512) {
        sceVif1PkAddGsData(&vif1_pkt, SCE_GS_SET_BITBLTBUF(start_addr, 512 / 64, pixel_mode, 0, 1, SCE_GS_PSMZ32));
    } else {
        sceVif1PkAddGsData(&vif1_pkt, SCE_GS_SET_BITBLTBUF(start_addr, 640 / 64, pixel_mode, 0, 1, SCE_GS_PSMZ32));
    }
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_BITBLTBUF);

    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_SET_TRXPOS(x, y, 0, 0, 0));
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_TRXPOS);

    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_SET_TRXREG(width, height));
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_TRXREG);

    sceVif1PkAddGsData(&vif1_pkt, 0);
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_FINISH);

    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_SET_TRXDIR(1));
    sceVif1PkAddGsData(&vif1_pkt, SCE_GS_TRXDIR);

    sceVif1PkTerminate(&vif1_pkt);

    prev_imr = sceGsPutIMR(sceGsGetIMR() | 0x200);    // no interrupt for the FINISH
    while (*D1_CHCR & 0x100);
    FlushCache(WRITEBACK_DCACHE);

    DIntr();
    *GS_CSR = 2;    // FINISH: 1 clears it
    *D1_QWC = 7;
    *D1_MADR = (u_int) vif1_pkt.pBase & 0xFFFFFFF;
    *D1_CHCR = 0x101;
    EIntr();

    while (*D1_CHCR & 0x100);
    while (!(*GS_CSR & 2));

    // now the other way: VIF1 takes the picture from the GS
    *VIF1_STAT = 0x800000;    // FDR
    FlushCache(WRITEBACK_DCACHE);

    DIntr();
    *GS_BUSDIR = 1;
    *D1_QWC = texture_qwc;
    *D1_MADR = (u_int) base_addr & 0xFFFFFFF;
    *D1_CHCR = 0x100;
    EIntr();

    while (*D1_CHCR & 0x100);
    *VIF1_STAT = 0;
    *GS_BUSDIR = 0;
    sceGsPutIMR(prev_imr);
    *GS_CSR = 2;

    // opens the third way again
    *VIF1_FIFO = *(u_long128 *) enable_path3;
}

/*
================
OcclusionTest

Whether something hides a point of the screen. The answer is the one for the point of the last call, since ReadZBuffer looks only once a frame; it is
1, too, when that point was outside the screen. With two players the point moves by half a picture, to where the camera's part of the screen is
================
*/
s32 OcclusionTest(s32 x, s32 y)
{
    sCameraClass *pCameraVar;
    sCamera *pCamera;
    sOcclusionTest *pOccTest;
    s32 bx;
    s32 by;

    pCameraVar = &gCameraVar;
    pCamera = pCameraVar->pCamera;
    pOccTest = &gOccTest[pCamera->num];

    bx = pOccTest->position.x;
    by = pOccTest->position.y;

    if (pCameraVar->numCamerasActive >= 2) {
        if (gScriptVar.pGameVarStruct->SplitMode == 0) {
            if (pCamera->pViewPort->x != 0) {
                x += 160;
            } else {
                x -= 160;
            }
        }
        if (gScriptVar.pGameVarStruct->SplitMode == 1) {
            if (pCamera->pViewPort->y != 0) {
                y += 128;
            } else {
                y -= 128;
            }
        }
    }

    pOccTest->position.x = x;
    pOccTest->position.y = y;

    if (bx > screenwidth || by > screenheight || bx < 0 || by < 0) {
        return 1;
    }

    return pOccTest->test;
}

/*
================
PointInView

Whether a point is in front of the camera, less than 60 degrees off its direction
================
*/
s32 PointInView(sVec3 *point)
{
    sCamera *kam;
    sVec3 view;
    sVec3 test;
    f32 angle;

    kam = gCameraVar.pCamera;
    view.x = kam->mat.Zx;
    view.y = kam->mat.Zy;
    view.z = kam->mat.Zz;
    Vec3_Set(&test, point->x - kam->pos.x, point->y - kam->pos.y, point->z - kam->pos.z);
    Vec3_Normalise(&test);
    angle = acosf(Vec3_Dot(&test, &view)) * 180.0f / 3.14f;
    if (angle >= 60.0f) {
        return 0;
    }
    return 1;
}

/*
================
CalcRatio

1 at a distance of 0, falling evenly to 0 at refdist and beyond
================
*/
f32 CalcRatio(f32 dist, f32 refdist)
{
    f32 ratio;

    if (dist > refdist) {
        dist = refdist;
    }

    ratio = dist / refdist;
    ratio = 1.0f - ratio;

    return ratio;
}

/*
================
ResetFlares

Takes over the sun's flares and sources from its resource, with their textures. length is what a flare's place on the line counts in
================
*/
void ResetFlares(sSun *pFlare, f32 length)
{
    u32 i;
    struct _sChunkSource *pRes;

    pRes = (struct _sChunkSource *) pFlare->sourceres;

    for (i = 0; i < pRes->flares->amount; i++) {
        pFlare->flrLnPos[i] = length * pRes->flares->flares[i].position;
        pFlare->flrSize[i] = pRes->flares->flares[i].size;

        pFlare->flrCol[i * 4] = pRes->flares->flares[i].color[0];
        pFlare->flrCol[i * 4 + 1] = pRes->flares->flares[i].color[1];
        pFlare->flrCol[i * 4 + 2] = pRes->flares->flares[i].color[2];
        pFlare->flrCol[i * 4 + 3] = pRes->flares->flares[i].color[3];

        pFlare->flrType[i] = gFlareTexStack[pRes->flares->flares[i].type];
    }

    for (i = 0; i < pRes->sources->amount; i++) {
        pFlare->srcType[i] = gFlareTexStack[pRes->sources->bits[i].type];
        pFlare->srcSize[i] = pRes->sources->bits[i].size;
        pFlare->srcAngle[i] = pRes->sources->bits[i].userotate;
    }
}

/*
================
GetScreen

The place of a point of the world on the screen, moved away from the middle by a quarter of its distance from there
================
*/
void GetScreen(sVec3 *pWorld, sVec2 *pScreen)
{
    sVec3 voo;            // unused in the original as well, like projection2 and between: the debug info and the stack frame have them
    sMat44 projection;
    sMat44 projection2;    // unused in the original as well
    sMat44 view;
    sMat44 result;
    sVec4 target;
    sVec3 between;        // unused in the original as well
    sVec2 line;
    f32 len;    // our name

    projection = gCameraVar.pCamera->matProj;
    XMatrixMode(X_VIEW);
    XGetMatrix44(&view);
    Vec4_Set(&target, pWorld->x, pWorld->y, pWorld->z, 1.0f);

    result = view;
    Mat44_Mul(&result, &result, &projection);
    Vec4_MulMat(&target, &target, &result);

    target.x /= target.z;
    target.y /= target.z;
    target.z /= target.z;

    pScreen->x = target.x + 1.0f;
    pScreen->y = 1.0f - target.y;
    pScreen->x *= screenwidth_half;
    pScreen->y *= screenheight_half;

    Vec2_Set(&line, screenwidth_half - pScreen->x, screenheight_half - pScreen->y);
    len = Vec2_Len(&line);
    line.x /= len;
    line.y /= len;
    Vec2_Scale(&line, len * -0.25f);
    Vec2_Add(pScreen, &line, pScreen);
}

/*
================
DrawFlare

Draws a square of the screen with a flare's texture, added to the picture. col is its colour, white for NULL, and intensity a factor for it; angle
turns it, in degrees. With occl, what is nearer than zed hides it
================
*/
void DrawFlare(sVec2 *pos, u32 occl, f32 zed, f32 size, u32 *col, f32 intensity, f32 angle, sXTexture *pTexture)
{
    u32 i;
    u32 finalcolor[3];
    f32 hlen;
    f32 rad;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    f32 x;
    f32 y;
    f32 s;
    f32 c;
    sXSprite poly;

    // BUG: finalcolor has room for three numbers; the fourth, alpha, goes behind it, where nothing is
    if (!col) {
        finalcolor[0] = 255;
        finalcolor[1] = 255;
        finalcolor[2] = 255;
        finalcolor[3] = 255;
    } else {
        finalcolor[0] = (u8) col[0];
        finalcolor[1] = (u8) col[1];
        finalcolor[2] = (u8) col[2];
        finalcolor[3] = (u8) col[3];
    }

    // each turn works out the same
    for (i = 0; i < 4; i++) {
        r = (s32) (finalcolor[0] * intensity);
        g = (s32) (finalcolor[1] * intensity);
        b = (s32) (finalcolor[2] * intensity);
        a = (s32) (finalcolor[3] * intensity);

        if (r > 255) {
            r = 255;
        }
        if (g > 255) {
            g = 255;
        }
        if (b > 255) {
            b = 255;
        }
        if (a > 255) {
            a = 255;
        }
    }
    poly.r = r;
    poly.g = g;
    poly.b = b;
    poly.a = a;

    hlen = size * 0.5f;
    poly.pos[0].x = hlen;
    poly.pos[0].y = hlen;
    poly.pos[0].z = zed;

    poly.pos[1].x = -hlen;
    poly.pos[1].y = hlen;
    poly.pos[1].z = zed;

    poly.pos[2].x = -hlen;
    poly.pos[2].y = -hlen;
    poly.pos[2].z = zed;

    poly.pos[3].x = hlen;
    poly.pos[3].y = -hlen;
    poly.pos[3].z = zed;

    rad = DEG2RAD(angle);
    s = HudSin(rad * 4096.0f / (2.0f * PI));
    c = HudCos(rad * 4096.0f / (2.0f * PI));

    for (i = 0; i < 4; i++) {
        x = poly.pos[i].x * c - poly.pos[i].y * s;
        y = poly.pos[i].y * c + poly.pos[i].x * s;

        poly.pos[i].x = pos->x + x;
        poly.pos[i].y = pos->y + y;
    }

    poly.texture[0].x = pTexture->width;
    poly.texture[0].y = pTexture->height;

    poly.texture[1].x = 0.0f;
    poly.texture[1].y = pTexture->height;

    poly.texture[2].x = 0.0f;
    poly.texture[2].y = 0.0f;

    poly.texture[3].x = pTexture->width;
    poly.texture[3].y = 0.0f;

    if (occl) {
        XEnable(X_DEPTH_TEST);
        XDepthMask(false);
    } else {
        XDisable(X_DEPTH_TEST);
        XDepthMask(false);
    }

    XEnable(X_TEXTURE_PASS_0);
    XEnable(X_BLEND);
    XDisable(X_LIGHTING);
    XEnable(X_CLIPPING);

    XBlendFunc(0, X_BLEND_ADDITIVE);

    XSetTexture(0, pTexture);

    XSprite(&poly);

    XBlendFunc(0, X_BLEND_NONE);

    XDisable(X_TEXTURE_PASS_0);
    XDisable(X_BLEND);
    XDisable(X_CLIPPING);
    XEnable(X_DEPTH_TEST);
    XDepthMask(true);
}

/*
================
Sun_Init

Sets the size of the screen for this file, always 640 by 512. bisecLength isn't read anywhere
================
*/
void Sun_Init(void)
{
    sVec2 a;
    sVec2 b;
    sVec2 ref;

    screenwidth = 640;
    screenheight = 512;

    screenwidth_half = screenwidth / 2;
    screenheight_half = screenheight / 2;

    Vec2_Set(&a, screenwidth_half, screenheight_half);
    Vec2_Set(&b, 0.0f, screenheight);

    Vec2_Set(&ref, b.x - a.y, b.y - a.y);

    bisecLength = Vec2_Len(&ref);
}

/*
================
Sun_Create

Sets a sun's place, 1000 times as far away as pos says, and its resource
================
*/
void Sun_Create(sSun *pFlare, sVec3 *pos, s32 *sourceres)
{
    sVec3 sv_a;    // worked out below like sv_b, but neither is used further
    sVec3 sv_b;

    pFlare->position = *pos;

    pFlare->position.x *= 1000.0f;
    pFlare->position.y *= 1000.0f;
    pFlare->position.z *= 1000.0f;

    pFlare->sourceres = sourceres;

    sv_a = pFlare->position;
    sv_b = pFlare->position;
    sv_b.y = 0.0f;

    Vec3_Normalise(&sv_a);
    Vec3_Normalise(&sv_b);
}

/*
================
Sun_Update

Sets how strong the sun's sources are, as the resource has it
================
*/
void Sun_Update(sSun *pFlare, f32 t)
{
    u32 i;
    struct _sChunkSource *moo;
    sVec3 sv_a;    // unused in the original as well, like sv_b: the debug info and the stack frame have them
    sVec3 sv_b;    // unused in the original as well

    moo = (struct _sChunkSource *) pFlare->sourceres;

    if (!moo) {
        return;
    }

    for (i = 0; i < moo->sources->amount; i++) {
        pFlare->srcIntn[i] = moo->sources->bits[i].intensity;
    }
}

/*
================
SetupFlares

Works out where the sun and its flares are on the screen. The flares lie on the line from the sun through the middle and are there only while the
camera looks towards the sun; visible is 2 while something hides it, and 1 while nothing does
================
*/
void SetupFlares(sSun *pFlare)
{
    struct _sChunkSource *pRes;
    sVec3 modpos;
    sVec2 light;
    sVec2 center;
    sVec2 line;
    f32 ratio;
    u32 i;
    s32 test;
    s32 test3;
    sVec2 ponce;
    sVec3 a;
    sVec3 b;
    f32 len;    // our name

    pRes = (struct _sChunkSource *) pFlare->sourceres;

    modpos = pFlare->position;
    Vec3_Add(&modpos, &modpos, &gCameraVar.pCamera->pos);
    Vec2_Set(&center, screenwidth_half, screenheight_half);

    pFlare->visible = 0;

    GetScreen(&modpos, &light);
    Vec2_Set(&line, center.x - light.x, center.y - light.y);
    len = Vec2_Len(&line);

    ratio = 1.0f / len;
    line.x *= ratio;
    line.y *= ratio;

    ResetFlares(pFlare, len);

    Vec3_Copy(&a, (sVec3 *) &gCameraVar.pCamera->mat.Zx);
    Vec3_Sub(&b, &modpos, &gCameraVar.pCamera->pos);
    Vec3_Normalise(&b);
    test = Vec3_Dot(&a, &b) > 0.4f;

    test3 = OcclusionTest(light.x, light.y);

    if (test) {
        if (test3) {
            pFlare->visible = 2;
        } else {
            pFlare->visible = 1;
        }
    }

    for (i = 0; i < pRes->flares->amount && pFlare->visible; i++) {
        ratio = CalcRatio(len, pRes->srcdist);

        ponce = line;
        Vec2_Scale(&ponce, pFlare->flrLnPos[i]);
        pFlare->flrScrnPos[i] = light;
        Vec2_Add(&pFlare->flrScrnPos[i], &pFlare->flrScrnPos[i], &ponce);
        pFlare->flrIntn[i] = ratio;
    }

    for (i = 0; i < pRes->sources->amount; i++) {
        pFlare->srcPos[i] = light;
        pFlare->srcAngle[i] = (light.x - screenwidth_half) / screenwidth_half * pRes->sources->bits[i].userotate;
    }
}

/*
================
Sun_Render

Draws the sun, and its flares while nothing hides it. A hidden sun has only the sources with occlude, which the depth buffer cuts off. There is none
on levels 2 and 7
================
*/
void Sun_Render(sSun *pSun)
{
    struct _sChunkSource *pRes;
    u32 i;
    sXSprite whiteout;    // unused in the original as well: the debug info and the stack frame have it

    pRes = (struct _sChunkSource *) pSun->sourceres;

    if (gGameVar.level == 2 || gGameVar.level == 7) {
        return;
    }

    if (!pRes) {
        return;
    }

    SetupFlares(pSun);

    XDepthMask(false);
    XEnable(X_CLIPPING);

    for (i = 0; i < pRes->sources->amount; i++) {
        if (pSun->visible && (pSun->visible != 2 || pRes->sources->bits[i].occlude)) {
            DrawFlare(&pSun->srcPos[i], pRes->sources->bits[i].occlude, 6000.0f, pSun->srcSize[i], NULL,
                    pSun->srcIntn[i], pSun->srcAngle[i], pSun->srcType[i]);
        }
    }

    for (i = 0; i < pRes->flares->amount && pSun->visible == 1; i++) {
        DrawFlare(&pSun->flrScrnPos[i], 0, 6000.0f, pSun->flrSize[i], (u32 *) &pSun->flrCol[i * 4],
                pSun->flrIntn[i], 0.0f, pSun->flrType[i]);
    }

    XDisable(X_DEPTH_TEST);
    XDisable(X_CLIPPING);
}
