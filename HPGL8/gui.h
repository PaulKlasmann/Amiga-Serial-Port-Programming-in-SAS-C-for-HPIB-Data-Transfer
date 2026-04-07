/* gui.h
 * 
 * Author: Paul Klasmann
 * Date: 08.06.2025
 *
 * Header for gui.c.
 */

#ifndef GUI_H
#define GUI_H

#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/gadtools.h>

extern struct Window *window;
extern struct Gadget *gadgets;
extern struct Gadget *openButton, *plotButton;

BOOL initGUI(struct Screen *screen);
void runGUIEventLoop(void);
void cleanupGUI(void);

#endif