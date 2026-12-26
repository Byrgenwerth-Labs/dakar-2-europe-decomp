// input.h -- reads the buttons and sticks of the players' pads

#ifndef INPUT_H
#define INPUT_H

/*
================
InputPadGetCaps

What kind of controller there is, and what it can do
================
*/
static inline u32 InputPadGetCaps(int padNo)    // our name
{
    return gInputPad[padNo].caps;
}

/*
================
InputPadIsPresent
================
*/
static inline bool InputPadIsPresent(int padNo)
{
    return gInputPad[padNo].caps != 0;
}

/*
================
InputPadIsButtonHeld
================
*/
static inline bool InputPadIsButtonHeld(int padNo, eInputPadButton button)
{
    return gInputPad[padNo].buttonState[button] != 0;
}

/*
================
InputPadIsButtonHit
================
*/
static inline bool InputPadIsButtonHit(int padNo, eInputPadButton button)
{
    if (gInputPad[padNo].buttonHit[button]) {
        return true;
    }
    return false;
}

/*
================
InputPadIsButtonReleased

Whether a button was let go since the last look at the pads
================
*/
static inline bool InputPadIsButtonReleased(int padNo, eInputPadButton button)    // our name
{
    if (gInputPad[padNo].buttonRelease[button]) {
        return true;
    }
    return false;
}

/*
================
InputPadGetStick1X
================
*/
static inline s8 InputPadGetStick1X(int padNo)
{
    return gInputPad[padNo].stick[0][0];
}

/*
================
InputPadGetStick1Y
================
*/
static inline s8 InputPadGetStick1Y(int padNo)
{
    return gInputPad[padNo].stick[0][1];
}

/*
================
InputPadGetStick2X
================
*/
static inline s8 InputPadGetStick2X(int padNo)
{
    return gInputPad[padNo].stick[1][0];
}

/*
================
InputPadGetStick2Y
================
*/
static inline s8 InputPadGetStick2Y(int padNo)
{
    return gInputPad[padNo].stick[1][1];
}

/*
================
InputPadGetButtonAnalogue
================
*/
static inline u8 InputPadGetButtonAnalogue(int padNo, eInputPadButton button)
{
    return gInputPad[padNo].buttonAnalogue[button];
}

#endif
