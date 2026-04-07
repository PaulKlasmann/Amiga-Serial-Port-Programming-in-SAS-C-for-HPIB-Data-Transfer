/*
 * hpgl6.c
 * Sending HPGL commands using a send function for each command.
 */


#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <devices/serial.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <stdio.h>
#include <string.h>

// Prototypes
void SendHPGL(const char *cmd);

// Globals
struct MsgPort *serialPort = NULL;
struct IOExtSer *serialIO = NULL;

void SendHPGL(const char *cmd) {
    if (!serialIO) return;

    serialIO->IOSer.io_Command = CMD_WRITE;
    serialIO->IOSer.io_Data = (APTR)cmd;
    serialIO->IOSer.io_Length = strlen(cmd);

    if (DoIO((struct IORequest *)serialIO) != 0) {
        printf("Failed to send command: %s\n", cmd);
    } else {
        printf("Sent: %s\n", cmd);
    }
}

int main(void) {
    int result;

    serialPort = CreatePort(NULL, 0);
    if (!serialPort) {
        printf("Failed to create message port.\n");
        return 1;
    }

    serialIO = (struct IOExtSer *)CreateExtIO(serialPort, sizeof(struct IOExtSer));
    if (!serialIO) {
        printf("Failed to create IO request.\n");
        DeletePort(serialPort);
        return 1;
    }

    result = OpenDevice("serial.device", 0, (struct IORequest *)serialIO, 0);
    if (result != 0) {
        printf("Failed to open serial.device (error %d)\n", result);
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return 1;
    }

    // Set serial parameters: 9600 baud, 8 data bits, 1 stop bit, XON/XOFF enabled
    serialIO->io_Baud      = 9600;
    serialIO->io_ReadLen   = 8;
    serialIO->io_WriteLen  = 8;
    serialIO->io_StopBits  = 1;
    serialIO->io_SerFlags  = 0; /* Enable software flow control (XON/XOFF) */
    serialIO->IOSer.io_Command = SDCMD_SETPARAMS; /* Or set to 0 for no flow control. */

    result = DoIO((struct IORequest *)serialIO);
    if (result != 0) {
        printf("Failed to set serial parameters.\n");
        CloseDevice((struct IORequest *)serialIO);
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return 1;
    }

    // HPGL Command sequence
    SendHPGL("IN;");                      // Initialize
    SendHPGL("SP1;");                     // Select pen 1
    SendHPGL("PA;");                      // Absolute positioning
    SendHPGL("PU1000,1000;");             // Move to start
    SendHPGL("PD3000,1000;");             // Draw lines
    SendHPGL("PD3000,3000;");
    SendHPGL("PD1000,3000;");
    SendHPGL("PD1000,1000;");
    SendHPGL("PU;");                      // Pen up
    SendHPGL("PA2000,3500;");             // Position for text
    SendHPGL("LBHello from Amiga!;");     // Label text

    // Cleanup
    CloseDevice((struct IORequest *)serialIO);
    DeleteExtIO((struct IORequest *)serialIO);
    DeletePort(serialPort);

    printf("Done sending HPGL plot commands.\n");
    return 0;
}