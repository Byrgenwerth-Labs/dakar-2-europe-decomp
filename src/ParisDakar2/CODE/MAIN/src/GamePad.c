// GamePad.c -- maps controller and wheel inputs to game pad actions

#include "common.h"
#include "input/inc/input.h"

sGamePadMap gDefaultPadMap[3] = {
    {
        {
            GAMEPAD_LEFT, GAMEPAD_RIGHT, GAMEPAD_TILT_FORWARD, GAMEPAD_TILT_BACK, GAMEPAD_DO_NOTHING,
            GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING,
            GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_ACCELERATE, GAMEPAD_REVERSE, GAMEPAD_HANDBRAKE,
            GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_REPAIR,
            GAMEPAD_GEAR_DOWN, GAMEPAD_GEAR_UP, GAMEPAD_DO_NOTHING, GAMEPAD_HORN, GAMEPAD_DO_NOTHING,
            GAMEPAD_DO_NOTHING
        },
        {
            { GAMEPAD_AXIS_STEER, GAMEPAD_AXIS_TILT },
            { GAMEPAD_AXIS_UNUSED, GAMEPAD_AXIS_UNUSED }
        },
        { GAMEPAD_ANALOG_REVERSE, GAMEPAD_ANALOG_ACCELERATE }
    },
    {
        {
            GAMEPAD_LEFT, GAMEPAD_RIGHT, GAMEPAD_TILT_FORWARD, GAMEPAD_TILT_BACK, GAMEPAD_DO_NOTHING,
            GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING,
            GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_ACCELERATE, GAMEPAD_HANDBRAKE, GAMEPAD_REVERSE,
            GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_REPAIR,
            GAMEPAD_GEAR_DOWN, GAMEPAD_GEAR_UP, GAMEPAD_DO_NOTHING, GAMEPAD_HORN, GAMEPAD_DO_NOTHING,
            GAMEPAD_DO_NOTHING
        },
        {
            { GAMEPAD_AXIS_STEER, GAMEPAD_AXIS_TILT },
            { GAMEPAD_AXIS_UNUSED, GAMEPAD_AXIS_UNUSED }
        },
        { GAMEPAD_ANALOG_REVERSE, GAMEPAD_ANALOG_ACCELERATE }
    },
    {
        {
            GAMEPAD_LEFT, GAMEPAD_RIGHT, GAMEPAD_TILT_FORWARD, GAMEPAD_TILT_BACK, GAMEPAD_DO_NOTHING,
            GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING,
            GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_LIGHTS, GAMEPAD_HORN,
            GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_DO_NOTHING, GAMEPAD_HANDBRAKE, GAMEPAD_REPAIR,
            GAMEPAD_GEAR_DOWN, GAMEPAD_GEAR_UP, GAMEPAD_DO_NOTHING, GAMEPAD_HORN, GAMEPAD_DO_NOTHING,
            GAMEPAD_DO_NOTHING
        },
        {
            { GAMEPAD_AXIS_STEER, GAMEPAD_AXIS_TILT },
            { GAMEPAD_AXIS_UNUSED, GAMEPAD_AXIS_UNUSED }
        },
        { GAMEPAD_ANALOG_REVERSE, GAMEPAD_ANALOG_ACCELERATE }
    }
};

// what the further buttons of a steering wheel do: of one kind, and of another in two styles, between which the player chooses
sGamePadExtras sExtrasGT[] = {
    { PAD_R1, GAMEPAD_HANDBRAKE, false },
    { PAD_L2, GAMEPAD_REPAIR, false },
    { PAD_L3, GAMEPAD_GEAR_DOWN, false },
    { PAD_R3, GAMEPAD_GEAR_UP, false },
    { PAD_DPAD_DOWN, GAMEPAD_HORN, false }
};
sGamePadExtras sExtrasDFA[] = {
    { PAD_L1, GAMEPAD_GEAR_DOWN, false },
    { PAD_R1, GAMEPAD_GEAR_UP, false },
    { PAD_R2, GAMEPAD_REPAIR, false },
    { PAD_CROSS, GAMEPAD_ACCELERATE, false },
    { PAD_SQUARE, GAMEPAD_REVERSE, false },
    { PAD_CIRCLE, GAMEPAD_HANDBRAKE, false },
    { PAD_DPAD_DOWN, GAMEPAD_HORN, false }
};
sGamePadExtras sExtrasDFB[] = {
    { PAD_L1, GAMEPAD_GEAR_DOWN, false },
    { PAD_R1, GAMEPAD_GEAR_UP, false },
    { PAD_R2, GAMEPAD_REPAIR, false },
    { PAD_CIRCLE, GAMEPAD_GEAR_UP, false },
    { PAD_SQUARE, GAMEPAD_HANDBRAKE, false },
    { PAD_CROSS, GAMEPAD_GEAR_DOWN, false },
    { PAD_DPAD_DOWN, GAMEPAD_HORN, false }
};

eInputPadButton analogList[] = { PAD_SQUARE, PAD_CROSS };
sGamePadClass gGamePad;

/*
================
GamePadClearData

Lets go of all buttons and sticks
================
*/
static inline void GamePadClearData(sGamePadData *pData)    // our name
{
    int i;

    for (i = 0; i < GAMEPAD_MAX_AXIS; i++) {
        pData->axes[i] = 0;
    }
    for (i = 0; i < GAMEPAD_MAX_ANALOG; i++) {
        pData->analog[i] = 0;
    }
    pData->data.asMask = 0;
}

/*
================
GamePadInit

Lets go of all buttons, and gives each player the buttons that they chose in the menus
================
*/
void GamePadInit(void)
{
    sGamePadClass *pGamePad = &gGamePad;
    int pad;

    GamePadClearData(&pGamePad->playerData[0]);
    GamePadClearData(&pGamePad->playerData[1]);
    GamePadClearData(&pGamePad->playerData[2]);
    GamePadClearData(&pGamePad->playerData[3]);

    for (pad = 0; pad < 4; pad++) {
        pGamePad->previousPlayerData[pad].asMask = 0;
        pGamePad->playerHitData[pad].asMask = 0;
        pGamePad->playerReleaseData[pad].asMask = 0;

        if (pad < 2) {
            GamePadPlayerSetup(pad, FEGetSetting(FE_SET_CONTROLLER_SETUP, pad));
        } else {
            GamePadPlayerSetup(pad, GAME_PAD_SETUP_A);
        }
    }
}

/*
================
GamePadTerm

Does nothing
================
*/
void GamePadTerm(void)
{
}

/*
================
GamePadAnyAxis

Returns the raw position of one stick axis for a player's controller.
Stick 0 is the left stick and non-zero is the right stick; direction 0 is horizontal and non-zero is vertical
================
*/
s8 GamePadAnyAxis(int player, int stick, int direction)
{
    if (stick == 0) {
        if (direction == 0) {
            return InputPadGetStick1X(player);
        } else {
            return InputPadGetStick1Y(player);
        }
    } else {
        if (direction == 0) {
            return InputPadGetStick2X(player);
        } else {
            return InputPadGetStick2Y(player);
        }
    }
}

/*
================
GamePadRebuildHits

Updates the newly pressed and newly released button masks for a pad from its current and previous button states,
then saves the current state as the previous state
================
*/
void GamePadRebuildHits(u32 pad)
{
    sGamePadData *pData;
    sBits *pPrevData;
    sBits *pHitData;
    sBits *pReleaseData;

    pData = &gGamePad.playerData[pad];
    pPrevData = &gGamePad.previousPlayerData[pad];
    pHitData = &gGamePad.playerHitData[pad];
    pReleaseData = &gGamePad.playerReleaseData[pad];

    pHitData->asMask = pData->data.asMask & ~pPrevData->asMask;
    pReleaseData->asMask = ~pData->data.asMask & pPrevData->asMask;
    pPrevData->asMask = pData->data.asMask;
}

/*
================
GamePadExtraWheelButtons

Polls extra wheel buttons listed in pG on the given pad and sets any matching mapped game pad bits in pData
================
*/
void GamePadExtraWheelButtons(sGamePadExtras *pG, u32 c, sGamePadMap *pMap, sGamePadData *pData, u32 pad)
{
    u32 i;
    u32 j;

    for (i = 0; i < c; i++) {
        if (InputPadIsButtonHeld(pad, pG[i].uWheel)) {
            pG[i].bHeld = true;
        } else {
            pG[i].bHeld = false;
        }
    }

    for (i = 0; i < PAD_MAX_BUTTONS; i++) {
        for (j = 0; j < c; j++) {
            if (pG[j].bHeld && pMap->buttonMaps[i] == pG[j].uPad) {
                pData->data.asMask |= 1 << pMap->buttonMaps[i];
            }
        }
    }
}

/*
================
GamePadFixDeadZone

Removes a symmetric deadzone from a signed input value in the -255 to 255 range and rescales the remaining range
back to full scale
================
*/
s16 GamePadFixDeadZone(s16 val, s16 deadzone)
{
    bool flip;

    flip = false;
    if (val < 0) {
        val = -val;
        flip = true;
    }

    if (val < deadzone) {
        val = 0;
    } else {
        val -= deadzone;
    }

    val = iScaleMe(val, 255 - deadzone, 255);
    if (flip) {
        val = -val;
    }

    return val;
}

u32 gAnalogMaxPressure = 60;

/*
================
GamePadUpdateFromPad

Reads a player's pad and works out what they do: buttons, axes, accelerator and brake. A steering wheel stands two ports
further on: it has other buttons, and its axis counts when it has moved more than the stick. Returns the port that steers
================
*/
u32 GamePadUpdateFromPad(u32 pad)
{
    sGamePadClass *pGamePadVar = &gGamePad;
    sGamePadMap *pMap = &pGamePadVar->playerMaps[pad];
    sGamePadData *pData = &pGamePadVar->playerData[pad];
    u32 i;
    u32 j;
    bool bWheel = false;
    bool bPS2Wheel = false;
    u32 pad2 = 0xFFFFFFFF;
    u32 pad3 = pad;
    s8 i1;    // our name
    s8 i2;
    s32 diff1;
    s32 diff2;

    pData->data.asMask = 0;

    if (InputPadGetCaps(pad + 2) & 0x40) {
        pData->data.asBits.flagWheelSteer = 1;
        bWheel = true;
        pad2 = pad + 2;
        if (InputPadGetCaps(pad2) & 0x80) {
            bPS2Wheel = true;
        } else {
            bPS2Wheel = false;
        }
    }

    for (i = 0; i < PAD_MAX_BUTTONS; i++) {
        if (pMap->buttonMaps[i] != GAMEPAD_DO_NOTHING) {
            if (InputPadIsButtonHeld(pad, i)) {
                pData->data.asMask |= 1 << pMap->buttonMaps[i];
            }
        }
    }

    if (bWheel) {
        if (!bPS2Wheel) {
            GamePadExtraWheelButtons(sExtrasGT, sizeof(sExtrasGT) / sizeof(sExtrasGT[0]), pMap, pData, pad2);
        } else {
            if (gGameVar.uWheelStyleee[pad] == 0) {
                GamePadExtraWheelButtons(sExtrasDFA, sizeof(sExtrasDFA) / sizeof(sExtrasDFA[0]), pMap, pData, pad2);
            } else {
                GamePadExtraWheelButtons(sExtrasDFB, sizeof(sExtrasDFB) / sizeof(sExtrasDFB[0]), pMap, pData, pad2);
            }
        }
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            if (pMap->axisMaps[i][j] != GAMEPAD_AXIS_UNUSED) {
                if (!bWheel) {
                    pData->axes[pMap->axisMaps[i][j]] = GamePadAnyAxis(pad, i, j);
                } else {
                    if (pMap->axisMaps[i][j] != GAMEPAD_AXIS_STEER) {
                        pData->axes[pMap->axisMaps[i][j]] = GamePadAnyAxis(pad, i, j);
                    } else {
                        i1 = GamePadAnyAxis(pad, i, j);
                        i2 = GamePadAnyAxis(pad2, i, j);
                        diff1 = gGamePad.previousAxes[pad][0];
                        diff2 = gGamePad.previousAxes[pad][1];

                        diff1 -= i1;
                        diff2 -= i2;
                        gGamePad.previousAxes[pad][0] = i1;
                        gGamePad.previousAxes[pad][1] = i2;

                        diff1 = abs(diff1);
                        diff2 = abs(diff2);

                        // a stick that nobody touches moves a little as well
                        if (diff1 <= 1) {
                            diff1 = 0;
                        }
                        if (diff2 <= 1) {
                            diff2 = 0;
                        }

                        if (diff1 > diff2) {
                            pData->axes[pMap->axisMaps[i][j]] = GamePadFixDeadZone(i1, 40);
                            gGamePad.previousAxes[pad][2] = 0;
                        } else if (diff2 > diff1) {
                            pData->axes[pMap->axisMaps[i][j]] = GamePadFixDeadZone(i2, 8);
                            gGamePad.previousAxes[pad][2] = 1;
                        }

                        if (gGamePad.previousAxes[pad][2] == 1) {
                            pad3 = pad2;
                        }
                    }
                }
            }

            if (pMap->axisMaps[i][j] == GAMEPAD_AXIS_STEER) {
                if (InputPadIsButtonHeld(pad, PAD_DPAD_LEFT)) {
                    pData->axes[pMap->axisMaps[i][j]] = -127;
                }
                if (InputPadIsButtonHeld(pad, PAD_DPAD_RIGHT)) {
                    pData->axes[pMap->axisMaps[i][j]] = 127;
                }
            }
        }
    }

    if (bWheel && bPS2Wheel) {
        if (InputPadIsButtonHeld(pad2, PAD_DPAD_UP)) {
            pData->data.asBits.pressedLights = 1;
        }
    }

    if (pGamePadVar->padSetup[pad] == GAME_PAD_SETUP_C) {
        // the right stick is the accelerator and the brake
        s16 stick2;

        stick2 = InputPadGetStick2Y(pad) * 2;

        pData->analog[1] = stick2 > 0 ? GamePadFixDeadZone(stick2, 40) : 0;
        pData->analog[0] = stick2 < 0 ? -GamePadFixDeadZone(stick2, 40) : 0;
    } else {
        // the right stick pushed far enough switches the lights
        s8 x;    // our name
        s8 y;    // our name

        y = InputPadGetStick2Y(pad);
        x = InputPadGetStick2X(pad);
        if (x * x + y * y > 110 * 110) {
            pData->data.asBits.pressedLights = 1;
        }
    }

    {
        u8 val;
        u32 input[2];
        u32 wheelinput[2];
        u8 capped;    // our name

        if (pGamePadVar->padSetup[pad] == GAME_PAD_SETUP_A) {
            input[0] = PAD_SQUARE;
            input[1] = PAD_CROSS;
        } else if (pGamePadVar->padSetup[pad] == GAME_PAD_SETUP_B) {
            input[0] = PAD_CIRCLE;
            input[1] = PAD_CROSS;
        } else {
            input[0] = input[1] = 0xFFFFFFFF;
        }

        wheelinput[0] = PAD_STICK1_DOWN;
        wheelinput[1] = PAD_STICK1_UP;

        for (i = 0; i < GAMEPAD_MAX_ANALOG; i++) {
            if (input[i] != 0xFFFFFFFF) {
                val = InputPadGetButtonAnalogue(pad, input[i]);
                capped = iCapMe(val, gAnalogMaxPressure);
                pData->analog[i] = iScaleMe(capped, gAnalogMaxPressure, 255);
            } else {
                val = pData->analog[i];
            }

            if (bWheel && val == 0) {
                pData->analog[i] = GamePadFixDeadZone(InputPadGetButtonAnalogue(pad2, wheelinput[i]), 10);
            }
        }
    }

    return pad3;
}

/*
================
GamePadGetSteering

How far a player steers, damped, and less at high speed. With a steering wheel the angle isn't damped. The second angle, fVsa, is damped with values
of its own
================
*/
f32 GamePadGetSteering(s32 player, struct _sVehiclePhysics *pVP, f32 *fVsa)
{
    s8 sAxis;
    f32 fRet;
    f32 dir;
    sGamePadData *pData;

    pData = &gGamePad.playerData[player];
    sAxis = pData->axes[GAMEPAD_AXIS_STEER];

    if (pData->data.asBits.flagWheelSteer && gGamePad.previousAxes[player][2]) {
        if (abs(sAxis) <= 7) {
            sAxis = 0;
        }
        fRet = Speed2SteerReduce(pVP, pVP->Body.fSpeed) * 0.8f;
        dir = sAxis / fRet;
        *fVsa = dir;
        return dir;
    }

    if (abs(sAxis) < 40) {
        sAxis = 0;
    } else if (sAxis > 0) {
        sAxis = ((sAxis - 40) * 128) / (128 - 40);
    } else {
        sAxis = ((sAxis + 40) * 128) / (128 - 40);
    }

    pVP->sBikeTurn = sAxis;
    fRet = Speed2SteerReduce(pVP, pVP->Body.fSpeed);
    dir = sAxis / fRet;
    fRet = ControlDampedInput(dir, pVP->steerangle, &pVP->lastChange, &pVP->filter, pVP->filter.central);
    *fVsa = ControlDampedInput(dir, *fVsa, &pVP->lastChangeV, &pVP->filterV, pVP->filterV.central);

    return fRet;
}

/*
================
GamePadGetAxis

Returns a player's mapped axis value after applying a deadzone of 40 and rescaling the remaining range
================
*/
s8 GamePadGetAxis(int player, eGamePadAxis axis)
{
    s8 sAxis;
    sGamePadData *pData;

    pData = &gGamePad.playerData[player];
    sAxis = pData->axes[axis];

    if (abs(sAxis) < 40) {
        sAxis = 0;
    } else if (sAxis > 0) {
        sAxis = ((sAxis - 40) * 128) / (128 - 40);
    } else {
        sAxis = ((sAxis + 40) * 128) / (128 - 40);
    }

    return sAxis;
}

/*
================
GamePadGetAnalog

Returns a player's mapped analog button pressure, or 0 when it is at most 15
================
*/
u8 GamePadGetAnalog(int player, eGamePadAnalog analog)
{
    sGamePadData *pData;
    u8 uAnalog;    // our name

    pData = &gGamePad.playerData[player];
    uAnalog = pData->analog[analog];
    if (uAnalog <= 15) {
        uAnalog = 0;
    }

    return uAnalog;
}

/*
================
GamePadIsButtonHeld

Returns whether the mapped game pad button is currently held for the given player, or false when player is 0xFFFFFFFF.
Player indices 2 and above wrap down by 2
================
*/
bool GamePadIsButtonHeld(int player, eGamePadButton button)
{
    sGamePadData *pData;
    u16 mask;    // our name

    pData = &gGamePad.playerData[player];
    if (player == 0xFFFFFFFF) {
        return false;
    }

    if (player >= 2) {
        player -= 2;
    }
    pData = &gGamePad.playerData[player];

    mask = 1 << button;
    return (pData->data.asMask & mask) != 0;
}

/*
================
GamePadIsButtonHit

Returns whether the mapped game pad button was newly pressed for the given player, or false when player is 0xFFFFFFFF
================
*/
bool GamePadIsButtonHit(int player, eGamePadButton button)
{
    sBits *pData;
    u16 mask;    // our name

    pData = &gGamePad.playerHitData[player];
    if (player == 0xFFFFFFFF) {
        return false;
    }

    mask = 1 << button;
    return (pData->asMask & mask) != 0;
}

/*
================
GamePadIsButtonReleased

Returns whether the mapped game pad button was newly released for the given player, or false when player is 0xFFFFFFFF
================
*/
bool GamePadIsButtonReleased(int player, eGamePadButton button)
{
    sBits *pData;
    u16 mask;    // our name

    pData = &gGamePad.playerReleaseData[player];
    if (player == 0xFFFFFFFF) {
        return false;
    }

    mask = 1 << button;
    return (pData->asMask & mask) != 0;
}

/*
================
GamePadPlayerSetup

Selects a default controller layout for a player and copies its button and axis mappings into that player's map
================
*/
void GamePadPlayerSetup(s32 player, eGamePadSetup setup)
{
    s32 i;
    s32 j;
    sGamePadClass *pGamePad;
    sGamePadMap *pMap;

    pGamePad = &gGamePad;
    pGamePad->padSetup[player] = setup;
    pMap = &pGamePad->playerMaps[player];

    for (i = 0; i < PAD_MAX_BUTTONS; i++) {
        pMap->buttonMaps[i] = gDefaultPadMap[pGamePad->padSetup[player]].buttonMaps[i];
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            pMap->axisMaps[i][j] = gDefaultPadMap[pGamePad->padSetup[player]].axisMaps[i][j];
        }
    }
}
