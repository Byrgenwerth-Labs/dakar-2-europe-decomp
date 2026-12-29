// Private data shared with the sound driver on the IOP.
#ifndef PS2_SND_H
#define PS2_SND_H

#include "types.h"

#define SND_INVALID_ID (-1)
#define SND_MAX_SOURCES 255
#define SND_MAX_CUE_BANKS 3
#define SND_MAX_COMMANDS 512
#define SND_ARG_BUFFER_SIZE 16384
#define SND_DMA_ALIGNMENT 64
#define SND_ARG_SCALE 1000.0f

// Our guess for the Dakar 2 type name and layout comes from XGRA's debug types.
// Its 0x4840-byte stride keeps both command lists on cache line boundaries.
struct _DmaDataStruct {
    u32 gCmndBuffer[SND_MAX_COMMANDS];
    s32 gCmndPointer;
    u8 gRPCArgBuffer[SND_ARG_BUFFER_SIZE];
    s32 gpRPCArgBufferPos;
    u8 pad[56];    // XGRA's recorded DMA field at 0x4808.
};
typedef struct _DmaDataStruct SndDmaDataStruct;

// RPC functions and command names are ours, based on the calls that send them.
#define SND_RPC_SERVER 0x12345
#define SND_RPC_WARN_AFTER 50
#define SND_RPC_INIT 0x100
#define SND_RPC_COMMANDS 0x800
#define SND_RPC_TERM 0x900
#define SND_RPC_RESET_VOLS 0x1700

#define SND_CMD_END 0
#define SND_CMD_CREATE_SOURCE 0x200
#define SND_CMD_DESTROY_SOURCE 0x300
#define SND_CMD_LOAD_BANK 0x400
#define SND_CMD_SET_GROUP_VOL 0x500
#define SND_CMD_UNLOAD_BANK 0xA00
#define SND_CMD_SET_LISTENER_POS 0xB00
#define SND_CMD_SET_LISTENER_VEL 0xC00
#define SND_CMD_SET_LISTENER_MAT 0xD00
#define SND_CMD_SET_NUM_LISTENERS 0xE00
#define SND_CMD_PAUSE_ALL 0xF00
#define SND_CMD_UNPAUSE_ALL 0x1000
#define SND_CMD_SET_LISTENER_REVERB_LEVEL 0x1100
#define SND_CMD_FLAG_BANK_FOR_UNLOAD 0x1200
#define SND_CMD_UNLOAD_FLAGGED_BANKS 0x1300
#define SND_CMD_SET_MODE 0x1400
#define SND_CMD_STOP_ALL 0x1500
#define SND_CMD_SET_GROUP_PITCH 0x1600
#define SND_CMD_PLAY 0x10100
#define SND_CMD_STOP 0x10200
#define SND_CMD_OVERRIDE_VOL 0x10300
#define SND_CMD_OVERRIDE_PAN 0x10400
#define SND_CMD_OVERRIDE_FREQ 0x10500
#define SND_CMD_SET_PUTT_RATE 0x10600
#define SND_CMD_PAUSE_SOURCE 0x10A00
#define SND_CMD_UNPAUSE_SOURCE 0x10B00
#define SND_CMD_SET_3D_PROPS 0x10C00
#define SND_CMD_SET_SOURCE_REVERB_LEVEL 0x10D00
#define SND_CMD_QUEUE_NEXT_SOURCE 0x10E00

// Each allocation packs a pointer to the owner's source number with status bits.
#define SND_SOURCE_HOLDER 0x0FFFFFFF
#define SND_SOURCE_TAKEN 0x10000000
#define SND_SOURCE_FREE_WHEN_SENT 0x40000000
#define SND_SOURCE_FREE_WHEN_REPORTED 0x80000000

// The reply contains one byte per source followed by the bank status.
#define SND_SOURCE_FINISHED 0x01
#define SND_BANK_LOADING 0x01
#define SND_BANK_REQUESTED 0x02

extern u8 gRetFlags;
extern s32 gIRXWait;
extern u32 gSndSourceAllocated[SND_MAX_SOURCES];
extern sSndCuebank gSndCueBanks[SND_MAX_CUE_BANKS];

#endif
