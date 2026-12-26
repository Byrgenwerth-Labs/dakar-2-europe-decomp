// splash.c -- shows a picture over the whole screen for some seconds

#include "common.h"

/*
================
SplashSetSprite

Sets the screen corners and texture coordinates of a sprite from a position and size
================
*/
static void SplashSetSprite(sXSprite *TheSprite, int XPos, int YPos, int Width, int Height)
{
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
ShowSplashScreen

Shows a picture over the whole screen for delaySec seconds, counting 60 frames each. After minDelaySec any button of the first pad ends it. Its alpha
rises and falls as in ShowSplashScreen2, but blending is off
================
*/
void ShowSplashScreen(char *pXTXResFilename, s32 delaySec, s32 minDelaySec)
{
    sXTexture *pXTX = NULL;
    s32 frames = 0;
    sXSprite spr;
    f32 u;
    f32 v;
    s32 Hz;

    Hz = 60;

    ResLoad(pXTXResFilename, (void **) &pXTX, 0xFFFFFFFF);

    u = pXTX->width;
    v = pXTX->height;

    spr.r = spr.g = spr.b = 255;
    spr.a = 0;
    spr.pos[0].z = spr.pos[1].z = spr.pos[2].z = spr.pos[3].z = 1.0f;
    spr.pos[0].x = 0.0f;
    spr.pos[0].y = 0.0f;
    spr.pos[1].x = 640.0f;
    spr.pos[1].y = 0.0f;
    spr.pos[2].x = 640.0f;
    spr.pos[2].y = XGetInteger(X_INTEGER_HEIGHT);
    spr.pos[3].x = 0.0f;
    spr.pos[3].y = XGetInteger(X_INTEGER_HEIGHT);
    spr.texture[0].x = 0.0f;
    spr.texture[0].y = v;
    spr.texture[1].x = u;
    spr.texture[1].y = v;
    spr.texture[2].x = u;
    spr.texture[2].y = 0.0f;
    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 0.0f;

    XScissor(0, 0, XGetInteger(X_INTEGER_WIDTH), XGetInteger(X_INTEGER_HEIGHT));
    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XDisable(X_BLEND);
    while (frames++ < Hz * delaySec) {
        XClear(3);
        XSetTexture(0, pXTX);
        XSprite(&spr);
        XSwapBuffers();

        if (spr.a < 254) {
            spr.a += 2;
        }
        InputPadUpdateState();

        if (frames >= Hz * minDelaySec && InputPadIsAnyButtonHit(0)) {
            break;
        }
    }
    while (spr.a > 2) {
        XClear(3);
        XSetTexture(0, pXTX);
        XSprite(&spr);
        XSwapBuffers();
        spr.a -= 2;
    }

    XClear(3);
    XSwapBuffers();
    XClear(3);
    XSwapBuffers();

    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);

    ResFree((void **) &pXTX);
}

/*
================
ShowSplashScreen2

The same with blending on, so that the picture fades in and out
================
*/
void ShowSplashScreen2(char *pXTXResFilename, s32 delaySec, s32 minDelaySec)
{
    sXTexture *pXTX = NULL;
    s32 frames = 0;
    sXSprite spr;
    f32 u;
    f32 v;
    s32 Hz;

    Hz = 60;

    ResLoad(pXTXResFilename, (void **) &pXTX, 0xFFFFFFFF);

    u = pXTX->width;
    v = pXTX->height;

    spr.r = spr.g = spr.b = 255;
    spr.a = 0;
    spr.pos[0].z = spr.pos[1].z = spr.pos[2].z = spr.pos[3].z = 1.0f;
    spr.pos[0].x = 0.0f;
    spr.pos[0].y = 0.0f;
    spr.pos[1].x = 640.0f;
    spr.pos[1].y = 0.0f;
    spr.pos[2].x = 640.0f;
    spr.pos[2].y = XGetInteger(X_INTEGER_HEIGHT);
    spr.pos[3].x = 0.0f;
    spr.pos[3].y = XGetInteger(X_INTEGER_HEIGHT);
    spr.texture[0].x = 0.0f;
    spr.texture[0].y = v;
    spr.texture[1].x = u;
    spr.texture[1].y = v;
    spr.texture[2].x = u;
    spr.texture[2].y = 0.0f;
    spr.texture[3].x = 0.0f;
    spr.texture[3].y = 0.0f;

    XScissor(0, 0, XGetInteger(X_INTEGER_WIDTH), XGetInteger(X_INTEGER_HEIGHT));
    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XEnable(X_BLEND);
    while (frames++ < Hz * delaySec) {
        XClear(3);
        XSetTexture(0, pXTX);
        XSprite(&spr);
        XSwapBuffers();

        if (spr.a < 254) {
            spr.a += 2;
        }
        InputPadUpdateState();

        if (frames >= Hz * minDelaySec && InputPadIsAnyButtonHit(0)) {
            break;
        }
    }
    while (spr.a > 2) {
        XClear(3);
        XSetTexture(0, pXTX);
        XSprite(&spr);
        XSwapBuffers();
        spr.a -= 2;
    }

    XClear(3);
    XSwapBuffers();
    XClear(3);
    XSwapBuffers();

    XSetTexture(0, NULL);
    XSetTexture(1, NULL);
    XSetTexture(2, NULL);
    XSetTexture(3, NULL);

    ResFree((void **) &pXTX);
}
