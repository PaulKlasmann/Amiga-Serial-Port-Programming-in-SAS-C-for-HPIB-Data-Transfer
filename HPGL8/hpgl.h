/* hpgl.h
 * 
 * Author: Paul Klasmann
 * Date: 08.06.2025
 *
 * Header for hpgl.c.
 */

#ifndef HPGL_H
#define HPGL_H

#include <exec/types.h>

BOOL init_serial(void);
void close_serial(void);
BOOL send_hpgl_file(char *filename);
BOOL send_hpgl(const char *cmd);

#endif