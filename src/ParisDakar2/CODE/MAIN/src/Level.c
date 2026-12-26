// Level.c -- loads a level and its lights

#include "common.h"

char gTrackFilename[12] = "TRACK00.LVL";
sPartSysClass gPSys;
sLevelClass gLevelVar;
static u32 lightData[64];

/*
================
LevelLoad

Loads a level, and limits how far one can see from each part of the track
================
*/
void LevelLoad(u32 level)
{
    u32 tens;    // our name
    u32 units;    // our name
    sNewVisibility *pRendVis;
    s32 i;

    tens = level / 10;
    units = level % 10;

    gTrackFilename[5] = tens + '0';
    gTrackFilename[6] = units + '0';

    gLevelVar.pLevelRes = NULL;

    printf("\n--- Loading Level %02d (%s) ---\n\n", level, gTrackFilename);
    if (ResLoad(gTrackFilename, (void **) &gLevelVar.pLevelRes, 11)) {
        LevelLoadLights();

        pRendVis = gLevelVar.pLevelRes->pRendVis;
        if (pRendVis) {
            for (i = 0; i < pRendVis->numNodes; i++) {
                if (pRendVis->vis[i].forwardDist > 80) {
                    pRendVis->vis[i].forwardDist = 80;
                }
                if (pRendVis->vis[i].backwardDist > 80) {
                    pRendVis->vis[i].backwardDist = 80;
                }
            }
        }
    }
}

/*
================
LevelFree

Gives back the memory of the level
================
*/
void LevelFree(void)
{
    sLevelClass *pLevelVar = &gLevelVar;    // our name

    ResFree((void **) &pLevelVar->pLevelRes);
}

/*
================
LevelLoadLights

Reads the lights of the level from a file of its own, if there is one: three sets of four. The fourth set is
made from the first: the main light weaker, and what it lost given to the next one
================
*/
s32 LevelLoadLights(void)
{
    s32 i;
    u32 *pData;
    char fileName[128];
    sFMFile *pFile = NULL;
    char path[256];

    strcpy(path, "physics\\");
    sprintf(fileName, "Level_%i.LGT", gGameVar.level);
    strcat(path, fileName);

    if (!FMExists(path)) {
        return false;
    }

    if (!FMOpen(&pFile, path, FM_PERMISSION_READ_ONLY)) {
        return false;
    }

    if (!FMRead(pFile, lightData, sizeof(gLvlLights[0]) * 3)) {
        DebugPrintf(0x100000, "Error loading light file\n");
        return false;
    }

    FMClose(&pFile);

    pData = (u32 *) gLvlLights;
    for (i = 0; i < sizeof(gLvlLights) / sizeof(u32); i++) {
        *pData++ = EndianFixU32(lightData[i]);
    }

    {
        u8 power;

        memcpy(gLvlLights[3], gLvlLights[0], sizeof(gLvlLights[0]));
        power = gLvlLights[3][0].power >> 1;

        if (power > 64) {
            gLvlLights[3][0].power -= (power - 64) >> 1;
        }

        gLvlLights[3][1].power = MIN(gLvlLights[3][1].power + power, 255);
        gLvlLights[3][1].r = MIN(gLvlLights[3][1].r + power, 255);
        gLvlLights[3][1].g = MIN(gLvlLights[3][1].g + power, 255);
        gLvlLights[3][1].b = MIN(gLvlLights[3][1].b + power, 255);
    }

    return true;
}
