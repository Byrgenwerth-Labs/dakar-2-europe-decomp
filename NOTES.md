# What is known about this game

Dakar 2 (Europe), PlayStation 2, SLES-50879, 2002-11-28. `ParisDakar2` is the game's name in its own paths.

## State (2026-12-25)

- 1,855 of 1,864 functions match, 735,780 of 759,044 bytes (96.94%); 105 of 111 files with functions are complete. The other nine functions stand in `notes/open/` ("The open functions").
- What the executable has: 906 functions of the game (514,160 bytes, 42 files) and 958 of the studio's libraries (244,884 bytes). zlib, the two C++ files of MATHS and the sound library are in `named/`. Left out is everything without debug info: Sony's and Logitech's libraries, the C library
  and the compiler's.
- **FEFONTS.c** is a resource file as a C array, and only that. Its contents aren't source, so `tools/extract.py` writes them to `include/fefonts_data.h` from the executable (`CONTENTS`).
- `build.py --types`: 5,360 of 5,360 size and offset checks pass. `rules`: no [match] finding.

## The compiler

SN's `ee-gcc2.95.3-114` with its own assembler `ps2eeas`, `-O2 -g -G8 -ffast-math`, and Libraries/FeckLib without `-ffast-math`. The debug info names no compiler, but its files write the range of `int` with 44 octal digits, as SN's compilers do; the few records
of Sony's libraries have 24. The proof is what matches. First column: XGRA's source without any change, in a mixture of its two versions of which 801 functions match with
-ffast-math for all files; second: `src/`, measured when it had 894 functions.

| compiler, assembler, flags | untouched | src/ |
|---|---|---|
| **2.95.3-114, ps2eeas, -O2 -G8 -ffast-math, FeckLib without the last** | | **894** |
| the same with -ffast-math for FeckLib, too | 801 | 886 |
| without -ffast-math | 789 | 881 |
| -O3 | 652 | 748 |
| -O1 | 151 | 161 |
| -G0 | 732 | 801 |
| the assembler `as.exe` of the same release | 663 | 726 |
| 2.95.2-273a with the assembler of 114 (with its own: 730) | 795 | 887 |
| 2.95.3-136 with the assembler of 114 (with its own: 312) | 319 | 349 |
| 2.9-ee-991111b with the assembler of 114 | 231 | 249 |

No line has a function that the first one lacks.

- **-ffast-math by file:** without it a division by a constant is a `div.s`, with it a multiplication by the reciprocal. FeckLibRender.c has 58 such `div.s`, by 255.0 or 100.0, and FeckLibScriptFn.c two by 100.0 (1BC834, 1BC8A0). In all other files together there are two, at one
  statement that stands in CarPhysics.c and in PhysicsBody.c (11A7CC, 142C2C: `1.0f / f`, behind `f = 0.707f`). 25 other files multiply by 1/255, 1/100, 1/60 and the like.
- **114 against 273a:** 273a loses _Col_TriOBBHierIntersect, FontGetMissingCharAlt, viBufRestartDMA, viBufStopDMA, videoDecMain and PCFileSeek, and gains nothing.
- **-fcommon:** with `-fno-common` nothing else changes, but 73 variables are in the wrong place.
- For the game's own files, 898 functions show this, all with the same flags.

## What this game has in common with XGRA

XGRA is the studio's next game. Its [American release](https://github.com/lemiur/xgra-usa-decomp) of August 2003 and a [prototype](https://github.com/lemiur/xgra-prototype-decomp) of September 2002 have decompilations of their own.

- 1,011 of the 1,864 functions (273,768 bytes) have a namesake in one of the two versions: 1,000 in the American one, 809 in the prototype. Of the game's own 906 functions these are 87; 819 are new.
- **819 functions (152,804 bytes) match with XGRA's source as it is:** 768 (144,668) with the American version's, 499 (68,124) with the prototype's when its asserts are taken out. 51 match only with the prototype's. 95 more match after small changes.
- **Older than XGRA's American version:** no critical sections in the memory manager, two memory cards and no more, saves with up to 99 entries in the directory, no RestrictPadUsage, no time bars that can be switched off, XEnable and XDisable without an early return, films
  read from memory, animations that take their frame from the time at each call (XGRA can have it set from outside), fonts without a special space, smaller records of a material (sXMDMat).
- **Library files that XGRA hasn't got:** Scf/scf.c (a settings file for Sony's T10000), Task/Task.c, alphasort, UTILITY/storage.c, StringTable/StringGroup.c and X/xgrab_ps2.c.
- **The asserts are gone,** as in XGRA's American version: UAssert and UAssertText are there, but nothing calls them. No text of an assert is in the executable.
- **Four lone instructions `break 1`:** DakCollideSphere (123F98), VehicleLoadVehicle (15B710, 15B734), StreamOpenFromBank (1A4C6C). The last is written `__asm__("break 1")`, as in XGRA.
- **Inline headers only this game has:** dakpart.h, inc/camera.h, inc/hud.h, inc/skeleton.h, inc/terragen.h and inc/vehicle.h of the game, UTILITY/inc/mystore.h. `config/header_lines.csv` lists their lines.
- Mat33_Det (vecmat.h) has two copies of its own, in Damage.c and XMDdust_ps2.c.

## Accepted forms

The rules of AGENTS.md forbid these forms, because a match of optimised code doesn't prove them by itself. At the places listed here, and only there, the original's code or its debug info shows that something of the kind stood there. Every function named here matches
with the form, and stands in `src/`.

| # | what | functions | evidence in this executable |
|---|---|---|---|
| 1 | `volatile` for cycleCountLo, cycleCountHi (gettime_ps2.c) | GetCPUTicks, CycleAlarmCallback | cycleCountLo is loaded at 1950DC and again at 1950F0, and the code jumps back while the two differ. Without it 24 of 34 and 23 of 29 instructions differ |
| 2 | `volatile` for VoBuf.write, VoBuf.count | voBufCreate, voBufReset, voBufIncCount, voBufGetTag, voBufDecCount, videoDecMain | videoDecMain waits in a loop that loads `count` each time (1C2558 to 1C256C); voBufDecCount loads it for the test and again for the `--` (1C2160, 1C216C). Without it 6 of 19, 4 of 4, 22 of 30, 2 of 25, 7 of 8 and 12 of 31 differ |
| 3 | `volatile` for isCountVblank, vblankCount, oddeven, handler_error (disp.c) | vblankHandler, startDisplay | handler_error is stored at 1C1458 and loaded by the next instruction; oddeven is loaded for each test (1C1498, 1C14D0, 1C14EC, 1C1534). Without it 88 of 110 and 4 of 19 differ |
| 4 | assembly for vector unit 0 as (nearly) the whole body | VfxVu0_random_init, VfxRandom, VfxVu0RenderBill, VfxVu0DistortBill, VfxVu0dist, VfxVu0Blur (Weather.c) | nothing but such instructions, which C can't give, on one line of the C file each (1729E0 to 172D14). In VfxVu0dist they are eleven of 14 (172C38 to 172C60); XGRA has that one in C, with Vec3_Sub and Vec3_Len |
| 5 | functions that were assembly although C could give their instructions | XVu0CopyVector, XVu0CopyMatrix (in XPushMatrix) | `config/original_asm.csv`: four `lq` in a row into $6 to $9, then four `sq` (18FC20 to 18FC3C) |
| 6 | a local that is set and never read | FeckLibAddMenu (pRes) | `config/accepted.csv`: the `lui` at 1BA9F8 stands in front of the first call, its `addiu` behind the second. Without it 17 of 97 differ |
| 7 | an empty `if` | XTexEnsureResident, VehXWheelDrive (CarPhysics.c) | `config/accepted.csv`. XTexEnsureResident: upload and uploadCount are loaded again at 1869AC, though they are in registers. Without it 17 of 345 differ. VehXWheelDrive, `if (!pV->noOfWheels) { }`: noOfWheels is loaded in front of the switch (1155F8), and all five cases test that register, where in plain C each loads it for itself. Without it 113 of 202 differ |
| 8 | GET_FPU_STATE, SET_FPU_STATE (library.h) | DebugCheckFPUState | `cfc1 s0,$31` (181FC4) and `ctc1 s0,$31` (18202C) |
| 9 | the COLOUR macros and MODULATE_COLOUR (library.h), LERP_BYTE and its companion in FeckLibRender.c | FeckLibRender.c | the bytes of a sFeckColour are read and written one by one; the macros are those of XGRA's prototype |
| 10 | our own macros MIN, MAX, ABS, DEG2RAD, ONE_DEGREE, RADIANS_PER_DEGREE (library.h) | 14 files | no evidence but the repetition; every function matches with them |
| 11 | an empty macro, LOST_MACRO (library.h), once in each | AnimObjRender (Anim_obj.c), ExhaustUpdate (careffect.c) | `config/accepted.csv`. AnimObjRender: 22 lines without code between line 142 and line 165, and nothing moves across them: `move s7,v0` (1A6730) stands in front of `lw a0,4(s6)` (1A6734). Without it 8 of 102 differ. `while (0) { }` or a loop in `if (0)` give the same code; what stood there isn't known. ExhaustUpdate: something without code stood on line 1021, and nothing moves across it: `i++` stays at the end of the loop (10C2FC, 10C280). Without it 28 of 91 differ; at every other place but two 2 to 29 differ, and only there the line records agree, too |
| 12 | a first value that is overwritten before anything reads it | ShadCreate (Shadow.c): `sVehicle *pVeh = NULL;` | pVeh->pVehRes is loaded at 1489E4 and again at 148A08, with a store into gShadowVar between the two. With a single assignment to pVeh the compiler knows that it points into gVehicleVar, which that store can't change, and keeps the first value: 12 of 480 differ. Seven forms without a second assignment were tried. Which value it was isn't known: `= pVehVar->Vehicle` matches as well. `rules` doesn't look for this form |
| 13 | the same statement twice | HudLvlInit (Hud.c): `pG->textHighlight = 0xFFE0C080;`, MenuSetEngineParams (Menu.c): `pLayer->maxVolChangeDown = ...`, ReplaySaveMachine (replaysave_ps2.c): `currentError = REPLAY_SAVE_ERROR_UNFORMATTED;` | only one store is left, but its constant or its load has the line of the first statement and the store that of the second: 1334D4 and 1334EC with line 383, 13351C with 386. In MenuSetEngineParams 98 of 130 instructions differ when it stands once. ReplaySaveMachine: only the store of line 391 is left (1476C0), but line 401 is free between two others of the same arm (1476D4, 1476D8), and the arm for a refused format has the same three statements on lines 558 to 560. With one statement 4 of 737 differ |
| 14 | a text that no code reads, in `config/lost_texts.csv` | Menu.c: `"\\RBB\\PS2\\"` (25C3F8); pdvfx.c: `"uhoh!\n"` (267B00) | the first stands between the texts of DrawEngineGraphs and MenuLightSave. It probably belongs to ResourceExists (140820), which returns true on line 5513 and has two arrays for paths without a use; the next function begins on line 5550. The second stands in .sdata between processParticles and cputimer, so in VFXProcess; `compare.py` checks it there |
| 15 | a value that nothing reads | PointMassUpdate (CarPhysics.c): `fG = Vec3_LenXZ(&pPM->vAcceleration);` | the debug info has the blocks of Vec3_LenXZ and Math_Sqrt twice in a row between lines 6217 and 6224, the second time around one instruction, `mov.s f3,f4` (1185D4). The registers of the pointers to vVelocity and vAcceleration are right only with vAcceleration. That fG took the length is a guess. Without it 19 of 585 differ |
| | | PointMassWorldCollide (CarCollision.c): `f = Vec3_Len(&vR);` | the closed blocks of Vec3_Len and Math_Sqrt stand behind line 2146, and all three members of vR are stored (10AC34 to 10AC3C) before the velocity is loaded (10AC40). That f took the length is a guess. Without it 26 of 509 differ |
| | | VehSetWheel (Vehicle.c): `Vec3_Len(&pV->vWheelPosFromSkel[index]);` | the closed blocks of Vec3_Len and Math_Sqrt stand in front of the function's first line, and Math_Sqrt's 0.0f is left, `mtc1 zero,f22` (1649D0, maths.h:145). vWheelPos gives the same code, so which of the two vectors it was isn't certain. Without it 24 of 479 differ |
| | | VehicleUpdateProgress (VehicleAI.c): `sSpline LocalSpline = *pSpline;` | the debug info lists LocalSpline, and the original fills it (16AE84 to 16AE98, line 360). Lines 361 to 395, which may have used it, have no code. Without it 52 of 253 differ |
| 16 | code that is never reached | DakCollideSphereList (DakCol.c), behind a `continue` in the loop over the dunes | a copy of the search for the nearest edge. The records of the loop list its variables s2p, s2e, c and cp and the blocks of its vector functions, without an instruction; the second cp has a place of its own on the stack (sp+144), and a lone nop (123EB4) has its source lines. Without it 40 of 1,288 differ |
| 17 | assignments that nothing reads, to locals that the debug info lists: 34 places | TerrRecurseDune (fX, fZ, eight), AnimOutputBlend, blendRecurseNode, AnimOutputMix, mixRecurseNode (pRot, ten), ShadHaze (f, three), HudDrawPosition (sx, sy), PhysicsTick (vcopy), ApplyForceTorque (bodyCentre), GamePadIsButtonHeld (the first pData), FEGenerateResults (prevTimeMS) | each was compiled without the assignment: 22 to 203 of 7,740 instructions differ in TerrRecurseDune, 30 to 92 in the four functions of anim.c, 20 to 26 of 352, 56 of 532, 99 of 1,061, 19 of 286, 12 of 20 and 1 of 234 in the others |
| | | LogitechDeviceDetect (result, three), audioDecSendToIOP in both audiodec.c (pos), setLoadImageTagsYX (p), PCFileSize (now) | without the first one of LogitechDeviceDetect 19 of 153 differ. The other six leave no trace; XGRA's source has the same statements, also that of its prototype, which isn't optimised |

LoadCurrentVehiclePhysicsSpec (Menu.c) sets gearcount twice as well, but there the original has both stores (lines 3967 and 3986).

`rules` compiles the places of `config/accepted.csv` with and without the form each time (6, 7, 11, 13, 15, 16): an entry counts only while the function matches with it and has other instructions without it. `config/original_asm.csv` has 5. `volatile`, 4, 8 and 9 are
advisories of `rules` (R17, R18). It doesn't look for 12 and 17.

## The open functions

| function | instructions that differ | what is known |
|---|---|---|
| CameraReplayCamSelect (Camera.c) | 3 of 86 | the address of gCameraVar is loaded whole (108FDC) where every form tried reads through its upper half |
| XRenderObject (xrender_ps2.c) | 22 of 1,611 | only the order of the same instructions, at the ends of two copies of XRenderSetupPass. XGRA's is open for the same reason. It is the last function of the libraries |
| VehicleLoadVehicle (Vehicle.c) | 12 of 127 | line 981 has left half an address, `lui v0,1` (15B674) and `addu a0,a3,v0` (15B678): it read a member of gVehicleVar about 64 KB behind its start, and nothing used the value. With a read of any such member the function matches, but nothing shows which one it was, so it would be invented |
| VehicleControlAINear (VehicleAI.c) | 18 of 911 | the comparison of line 1340 is there (16C308), but nothing hangs on it any more: a test whose body left no code. 15 bodies tried |
| VehicleResetVehicle (Vehicle.c) | 20 of 563 | only the stack slots of seven addresses. The original had four to seven instructions more at first, which are gone |
| VehicleAIPositionInit (VehicleAI.c) | 31 of 680 | only two registers are swapped, ezrand and pVehicle |
| WorldRender (World.c) | 11 of 1,599 | only the places of three values on the stack. With five to eight more scalar locals that nothing reads the function matches; their names and types can't be known, so they would be invented |
| WorldTrainRender (World.c) | 20 of 78 | the original takes gTrain's address twice, for the early tests and again for the rest. No form gives both |
| DakPAdd (dakpart.c) | 12 of 161 | only two registers are swapped: the counter i and an address, or i * 8. In the original something in the first loop (lines 218 to 231) must have used i without leaving code |

## Mistakes of the original

`// BUG:` marks them in `src/` (`grep -rn "BUG:" src`). They are read from the code, not seen in the running game.

- **In the libraries, as in XGRA:** films ask for too much after a short read (Fmv_ps2.c), Res.c frees a block through a wrong pointer, a script function meant for the spacing of a font sets its
  width, logitech_ps2.c lets go of the spring twice and never of the constant force, MemFragPoolCreate's maxFrags is no limit, the third light of a menu's model replaces the second.
- **In the libraries, only here:** a scene's camera jumps from frame to frame, because what should lead it from one to the next is always 0 (SceneUpdateCamera; XGRA has other code there), alphasort.c
  draws the nearer of two objects in one list first and compares a distance that isn't set for the stencil and the shadows, scf.c leaves its file open when there is no memory.
- **Camera.c** fades with b in the place of green (CameraFade, CameraFadeSet), never moves a camera by its fDoll because the test is the wrong way round (CameraSetView), throws it sideways by its
  speed upwards after a fall and brakes that without the square root (CameraSetMode), throws away the disturbance of a hand-held one's target (CameraLookAtShake2), gives all players the view of one at
  the start (CameraSetLvlStartupMode), and never comes back from a jump (CameraCheckArial).
- **XMDdust_ps2.c** throws the dust of every vehicle at a wheel of the first one, because VehicleGetWheelPos reads gVehicleVar.pVehicle, which only VehicleLvlInit sets (XMDDustDustWheels).
- **Detail.c** corrects the distances of its levels with the tangent of the whole field of view instead of half of it (DetailScaleDistByFov).
- **frontend.c** shows a truck the record of the motorcycles and the other way round (ScriptFnGetInfoString), takes the vehicles from the wrong profile when it loads the last one
  (ScriptFnFEPrepareSave), returns a variable that isn't set when there is no table (FrontEndUseRes) and measures a time from a variable that is new in each turn of the loop
  (FEGenerateResults).
- **Menu.c** loads a camera file into the wrong array (MenuCameraLoad), stops the rain for good (MenuCameraEditor), leaves the address of a local in gpCameraPos (MenuArcadeVehicleClass) and writes
  texts of 38 characters and more into 32 (DrawEngineGraphs).
- **careffect.c** looks at the distance of the wrong vehicle when it chooses the wheels that leave tracks (CarEffect_Update, CarEffect_Render), has a wrong element in its matrix of a rotation
  (RotationAroundAxis), clears only a part of two lists (TyreCreate, WakeCreate) and takes the greatest size of the smoke for the least one (ExhaustUpdate).
- **enveffect.c** moves the helicopter's lights through a pointer that isn't set (HeliLightsUpdate) and puts an eleventh fire behind its list (FireUpdate).
- **dakpart.c** counts one particle too many (DakPSysUpdate) and leaves freed systems in a list (DakPStop).
- **vfxflare.c** writes a fourth number into three (DrawFlare).
- **replay.c** counts in front of a local when a recording is full, and clears only half of that local (ReplayTickProcess).
- **StateReplay.c** clears a quarter of its index (StateRecordReset).
- **main.c** reads the number of /testcam= one character too early (ParseCommandLine).
- **Sound.c** unloads the wrong bank (SoundUnloadVehicle), takes the surface of the first wheel for all (SoundUpdateVehicle), makes the brakes too quiet below 20 km/h (there, too) and never uses the
  inner box or sphere of a trigger (SoundDistToSubTrigger).
- **CarPhysics.c** confuses front-wheel and rear-wheel drive (VehXWheelDrive), and in a collision of two vehicles uses the spheres and the centre of mass of the first one for the second as well
  (FindPrimaryCollision, CarPhysicsBodyCollision). There and in PhysicsBody.c the last report of a sphere isn't combined with the others, and the one behind the list is looked at
  (CombineSphereColReports).
- **PhysObj.c** mixes up the numbers of parts that fell off a vehicle when one leaves a list (PhysObjAnimationMover, PhysObjRemove) and tests how fast such a part turns instead of how it stands.
- **Damage.c** lets the number behind the last node through (DamageXmdBoundRender).
- **CarCollision.c** pushes a point mass out of the ground along the normal of the first triangle, not of the one that it touches (PointMassWorldCollide).
- **Vehicle.c** takes the mean of a motorbike's turns over 14 ticks and keeps the first one in it for good (VehicleBikeGetWheelAng), gives the oldest velocity whatever is asked for
  (VehicleBikeGetVelHist), leaves the first part of a list lying when a vehicle is repaired (VehicleRepair), draws the rider's shadow or not by a variable that isn't set (VehicleRiderRender), kicks
  loose parts in the air by the last value there was (VehicleShakeUpdate), limits a hub's height by an angle (VehicleUpdateSkeleton), never turns a vehicle on a spline (VehicleControlSpline), makes
  the masks of the levels of detail wrong (VehicleBuildDetailMask, VehicleStreamProcess) and tests only the first of the camera's spheres (VehicleCameraCollision).
- **VehicleAI.c** asks a variable that isn't set whether to draw (RenderAICar).
- **World.c** asks a chunk's data in place of its state whether it is loaded (WorldLvlTerm).
- **DakCol.c** compares with the wrong corner in one of the six directions in which it tests whether a sphere lies over a triangle (DakCollideSphereList), takes the height of a dune's corner from the
  corner before it, and leaves the material of the ground as it was (DakColRayCastDown).
- **TerraGen.c** puts the edge flags 48 bytes too early in the scratchpad, where it does no harm (TerrLvlInit).

## Not checked

- **The game was never run.** Comments that say what something is for, the names of ours and the mistakes of the original come from reading the code. In the libraries most of the comments were written for XGRA. Those that spoke of other versions, of who
  calls a function or of what the game does were read again for this game; the others only where the function was changed.
- The `structure:` and `layout:` notes of `match` on matching functions were not settled one by one. The 78 advisories of `rules` are a list and no faults: 38 places with assembly that C can't give (R18), 11 calls without a prototype (R25), 19 with `volatile` or an accepted form
  (R17), and ten inline functions of ours or XGRA's whose lines in the original nothing proves (R7). Locals that neither this game's debug info nor XGRA's names say `// our name`.
- The prototypes of Sony's and Logitech's functions in `include/library.h` are from general knowledge. The calls confirm how many parameters there are and which are floats, nothing more.
- **FMVPlatformInit:** the block that gets the memory for the sound can't run, because bSoundOn was set to false just before, and the compiler left it out. Only its texts are in the executable; the sizes in it are XGRA's.
- **What the records show and `src/` lacks.** `python tools/records.py` compares the recorded variables and blocks: 1,743 of the 1,855 functions agree, and it lists the other 112. Most of them lack one block without variables: a local that
  the compiler removed, or a function that was called without a prototype. XInit, XTerm and XSwapBuffers have the original's records as soon as any of their calls has no prototype; which one it was can't be told. Of the fifteen
  that differ in frontend.c and Menu.c ten agree when nine functions have no prototype: GetTimeMS, GameCheckUnlocks, GameRewardUnlocks, GameInitFrontEndSettings, VehicleAI_AddStageTimeToCampaignTimeMS, dprintf and SoundUpdate (or
  SndKickTheIOP); SoundSaveEngines and ScriptFnMikePTest. GetTimeMS doesn't fit everywhere: ScriptFnFEPrepareSave and ScriptFnNameEntryFunc call it, too, and have no such block. The code is the same either way, so `src/` calls them with
  their prototypes. In WeatherCameraRainRender it was XSprite2, in GameInitFrontEndSettings, PutSteeringSensitivityIntoGameVar and
  GamePadInit FEGetSetting, in GameAttractMovie and MainDisplayIntroMovies mpegStrPlay, in GameLvlTask VehIntoGear, in GameRender XCreateImmediateTexture or MemBlockFree. In CarPhysics.c VehIntoGear, VehCreateData and VehCalculateSlips lack an empty block
  and ControlDampedInput two; VehCreateData does nothing, so no call can be the cause there. Six of the seven in Vehicle.c and VehicleAI.c agree
  as soon as one of their calls has no prototype (SoundTermVehicle or another in VehicleTermVehicle, PhysObjRemove in VehicleRepair, LoadAllVehiclePhysicsSpec in VehicleAIInit). In simpleatoi, ParseCommandLine, SoundInitEngines and SoundTerm the cause isn't known.
  GameCheckUnlocks has no local for the scripts' class in the records; `src/` has one of ours, pScriptVar, in two of its four parts.
  Looked at more closely:
  XMDDust (the first parameter of Vec3_Sub has no record in the original; five ways to write the argument change nothing), CameraLvlTerm (a local in its empty loop), CameraModeFree (six more queries of buttons, four between the choice of the speed and the
  turning, in front of line 2227, and two behind the turning), CameraRender and SkeletonTerm (a local), TaskProcess (pTask stands in a block of its own). In CameraHeliLvlInit it is the other way round: pHeliSpl has a record in ours only. The original loads pSpl at line 3632 (109128) and uses it at line 3644.
  WorldLvlInit, WorldResetAnimsStart, WorldColBoxInBox, WorldRenderSortedObject and TerrUpdateAlpha (World.c, TerraGen.c) each lack an empty block or two, and what stood there isn't known. ReplaySaveMachine and DakCollideSphereList lack two each.
- **TerrRecurseDune:** on line 519 one access goes through `gTerraVar.` in place of `pG->`. Ten places give the same code, so which one it was can't be told.
- `match` compares a text only up to its first zero byte. `compare.py` sees the rest (its CONSTANTS lines), once all functions of a file are there.

## Tests of the tools (2026-12-25)

- **The self-test** (its examples aren't in this repository): both comparison programs accept the 23 right answers and report all planted mistakes (53 and 54); the rule checker gives the 248 findings of its examples; 48 mistakes planted in a copy of this project, all as expected.
- **Addresses** (with a test script that isn't in this repository): each of the 16,335 addresses in the matching functions was changed in the original, one at a time. `compare.py` noticed all but 14. In those the same bytes stand at the other address: FLT_MAX beside another
  FLT_MAX (Col_RayABBIntersect, Col_RayOBBIntersect), 1e-38f beside another (DakColRayCastDown), an empty text beside a zero (loadModule, ostrFileOpen, FrontEndUpdate, ScriptFnFEGetSaveInfo).
- **Planted mistakes** (`build/bin/mutate -s src -n 1 -r 7`): of 1,290 changes 1,231 compile, and `match` noticed all but 7, which change no instruction: `while (2)` for `while (1)` (iopalloc), a bit that a shift drops (CameraVehicleFadeReturn), arrays that grow within their
  padding (dprintf, VehInverseKinetics, VehEngineEngine; the debug info has their sizes), a product of two constants that rounds to the same float (SDunnKeystrokes), and `i && 4` for `i && 3` (VehicleBuildDetailMask).
- **A clean copy** without `build/`, with only `orig/SLES_508.79` added, gives the same generated files and the same result with the steps of README.md.
