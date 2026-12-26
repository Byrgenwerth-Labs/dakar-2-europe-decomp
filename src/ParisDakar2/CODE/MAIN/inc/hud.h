// hud.h -- sine and cosine from the display's table

#ifndef HUD_H
#define HUD_H

/*
================
HudSin

The sine of an angle of 4096 units a turn
================
*/
static inline f32 HudSin(s32 ang)    // our name
{
    return gHudVar.sineTable[ang & 4095];
}

/*
================
HudCos

The cosine of such an angle
================
*/
static inline f32 HudCos(s32 ang)    // our name
{
    return gHudVar.sineTable[(ang + 1024) & 4095];
}

#endif
