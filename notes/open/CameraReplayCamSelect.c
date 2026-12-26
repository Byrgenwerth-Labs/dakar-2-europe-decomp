// CameraReplayCamSelect (ParisDakar2/CODE/MAIN/src/Camera.c, 0x00108F28, 344 bytes): 3 of 86 instructions differ
//
// OPEN: how the original writes "is there a helicopter". It loads the address of gCameraVar whole and reads at an offset, all behind the test of the flag:
// lui v0; addiu v0,v0,gCameraVar; lw v1,0x17fc(v0) (108FDC to 108FE4, line 3496). Every form here gives lui v0; lw v1,gCameraVar+0x17fc(v0), one instruction less.
// Tried: gCameraVar.helicopter.bHeli; a sCameraClass pointer at the top (gets $s2, 26 differ), in the block of the changed trigger (21), in that of pTrig (25), in the last else
// (8: only the lui stands before the test of the flag), inside if (flags & 8) (3); a sHelicopter pointer; the pointer assigned in the condition; nested ifs, !(a || b), a bool
// local; the test written twice; a further else if behind it. HudDrawMap and HudLvlInit have the same three instructions, where a value is tested twice and in a loop.
// The debug info has no pGameVar, though $s1 holds &gGameVar from line 3466 on (108F2C, 108F4C). A local that is set from gGameVar there and never read, with gGameVar.level
// below, gives the same instructions and the same records. An unread local isn't proven by that, and the three instructions above still differ then.
// The three calls of RandomGetNDRange2 at the beginning (lines 3467 to 3471) have no visible use of their results either. firstTime is in the debug info, no code uses it.

#include "common.h"

/*
================
CameraReplayCamSelect

Changes the mode of a replay's camera when the vehicle comes into the area of another trigger, to the one that the trigger wants. Outside of all areas
it is the driver's view or the close one, by chance
================
*/
void CameraReplayCamSelect(sCamera *pCamera)
{
    static s32 firstTime = 1;
    sCameraTrigger *pTrig;
    sGameClass *pGameVar = &gGameVar;    // our name

    RandomGetNDRange2(2, 4);
    RandomGetNDRange2(0, 1000);
    RandomGetNDRange2(0, 1000);

    pTrig = CameraReplayTrigger(pCamera);
    pCamera->pActTrackCam = pTrig;
    if (pCamera->pOldTrackCam != pTrig) {
        pCamera->pOldTrackCam = pTrig;
        if (pTrig != NULL) {
            if (pTrig->flags & 1) {
                pCamera->replay_random = 0;
                CameraSetMode(pCamera, CAMERA_MODE_TRACK, pCamera->target.pData, NULL);
            } else if (pTrig->flags & 2) {
                pCamera->replay_random = 0;
                CameraSetMode(pCamera, CAMERA_MODE_DRIVER, pCamera->target.pData, NULL);
            } else if (pTrig->flags & 4) {
                pCamera->replay_random = 0;
                CameraSetMode(pCamera, CAMERA_MODE_CHASE_CLOSE, pCamera->target.pData, NULL);
            } else if ((pTrig->flags & 8) && gCameraVar.helicopter.bHeli && pGameVar->level != 2) {
                pCamera->replay_random = 0;
                CameraSetMode(pCamera, CAMERA_MODE_HELI, pCamera->target.pData, NULL);
            }
        } else if (pCamera->replay_random == 0) {
            s32 rnd = RandomGetNDRange2(0, 1);    // our name

            pCamera->replay_random = 1;
            if (rnd == 0) {
                CameraSetMode(pCamera, CAMERA_MODE_DRIVER, pCamera->target.pData, NULL);
            } else {
                CameraSetMode(pCamera, CAMERA_MODE_CHASE_CLOSE, pCamera->target.pData, NULL);
            }
        }
    }
}
