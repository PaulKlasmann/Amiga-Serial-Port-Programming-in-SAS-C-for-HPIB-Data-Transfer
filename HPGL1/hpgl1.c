/* hpgl1.c
 * Author: Paul Klasmann 
 * Date: 29.05.2025
 *
 * The first in a series of tutorials with the aim to output a byte of data via
 * the serial port.  Finally we will have a program to send an hpgl file to an
 * HP plotter via serial.
 */

/* THe Amiga will send one byte via the serial port. */

#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <exec/libraries.h>
#include <devices/serial.h>
#include <proto/exec.h>
#include <stdio.h>

struct MsgPort *serialPort = NULL;
struct IOExtSer *serialIO = NULL;

int main() {

    char ch = 'A';
    /* Create a message port */
    serialPort = CreatePort(NULL, 0);
    if (!serialPort) {
        printf("Failed to create message port.\n");
        return 1;
    }

    /* Create extended IO request */
    serialIO = (struct IOExtSer *)CreateExtIO(serialPort, sizeof(struct IOExtSer));
    if (!serialIO) {
        printf("Failed to create IO request.\n");
        DeletePort(serialPort);
        return 1;
    }

    /* Open serial.device unit 0 */
    if (OpenDevice("serial.device", 0, (struct IORequest *)serialIO, 0)) {
        printf("Failed to open serial.device.\n");
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return 1;
    }

    /* Set up serial parameters (e.g. 9600 baud, 8N1) */
    serialIO->io_SerFlags = SERF_SHARED;
    serialIO->io_Baud = 9600;
    serialIO->io_ReadLen = 8;
    serialIO->io_StopBits = 1;
    serialIO->io_WriteLen = 8;
    serialIO->IOSer.io_Command = SDCMD_SETPARAMS;
    DoIO((struct IORequest *)serialIO);

    /* Send a single byte ('A') */
    serialIO->IOSer.io_Command = CMD_WRITE;
    serialIO->IOSer.io_Data = &ch;
    serialIO->IOSer.io_Length = 1;
    if (DoIO((struct IORequest *)serialIO) == 0) {
        printf("Byte sent successfully.\n");
    } else {
        printf("Failed to send byte.\n");
    }

    /* Close and clean up */
    CloseDevice((struct IORequest *)serialIO);
    DeleteExtIO((struct IORequest *)serialIO);
    DeletePort(serialPort);

    return 0;
}
