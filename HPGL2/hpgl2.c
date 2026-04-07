/* hpgl2.c
* Author:Paul Klasmann
* Date: 30.05.2025
*
* Modified hpgl1.c to implement manual read timeout using timer.device.
*/

#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <exec/libraries.h>
#include <devices/serial.h>
#include <devices/timer.h>
#include <proto/exec.h>
#include <stdio.h>

#define TIMERUNIT_MICROHZ 0

struct MsgPort *serialPort = NULL;  /* Define structures for the */
struct IOExtSer *serialIO = NULL;   /* message port and IOExtSer pointers */

struct MsgPort *timerPort = NULL;   /* Define structures for the */
struct timerequest *timerIO = NULL; /* timer port and timer request pointers */

int main() {
    char tx = 'A';     /* Initialize some variables at top of function block */
    char rx = 0;
    BOOL timedOut = FALSE;
    ULONG signals = 0;
    /* Create messge port */
    serialPort = CreatePort(NULL, 0);
    if (!serialPort) {
        printf("Failed to create serial message port.\n");
        return 1;
    }
    /* Create serial port */
    serialIO = (struct IOExtSer *)CreateExtIO(serialPort, sizeof(struct IOExtSer));
    if (!serialIO) {
        printf("Failed to create serial IORequest.\n");
        DeletePort(serialPort);
        return 1;
    }
    /* Open serial device */
    if (OpenDevice("serial.device", 0, (struct IORequest *)serialIO, 0)) {
        printf("Failed to open serial.device.\n");
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return 1;
    }
    /* Setup serial parameters */
    serialIO->io_SerFlags = SERF_SHARED;
    serialIO->io_Baud = 9600;
    serialIO->io_ReadLen = 8;
    serialIO->io_StopBits = 1;
    serialIO->io_WriteLen = 8;
    serialIO->IOSer.io_Command = SDCMD_SETPARAMS;
    DoIO((struct IORequest *)serialIO);

    /* Send 'A' */
    serialIO->IOSer.io_Command = CMD_WRITE;
    serialIO->IOSer.io_Data = &tx;
    serialIO->IOSer.io_Length = 1;
    if (DoIO((struct IORequest *)serialIO) == 0) {
        printf("Sent: %c\n", tx);
    } else {
        printf("Send failed.\n");
    }

    /* Setup timer.device */
    timerPort = CreatePort(NULL, 0);
    if (!timerPort) {
        printf("Failed to create timer port.\n");
        CloseDevice((struct IORequest *)serialIO);
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return 1;
    }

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

    /* Start serial read */
    serialIO->IOSer.io_Command = CMD_READ;
    serialIO->IOSer.io_Data = &rx;
    serialIO->IOSer.io_Length = 1;
    SendIO((struct IORequest *)serialIO);

    /* Start timer (3 seconds) */
    timerIO->tr_node.io_Command = TR_ADDREQUEST;
    timerIO->tr_time.tv_secs = 3;
    timerIO->tr_time.tv_micro = 0;
    SendIO((struct IORequest *)timerIO);

    /* Wait for either */
    signals = Wait((1L << serialPort->mp_SigBit) | (1L << timerPort->mp_SigBit));

    if (signals & (1L << timerPort->mp_SigBit)) {
        timedOut = TRUE;
        AbortIO((struct IORequest *)serialIO);
        WaitIO((struct IORequest *)serialIO);
        WaitIO((struct IORequest *)timerIO); /* cleanup */
        printf("Timeout: No data received in 3 seconds.\n");
    } else if (signals & (1L << serialPort->mp_SigBit)) {
        WaitIO((struct IORequest *)serialIO);
        AbortIO((struct IORequest *)timerIO);
        WaitIO((struct IORequest *)timerIO);
        if (serialIO->IOSer.io_Actual > 0) {
            printf("Received: %c\n", rx);
        } else {
            printf("No data received.\n");
        }
    }

    /* Cleanup timer and serial devices in the opposite order created */
    CloseDevice((struct IORequest *)timerIO);
    DeleteExtIO((struct IORequest *)timerIO);
    DeletePort(timerPort);

    CloseDevice((struct IORequest *)serialIO);
    DeleteExtIO((struct IORequest *)serialIO);
    DeletePort(serialPort);

    return 0;
}