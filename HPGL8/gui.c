/* gui.c
 * 
 * Author: Paul Klasmann
 * Date: 08.06.2025
 *
 * Contains functions related to HPGLPLOT GUI.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <libraries/gadtools.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/gadtools.h>
#include <proto/utility.h>
#include <proto/dos.h>
#include <stdio.h>
#include <string.h>
#include <libraries/asl.h>
#include <proto/asl.h>

#include "gui.h"
#include "hpgl.h"

#define GA_Left       (TAG_USER + 0x0001)
#define GA_Top        (TAG_USER + 0x0002)
#define GA_Width      (TAG_USER + 0x0004)
#define GA_Height     (TAG_USER + 0x0005)
#define GA_Text       (TAG_USER + 0x0009)
#define GA_RelVerify  (TAG_USER + 0x0010)
#define WA_Font       (TAG_USER + 0x0026)


struct Window *window = NULL;
struct Gadget *openButton = NULL;
struct Gadget *plotButton = NULL;

static struct Gadget *glist = NULL;
static APTR visualInfo = NULL;
static struct Screen *screen = NULL;

static struct FileRequester *fileReq = NULL;
static char selectedFile[256] = "";

BOOL initGUI(struct Screen *scr) {
    struct TextAttr topaz8 = {
        (STRPTR)"topaz.font", 8, FS_NORMAL, FPF_DESIGNED
    };

    struct NewGadget ng[2];
    ULONG buttonKinds[2] = { BUTTON_KIND, BUTTON_KIND };
    ULONG relverify[] = { GA_RelVerify, TRUE, TAG_DONE };

    struct Gadget *gad1 = NULL;
    int i;

    screen = scr ? scr : LockPubScreen("Workbench");
    if (!screen) {
        printf("Failed to lock screen.\n");
        return FALSE;
    }

    visualInfo = GetVisualInfo(screen, TAG_DONE);
    if (!visualInfo) {
        printf("GetVisualInfo() failed.\n");
        UnlockPubScreen(NULL, screen);
        return FALSE;
    }

    if (!(gad1 = CreateContext(&glist))) {
        printf("CreateContext() failed.\n");
        FreeVisualInfo(visualInfo);
        UnlockPubScreen(NULL, screen);
        return FALSE;
    }

    // First gadget: Open File
    ng[0].ng_LeftEdge   = 10;
    ng[0].ng_TopEdge    = 10;
    ng[0].ng_Width      = 100;
    ng[0].ng_Height     = 16;
    ng[0].ng_GadgetText = (UBYTE *)"Open File";
    ng[0].ng_TextAttr   = &topaz8;
    ng[0].ng_GadgetID   = 1;
    ng[0].ng_Flags      = PLACETEXT_IN;
    ng[0].ng_VisualInfo = visualInfo;
    ng[0].ng_UserData   = NULL;

    // Second gadget: Plot
    ng[1].ng_LeftEdge   = 120;
    ng[1].ng_TopEdge    = 10;
    ng[1].ng_Width      = 100;
    ng[1].ng_Height     = 16;
    ng[1].ng_GadgetText = (UBYTE *)"Plot";
    ng[1].ng_TextAttr   = &topaz8;
    ng[1].ng_GadgetID   = 2;
    ng[1].ng_Flags      = PLACETEXT_IN;
    ng[1].ng_VisualInfo = visualInfo;
    ng[1].ng_UserData   = NULL;

    // Create gadgets
    for (i = 0; i < 2; i++) {
        gad1 = CreateGadgetA(buttonKinds[i], gad1, &ng[i], (struct TagItem *)relverify);
        if (!gad1) {
            printf("Failed to create gadget %d.\n", i);
            FreeGadgets(glist);
            FreeVisualInfo(visualInfo);
            UnlockPubScreen(NULL, screen);
            return FALSE;
        } else {
            printf("Gadget %d created.\n", i);
            if (i == 0) openButton = gad1;
            if (i == 1) plotButton = gad1;
        }
    }

    glist = openButton;

    // Open window
    window = OpenWindowTags(NULL,
        WA_Left, 50,
        WA_Top, 50,
        WA_Width, 250,
        WA_Height, 80,
        WA_IDCMP, IDCMP_GADGETUP | IDCMP_CLOSEWINDOW,
        WA_Flags, WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_ACTIVATE | WFLG_GIMMEZEROZERO,
        WA_Title, (ULONG)"HPGL Plotter ...by Paul Klasmann",
        WA_Gadgets, glist,
        WA_CustomScreen, screen,
        WA_DepthGadget, TRUE,
        TAG_DONE);

    if (!window) {
        printf("Failed to open window\n");
        FreeGadgets(glist);
        FreeVisualInfo(visualInfo);
        UnlockPubScreen(NULL, screen);
        return FALSE;
    }

    GT_RefreshWindow(window, NULL);
    WindowToFront(window);

    return TRUE;
}


void cleanupGUI(void) {
    if (window) CloseWindow(window);
    if (openButton) FreeGadgets(openButton);
    if (visualInfo) FreeVisualInfo(visualInfo);
    if (screen) UnlockPubScreen(NULL, screen);

    window = NULL;
    openButton = NULL;
    plotButton = NULL;
    glist = NULL;
    visualInfo = NULL;
    screen = NULL;
    if(fileReq) FreeFileRequest(fileReq);
    fileReq = NULL;
}

void runGUIEventLoop(void) {
    BOOL running = TRUE;
    struct IntuiMessage *msg;

    while (running) {
        WaitPort(window->UserPort);
        while ((msg = (struct IntuiMessage *)GetMsg(window->UserPort))) {
            switch (msg->Class) {
                case IDCMP_CLOSEWINDOW:
                    running = FALSE;
                    break;
                case IDCMP_GADGETUP: {
                    WORD gid = ((struct Gadget *)msg->IAddress)->GadgetID;
                    if (gid == 1) {
                        printf("Open File button clicked\n");
                        if(!fileReq){
                           fileReq = AllocFileRequest();
                        }
                        
                        if(fileReq && RequestFile(fileReq)){
                           strcpy(selectedFile, fileReq->fr_Drawer);
                           AddPart(selectedFile, fileReq->fr_File, sizeof(selectedFile));
                           printf("Selected file: %s\n",selectedFile);
                        } else {
                           printf("No file selected.\n");
                        }
                        
                    } else if (gid == 2) {
                        printf("Plot button clicked\n");
                        
                        if (strlen(selectedFile) == 0){
                           printf("No file selected to plot.\n");
                        } else {
                           printf("Plotting file: %s\n", selectedFile);
                           if(send_hpgl_file(selectedFile)){
                              printf("Plotting complete.\n");
                           } else {
                                printf("Plotting Failed.\n");
                           }
                         selectedFile[0] = '\0';  
                        }
                    }
                    break;
                }
            }
            ReplyMsg((struct Message *)msg);
        }
    }
}
