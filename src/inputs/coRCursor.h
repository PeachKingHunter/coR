#ifndef CoRCursor_H
#define CoRCursor_H
#pragma once

// Wlroot
#include "wlr/backend/libinput.h"
#include <wayland-util.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_xdg_shell.h>

// My Lib
#include "../coRState.h"
#include "../surfaces/coRSurface.h"

// Structure
struct coR_pointer_input {
  struct wlr_input_device *inputDevice;
  struct coR_state *coRState;

  // Listeners
  struct wl_listener buttonListener;
  struct wl_listener motionListener;
  struct wl_listener motionAbsoluteListener;
  struct wl_listener axisListener;
};

// Functions

// Listeners Handlers
void cursorButtonHandler(struct wl_listener *listener, void *data);
void cursorMotionHandler(struct wl_listener *listener, void *data);
void cursorMotionAbsoluteHandler(struct wl_listener *listener, void *data);
void cursorAxisHandler(struct wl_listener *listener, void *data);
// ---------

// Functions for managing cursor
struct wlr_surface *getSurfaceBelowCursor(struct coR_state *coRState,
                                          double *sX, double *sY);
void moveCursorTo(struct coR_state *coRState, float posX, float posY);
// ---------

// Used in the .c I think -> can be remove from the .h
// Just reset the movingTopLevel and replace it at it's place
void resetMovingTopLevel(struct coR_state *coRState);
// Desable the resize
void resetResizingTopLevel();
void startResizingSurface(struct coR_state *coRState,
                          struct coR_surface *newResizingSurface);
void stopResizingSurface();
// ---------

#endif
