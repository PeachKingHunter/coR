#ifndef coRInputs_H
#define coRInputs_H
#pragma once

// Wlroot
#include "wlr/backend/libinput.h"
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_tablet_pad.h>
#include <wlr/types/wlr_tablet_tool.h>
#include <wlr/types/wlr_tablet_v2.h>

// My Lib
#include "../coRState.h"
#include "coRCursor.h"

// Lib c
#include <unistd.h>

// Functions
void newInputHandler(struct wl_listener *listener, void *data);
void inputsChangeSurfaceToFocus(struct coR_state *coRState,
                                struct wlr_surface *surface, int cursorX,
                                int cursorY);
#endif
