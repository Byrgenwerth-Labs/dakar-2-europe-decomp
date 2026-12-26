// ScriptExec.c -- gives the scripts the game's functions, and runs them

#include "common.h"
#include "maths/inc/vecmat.h"
#include "input/inc/input.h"

/*
================
ScriptExecRegisterCardSlot

Tells the script system about the functions of cardslot.c
================
*/
void ScriptExecRegisterCardSlot(void)
{
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTGETSTATE, ScriptFnCardSlotGetState);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTGETRESULT, ScriptFnCardSlotGetResult);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTFINDSAVEDGAME, ScriptFnCardSlotFindSavedGame);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTFORMATCARD, ScriptFnCardSlotFormatCard);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTCHECKFREESPACE, ScriptFnCardSlotCheckFreeSpace);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTGETSAVEINFO, ScriptFnCardSlotGetSaveInfo);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTLOAD, ScriptFnCardSlotLoad);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTSAVEGAME, ScriptFnCardSlotSaveGame);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTSAVEGAMEANDCONFIG, ScriptFnCardSlotSaveGameAndConfig);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTLOADGAME, ScriptFnCardSlotLoadGame);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTSAVECONFIG, ScriptFnCardSlotSaveConfig);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTLOADCONFIG, ScriptFnCardSlotLoadConfig);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_CARDSLOTRESET, ScriptFnCardSlotReset);
}

/*
================
ScriptExecInit

Tells the script system about the functions of the game
================
*/
void ScriptExecInit(void)
{
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_READMEMORYU32, ScriptFnReadMemoryU32);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_VEHICLESELECT, ScriptFnVehicleSelect);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_NAMEENTRYFUNC, ScriptFnNameEntryFunc);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_GETPLAYERPOS, ScriptFnGetPlayerPos);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_GETINFOSTRING, ScriptFnGetInfoString);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_RESTARTRACE, ScriptFnRestartRace);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_LOADLEVEL, ScriptFnLoadLevel);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FECKTERM, ScriptFnFeckTerm);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_REPLAYSAVEMACHINE, ScriptFnReplaySaveMachine);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_REPLAYSAVESTART, ScriptFnReplaySaveStart);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_QUALIFIEDSTAGESCR, ScriptFnPlayerQualifiedScr);

    ScriptExecRegisterCardSlot();
    FontRegisterScripts();
    InputPadRegisterScripts();
    ScriptExecRegisterCardSlot();
}

/*
================
ScriptExecTerm

Does nothing
================
*/
void ScriptExecTerm(void)
{
}

/*
================
ScriptExecExecuteScript

Runs a script that belongs to no object
================
*/
void ScriptExecExecuteScript(sScript *pScript)
{
    if (pScript) {
        sScriptInstance scriptInst;

        scriptInst.numObjectVars = 0;
        scriptInst.pObject = NULL;
        scriptInst.pObjectVars = NULL;

        ScriptExecute(&scriptInst, pScript);
    }
}
