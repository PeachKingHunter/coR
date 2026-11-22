#include "coRXdgPopup.h"

#include "../coRState.h"
#include "../inputs/coRCursor.h"
#include "coRSurface.h"
#include "src/surfaces/coRLayerSurface.h"
#include "wlr/util/box.h"
#include <stdint.h>
#include <stdio.h>
#include <wayland-util.h>
#include <wlr-layer-shell-unstable-v1-protocol.h>

#include <wlr/types/wlr_xdg_shell.h>

static void commitXdgPopupHandler(struct wl_listener *listener, void *data) {
  printf("-> commitXdgPopupHandler\n");
  // Variables
  struct coR_xdg_popup *coRXdgPopup =
      wl_container_of(listener, coRXdgPopup, commitListener);
  struct coR_surface *coRSurface = (struct coR_surface *)coRXdgPopup;

  struct wlr_xdg_popup *xdgPopup = coRSurface->surfaceAbs;
  struct wlr_xdg_surface *xdgSurface = xdgPopup->base;

  // if (coRXdgTopLevel->xdgTopLevel->base->initial_commit) {
  if (!xdgSurface->initialized || xdgSurface->configured) {
    return;
  }

  printf("-> first commit XdgSurface\n");
  wlr_xdg_surface_schedule_configure(xdgSurface);

  // Variables
  struct coR_state *coRState = coRSurface->coRState;
  // struct coR_surface *focusedCoRSurface = coRState->focusedCoRSurface;
  struct coR_workspace *workspace =
      coRState->workspaces + coRState->focusedWorkspaceNum;

  // Change workspace
  coRSurface->onWorkspaceNum = coRState->focusedWorkspaceNum;
  // wlr_scene_node_reparent(surfaceGetNode(coRSurface), workspace->rootNode);
  // -> surfaceGetNode Pas redef pour popup

  printf("start P4\n");
  // Calcul usable_area (not taken by docks)
  struct wlr_box box;
  getUsableArea(coRState, workspace->currentOutput, &box);

  // Take the entire screen (exept docks)
  // surfaceSetPos(coRSurface, box.x, box.y); -> Pas def pour les popup
  // surfaceSetSize(coRSurface, box.width, box.height); -> Pas def pour les
  // popup
  wl_list_insert(&coRState->popup, &coRSurface->link);
}

static void destroyXdgPopupHandler(struct wl_listener *listener, void *data) {
  printf("-> destroy XdgTopLevel\n");
  /*
    1. Retirer de la liste dans struct coR_state
    2. Retire les listeners de leur listes
    3. Clear la mémoire utilisé
  */

  // Variables
  struct coR_xdg_popup *coRXdgPopup =
      wl_container_of(listener, coRXdgPopup, destroyListener);
  struct coR_surface *coRSurface = (struct coR_surface *)coRXdgPopup;
  // struct coR_state *coRState = coRSurface->coRState;

  // 1.
  wl_list_remove(&coRSurface->link);

  // 2.
  wl_list_remove(&coRXdgPopup->destroyListener.link);
  wl_list_remove(&coRXdgPopup->commitListener.link);

  // 3.
  free(coRXdgPopup);

  printf("<- destroy XdgPopup\n");
}

void newXdgPopupHandler(struct wl_listener *listener, void *data) {
  printf("-> obtain new xdg Popup\n");

  // struct wlr_xdg_surface *surface = data;

  /*
    1.Structure de donnée
    3.Scene for position management
    5.Listeners
  */

  // Variables
  struct wlr_xdg_popup *xdgPopup = data;
  struct coR_state *coRState =
      wl_container_of(listener, coRState, newXdgPopupListener);

  // 1.
  struct coR_xdg_popup *coRXdgPopup = calloc(1, sizeof(struct coR_xdg_popup));
  if (coRXdgPopup == NULL) {
    printf("newXdgPopupHandler -> Malloc failled\n");
    return;
  }
  struct coR_surface *coRSurface = (struct coR_surface *)coRXdgPopup;
  coRSurface->surfaceAbs = xdgPopup;
  coRSurface->coRState = coRState;
  coRSurface->posX = 0;
  coRSurface->posY = 0;
  coRSurface->type = TYPE_XDG_POPUP;

  // 3.
  struct wlr_scene_tree *topLevelSceneTree = wlr_scene_xdg_surface_create(
      coRState->workspaces[coRState->focusedWorkspaceNum].rootNode,
      xdgPopup->base);
  coRSurface->onWorkspaceNum = coRState->focusedWorkspaceNum;

  topLevelSceneTree->node.data = coRXdgPopup;
  xdgPopup->base->data = topLevelSceneTree;
  xdgPopup->base->surface->data = coRXdgPopup;
  printf("-> Popup saved\n");

  // 5.
  coRXdgPopup->commitListener.notify = commitXdgPopupHandler;
  wl_signal_add(&xdgPopup->base->surface->events.commit,
                &coRXdgPopup->commitListener);

  coRXdgPopup->destroyListener.notify = destroyXdgPopupHandler;
  wl_signal_add(&xdgPopup->events.destroy, &coRXdgPopup->destroyListener);
}
