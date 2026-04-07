/*
 * hpgl.7
 * Reading an external HPGL file and sending data over serial to a plotter
 /*

#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <devices/serial.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <stdio.h>
#include <string.h>

struct MsgPort *serialPort = NULL;
struct IOExtSer *serialIO = NULL;

void send_hpgl(const char *cmd, LONG len) {
    serialIO->IOSer.io_Command = CMD_WRITE;
    serialIO->IOSer.io_Data = (APTR)cmd;
    serialIO->IOSer.io_Length = len;
    if (DoIO((struct IORequest *)serialIO) != 0) {
        printf("Failed to send command block.\n");
    }
}

int main() {
    BPTR file;
    char buffer[256];
    LONG bytesRead;

    serialPort = CreatePort(NULL, 0);
    if (!serialPort) {
        printf("Failed to create serial port.\n");
        return 1;
    }

    serialIO = (struct IOExtSer *)CreateExtIO(serialPort, sizeof(struct IOExtSer));
    if (!serialIO) {
        printf("Failed to create IO request.\n");
        DeletePort(serialPort);
        return 1;
    }

    if (OpenDevice("serial.device", 0, (struct IORequest *)serialIO, 0)) {
        printf("Failed to open serial.device.\n");
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return 1;
    }

    // Serial settings
    serialIO->io_SerFlags = SERF_SHARED | SERF_XDISABLED;
    serialIO->io_Baud = 9600;
    serialIO->io_ReadLen = 8;
    serialIO->io_StopBits = 1;
    serialIO->io_WriteLen = 8;
    serialIO->IOSer.io_Command = SDCMD_SETPARAMS;
    DoIO((struct IORequest *)serialIO);

    // Optional initialization HPGL command
    send_hpgl("IN;", 3);

    // Open HPGL file
    file = Open("plot.hpgl", MODE_OLDFILE);
    if (!file) {
        printf("Failed to open plot.hpgl\n");
    } else {
        printf("Sending HPGL from file...\n");
        while ((bytesRead = Read(file, buffer, sizeof(buffer))) > 0) {
            send_hpgl(buffer, bytesRead);
        }
        Close(file);
    }

    // Cleanup
    CloseDevice((struct IORequest *)serialIO);
    DeleteExtIO((struct IORequest *)serialIO);
    DeletePort(serialPort);

    printf("Done.\n");
    return 0;
}