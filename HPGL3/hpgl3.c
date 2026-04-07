/* hpgl3.c
 * Simple serial terminal for AmigaOS with line-based input and timeout.
 * Compatible with SAS/C 6.58
 */

#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <exec/libraries.h>
#include <devices/serial.h>
#include <devices/timer.h>
#include <proto/exec.h>
#include <stdio.h>
#include <string.h>

#define TIMERUNIT_MICROHZ 0
#define BUFSIZE 256

int main() {
    struct MsgPort *serialPort = NULL;
    struct IOExtSer *serialIO = NULL;
    struct MsgPort *timerPort = NULL;
    struct timerequest *timerIO = NULL;

    char input[BUFSIZE];
    char rx;
    BOOL running = TRUE;
    BOOL timedOut;
    ULONG signals = 0;

    serialPort = CreatePort(NULL, 0);
    if (!serialPort) {
        printf("Failed to create serial message port.\n");
        return 1;
    }

    serialIO = (struct IOExtSer *)CreateExtIO(serialPort, sizeof(struct IOExtSer));
    if (!serialIO) {
        printf("Failed to create serial IORequest.\n");
        DeletePort(serialPort);
        return 1;
    }

    if (OpenDevice("serial.device", 0, (struct IORequest *)serialIO, 0)) {
        printf("Failed to open serial.device.\n");
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return 1;
    }

    serialIO->io_SerFlags = SERF_SHARED;
    serialIO->io_Baud = 9600;
    serialIO->io_ReadLen = 8;
    serialIO->io_StopBits = 1;
    serialIO->io_WriteLen = 8;
    serialIO->IOSer.io_Command = SDCMD_SETPARAMS;
    DoIO((struct IORequest *)serialIO);

    /* Setup the timerPort and test it is created successfully. */
    /* If failed then delete the previously created items. */
    timerPort = CreatePort(NULL, 0);
    if (!timerPort) {
        printf("Failed to create timer port.\n");
        CloseDevice((struct IORequest *)serialIO);
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return 1;
    }

    /* Setup the timerIO and test it is created successfully. */
    /* If failed then delete the previously created items. */
    timerIO = (struct timerequest *)CreateExtIO(timerPort, sizeof(struct timerequest));
    if (!timerIO || OpenDevice("timer.device", TIMERUNIT_MICROHZ, (struct IORequest *)timerIO, 0)) {
        printf("Failed to open timer.device.\n");
        if (timerIO) DeleteExtIO((struct IORequest *)timerIO);
        DeletePort(timerPort);
        CloseDevice((struct IORequest *)serialIO);
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return 1;
    }

    printf("Serial terminal ready. Type text and press RETURN to send. Type QUIT to exit.\n");

    while (running) {
        printf("> ");
        if (fgets(input, BUFSIZE, stdin)) {
            if (strncmp(input, "QUIT", 4) == 0) {
                running = FALSE;
                break;
            }

            serialIO->IOSer.io_Command = CMD_WRITE;
            serialIO->IOSer.io_Data = input;
            serialIO->IOSer.io_Length = strlen(input);
            if (DoIO((struct IORequest *)serialIO) != 0) {
                printf("Failed to send line.\n");
            }
        }

        /* Try to read response (one byte at a time with timeout) */
        timedOut = FALSE;
        serialIO->IOSer.io_Command = CMD_READ;
        serialIO->IOSer.io_Data = &rx;
        serialIO->IOSer.io_Length = 1;
        SendIO((struct IORequest *)serialIO);

        timerIO->tr_node.io_Command = TR_ADDREQUEST;
        timerIO->tr_time.tv_secs = 3;
        timerIO->tr_time.tv_micro = 0;
        SendIO((struct IORequest *)timerIO);

        while (1) {
            signals = Wait((1L << serialPort->mp_SigBit) | (1L << timerPort->mp_SigBit));
            if (signals & (1L << timerPort->mp_SigBit)) {
                timedOut = TRUE;
                AbortIO((struct IORequest *)serialIO);
                WaitIO((struct IORequest *)serialIO);
                WaitIO((struct IORequest *)timerIO);
                break;
            } else if (signals & (1L << serialPort->mp_SigBit)) {
                WaitIO((struct IORequest *)serialIO);
                AbortIO((struct IORequest *)timerIO);
                WaitIO((struct IORequest *)timerIO);
                if (serialIO->IOSer.io_Actual > 0) {
                    printf("Received: %c\n", rx);
                } else {
                    printf("No data received.\n");
                }
                break;
            }
        }
    }

    CloseDevice((struct IORequest *)timerIO);
    DeleteExtIO((struct IORequest *)timerIO);
    DeletePort(timerPort);

    CloseDevice((struct IORequest *)serialIO);
    DeleteExtIO((struct IORequest *)serialIO);
    DeletePort(serialPort);

    return 0;
}