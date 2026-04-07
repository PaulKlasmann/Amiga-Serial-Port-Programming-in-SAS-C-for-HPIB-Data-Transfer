/*
 * hpgl5.c
 * Program to test sending some HPGL commands to plotter
 */


#include <exec/types.h>
#include <exec/io.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <exec/devices.h>
#include <devices/serial.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include <string.h>
#include <stdio.h>

/* Prototypes */
BOOL InitSerial(struct IOExtSer **serialIO, struct MsgPort **serialPort);
void CleanupSerial(struct IOExtSer *serialIO, struct MsgPort *serialPort);
BOOL SendHPGL(struct IOExtSer *serialIO, UBYTE *command);
void DelaySeconds(ULONG seconds);

/* List of HPGL commands to send */
UBYTE *hpglCommands[] = {
    "IN;",               // Initialize
    "SP1;",              // Select Pen 1
    "PU1000,1000;",      // Pen Up to (1000,1000)
    "PD2000,1000;",      // Pen Down to (2000,1000)
    "PD2000,2000;",      // Line to (2000,2000)
    "PD1000,2000;",      // Line to (1000,2000)
    "PD1000,1000;",      // Line to (1000,1000)
    "PU;",               // Pen Up
    NULL                 // End of list
    };

int main(void)
{
    int i = 0;
    struct IOExtSer *serialIO = NULL;
    struct MsgPort *serialPort = NULL;

    if (!InitSerial(&serialIO, &serialPort))
    {
        PutStr("Failed to initialize serial port.\n");
        return RETURN_FAIL;
    }

    PutStr("Sending HPGL commands...\n");

    
    while (hpglCommands[i] != NULL)
    {
        if (!SendHPGL(serialIO, hpglCommands[i]))
        {
            PutStr("Failed to send command: ");
            PutStr(hpglCommands[i]);
            PutStr("\n");
        }
        else
        {
            PutStr("Sent: ");
            PutStr(hpglCommands[i]);
            PutStr("\n");
        }

        DelaySeconds(1); // 1 second between commands
        i++;
    }

    CleanupSerial(serialIO, serialPort);
    PutStr("Done.\n");

    return RETURN_OK;
}

/* Initialize serial.device */
BOOL InitSerial(struct IOExtSer **serialIO, struct MsgPort **serialPort)
{
    *serialPort = CreatePort(NULL, 0);
    if (!*serialPort)
        return FALSE;

    *serialIO = (struct IOExtSer *)CreateExtIO(*serialPort, sizeof(struct IOExtSer));
    if (!*serialIO)
    {
        DeletePort(*serialPort);
        return FALSE;
    }

    if (OpenDevice("serial.device", 0, (struct IORequest *)*serialIO, 0) != 0)
    {
        DeleteExtIO((struct IORequest *)*serialIO);
        DeletePort(*serialPort);
        return FALSE;
    }

    /* Set serial parameters */
    (*serialIO)->io_Baud = 9600;
    (*serialIO)->IOSer.io_Length= 0;
    (*serialIO)->io_StopBits = 1;
    (*serialIO)->io_SerFlags = SERF_XDISABLED; /* No flow control set to 0 for XON/XOFF */
    (*serialIO)->IOSer.io_Command = SDCMD_SETPARAMS;

    if (DoIO((struct IORequest *)*serialIO) != 0)
    {
        CloseDevice((struct IORequest *)*serialIO);
        DeleteExtIO((struct IORequest *)*serialIO);
        DeletePort(*serialPort);
        return FALSE;
    }

    return TRUE;
}

/* Cleanup */
void CleanupSerial(struct IOExtSer *serialIO, struct MsgPort *serialPort)
{
    if (serialIO)
    {
        CloseDevice((struct IORequest *)serialIO);
        DeleteExtIO((struct IORequest *)serialIO);
    }

    if (serialPort)
    {
        DeletePort(serialPort);
    }
}

/* Send one HPGL command */
BOOL SendHPGL(struct IOExtSer *serialIO, UBYTE *command)
{
    ULONG length = strlen(command);

    serialIO->IOSer.io_Command = CMD_WRITE;
    serialIO->IOSer.io_Data = (APTR)command;
    serialIO->IOSer.io_Length = length;

    if (DoIO((struct IORequest *)serialIO) != 0)
    {
        return FALSE;
    }

    return TRUE;
}

/* Delay in seconds (1 second = 50 ticks) */
void DelaySeconds(ULONG seconds)
{
    Delay(seconds * 5);
}