// vehicle.h -- the places for effects on a vehicle, and its resources that are streamed in

#ifndef VEHICLE_H
#define VEHICLE_H

#include "res/inc/res.h"

/*
================
VehicleIsEffectPosOn

Whether a vehicle has this place for an effect, and it isn't switched off: bit 0 of the flags is set and bit 1 isn't
================
*/
static inline bool VehicleIsEffectPosOn(sCarEffectPos *pVehEffectPos)    // our name
{
    return (pVehEffectPos->flags & 3) == 1;
}

/*
================
VehicleGetResCopy

Which of the resource's sets of models a vehicle uses for a level of detail. All vehicles share the set of that number. Only for the nearest level
each player but the first has a set of their own: 8 and the vehicle's number
================
*/
static inline s32 VehicleGetResCopy(sVehicle *pVehicle, s32 lod)    // our name
{
    s32 playerMod = 0;

    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER && pVehicle->idx != 0 && lod == 0) {
        playerMod = pVehicle->idx + 8;
    }
    return playerMod + lod;
}

/*
================
VehicleGetLOD

A list of the vehicle's models. There are four in a set: 0 has the undamaged ones, 2 the data for the damage and 3 the dust
================
*/
static inline sSkeletonDetailList **VehicleGetLOD(sVehicle *pVehicle, s32 lod, s32 detail)    // our name
{
    return &pVehicle->pVehRes->pLOD[VehicleGetResCopy(pVehicle, lod) * 4 + detail];
}

/*
================
VehicleIsLODLoaded

Whether there is such a list, and it has been streamed in
================
*/
static inline bool VehicleIsLODLoaded(void *pPointer)    // our name
{
    if (*(u32 *) pPointer == 0) {
        return false;
    }
    return ResIsStreamLoaded(pPointer);
}

/*
================
VehicleIsLODLoading

Whether there is such a list, and it is being streamed in at the moment
================
*/
static inline bool VehicleIsLODLoading(void *pPointer)    // our name
{
    if (*(u32 *) pPointer == 0) {
        return false;
    }
    return ResIsStreamLoading(pPointer);
}

#endif
