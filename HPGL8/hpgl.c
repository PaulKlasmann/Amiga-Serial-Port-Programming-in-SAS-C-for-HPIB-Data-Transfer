/* hpgl.c
 * 
 * Author: Paul Klasmann
 * Date: 08.06.2025
 *
 * Contains functions related to serial IO and sending of HPGL files.
 */



#include "hpgl.h"
#include <proto/exec.h>
#include <proto/dos.h>
#include <devices/serial.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <stdio.h>
#include <string.h>

static struct MsgPort *serialPort = NULL;
static struct IOExtSer *serialIO = NULL;
char buffer[256];
LONG len;

BOOL init_serial(void) {
    serialPort = CreatePort(NULL, 0);
    if (!serialPort) return FALSE;

    serialIO = (struct IOExtSer *)CreateExtIO(serialPort, sizeof(struct IOExtSer));
    if (!serialIO) {
        DeletePort(serialPort);
        return FALSE;
    }

    if (OpenDevice("serial.device", 0, (struct IORequest *)serialIO, 0)) {
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return FALSE;
    }

    serialIO->io_SerFlags = SERF_SHARED | SERF_XDISABLED;
    serialIO->io_Baud = 9600;
    serialIO->io_ReadLen = 8;
    serialIO->io_WriteLen = 8;
    serialIO->io_StopBits = 1;
    serialIO->IOSer.io_Command = SDCMD_SETPARAMS;
    if (DoIO((struct IORequest *)serialIO) != 0) {
        CloseDevice((struct IORequest *)serialIO);
        DeleteExtIO((struct IORequest *)serialIO);
        DeletePort(serialPort);
        return FALSE;
    }

    return TRUE;
}

void close_serial(void) {
    if (serialIO) {
        CloseDevice((struct IORequest *)serialIO);
        DeleteExtIO((struct IORequest *)serialIO);
    }
    if (serialPort) DeletePort(serialPort);
}

BOOL send_hpgl_file(char *filename) {
    BPTR fh = Open(filename, MODE_OLDFILE);
    if (!fh) {
        printf("Could not open file: %s\n", filename);
        return FALSE;
    }
    
    send_hpgl("IN;");
    send_hpgl("PA;");
    
    while ((len = Read(fh, buffer, sizeof(buffer))) > 0) {
        serialIO->IOSer.io_Command = CMD_WRITE;
        serialIO->IOSer.io_Data = buffer;
        serialIO->IOSer.io_Length = len;
        if (DoIO((struct IORequest *)serialIO) != 0) {
            printf("Failed to send data.\n");
            Close(fh);
            return FALSE;
        }
    }
    send_hpgl(";");
    Close(fh);
    printf("File closed.\n");
    return TRUE;
}

BOOL send_hpgl(const char *cmd){
   serialIO->IOSer.io_Command = CMD_WRITE;
   serialIO->IOSer.io_Data = (APTR)cmd;
   serialIO->IOSer.io_Length = strlen(cmd);
   if(DoIO((struct IORequest *)serialIO) != 0){
      printf("Failed to send command: %s\n", cmd);
      return FALSE;
   }else {
   return TRUE;
   }
}