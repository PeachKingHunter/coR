// My lib
#include "coRConfigParser.h"
#include "coROutput.h"
#include "coRState.h"
#include "surfaces/coRLayerSurface.h"
#include "surfaces/coRXSurface.h"
#include "surfaces/coRXdgPopup.h"
#include "surfaces/coRXdgTopLevel.h"

#include "inputs/coRInputs.h"

// Input managing
#include <stdlib.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_tablet_v2.h>

// Rendering
#include <wayland-server-protocol.h>
#include <wayland-util.h>
#include <wlr/render/allocator.h>

// Compositor
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_shm.h>
#include <wlr/types/wlr_subcompositor.h>

// XWayland
#include <wlr/xwayland.h>

// Layer shell
#include <wlr/types/wlr_layer_shell_v1.h>

// Other protocoles
#include <wlr/types/wlr_cursor_shape_v1.h> // for hyprpaper cursor_shape_manager
#include <wlr/types/wlr_data_control_v1.h>
#include <wlr/types/wlr_data_device.h>
#include <wlr/types/wlr_fractional_scale_v1.h>
#include <wlr/types/wlr_linux_dmabuf_v1.h>
#include <wlr/types/wlr_linux_drm_syncobj_v1.h>
#include <wlr/types/wlr_presentation_time.h>
#include <wlr/types/wlr_primary_selection_v1.h>
#include <wlr/types/wlr_screencopy_v1.h>
#include <wlr/types/wlr_viewporter.h>
#include <wlr/types/wlr_xdg_decoration_v1.h>
#include <wlr/types/wlr_xdg_output_v1.h>

// wlroot for initialization Pattern
#include <wayland-server-core.h>
#include <wlr/backend.h>
#include <wlr/util/log.h>

// LibC
#include <unistd.h> // Forks

#define COMPOSITOR_VERSION 6
#define WM_BASE_VERSION 7 // XdgShell
#define CURSOR_SHAPE_MANAGER_V1_VERSION 2
#define LAYER_SHELL_VERSION 5
#define FRACTIONAL_SCALE_VERSION 1
#define PRESENTATION_VERSION 2
#define LINUX_DMABUF_VERSION 5

int main() {
  // More logs
  // wlr_log_init(WLR_DEBUG, NULL);

  /* Initialization Pattern
  0.Structure for server's components, listeners
  1.Create a Wayland display
  2.Create a wlroots backend (graphical)
  3.Inputs managing
    3.1.Cursor
  4.Render's main components
    4.1 Renderer
    4.2 Allocator
  5.surface managing
    5.1 Compositor & SubCompositor
    5.2 XdgTopLevel
    5.3 Scene root for surface position
      5.3.1 Cursor Rect in scene for render cursor
  6.Set up event listeners
  7.Other protocols
  8.Workspaces
  9.Start the backend
  10.Run the Wayland event loop
  11.Clear all
  */

  // 0. Main struture
  struct coR_state coRState = {0};

  // 1. Wayland display
  struct wl_display *display = wl_display_create();
  if (!display)
    exit(1);
  coRState.display = display;

  // 2. Wlroots backend
  struct wl_event_loop *eventLoop = wl_display_get_event_loop(display);

  struct wlr_backend *backend = wlr_backend_autocreate(eventLoop, NULL);
  if (!backend)
    exit(1);
  coRState.backend = backend;

  // 3. Inputs
  // coRState.session = wlr_session_create(eventLoop);
  coRState.seat = wlr_seat_create(display, "cearT0");

  //  Set capabilities
  wlr_seat_set_capabilities(coRState.seat, WL_SEAT_CAPABILITY_KEYBOARD |
                                               WL_SEAT_CAPABILITY_POINTER);

  // Tablet
  coRState.tabletManager = wlr_tablet_v2_create(display);

  //  3.1 Curseur
  coRState.cursor = wlr_cursor_create();
  coRState.outputLayout = wlr_output_layout_create(display);
  wlr_cursor_attach_output_layout(coRState.cursor, coRState.outputLayout);
  // server.cursor_mgr = wlr_xcursor_manager_create(NULL, 24); // To add

  // 4. Render components
  //  4.1 Renderer
  coRState.renderer = wlr_renderer_autocreate(backend);
  if (coRState.renderer == NULL) {
    wlr_log(WLR_ERROR, "Error: rendererCreation");
    exit(1);
  }
  wlr_renderer_init_wl_display(coRState.renderer, display);

  //  4.2 Allocator
  coRState.allocator = wlr_allocator_autocreate(backend, coRState.renderer);
  if (coRState.allocator == NULL) {
    wlr_log(WLR_ERROR, "Error: allocatorCreation");
    exit(1);
  }

  // 5. Compositor
  //  5.1 Compositor & SubCompositor
  struct wlr_compositor *compositor =
      wlr_compositor_create(display, COMPOSITOR_VERSION, coRState.renderer);
  if (compositor == NULL)
    exit(1);
  coRState.compositor = compositor;

  struct wlr_subcompositor *subCompositor = wlr_subcompositor_create(display);
  if (subCompositor == NULL)
    exit(1);

  //  5.2 XdgTopLevel & LayerSurface
  struct wlr_xdg_shell *xdgShell =
      wlr_xdg_shell_create(display, WM_BASE_VERSION);
  if (xdgShell == NULL)
    exit(1);
  wl_list_init(&coRState.popup);

  struct wlr_layer_shell_v1 *layerShell =
      wlr_layer_shell_v1_create(display, LAYER_SHELL_VERSION);
  if (layerShell == NULL)
    exit(1);
  wl_list_init(&coRState.docks);

  //  5.3 Scene root for surface position
  coRState.scene = wlr_scene_create();
  if (coRState.scene == NULL)
    exit(1);

  coRState.sceneLayout =
      wlr_scene_attach_output_layout(coRState.scene, coRState.outputLayout);
  if (coRState.sceneLayout == NULL)
    exit(1);

  //    5.3.1 Cursor Rect in scene for render cursor (temp I think)
  float color[4] = {1, 0, 0, 1};
  coRState.cursorScene =
      wlr_scene_rect_create(&coRState.scene->tree, 5, 5, color);

  // XWayland
  struct wlr_xwayland *xwayland =
      wlr_xwayland_create(display, compositor, false);
  setenv("DISPLAY", xwayland->display_name, 1);

  wlr_xwayland_set_seat(xwayland, coRState.seat);

  // 7. Other protocols
  wlr_cursor_shape_manager_v1_create(display, CURSOR_SHAPE_MANAGER_V1_VERSION);
  wlr_viewporter_create(display);
  wlr_fractional_scale_manager_v1_create(display, FRACTIONAL_SCALE_VERSION);
  wlr_presentation_create(display, backend, PRESENTATION_VERSION);

  struct wlr_linux_dmabuf_v1 *linuxDmabufV1 =
      wlr_linux_dmabuf_v1_create_with_renderer(display, LINUX_DMABUF_VERSION,
                                               coRState.renderer);
  wlr_scene_set_linux_dmabuf_v1(coRState.scene, linuxDmabufV1);

  wlr_data_device_manager_create(coRState.display);
  wlr_screencopy_manager_v1_create(display);
  wlr_xdg_output_manager_v1_create(display, coRState.outputLayout);

  // Data control manager (copy & paste)
  // struct wlr_data_control_manager_v1 *dataControlManager =
  wlr_data_control_manager_v1_create(display);
  wlr_primary_selection_v1_device_manager_create(display);

  struct wlr_xdg_decoration_manager_v1 *decoration =
      wlr_xdg_decoration_manager_v1_create(display);

  int drm_fd = wlr_renderer_get_drm_fd(coRState.renderer);
  if (drm_fd >= 0 && coRState.renderer->features.timeline &&
      coRState.backend->features.timeline) {

    wlr_linux_drm_syncobj_manager_v1_create(display, 1, drm_fd);
  }

  // 6. Listeners
  coRState.newOutputListener.notify = newOutputHandler;
  wl_signal_add(&backend->events.new_output, &coRState.newOutputListener);

  coRState.newXdgTopLevelListener.notify = newXdgTopLevelHandler;
  wl_signal_add(&xdgShell->events.new_toplevel,
                &coRState.newXdgTopLevelListener);

  coRState.newXdgPopupListener.notify = newXdgPopupHandler;
  wl_signal_add(&xdgShell->events.new_popup, &coRState.newXdgPopupListener);

  coRState.newInputListener.notify = newInputHandler;
  wl_signal_add(&backend->events.new_input, &coRState.newInputListener);

  coRState.cursorButtonListener.notify = cursorButtonHandler;
  wl_signal_add(&coRState.cursor->events.button,
                &coRState.cursorButtonListener);

  coRState.cursorMotionListener.notify = cursorMotionHandler;
  wl_signal_add(&coRState.cursor->events.motion,
                &coRState.cursorMotionListener);

  coRState.cursorMotionAbsoluteListener.notify = cursorMotionAbsoluteHandler;
  wl_signal_add(&coRState.cursor->events.motion_absolute,
                &coRState.cursorMotionAbsoluteListener);
  coRState.cursorAxisListener.notify = cursorAxisHandler;
  wl_signal_add(&coRState.cursor->events.axis, &coRState.cursorAxisListener);

  coRState.newLayerSurfaceListener.notify = newLayerSurfaceHandler;
  wl_signal_add(&layerShell->events.new_surface,
                &coRState.newLayerSurfaceListener);

  coRState.xwaylandReadyListener.notify = xwaylandReadyHandler;
  wl_signal_add(&xwayland->events.ready, &coRState.xwaylandReadyListener);

  coRState.xwaylandNewSurfaceListener.notify = xwaylandNewSurfaceHandler;
  wl_signal_add(&xwayland->events.new_surface,
                &coRState.xwaylandNewSurfaceListener);

  coRState.newDecorationListener.notify = newDecorationHandler;
  wl_signal_add(&decoration->events.new_toplevel_decoration,
                &coRState.newDecorationListener);

  // coRState.newDataControlManagerListener.notify =
  // newDataControlManagerHandler;
  // wl_signal_add(&dataControlManager->events.new_device,
  //               &coRState.newDataControlManagerListener);

  coRState.setSelectionListener.notify = setSelectionHandler;
  wl_signal_add(&coRState.seat->events.request_set_selection,
                &coRState.setSelectionListener);

  coRState.setPrimarySelectionListener.notify = setPrimarySelectionHandler;
  wl_signal_add(&coRState.seat->events.request_set_primary_selection,
                &coRState.setPrimarySelectionListener);

  // 8. Workspaces's structure initialisation
  coRState.focusedWorkspaceNum = 0;
  for (int i = 0; i < NB_WORKSPACE; i++) {
    struct coR_workspace *workspace = coRState.workspaces + i;

    wl_list_init(&workspace->xdgTopLevels);
    workspace->currentOutput = NULL;
    // workspace->posX = 2000 * i;
    workspace->posX = 19204564; // Temp
    workspace->posY = 0;
    workspace->rootNode = wlr_scene_tree_create(&coRState.scene->tree);
    if (workspace->rootNode == NULL)
      exit(1);
    wlr_scene_node_place_below(&workspace->rootNode->node,
                               &coRState.cursorScene->node);
    wlr_scene_node_set_position(&workspace->rootNode->node, workspace->posX,
                                workspace->posY);
  }
  // outputs list
  wl_list_init(&coRState.outputs);

  // 9. Backend & Socket for get apps
  const char *socket = wl_display_add_socket_auto(coRState.display);
  if (!socket) {
    exit(1);
  }

  // Environement variable
  setenv("WAYLAND_DISPLAY", socket, true);
  wlr_log(WLR_INFO, "Running Wayland compositor on WAYLAND_DISPLAY=%s", socket);

  // User configuration
  wl_list_init(&coRState.commands);
  coRState.scrollPower = 1;

  runConfig(&coRState);

  wlr_backend_start(backend);

  // 10. Launch the compositor
  wl_display_run(display);

  // 11. Clear all
  wl_list_remove(&coRState.newOutputListener.link);
  wl_list_remove(&coRState.newXdgTopLevelListener.link);
  wl_list_remove(&coRState.newInputListener.link);
  wl_list_remove(&coRState.cursorButtonListener.link);
  wl_list_remove(&coRState.cursorMotionListener.link);
  wl_list_remove(&coRState.cursorMotionAbsoluteListener.link);
  wl_list_remove(&coRState.newLayerSurfaceListener.link);

  wlr_xwayland_destroy(xwayland);
  wlr_scene_node_destroy(&coRState.scene->tree.node);
  wlr_allocator_destroy(coRState.allocator);
  wlr_renderer_destroy(coRState.renderer);
  wlr_cursor_destroy(coRState.cursor);
  wlr_seat_destroy(coRState.seat);
  // wlr_session_destroy(coRState.session);
  wlr_backend_destroy(backend);
  wl_display_destroy(display);
  exit(1);
}

/* TODO:
   --- ACTUELLEMENT ---
   - Selection de surface avec clavier (décaler le focus sur les surfaces
   adjacentes)
   - Changer une surface de workspace avec un racourci clavier
   - Si fenêtre change de workspace sur un vide -> ignore les layerSurfaces

   --- Bug ---
   - Crash si aucun écran

   --- Manquant ---
   - Position de départ des popups
   - Le keep focus des layerSuface n'est pas implémenté (ex sur l'appLauncher)
   - LayerSurface in Background no focus ?? LayerSurface request focus ??
   - Tablet device input: Should have the tablet implementation (pressure,...) in
   addition for application that recognize it. And the tablet pad and other button
   on it

   - Touch device input
   - Popup for x11 apps

   --- Fonctionnalité ---
   - Raccourci PERSONALISER pour Resize les fenêtres


   --- Plus tard ---
   - Séparer la partie type de compositeur (position des fenêtre,...)
   - Plus de position mais un arbre avec des pourcentage de la fenêtre
   - Configuration en lua c'est mieux que avec mon parser actuel
   - Configurer par workspace (scroll vertical/horizontal/Aucun)
   - Ouverture automatique d'appli sur des workspace (en PAUSE quand pas dessus ou se ferme selon la config)

   - Être heureux (｡◕‿‿◕｡)
*/
