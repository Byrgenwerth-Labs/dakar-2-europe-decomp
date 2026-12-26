// pdvfx.c -- the effects of the game: calls the parts for particles, environment and vehicles, and measures their time

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

u64 passTime = 0;
sPartSysClass gPSys;
u32 displayStats;
eCullStages aiculling[3];
sPartSys *pPig;
f32 poos;

/*
================
displayMoostat

Prints material, skid and slip of each wheel of the first vehicle
================
*/
void displayMoostat(void)
{
    sVehicle *pVehicle = gVehicleVar.pVehicle;
    char buffer[100];
    u32 i;

    XDisable(X_DEPTH_TEST);
    FontSetGroupFont(gpConsoleFontGroup, 5);
    FontSetColour(0x7FFFFFFF);
    FontSetBox(0, 0, 640, 256);
    FontSetJustify(FONT_JUSTIFY_NONE, FONT_V_TOP);

    for (i = 0; i < pVehicle->vehPhysics.noOfWheels; i++) {
        // BUG: the whole material goes to %s, not its name. It works because the compiler passes the address of a copy, which begins with the name
        sprintf(buffer, "wheel material %d -> %d (%s)", i, pVehicle->vehPhysics.wheel[i].MaterialType,
                gLevelVar.pLevelRes->pDakColMat[pVehicle->vehPhysics.wheel[i].MaterialType]);
        FontPrint(40.0f, i * 15 + 40, true, buffer);
        sprintf(buffer, "wheel skid %d -> %f ", i, pVehicle->vehPhysics.wheel[i].fStateSkid);
        FontPrint(40.0f, i * 15 + 240, true, buffer);
        sprintf(buffer, "wheel slip %d -> %f ", i, pVehicle->vehPhysics.wheel[i].fStateSlip);
        FontPrint(40.0f, i * 15 + 340, true, buffer);
    }
}

/*
================
VFXInit

Starts the effects
================
*/
void VFXInit(void)
{
    DakPInit();
    EnvEffect_Init();
    CarEffect_Init();
}

/*
================
VFXLvlInit

Starts the effects of a level
================
*/
void VFXLvlInit(void)
{
    sVec3 p;
    sVec3 n;

    Vec3_Set(&p, 0.0f, 0.0f, 0.0f);
    Vec3_Set(&n, 0.0f, 1.0f, 0.0f);

    EnvEffect_LvlInit(&gEnvEffect);
    CarEffect_LvlInit();
    passTime = 0;
}

/*
================
VFXTerm

Ends the effects
================
*/
void VFXTerm(void)
{
    DakPTerm();
    EnvEffect_Term();
    CarEffect_Term();
}

/*
================
VFXLvlTerm

Ends the effects of a level
================
*/
void VFXLvlTerm(void)
{
    EnvEffect_LvlTerm(&gEnvEffect);
    CarEffect_LvlTerm();
    DakPStopAll();
}

u64 cputimep = 0;
u32 processParticles = 1;

/*
================
VFXProcess

Moves the effects on. aiculling gets how far each vehicle of the computer is from the first vehicle; no step has the distances from 80 to 120.
time counts in millionths of a second
================
*/
void VFXProcess(u64 time)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVec3 view;
    s32 deltaTime;
    u32 i;
    u64 b;
    f32 dist;    // our name

    for (i = 0; i < pVehicleVar->numAIVehicles; i++) {
        Vec3_Sub(&view, &pVehicleVar->Vehicle[0].vehPhysics.Body.vPosition, &pVehicleVar->Vehicle[i + 1].vehPhysics.Body.vPosition);
        dist = Vec3_Len(&view);
        if (dist >= FX_CULL_0 && dist < FX_CULL_1) {
            aiculling[i] = FX_CULL_0;
        }
        if (dist >= FX_CULL_1 && dist < FX_CULL_2) {
            aiculling[i] = FX_CULL_1;
        }
        if (dist >= FX_CULL_3 && dist < FX_CULL_4) {
            aiculling[i] = FX_CULL_2;
        }
        if (dist >= FX_CULL_4) {
            aiculling[i] = FX_CULL_3;
        }
    }

    deltaTime = time - passTime;
    for (i = 0; i < pVehicleVar->vehicleNumActive; i++) {
        sVehicle *pVehicle = &gVehicleVar.Vehicle[i];    // our name

        if (pVehicle->controlMode != VEHICLE_CONTROL_AIFAR) {
            CarEffect_Update(&pVehicleVar->Vehicle[i].carEffect, deltaTime / 1000000.0f);
        }
    }
    EnvEffect_Update(&gEnvEffect, deltaTime / 1000000.0f);

    b = GetCPUTicks();
    if (processParticles) {
        DakPUpdate(deltaTime / 1000000.0f);
    }
    cputimep = GetCPUTicks() - b;
    passTime = time;
}

u64 cputimer = 0;
u32 drawParticles = 1;

/*
================
VFXRender

Draws the effects, except the flares
================
*/
void VFXRender(void)
{
    u64 b;
    sVehicleClass *pVehicleVar = &gVehicleVar;
    u32 i;

    EnvEffect_Render(&gEnvEffect);
    for (i = 0; i < pVehicleVar->vehicleNumActive; i++) {
        CarEffect_Render(&pVehicleVar->Vehicle[i].carEffect);
    }

    b = GetCPUTicks();
    if (drawParticles) {
        DakPRender();
    }
    cputimer = GetCPUTicks() - b;

    if (displayStats) {
        displayMoostat();
    }
}

/*
================
VFXRenderFlare

Draws the flares of the sun
================
*/
void VFXRenderFlare(void)
{
    EnvEffect_FlareRender(&gEnvEffect);
}
