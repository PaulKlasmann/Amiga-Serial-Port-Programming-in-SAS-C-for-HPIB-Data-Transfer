/* main.c
 * 
 * Author: Paul Klasmann
 * Date: 08.06.2025
 *
 * Main program to setup serial IO and sending of HPGL files,
 * via a simple GUI.
 */

#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <libraries/gadtools.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/gadtools.h>

#include "gui.h"
#include "hpgl.h"
struct Screen *screen;

int main() {
    if (!init_serial()) {
        Printf("Serial setup failed\n");
        return RETURN_FAIL;
    }

    if (!initGUI(screen)) {
        Printf("GUI initialization failed\n");
        close_serial();
        return RETURN_FAIL;
    }

    runGUIEventLoop();

    cleanupGUI();
    close_serial();
    return RETURN_OK;
}