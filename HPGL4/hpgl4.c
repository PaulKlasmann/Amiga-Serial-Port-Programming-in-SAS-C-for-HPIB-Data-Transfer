/*
 * Simple Amiga Serial Terminal with 3-second timeout on serial read.
 * Based on working hpgl3.c foundation.
 */

#include <exec/types.h>
#include <exec/io.h>
#include <devices/serial.h>
#include <devices/timer.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <exec/tasks.h>
#include <dos/dos.h>
#include <stdio.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>

VOID Delay(ULONG);
int WaitForChar(struct IOStdReq *serialIO, struct MsgPort *timerPort, struct timerequest *timerIO);

#define BUF_SIZE 256

int main() {
    struct MsgPort *serialPort = NULL, *timerPort = NULL;
    struct IOExtSer *serialIO = NULL;
    struct timerequest *timerIO = NULL;
    struct MsgPort *timerMsgPort = NULL;

    char buffer[BUF_SIZE];
    int running = 1;

    printf("Simple Serial Terminal with Timeout\n");

    serialPort = CreatePort(NULL, 0);
    if (!serialPort) {
        printf("Failed to create serial message port.\n");
        return RETURN_FAIL;
    }

    serialIO = (struct IOExtSer *)CreateExtIO(serialPort, sizeof(struct IOExtSer));
    if (!serialIO) {
        printf("Failed to create serial IO request.\n");
        DeletePort(serialPort);
        return RETURN_FAIL;
    }

    if (OpenDevice("serial.device", 0L, (struct IORequest *)serialIO, 0L)) {
        printf("Failed to open serial.device.\n");
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return RETURN_FAIL;
    }

    serialIO->io_Baud = 9600;
    serialIO->IOSer.io_Length = 8;
    serialIO->io_StopBits = 1;
    serialIO->IOSer.io_Command = SDCMD_SETPARAMS;
    DoIO((struct IORequest *)serialIO);

    // Set up timer
    timerPort = CreatePort(NULL, 0);
    if (!timerPort) {
        printf("Failed to create timer port.\n");
        goto cleanup_serial;
    }

    timerIO = (struct timerequest *)CreateExtIO(timerPort, sizeof(struct timerequest));
    if (!timerIO) {
        printf("Failed to create timer request.\n");
        goto cleanup_timerport;
    }

    if (OpenDevice("timer.device", UNIT_MICROHZ, (struct IORequest *)timerIO, 0)) {
        printf("Failed to open timer.device.\n");
        goto cleanup_timerio;
    }

    printf("Connected. Type and press RETURN to send. Ctrl+C to quit.\n\n");

    while (running) {
        int bytesRead = 0;

        // SERIAL -> STDOUT
        bytesRead = WaitForChar((struct IOStdReq *)serialIO, timerPort, timerIO);
        if (bytesRead > 0) {
            char ch;
            serialIO->IOSer.io_Command = CMD_READ;
            serialIO->IOSer.io_Data = &ch;
            serialIO->IOSer.io_Length = 1;
            DoIO((struct IORequest *)serialIO);
            PutChar(ch);
        }

        // STDIN -> SERIAL
        if (Input()) {
            if (FGets(buffer, BUF_SIZE, Input())) {
                int len = strlen(buffer);
                serialIO->IOSer.io_Command = CMD_WRITE;
                serialIO->IOSer.io_Data = buffer;
                serialIO->IOSer.io_Length = len;
                DoIO((struct IORequest *)serialIO);
            }
        }
    }

    CloseDevice((struct IORequest *)timerIO);

cleanup_timerio:
    DeleteExtIO((struct IORequest *)timerIO);

cleanup_timerport:
    DeletePort(timerPort);

cleanup_serial:
    CloseDevice((struct IORequest *)serialIO);
    DeleteExtIO((struct IORequest *)serialIO);
    DeletePort(serialPort);

    return RETURN_OK;
}

// Waits up to 3 seconds for serial input
int WaitForChar(struct IOStdReq *serialIO, struct MsgPort *timerPort, struct timerequest *timerIO) {
    ULONG signals;

    // Prepare serial read (check if char is ready)
    serialIO->io_Command = CMD_CLEAR;
    DoIO((struct IORequest *)serialIO);

    // Set timer for 3 seconds
    timerIO->tr_node.io_Command = TR_ADDREQUEST;
    timerIO->tr_time.tv_secs = 3;
    timerIO->tr_time.tv_micro = 0;
    SendIO((struct IORequest *)timerIO);

    // Check serial input
    serialIO->io_Command = CMD_READ;
    serialIO->io_Length = 1;
    serialIO->io_Data = NULL;
    SendIO((struct IORequest *)serialIO);

    // Wait for either timer or serial
    signals = Wait((1L << serialIO->io_Message.mn_ReplyPort->mp_SigBit) |
                   (1L << timerIO->tr_node.io_Message.mn_ReplyPort->mp_SigBit));

    // Abort timer if serial came first
    if (CheckIO((struct IORequest *)serialIO)) {
        AbortIO((struct IORequest *)timerIO);
        WaitIO((struct IORequest *)timerIO);
        WaitIO((struct IORequest *)serialIO);
        return 1;
    } else {
        AbortIO((struct IORequest *)serialIO);
        WaitIO((struct IORequest *)serialIO);
        WaitIO((struct IORequest *)timerIO);
        return 0;
    }
}