// names.h -- constants and macros that no debug record has
//
// Written by hand; it started as the part of XGRA's names.h that belongs to the shared libraries. The first part has names of the original's, from the texts of the
// asserts in XGRA's prototype. This game has none of these texts. The second part has names of ours, for numbers whose meaning the functions that take them, a table or
// a text of the game shows; each group says which. Some of them wait for library functions that aren't in src/ yet. The headers that they all stood in aren't known.

#ifndef HH_NAMES_H
#define HH_NAMES_H

// The original's names

// Libraries
#define MEM_SIZE_CONTEXT 32                                // sizeof(sMemContext)
#define MEM_POOL_MIN_SIZE 48                               // a header, and sizeof(sMemFreeBlock), 24, up to the next multiple of 16
#define RES_INDEX_NOT_LOADED 1                             // two flags in the lowest bits of a resource's address
#define RES_INDEX_NOT_CONSTRUCTED 2
#define SCRIPT_MAX_STACK_SIZE 40
#define LANGUAGE_ENGLISH 0
#define LANGUAGE_JAPANESE 5                                // MBSToUnicodeChar compares with 5, as in XGRA's American release. Its prototype has 4
#define MEMCARD_MAX_CARDS 2                                // the length of sMemCardClass's card
#define MAX_CONTROL_ATXS 255

// Controllers. Sony's libpad and Logitech's library have the names in capitals and small letters
#define PAD_MAX_PADS 4
#define PS2_TYPE_ANALOGUE 7
#define InfoModeCurExID 2
#define LG_SUCCESS 0
#define LG_NEW_EFFECTID 0
#define LGERR_DEVICE_LOST 0x80000006
#define LGASYNC_MODE_NOWAIT 1

// Our names

// The bits of sAnim's flags, and one of a camera's in an animated scene
#define ANIM_HIERARCHICAL 4                                // a node's rotation is relative to its parent's, and only the root has positions
#define ANIM_COMPRESSED 8                                  // the rotations are pCompRot's
#define SCENE_CAMERA_COMPRESSED 8                          // the rotations are pFrameCompQtn's

// A bit of sTask's flags: TaskInsert sets it, TaskPop and TaskDelete clear it, and TaskDelete tests it first (Task.c)
#define TASK_IN_LIST 1u                                    // unsigned: ~ gives a mask of lui and ori

// The flags of a camera beside the track (sCameraTrigger), from CameraReplayCamSelect, CameraModeTrackInit and CameraModeTrack
#define TRACK_CAM_VIEW_TRACK 1                             // where it is in charge, a replay shows its own picture,
#define TRACK_CAM_VIEW_DRIVER 2                            // that from the vehicle,
#define TRACK_CAM_VIEW_CHASE 4                             // that from behind,
#define TRACK_CAM_VIEW_HELI 8                              // or that from the helicopter
#define TRACK_CAM_FIXED 0x10                               // looks where its qtn says, not at the target
#define TRACK_CAM_ANIMATED 0x20                            // moves along pCamAnim

// dirtyRenderStates: which registers of the GS XRenderStateData has to write, named after them
#define XDIRTY_CLAMP 1
#define XDIRTY_TEST 2
#define XDIRTY_SCISSOR 4
#define XDIRTY_FILTER 8                                    // XTexFilter sets it, but no register belongs to it
#define XDIRTY_ZBUF 0x10
#define XDIRTY_TEX0 0x20
#define XDIRTY_ALPHA 0x40
#define XDIRTY_TEXA 0x80
#define XDIRTY_DITHER 0x100
#define XDIRTY_FOGCOL 0x200
#define XDIRTY_COLCLAMP 0x400
#define XDIRTY_FRAME 0x800
#define XDIRTY_ALL 0xFFFFFFFF

// The steps of saving to a memory card and of deleting a save, and those of one file in them (memcard_ps2.c)
#define MEMCARD_STEP_CHECK_DIR 0
#define MEMCARD_STEP_MAKE_DIR 1
#define MEMCARD_STEP_ENTER_DIR 2
#define MEMCARD_STEP_MAKE_HEADER 3
#define MEMCARD_STEP_WRITE_HEADER 4
#define MEMCARD_STEP_WRITE_ICON1 5
#define MEMCARD_STEP_WRITE_ICON2 6
#define MEMCARD_STEP_WRITE_ICON3 7
#define MEMCARD_STEP_ADD_CHECKSUM 8
#define MEMCARD_STEP_WRITE_DATA 9
#define MEMCARD_STEP_FIND_HEADER 10
#define MEMCARD_STEP_ERASE_HEADER 11
#define MEMCARD_STEP_FIND_ICON1 12
#define MEMCARD_STEP_ERASE_ICON1 13
#define MEMCARD_STEP_FIND_ICON2 14
#define MEMCARD_STEP_ERASE_ICON2 15
#define MEMCARD_STEP_FIND_ICON3 16
#define MEMCARD_STEP_ERASE_ICON3 17
#define MEMCARD_STEP_FIND_DATA 18
#define MEMCARD_STEP_ERASE_DATA 19
#define MEMCARD_STEP_FIND_DIR 20
#define MEMCARD_STEP_ERASE_DIR 21
#define MEMCARD_FILE_IDLE 0
#define MEMCARD_FILE_OPEN 1
#define MEMCARD_FILE_WAIT_OPEN 2
#define MEMCARD_FILE_WRITE 3
#define MEMCARD_FILE_WAIT_WRITE 4
#define MEMCARD_FILE_CLOSE 5
#define MEMCARD_FILE_WAIT_CLOSE 6
#define MEMCARD_FILE_LOOK 7
#define MEMCARD_FILE_WAIT_LOOK 8
#define MEMCARD_FILE_ERASE 9
#define MEMCARD_FILE_WAIT_ERASE 10

// The menus (FeckLib): an option's optionFlags, from the arguments of ScriptFnFeckSetOptionGrey, and an object's objectFlags, from the functions that
// draw it
#define FECK_OPTION_GREY 1
#define FECK_OPTION_REMOVED 2
#define FECK_OPTION_DISABLED 4
#define FECK_OBJ_FULL_SCREEN 1                             // a layer that fills the screen
#define FECK_OBJ_COLOURS_CHILDREN 4                        // a layer gives its colour to its objects
#define FECK_OBJ_TILED 8                                   // the texture is repeated
#define FECK_OBJ_TEXTURED 0x10
#define FECK_OBJ_DEFAULT_LAYER 0x20                        // the layer that a menu begins with
#define FECK_OBJ_DEFAULT_OPTION 0x40                       // a layer that begins with its default option each time, not with the last one
#define FECK_OBJ_HIDDEN 0x400
#define FECK_OBJ_GREYED 0x800
#define FECK_OBJ_OWN_STATE 0x1000                          // doesn't change its state with its layer

// The states of the decoders of films (MpegStr, FMV)
#define VIDEODEC_RUNS 0
#define VIDEODEC_ABORTED 1
#define VIDEODEC_FLUSHED 2                                 // all of the film has been read
#define VIDEODEC_ENDED 3
#define AUDIODEC_INIT 0                                    // waits for the header
#define AUDIODEC_PRESET 1                                  // fills the I/O processor's buffer
#define AUDIODEC_PLAY 2
#define AUDIODEC_PAUSE 3

// The calls to the driver that reads streams, named after the function that sends them
#define STREAM_RPC_INIT 0
#define STREAM_RPC_CREATE 1
#define STREAM_RPC_DESTROY 2
#define STREAM_RPC_GET_STATE 5
#define STREAM_RPC_OPEN_SOURCE 10
#define STREAM_RPC_CLOSE_SOURCE 11
#define STREAM_RPC_READ_SOURCE 12
#define STREAM_RPC_GET_SIZE 13
#define STREAM_RPC_GET_TOC 14
#define STREAM_RPC_OPEN_FILE 15
#define STREAM_RPC_CLOSE_FILE 16
#define STREAM_RPC_READ_FILE 17
#define STREAM_RPC_GET_FILE_SIZE 18
#define STREAM_RPC_CONTINUE 19
#define STREAM_RPC_OPEN_FROM_BANK 22
#define STREAM_RPC_PLAY 28
#define STREAM_RPC_STOP 29
#define STREAM_RPC_RESET 30
#define STREAM_RPC_READ_ENTRY 52
#define STREAM_RPC_GET_ENTRY_SIZE 53
#define STREAM_RPC_PULL_AUDIO 100

#endif
