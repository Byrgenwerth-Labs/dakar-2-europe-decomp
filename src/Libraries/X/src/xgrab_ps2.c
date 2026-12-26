// xgrab_ps2.c -- taking pictures of the screen, switched off in this game (PS2)

#include "common.h"

sXGrabClass gXGrabVar;

/*
================
XGrabInit

Prepares for the first picture
================
*/
void XGrabInit(void)
{
    sXGrabClass *pG = &gXGrabVar;

    pG->grabbing = 0;
    pG->grabNumber = 0;
    pG->timeout = 0;
}

/*
================
XGrab

Would save a part of the screen. In this game it only tells whether pictures are being taken, which is never so
================
*/
s32 XGrab(s32 x, s32 y, s32 w, s32 h)
{
    sXGrabClass *pG = &gXGrabVar;
    sceGsStoreImage gsImage;    // unused in the original as well: the debug info and the stack frame have it

    return pG->grabbing;
}
