// strfile.c -- reads the file of a movie through stream 13

#include "common.h"

static int isStrFileInit = 0;
static int nonBlockReadReq = 0;
static StrFile infile;

/*
================
strFileOpen

Returns 1 when the file is open
================
*/
int strFileOpen(char *filename)
{
    eStreamState state;

    StreamCreateStream(13, 13, 0x40000, STREAM_FILE);

    if (StreamOpenFile(13, filename) == -1) {
        printf(filename);
        return 0;
    }

    printf("About to wait for the stream to open\n");
    state = StreamGetState(13, 1, NULL);
    printf("Have waited\n");
    if (state) {
        printf(filename);
        return 0;
    }

    return 1;
}

/*
================
strFileReset

Stops the stream, and forgets its error
================
*/
int strFileReset(void)
{
    StreamReset(13);
    return 0;
}

/*
================
strFileClose

Closes the file, and frees its stream
================
*/
int strFileClose(void)
{
    StreamStop(13);
    StreamGetState(13, 1, NULL);
    StreamCloseSource(13);
    StreamGetState(13, 1, NULL);
    StreamDestroyStream(13);
    printf("close stream 13\n");

    return 1;
}

/*
================
strFileRead

Copies the next part of the film, which is in the memory as a whole. Returns the number of bytes
================
*/
int strFileRead(void *buff, int size)
{
    memcpy(buff, pReadPoint, size);
    pReadPoint += size;

    return size;
}
