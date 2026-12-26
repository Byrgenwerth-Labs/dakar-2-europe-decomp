// VehicleLoadVehicle (ParisDakar2/CODE/MAIN/src/Vehicle.c, 0x0015B638, 508 bytes): matches, 0 of 127 instructions differ, 12 without the line with `lost`
//
// OPEN: line 981 of the original (between `pVL = ...`, 977, and `pVehicle->modelIdx = i`, 983) has left only the first half of an address: `lui v0,1` (15B674) and
// `addu a0,a3,v0` (15B678), pVehicleVar + 0x10000. So the line read a member of gVehicleVar behind 0x10000 (vehicleNumActive to modelIdx's lists) and nothing used the value. The load is gone, and the
// later read of numPlayerVehicles (15B694) goes over $a0. An unread local that is set from any such member matches, and so does an empty `if (pVehicleVar->vehicleNumActive) { }`.
// Nothing shows which member it was, so any choice would be invented. That is why the function isn't in src/, though it matches.

#include "common.h"

// VehicleIsBurnt stands in Vehicle.c

/*
================
VehicleLoadVehicle

Makes a vehicle use model i: looks up its resource, checks the resource's version and orders the levels of detail that it needs
================
*/
bool VehicleLoadVehicle(sVehicle *pVehicle, s32 i, eVehicleControlType controlMode)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicleList *pVL = gVehicleList;
    s32 burnt = 0;
    u32 lost;    // ours, see above

    lost = pVehicleVar->vehicleNumActive;

    pVehicle->modelIdx = i;
    pVehicle->controlMode = controlMode;

    if (VehicleIsBurnt(pVehicle)) {
        burnt = 18;
        pVehicle->burntOn = true;
    } else {
        pVehicle->burntOn = false;
    }

    pVehicle->pVehRes = pVehicleVar->pAllVehData->pVehicleRes[i + burnt];

    if (pVehicle->pVehRes->version > 0.6f) {
        printf("OLD VEHICLE CODE... get da code\n");
        __asm__("break 1");
    } else if (pVehicle->pVehRes->version < 0.6f) {
        printf("OLD VEHICLE RESOURCE ... run GetVehicles.bat\n");
        __asm__("break 1");
    }

    VehicleSetLod(pVehicle, 0, 0, false);
    VehicleSetLod(pVehicle, 0, 1, false);
    VehicleSetLod(pVehicle, 2, 0, false);
    VehicleSetLod(pVehicle, 2, 1, false);

    if (pVehicle->controlMode == VEHICLE_CONTROL_PLAYER) {
        VehicleSetLod(pVehicle, 0, 3, false);
        VehicleSetLod(pVehicle, 0, 2, false);
        VehicleSetLod(pVehicle, 2, 3, false);
        VehicleSetLod(pVehicle, 2, 2, false);
    }

    if (pVehicle->pVehRes->pBikeData) {
        VehicleSetLod(pVehicle, 10, 0, false);
    }

    pVL[i].numVeh++;
    return true;
}
