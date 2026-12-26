// VehicleAIPositionInit (ParisDakar2/CODE/MAIN/src/VehicleAI.c, 0x0016DE10, 2720 bytes): 31 of 680 instructions differ, only by two registers: ezrand is in $s2 and pVehicle (and pVehicleAICampaignInfo) in $s3,
// in the original the other way round
//
// OPEN: the compiler gives the registers by (uses / length of life). ezrand has 44 uses in 476 instructions (0.4622), pVehicle 8 in 52 (0.4615). One instruction more in the function or one less in
// the first loop, at the time when the registers are given, turns the order. Everything else is the same: instructions, blocks, locals, line order. Tried (about 45 forms): the order and the
// places of the declarations, `? :` against `if` for "Player" (`nPlayerHumans == 1 ? "Player" : "Player 1"` gives the right registers, but two instructions less), pVehicle from pVehicleVar,
// the order of the assignments to pDriver, loops as `for` and `while`, other forms of MIN, of the comparisons and of the shifts, second condition with and without `||`.

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/maths.h"

/*
================
VehicleAIPositionInit

Builds the race's field of human and computer drivers, sets each driver's starting time and pace modifier, and links the four standing lists. mode
controls whether existing challenge data and checkpoint times are cleared (0), reset (1) or kept for replay playback (2)
================
*/
void VehicleAIPositionInit(int mode)
{
    sVehicleClass *pVehicleVar = &gVehicleVar;
    sVehicleAIData *pAIData = gLevelVar.pLevelRes->pAIData;
    int PlayerVehType = pVehicleVar->Vehicle[0].vehType;
    sVehicleAI_ChallengeInitInfo InitInfo;
    sVehicleAIArcadeInfo *pVehicleAIArcadeInfo = VehicleAILookup_ArcadeInfo(gGameVar.real_level);
    sVehicleAICampaignInfo *pVehicleAICampaignInfo = VehicleAILookup_CampaignInfo(gGameVar.real_level);
    int cn;
    int nPlayerHumans = gGameVar.numPlayers;
    int nPlayerCompetitors;
    int *pArcadeNums = pVehicleAIArcadeInfo->Num[gGameVar.vehicle][gGameVar.difficulty];
    sVehicleAI_Driver *pPlayerCompetitors;
    int nOtherCompetitors1;
    int nOtherCompetitors2;
    sVehicleAI_Driver *pOtherCompetitors1;
    sVehicleAI_Driver *pOtherCompetitors2;
    f32 skill_other1 = 1.0f, skill_other2 = 1.0f, skill_players = 1.0f;
    f32 skill_modify[3];
    int index_player = -1, index_other1 = -1, index_other2 = -1;
    int place_player, place_other1, place_other2;
    u32 ezrand = 0x34539aef;

    gnVehicleAI_Racing = 0;

    if (!mode) {
        memset(gaVehicleAI_ChallengePlayer, 0, sizeof(gaVehicleAI_ChallengePlayer));
        memset(gaVehicleAI_Challenge, 0, sizeof(gaVehicleAI_Challenge));
    }

    if (!gpVehicleAIStatistics) {
        return;
    }

    skill_modify[VEHICLE_TYPE_4X4] =
            (f32) pAIData->paVehicleAIDroneInfo[VEHICLE_TYPE_4X4]->aInfo[pAIData->paVehicleAIDroneInfo[VEHICLE_TYPE_4X4]->nCheckPoint - 1].time
            / (f32) VehicleAI_GetQualifyTarget(gGameVar.real_level, gGameVar.difficulty, VEHICLE_TYPE_4X4);
    skill_modify[VEHICLE_TYPE_BIKE] =
            (f32) pAIData->paVehicleAIDroneInfo[VEHICLE_TYPE_BIKE]->aInfo[pAIData->paVehicleAIDroneInfo[VEHICLE_TYPE_BIKE]->nCheckPoint - 1].time
            / (f32) VehicleAI_GetQualifyTarget(gGameVar.real_level, gGameVar.difficulty, VEHICLE_TYPE_BIKE);
    skill_modify[VEHICLE_TYPE_TRUCK] =
            (f32) pAIData->paVehicleAIDroneInfo[VEHICLE_TYPE_TRUCK]->aInfo[pAIData->paVehicleAIDroneInfo[VEHICLE_TYPE_TRUCK]->nCheckPoint - 1].time
            / (f32) VehicleAI_GetQualifyTarget(gGameVar.real_level, gGameVar.difficulty, VEHICLE_TYPE_TRUCK);

    if (gGameVar.numAIPlayers) {
        switch (PlayerVehType) {
        case VEHICLE_TYPE_4X4:
            nPlayerCompetitors = gpVehicleAIStatistics->pChallengeDat->n4x4;
            pPlayerCompetitors = gpVehicleAIStatistics->pChallengeDat->p4x4;
            skill_players = skill_modify[VEHICLE_TYPE_4X4];
            nOtherCompetitors1 = gpVehicleAIStatistics->pChallengeDat->nBike;
            pOtherCompetitors1 = gpVehicleAIStatistics->pChallengeDat->pBike;
            skill_other1 = skill_modify[VEHICLE_TYPE_BIKE];
            nOtherCompetitors2 = gpVehicleAIStatistics->pChallengeDat->nTruck;
            pOtherCompetitors2 = gpVehicleAIStatistics->pChallengeDat->pTruck;
            skill_other2 = skill_modify[VEHICLE_TYPE_TRUCK];
            break;
        case VEHICLE_TYPE_BIKE:
            nPlayerCompetitors = gpVehicleAIStatistics->pChallengeDat->nBike;
            pPlayerCompetitors = gpVehicleAIStatistics->pChallengeDat->pBike;
            skill_players = skill_modify[VEHICLE_TYPE_BIKE];
            nOtherCompetitors1 = gpVehicleAIStatistics->pChallengeDat->n4x4;
            pOtherCompetitors1 = gpVehicleAIStatistics->pChallengeDat->p4x4;
            skill_other1 = skill_modify[VEHICLE_TYPE_4X4];
            nOtherCompetitors2 = gpVehicleAIStatistics->pChallengeDat->nTruck;
            pOtherCompetitors2 = gpVehicleAIStatistics->pChallengeDat->pTruck;
            skill_other2 = skill_modify[VEHICLE_TYPE_TRUCK];
            break;
        case VEHICLE_TYPE_TRUCK:
            nPlayerCompetitors = gpVehicleAIStatistics->pChallengeDat->nTruck;
            pPlayerCompetitors = gpVehicleAIStatistics->pChallengeDat->pTruck;
            skill_players = skill_modify[VEHICLE_TYPE_TRUCK];
            nOtherCompetitors1 = gpVehicleAIStatistics->pChallengeDat->nBike;
            pOtherCompetitors1 = gpVehicleAIStatistics->pChallengeDat->pBike;
            skill_other1 = skill_modify[VEHICLE_TYPE_BIKE];
            nOtherCompetitors2 = gpVehicleAIStatistics->pChallengeDat->n4x4;
            pOtherCompetitors2 = gpVehicleAIStatistics->pChallengeDat->p4x4;
            skill_other2 = skill_modify[VEHICLE_TYPE_4X4];
            break;
        }

        if (gGameVar.gameType == GAME_TYPE_ARCADE) {
            nOtherCompetitors1 = nOtherCompetitors2 = 0;
            nPlayerCompetitors = MIN(nPlayerCompetitors, 4 - nPlayerHumans);
        }
    } else {
        nPlayerCompetitors = nOtherCompetitors1 = nOtherCompetitors2 = 0;
    }

    place_player = nPlayerCompetitors + nPlayerHumans;
    place_other1 = nOtherCompetitors1;
    place_other2 = nOtherCompetitors2;

    gnVehicleAI_Challenge = nOtherCompetitors1 + nOtherCompetitors2 + nPlayerCompetitors + nPlayerHumans;

    memset(&InitInfo, 0, sizeof(InitInfo));
    InitInfo.index = 0;
    InitInfo.reset_mode = mode;
    InitInfo.time = -6000;
    InitInfo.index_race = -1;
    InitInfo.skill_modify = 1.0f;
    InitInfo.pVehicleAICampaignInfo = pVehicleAICampaignInfo;

    for (cn = 0; cn < nPlayerHumans; cn++) {
        sVehicle *pVehicle = &gVehicleVar.Vehicle[cn];
        sVehicleAI_Driver *pDriver = &gaVehicleAI_ChallengePlayer[cn];
        sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[InitInfo.index];

        pDriver->pPilot1 = (char *) FEGetSetting(FE_SET_PLAYER_NAME, cn);
        if (!pDriver->pPilot1) {
            switch (cn) {
            case 0:
                pDriver->pPilot1 = nPlayerHumans > 1 ? "Player 1" : "Player";
                break;
            case 1:
                pDriver->pPilot1 = "Player 2";
                break;
            case 2:
                pDriver->pPilot1 = "Player 3";
                break;
            case 3:
                pDriver->pPilot1 = "Player 4";
                break;
            }
        }
        pDriver->skill = 1.0f;
        pDriver->luck = 0.0f;
        pDriver->Shape = pVehicle->modelIdx;
        pDriver->Make = make_type_lookup[pVehicle->modelIdx][0];
        pDriver->Type = make_type_lookup[pVehicle->modelIdx][1];

        pVehicle->progress.index = InitInfo.index;

        VehicleAI_ChallengeInit(&InitInfo, pDriver, &index_player, &place_player);

        pChallenge->pInGame = pVehicle;
        if (mode < 2) {
            pChallenge->totalSections = 0;
        }
    }

    if (nOtherCompetitors1 >= 4 || nOtherCompetitors2 >= 4) {
        int nOtherBefore1 = nOtherCompetitors1 / 4;
        int nOtherBefore2 = nOtherCompetitors2 / 4;

        InitInfo.time -= (nOtherBefore1 + nOtherBefore2) * 5000;
        InitInfo.time -= 10000;

        nOtherCompetitors1 -= nOtherBefore1;
        nOtherCompetitors2 -= nOtherBefore2;

        while (nOtherBefore1 || nOtherBefore2) {
            if (nOtherBefore1 && (!nOtherBefore2 || (ezrand & 1))) {
                InitInfo.skill_modify = skill_other1;
                if (VehicleAI_ChallengeInit(&InitInfo, pOtherCompetitors1++, &index_other1, &place_other1)) {
                    InitInfo.time += 5000;
                }
                nOtherBefore1--;
            }

            if (nOtherBefore2 && (!nOtherBefore1 || (ezrand & 2))) {
                InitInfo.skill_modify = skill_other2;
                if (VehicleAI_ChallengeInit(&InitInfo, pOtherCompetitors2++, &index_other2, &place_other2)) {
                    InitInfo.time += 5000;
                }
                nOtherBefore2--;
            }

            ezrand ^= ezrand >> 2;
            if (!(ezrand & 3)) {
                ezrand |= 1;
            }
        }

        InitInfo.time += 10000;
    }

    if (gGameVar.gameType != GAME_TYPE_ARCADE) {
        InitInfo.time = 0;
    }

    ezrand = 0x34539ae4;

    while (nPlayerCompetitors || nOtherCompetitors1 || nOtherCompetitors2) {
        // BUG: tests !nOtherCompetitors1 inside an nOtherCompetitors1 guard instead of !nOtherCompetitors2
        if (nOtherCompetitors1 && ((!nPlayerCompetitors && !nOtherCompetitors1) || (ezrand & 1))) {
            InitInfo.skill_modify = skill_other1;
            if (VehicleAI_ChallengeInit(&InitInfo, pOtherCompetitors1++, &index_other1, &place_other1)) {
                InitInfo.time += 5000;
            }
            nOtherCompetitors1--;
        }

        if (nOtherCompetitors2 && (ezrand & 2)) {
            InitInfo.skill_modify = skill_other2;
            if (VehicleAI_ChallengeInit(&InitInfo, pOtherCompetitors2++, &index_other2, &place_other2)) {
                InitInfo.time += 5000;
            }
            nOtherCompetitors2--;
        }

        if (nPlayerCompetitors && ((!nOtherCompetitors1 && !nOtherCompetitors2) || (ezrand & 4))) {
            if (gGameVar.gameType == GAME_TYPE_ARCADE) {
                sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[InitInfo.index];

                InitInfo.skill_modify = pVehicleAIArcadeInfo->SkillModify[PlayerVehType][gGameVar.difficulty];
                if (gGameVar.level != 6 && gGameVar.level != 8) {
                    switch (nPlayerCompetitors) {
                    case 1:
                        InitInfo.skill_modify *= 1.05f;
                        break;
                    case 3:
                        InitInfo.skill_modify *= 0.95f;
                        break;
                    }
                }

                pPlayerCompetitors = VehicleAILookup_Driver(*pArcadeNums++);
                VehicleAI_ChallengeInit(&InitInfo, pPlayerCompetitors, &index_player, &place_player);

                if (gGameVar.level == 6 || gGameVar.level == 8) {
                    switch (nPlayerCompetitors) {
                    case 1:
                        pChallenge->path_choice = 1;
                        break;
                    case 2:
                        pChallenge->path_choice = 2;
                        break;
                    case 3:
                        pChallenge->path_choice = 0;
                        break;
                    }
                }
            } else {
                InitInfo.skill_modify = skill_players;
                if (!InitInfo.time && pPlayerCompetitors->Shape != -1) {
                    sVehicleAI_Challenge *pChallenge = &gaVehicleAI_Challenge[InitInfo.index];

                    pChallenge->absolute_position = 0.0002f;
                    pChallenge->pInfo = pPlayerCompetitors;
                    pChallenge->pInGame = NULL;
                    InitInfo.time = VehicleAI_TimeFromAbsolutePosition(pChallenge, 0);

                    VehicleAI_ChallengeInit(&InitInfo, pPlayerCompetitors++, &index_player, &place_player);
                    InitInfo.time += 5000;

                    pChallenge->time -= 1200;
                    pChallenge->real_time_adjust += 1200;
                } else {
                    if (VehicleAI_ChallengeInit(&InitInfo, pPlayerCompetitors++, &index_player, &place_player)) {
                        InitInfo.time += 5000;
                    }
                }
            }
            nPlayerCompetitors--;
        }

        ezrand ^= ezrand >> 4;
        if (!(ezrand & 3)) {
            ezrand |= 1;
        }
    }

    {
        int sort;
        sVehicleAI_Challenge *pChallenge;

        pChallenge = &gaVehicleAI_Challenge[InitInfo.index_race];
        pChallenge->sort[0].next = -1;
        gaVehicleAI_ChallengeFirst[0] = InitInfo.index_race;

        gnVehicleAI_Racing = 0;
        while (pChallenge) {
            gnVehicleAI_Racing++;
            pChallenge->sort[0].place = gnVehicleAI_Racing;
            pChallenge = pChallenge->sort[0].prev < 0 ? NULL : &gaVehicleAI_Challenge[pChallenge->sort[0].prev];
        }

        if (index_player >= 0) {
            pChallenge = &gaVehicleAI_Challenge[index_player];
            for (sort = 1; sort < sizeof(pChallenge->sort) / sizeof(pChallenge->sort[0]); sort++) {
                pChallenge->sort[sort].next = -1;
                gaVehicleAI_ChallengeFirst[sort] = index_player;
            }
        }

        if (index_other1 >= 0) {
            pChallenge = &gaVehicleAI_Challenge[index_other1];
            for (sort = 1; sort < sizeof(pChallenge->sort) / sizeof(pChallenge->sort[0]); sort++) {
                pChallenge->sort[sort].next = -1;
            }
        }

        if (index_other2 >= 0) {
            pChallenge = &gaVehicleAI_Challenge[index_other2];
            for (sort = 1; sort < sizeof(pChallenge->sort) / sizeof(pChallenge->sort[0]); sort++) {
                pChallenge->sort[sort].next = -1;
            }
        }
    }
}
