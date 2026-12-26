// platform_ps2.c -- starts the PlayStation: its I/O processor, modules and libraries

#include "common.h"
#include "maths/inc/vecmat.h"
#include "maths/inc/plane.h"
#include "input/inc/input.h"
char *gIRXNames[] = {
    "SIO2MAN.IRX", "PADMAN.IRX", "LIBSD.IRX", "SDRDRV.IRX", "MCMAN.IRX", "MCSERV.IRX", "USBD.IRX", "LGDEVW.IRX",
    "MAINREL.IRX"
};
u8 gIRXessential[] = { 1, 1, 1, 1, 1, 1, 1, 1, 1 };
sPlatform gPlatform;

static char *mystrcpy(char *target, char *source);

/*
================
PlatformInit

Finds out whether the files are on the disc or on the developer's PC, starts the I/O processor with its modules, and
takes as much memory for the game's memory manager as there is
================
*/
void PlatformInit(void)
{
    sPlatform *pPlatform = &gPlatform;
    char fullNameIRX[32];
    char *copyTarget;
    char *append;
    int i;
    s32 size = 29900 * 1024;

    if (sceOpen("host0:X:\\DVD\\SLES_508.79", SCE_RDONLY) < 0) {
        printf("must be on CD\n");
    } else {
        printf("must be on NET\n");
        gDefaultStreamSource = STREAM_NET;
        gDefaultIRXSource = STREAM_NET;
        gEnableIOPReboot = false;
    }

    if (gDefaultIRXSource != STREAM_CD || gDefaultStreamSource != STREAM_CD) {
        sceOpen("host:SETROOT:X:\\DVD", SCE_RDONLY);
    }

    if (gEnableIOPReboot) {
        sceSifInitRpc(0);
        sceCdInit(SCECdINIT);

        if (gDefaultIRXSource != STREAM_CD) {
            while (!sceSifRebootIop("host0:IOP\\IOPRP243.IMG")) {
            }
        } else {
            while (!sceSifRebootIop("cdrom0:\\IOP\\IOPRP243.IMG;1")) {
            }
        }

        while (!sceSifSyncIop()) {
        }
    }

    sceSifInitRpc(0);

    if (gDefaultIRXSource == STREAM_CD || gDefaultStreamSource == STREAM_CD) {
        sceCdInit(SCECdINIT);

        switch (i = sceCdGetDiskType()) {
        case SCECdPS2DVD:
            sceCdMmode(SCECdDVD);
            break;
        case SCECdPS2CD:
            sceCdMmode(SCECdCD);
            break;
        default:
            printf("Unknown disc type %x\n", i);
            sceCdMmode(SCECdDVD);
            break;
        }

        sceFsReset();
    }

    if (gDefaultIRXSource == STREAM_CD) {
        strcpy(fullNameIRX, "cdrom0:\\IRX\\");
        copyTarget = fullNameIRX + strlen("cdrom0:\\IRX\\");
    } else {
        strcpy(fullNameIRX, "host0:IRX\\");
        copyTarget = fullNameIRX + strlen("host0:IRX\\");
    }

    for (i = 0; i < sizeof(gIRXNames) / sizeof(gIRXNames[0]); i++) {
        append = mystrcpy(copyTarget, gIRXNames[i]);
        if (gDefaultIRXSource == STREAM_CD) {
            strcpy(append, ";1");
        }
        sceSifLoadModule(fullNameIRX, 0, NULL);
    }

    DebugPrintf(0xDFFFFFFF, "Memory attempting to allocate: %dKb\n", 29900);
    pPlatform->pMemoryPool = malloc(29900 * 1024);
    if (!pPlatform->pMemoryPool) {
        do {
            size -= 256 * 1024;
            pPlatform->pMemoryPool = malloc(size);
        } while (!pPlatform->pMemoryPool);
    }
    MemBlockInit((u32) pPlatform->pMemoryPool, size);
    DebugPrintf(0xDFFFFFFF, "succeeded in allocating: %dKb\n", size / 1024);
}

/*
================
PlatformTerm

Ends the game's memory manager
================
*/
void PlatformTerm(void)
{
    MemBlockTerm();
}

/*
================
mystrcpy

Copies a string, and returns the end of the copy
================
*/
static char *mystrcpy(char *target, char *source)
{
    char c;

    c = *source++;
    while (c) {
        *target++ = c;
        c = *source++;
    }
    *target = '\0';
    return target;
}

/*
================
FindItem

Finds a line in a file by its beginning, and returns what is behind the =, or NULL
================
*/
char *FindItem(char *pItem, char *where, s32 limit)
{
    s32 len = strlen(pItem);
    s32 offset = 0;
    char c;

    while (offset < limit) {
        if (strncmp(pItem, where + offset, len)) {
            // to the end of the line
            while (1) {
                c = where[offset];
                if (c == '\r') {
                    break;
                }
                offset++;
            }

            // and to the start of the next
            while (1) {
                c = where[offset];
                if (c != '\n' && c != '\r') {
                    break;
                }
                offset++;
            }
        } else {
            offset += len;
            while (1) {
                c = where[offset];
                if (c != ' ' && c != '=') {
                    break;
                }
                offset++;
            }
            return where + offset;
        }
    }
    return NULL;
}

/*
================
GetVideoModeFromConfig

Looks in SYSTEM.CNF for a VMODE line, and switches to NTSC if it says something else than PAL
================
*/
void GetVideoModeFromConfig(void)
{
    char *pBuff = NULL;
    sFMFile *pFile = NULL;
    s32 length;
    char *pMode;

    MemBlockAllocLo((memHandle *) &pBuff, 2048);

    FMOpen(&pFile, "SYSTEM.CNF", FM_PERMISSION_READ_ONLY);
    length = FMLength(pFile);
    FMRead(pFile, pBuff, length);
    FMClose(&pFile);

    pMode = FindItem("VMODE", pBuff, length);
    if (pMode) {
        if (strncmp("PAL", pMode, 3)) {
            gMainVar.videoMode = X_NTSC_INTERLACED;
        }
    }

    MemBlockFree((memHandle *) &pBuff);
}
