/*
 * The two callers (ShowImage, Magnify) need set_mouse_position().
 * BWindowScreen itself is the game kit's framebuffer takeover, which
 * fbdev cannot do. That class is not declared here.
 */
#ifndef _WINDOW_SCREEN_H
#define _WINDOW_SCREEN_H

#include <SupportDefs.h>

void set_mouse_position(int32 x, int32 y);

#endif
