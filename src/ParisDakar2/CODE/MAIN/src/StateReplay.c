// StateReplay.c -- recording and playing back a vehicle's physics state and inputs

#include "common.h"

u8 StateReplayBuffer[16384];
s32 StateReplayIndex[2048];
sStateReplay StateReplay;
sStatePlay StatePlay;
sVehiclePhysics StateVehicle;

/*
================
StateRecordVehicle

Records the inputs of one step, and in front of them the whole vehicle on the first frame and its body and wheels once a second
================
*/
void StateRecordVehicle(sVehiclePhysics *pV, f32 timeSlice)
{
    if (StateReplay.FirstFrame) {
        StateRecordAllVehicle(pV, 0);
        StateReplay.FirstFrame = 0;
    } else if (StateReplay.StateReplayTime >= 1.0f) {
        StateReplay.StateReplayTime -= 1.0f;
        StateRecordAllVehicle(pV, 1);
    }

    StateRecordInputVehicle(pV, timeSlice);
    StateReplay.StateReplayTime += timeSlice;
}

/*
================
StateRecordReset

Starts a new recording: empties the ring buffer, and the first quarter of the index
================
*/
void StateRecordReset(void)
{
    StateReplay.Record = 1;
    StateReplay.StateMemPos = 0;
    StateReplay.StateReplayIndexPos = 0;
    StateReplay.StateReplayTime = 0.0f;
    StateReplay.FirstFrame = 1;
    memset(StateReplayBuffer, 0, sizeof(StateReplayBuffer));
    memset(StateReplayIndex, 0, 2048);    // BUG: these are the 2048 entries, but 8192 bytes
}

/*
================
StateRecordAllVehicle

Writes a vehicle's body, wheels and the time into the ring buffer, and notes the place in the index. With format 0 StateVehicle keeps the whole
physics, too
================
*/
void StateRecordAllVehicle(sVehiclePhysics *pV, u32 format)
{
    StateReplayIndex[StateReplay.StateReplayIndexPos] = StateReplay.StateMemPos;

    if (format == 0) {
        memcpy(&StateVehicle, pV, sizeof(sVehiclePhysics));
    }

    StateOutput((u8 *) &pV->Body, sizeof(sRigidBody));
    StateOutput((u8 *) pV->wheel, sizeof(pV->wheel));
    StateOutput((u8 *) &StateReplay.StateReplayTime, sizeof(StateReplay.StateReplayTime));

    StateReplay.StateReplayIndexPos++;
    StateReplay.StateReplayIndexPos &= 0x7FF;
}

/*
================
StateRecordInputVehicle

Writes what the driver does into the ring buffer: acceleration, steering angle and the length of the step
================
*/
void StateRecordInputVehicle(sVehiclePhysics *pV, f32 timeSlice)
{
    sStateInput StateInput;

    StateInput.accel = pV->acceleration;
    StateInput.steer = pV->steerangle;
    StateInput.time = timeSlice;
    StateOutput((u8 *) &StateInput, sizeof(sStateInput));
}

/*
================
StateOutput

Writes size bytes into the ring buffer, and works out which part of the recording is still in it
================
*/
void StateOutput(u8 *pD, u32 size)
{
    u32 i;

    for (i = 0; i < size; i++) {
        StateReplayBuffer[StateReplay.StateMemPos & 0x3FFF] = *pD++;
        StateReplay.StateMemPos++;
    }

    StateReplay.StateEndPos = StateReplay.StateMemPos - 16384;
    if (StateReplay.StateEndPos < 0) {
        StateReplay.StateEndPos = 0;
    }

    StateReplay.StateMemMaxPos = StateReplay.StateMemPos;
    if (StateReplay.StateMemMaxPos >= 16384) {
        StateReplay.StateMemMaxPos = 16384;
    }
}

/*
================
StateInput

Reads size bytes from the ring buffer. Returns false without reading them at the end of the recording
================
*/
bool StateInput(u8 *pD, u32 size)
{
    u32 i;

    if (StatePlay.StateMemPos >= StateReplay.StateMemPos) {
        return false;
    }

    for (i = 0; i < size; i++) {
        *pD++ = StateReplayBuffer[StatePlay.StateMemPos & 0x3FFF];
        StatePlay.StateMemPos++;
    }

    return true;
}

/*
================
StatePlayReset

Ends the recording and goes back in it by time snapshots, one for each second, or to the oldest one that is still in the ring buffer
================
*/
void StatePlayReset(f32 time)
{
    u32 i;
    s32 cap;

    StateReplay.Record = 0;
    StatePlay.StateEndPos = 0;
    StatePlay.StateMemPos = 0;
    StatePlay.StatePlayIndexPos = 0;
    StatePlay.StatePlayTime = 0.0f;
    StatePlay.FirstFrame = 1;

    cap = StateReplay.StateMemPos - 16384;
    for (i = 0; i < StateReplay.StateReplayIndexPos; i++) {
        if (StateReplayIndex[i] < cap) {
            StatePlay.StateMemPos = StateReplayIndex[i + 1];
            StatePlay.StatePlayIndexPos = i + 1;
        }
    }

    if (StateReplay.StateReplayIndexPos - StatePlay.StatePlayIndexPos > time) {
        i = StateReplay.StateReplayIndexPos;
        i -= (u32) time;
        StatePlay.StateMemPos = StateReplayIndex[i];
        StatePlay.StatePlayIndexPos = i;
    }
}

/*
================
StatePlayVehicle

Plays one step: the inputs, and in front of them the whole vehicle on the first frame and its body and wheels once a second. Returns the step's length
================
*/
f32 StatePlayVehicle(sVehiclePhysics *pV)
{
    f32 timeSlice;

    if (StatePlay.FirstFrame) {
        StatePlayAllVehicle(pV, 0);
        StatePlay.FirstFrame = 0;
    } else if (StatePlay.StatePlayTime >= 1.0f) {
        StatePlayAllVehicle(pV, 1);
    }

    timeSlice = StatePlayInputVehicle(pV);
    StatePlay.StatePlayTime += timeSlice;

    return timeSlice;
}

/*
================
StatePlayAllVehicle

Reads the next snapshot of the index: body, wheels and time. With format 0 the rest of the physics comes from StateVehicle
================
*/
void StatePlayAllVehicle(sVehiclePhysics *pV, u32 format)
{
    StatePlay.StateMemPos = StateReplayIndex[StatePlay.StatePlayIndexPos];

    if (format == 0) {
        memcpy(pV, &StateVehicle, sizeof(sVehiclePhysics));
    }

    StateInput((u8 *) &pV->Body, sizeof(sRigidBody));
    StateInput((u8 *) pV->wheel, sizeof(pV->wheel));
    StateInput((u8 *) &StatePlay.StatePlayTime, sizeof(StatePlay.StatePlayTime));

    StatePlay.StatePlayIndexPos++;
    StatePlay.StatePlayIndexPos &= 0x7FF;
}

/*
================
StatePlayInputVehicle

Reads the inputs of the next step, or 0 at the end of the recording. Returns the step's length
================
*/
f32 StatePlayInputVehicle(sVehiclePhysics *pV)
{
    sStateInput Input;

    if (!StateInput((u8 *) &Input, sizeof(sStateInput))) {
        Input.accel = 0.0f;
        Input.steer = 0.0f;
        Input.time = 0.0f;
    }

    pV->acceleration = Input.accel;
    pV->steerangle = Input.steer;

    return Input.time;
}
