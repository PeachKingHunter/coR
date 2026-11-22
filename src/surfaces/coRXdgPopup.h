#ifndef CoRXdgPopup_H
#define CoRXdgPopup_H

#include "coRSurface.h"

#include <stddef.h>
#include <wayland-util.h>

// wlroot
#include <wayland-util.h>
#include <wlr/types/wlr_xdg_shell.h>

#define TYPE_XDG_TOPLEVEL 0

// Struture
struct coR_xdg_popup {
  struct coR_surface coRSurface;

  // Listeners
  struct wl_listener mapListener;
  struct wl_listener unMapListener;
  struct wl_listener destroyListener;
  struct wl_listener commitListener;
};

// Methods
void newXdgPopupHandler(struct wl_listener *listener, void *data);

#endif
