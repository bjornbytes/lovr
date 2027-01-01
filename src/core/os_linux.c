#include "os.h"
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <pwd.h>
#include <sys/mman.h>

#ifdef LOVR_USE_GLFW
#include "os_glfw.h"
#else
#include <dlfcn.h>
#include <errno.h>

#define MIN(x, y) (x < y ? x : y)

struct wl_array;
struct wl_interface;

static struct wl_proxy* (*wl_proxy_marshal_flags)(struct wl_proxy*, uint32_t, const struct wl_interface*, uint32_t, uint32_t, ...);
static void (*wl_proxy_destroy)(struct wl_proxy*);
static int (*wl_proxy_add_listener)(struct wl_proxy*, void (**)(void), void*);
static void (*wl_proxy_set_user_data)(struct wl_proxy*, void*);
static void* (*wl_proxy_get_user_data)(struct wl_proxy*);
static uint32_t (*wl_proxy_get_version)(struct wl_proxy*);
static struct wl_display* (*wl_display_connect)(const char*);
static void (*wl_display_disconnect)(struct wl_display*);
static int (*wl_display_dispatch_timeout)(struct wl_display*, const struct timespec*);
static int (*wl_display_dispatch_pending)(struct wl_display*);
static int (*wl_display_get_error)(struct wl_display*);
static int (*wl_display_roundtrip)(struct wl_display*);
static int (*wl_display_prepare_read)(struct wl_display*);

#define WAYLAND_CLIENT_H
#define WL_MARSHAL_FLAG_DESTROY (1 << 0)
#include "wayland/wayland.h"
#include "wayland/xdg-shell.h"
#include "wayland/viewporter.h"
#include "wayland/fractional-scale-v1.h"
#include "wayland/pointer-constraints-unstable-v1.h"
#include "wayland/relative-pointer-unstable-v1.h"
#include "wayland/cursor-shape-v1.h"
#include "wayland/xdg-decoration-unstable-v1.h"
#include <wayland-client-protocol.h>

#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-compose.h>
#include <linux/input.h>

static struct {
  uint32_t (*keysym_to_utf32)(xkb_keysym_t keysym);
  struct xkb_context* (*context_new)(enum xkb_context_flags flags);
  void (*context_unref)(struct xkb_context* context);
  struct xkb_keymap* (*keymap_new_from_buffer)(struct xkb_context* context, const char* buffer, size_t length, enum xkb_keymap_format, enum xkb_keymap_compile_flags flags);
  void (*keymap_unref)(struct xkb_keymap* keymap);
  struct xkb_state* (*state_new)(struct xkb_keymap* keymap);
  void (*state_unref)(struct xkb_state* state);
  void (*state_update_mask)(struct xkb_state* state, xkb_mod_mask_t depressed, xkb_mod_mask_t latched, xkb_mod_mask_t locked, xkb_layout_index_t depressedLayout, xkb_layout_index_t latched_layout, xkb_layout_index_t lockedLayout);
  uint32_t (*state_key_get_utf32)(struct xkb_state* state, xkb_keycode_t key);
  uint32_t (*state_key_get_one_sym)(struct xkb_state* state, xkb_keycode_t key);
  struct xkb_compose_table* (*compose_table_new_from_locale)(struct xkb_context* context, const char* locale, enum xkb_compose_compile_flags flags);
  void (*compose_table_unref)(struct xkb_compose_table* table);
  struct xkb_compose_state* (*compose_state_new)(struct xkb_compose_table* table, enum xkb_compose_state_flags flags);
  void (*compose_state_unref)(struct xkb_compose_state* state);
  enum xkb_compose_feed_result (*compose_state_feed)(struct xkb_compose_state* state, xkb_keysym_t keysym);
  void (*compose_state_reset)(struct xkb_compose_state* state);
  enum xkb_compose_status (*compose_state_get_status)(struct xkb_compose_state* state);
  xkb_keysym_t (*compose_state_get_one_sym)(struct xkb_compose_state* state);
} xkb;

static struct {
  void* wayland;
  void* xkbcommon;
  struct wl_display* display;
  struct wl_registry* registry;
  struct wl_compositor* compositor;
  struct wl_surface* surface;
  struct xdg_wm_base* xdgBase;
  struct xdg_surface* xdgSurface;
  struct xdg_toplevel* window;
  struct wp_viewporter* viewporter;
  struct wp_viewport* viewport;
  struct zxdg_decoration_manager_v1* decorationManager;
  struct zxdg_toplevel_decoration_v1* decoration;
  struct wp_fractional_scale_manager_v1* scaleManager;
  struct wp_fractional_scale_v1* scaler;
  struct wp_cursor_shape_manager_v1* cursorShapeManager;
  struct wp_cursor_shape_device_v1* cursorShaper;
  struct zwp_relative_pointer_manager_v1* relativePointerManager;
  struct zwp_pointer_constraints_v1* constrainer;
  struct zwp_relative_pointer_v1* relativePointer;
  struct zwp_locked_pointer_v1* lockedPointer;
  struct wl_data_device_manager* dataDeviceManager;
  struct wl_data_device* dataDevice;
  struct wl_data_source* dataSource;
  struct wl_data_offer* selectionOffer;
  struct wl_data_offer* dragOffer;
  struct wl_seat* seat;
  struct wl_pointer* pointer;
  struct wl_surface* pointerSurface;
  struct wl_keyboard* keyboard;
  struct xkb_context* xkb;
  struct xkb_keymap* keymap;
  struct xkb_state* keystate;
  struct xkb_compose_table* composeTable;
  struct xkb_compose_state* compose;
  uint32_t pointerEnterSerial;
  uint32_t keyboardEnterSerial;
  fn_event* callback;
  uint32_t width;
  uint32_t height;
  float density;
  bool fullscreen;
  bool visible;
  bool hovered;
  bool focused;
  double mouseX;
  double mouseY;
  double relativeMouseX;
  double relativeMouseY;
  os_mouse_mode mouseMode;
  char* clipboard;
} state;
#endif

bool os_init(void) {
  return true;
}

void os_destroy(void) {
#ifdef LOVR_USE_GLFW
  glfwTerminate();
#else
  free(state.clipboard);
  if (state.compose) xkb.compose_state_unref(state.compose);
  if (state.composeTable) xkb.compose_table_unref(state.composeTable);
  if (state.keystate) xkb.state_unref(state.keystate);
  if (state.keymap) xkb.keymap_unref(state.keymap);
  if (state.xkb) xkb.context_unref(state.xkb);
  if (state.keyboard) wl_keyboard_release(state.keyboard);
  if (state.pointer) wl_pointer_release(state.pointer);
  if (state.seat) wl_seat_destroy(state.seat);
  if (state.dragOffer) wl_data_offer_destroy(state.dragOffer);
  if (state.selectionOffer) wl_data_offer_destroy(state.selectionOffer);
  if (state.dataSource) wl_data_source_destroy(state.dataSource);
  if (state.dataDevice) wl_data_device_release(state.dataDevice);
  if (state.dataDeviceManager) wl_data_device_manager_destroy(state.dataDeviceManager);
  if (state.lockedPointer) zwp_locked_pointer_v1_destroy(state.lockedPointer);
  if (state.relativePointer) zwp_relative_pointer_v1_destroy(state.relativePointer);
  if (state.constrainer) zwp_pointer_constraints_v1_destroy(state.constrainer);
  if (state.relativePointerManager) zwp_relative_pointer_manager_v1_destroy(state.relativePointerManager);
  if (state.cursorShaper) wp_cursor_shape_device_v1_destroy(state.cursorShaper);
  if (state.cursorShapeManager) wp_cursor_shape_manager_v1_destroy(state.cursorShapeManager);
  if (state.scaler) wp_fractional_scale_v1_destroy(state.scaler);
  if (state.scaleManager) wp_fractional_scale_manager_v1_destroy(state.scaleManager);
  if (state.decoration) zxdg_toplevel_decoration_v1_destroy(state.decoration);
  if (state.decorationManager) zxdg_decoration_manager_v1_destroy(state.decorationManager);
  if (state.viewport) wp_viewport_destroy(state.viewport);
  if (state.viewporter) wp_viewporter_destroy(state.viewporter);
  if (state.window) xdg_toplevel_destroy(state.window);
  if (state.xdgSurface) xdg_surface_destroy(state.xdgSurface);
  if (state.xdgBase) xdg_wm_base_destroy(state.xdgBase);
  if (state.surface) wl_surface_destroy(state.surface);
  if (state.compositor) wl_compositor_release(state.compositor);
  if (state.registry) wl_registry_destroy(state.registry);
  if (state.display) wl_display_disconnect(state.display);
  if (state.xkbcommon) dlclose(state.xkbcommon);
  if (state.wayland) dlclose(state.wayland);
  memset(&state, 0, sizeof(state));
#endif
}

const char* os_get_name(void) {
  return "Linux";
}

uint32_t os_get_core_count(void) {
  return sysconf(_SC_NPROCESSORS_ONLN);
}

void os_open_console(void) {
  //
}

double os_get_time(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double) t.tv_sec + (t.tv_nsec / (double) 1e9);
}

void os_sleep(double seconds) {
  seconds += .5e-9;
  struct timespec t;
  t.tv_sec = seconds;
  t.tv_nsec = (seconds - t.tv_sec) * 1e9;
  while (nanosleep(&t, &t));
}

bool os_has_permission(os_permission permission) {
  return true;
}

void os_request_permission(os_permission permission) {
  //
}

void os_thread_attach(void) {
  //
}

void os_thread_detach(void) {
  //
}

void os_thread_set_name(const char* name) {
#if defined(__linux__) && defined(_GNU_SOURCE)
  pthread_setname_np(pthread_self(), name);
#endif
}

#ifndef LOVR_USE_GLFW

// wl_data_source

static void wl_data_source_target(void* data, struct wl_data_source* source, const char* mime) {
  //
}

static void wl_data_source_send(void* ctx, struct wl_data_source* source, const char* mime, int32_t fd) {
  if (source != state.dataSource || !state.clipboard || strcmp(mime, "text/plain")) {
    close(fd);
    return;
  }

  char* data = state.clipboard;
  size_t length = strlen(data);

  while (length > 0) {
    ssize_t result = write(fd, data, length);

    if (result == -1) {
      break;
    }

    data += result;
    length -= result;
  }

  close(fd);
}

static void wl_data_source_cancelled(void* data, struct wl_data_source* source) {
  wl_data_source_destroy(state.dataSource);
  if (source == state.dataSource) {
    free(state.clipboard);
    state.clipboard = NULL;
    state.dataSource = NULL;
  }
}

static const struct wl_data_source_listener wl_data_source_listener = {
  .target = wl_data_source_target,
  .send = wl_data_source_send,
  .cancelled = wl_data_source_cancelled
};

// wl_data_offer

enum {
  DATA_TEXT = (1 << 0),
  DATA_FILE = (1 << 1)
};

static char* readOffer(struct wl_data_offer* offer, const char* mime) {
  int fds[2];
  if (pipe(fds) == -1) {
    return NULL;
  }

  wl_data_offer_receive(offer, mime, fds[1]);
  wl_display_roundtrip(state.display);
  close(fds[1]);

  size_t length = 0;
  size_t size = 1024;
  char* string = malloc(size);
  if (!string) goto fail;

  for (;;) {
    if (length + 1 >= size) {
      size *= 2;
      char* s = size ? realloc(string, size) : NULL;
      if (!s) goto fail;
      string = s;
    }

    ssize_t result = read(fds[0], string + length, size - length - 1);

    if (result == 0) {
      break;
    } else if (result > 0) {
      length += result;
    } else if (errno != EINTR) {
      goto fail;
    }
  }

  close(fds[0]);
  string[length] = '\0';
  return string;
fail:
  close(fds[0]);
  free(string);
  return NULL;
}

static void wl_data_offer_offer(void* data, struct wl_data_offer* offer, const char* mime) {
  uintptr_t flags = (uintptr_t) wl_data_offer_get_user_data(offer);

  if (!strcmp(mime, "text/plain")) {
    flags |= DATA_TEXT;
  } else if (!strcmp(mime, "text/uri-list")) {
    flags |= DATA_FILE;
  } else {
    return;
  }

  wl_data_offer_set_user_data(offer, (void*) (uintptr_t) flags);
}

static void wl_data_offer_source_actions(void* data, struct wl_data_offer* offer, uint32_t actions) {
  //
}

static void wl_data_offer_action(void* data, struct wl_data_offer* offer, uint32_t action) {
  //
}

static const struct wl_data_offer_listener wl_data_offer_listener = {
  .offer = wl_data_offer_offer,
  .source_actions = wl_data_offer_source_actions,
  .action = wl_data_offer_action
};

// wl_data_device

static void wl_data_device_data_offer(void* data, struct wl_data_device* device, struct wl_data_offer* offer) {
  wl_data_offer_add_listener(offer, &wl_data_offer_listener, (void*) (uintptr_t) 0);
}

static void wl_data_device_enter(void* data, struct wl_data_device* device, uint32_t serial, struct wl_surface* surface, wl_fixed_t x, wl_fixed_t y, struct wl_data_offer* offer) {
  if (state.dragOffer) {
    wl_data_offer_destroy(state.dragOffer);
    state.dragOffer = NULL;
  }

  uint32_t flags = (uint32_t) (uintptr_t) wl_data_offer_get_user_data(offer);

  if (flags & DATA_FILE) {
    state.dragOffer = offer;
    wl_data_offer_accept(offer, serial, "text/uri-list");
  } else {
    wl_data_offer_accept(offer, serial, NULL);
    wl_data_offer_destroy(offer);
  }
}

static void wl_data_device_leave(void* data, struct wl_data_device* device) {
  if (state.dragOffer) {
    wl_data_offer_destroy(state.dragOffer);
    state.dragOffer = NULL;
  }
}

static void wl_data_device_motion(void* data, struct wl_data_device* device, uint32_t time, wl_fixed_t x, wl_fixed_t y) {
  //
}

static void wl_data_device_drop(void* ctx, struct wl_data_device* device) {
  if (!state.dragOffer) {
    return;
  }

  char* string = readOffer(state.dragOffer, "text/uri-list");
  const char* prefix = "file://";
  char* line = string;

  while (line && *line) {
    if (line[0] == '#') {
      char* cr = strchr(line, '\r');
      if (!cr || cr[1] != '\n') break;
      line = cr + 2;
      continue;
    }

    if (!strncmp(line, prefix, strlen(prefix))) {
      line += strlen(prefix);
    }

    char* cr = strchr(line, '\r');

    if (cr) *cr = '\0';
    state.callback(&(os_event) { .type = OS_EVENT_FILE_DROP, .path = line });
    if (cr) *cr = '\r';

    if (!cr || cr[1] != '\n') break;
    line = cr + 2;
  }

  free(string);
}

static void wl_data_device_selection(void* data, struct wl_data_device* device, struct wl_data_offer* offer) {
  if (state.selectionOffer) {
    wl_data_offer_destroy(state.selectionOffer);
    state.selectionOffer = NULL;
  }

  if (!offer) {
    return;
  }

  uint32_t flags = (uint32_t) (uintptr_t) wl_data_offer_get_user_data(offer);

  if (flags & DATA_TEXT) {
    state.selectionOffer = offer;
  } else {
    wl_data_offer_destroy(offer);
  }
}

static const struct wl_data_device_listener wl_data_device_listener = {
  .data_offer = wl_data_device_data_offer,
  .enter = wl_data_device_enter,
  .leave = wl_data_device_leave,
  .motion = wl_data_device_motion,
  .drop = wl_data_device_drop,
  .selection = wl_data_device_selection
};

const char* os_get_clipboard_text(void) {
  if (state.dataSource) {
    return state.clipboard;
  }

  if (!state.selectionOffer) {
    return NULL;
  }

  free(state.clipboard);
  state.clipboard = readOffer(state.selectionOffer, "text/plain");
  return state.clipboard;
}

void os_set_clipboard_text(const char* text) {
  if (!state.dataDevice) return;

  if (state.clipboard) {
    free(state.clipboard);
    state.clipboard = NULL;
  }

  if (state.dataSource) {
    wl_data_source_destroy(state.dataSource);
    state.dataSource = NULL;
  }

  size_t length = strlen(text);
  state.clipboard = malloc(length + 1);
  if (!state.clipboard) return;

  memcpy(state.clipboard, text, length + 1);

  state.dataSource = wl_data_device_manager_create_data_source(state.dataDeviceManager);
  wl_data_source_add_listener(state.dataSource, &wl_data_source_listener, NULL);
  wl_data_source_offer(state.dataSource, "text/plain");
  wl_data_device_set_selection(state.dataDevice, state.dataSource, state.keyboardEnterSerial);
}

void os_on_event(fn_event* callback) {
  state.callback = callback;
}

void os_poll_events(double wait) {
  if (!state.display) return;

  struct timespec t, *timeout = &t;
  if (wait < 0. || isinf(wait)) {
    timeout = NULL;
  } else if (wait == 0.) {
    memset(&t, 0, sizeof(t));
  } else {
    double seconds;
    t.tv_nsec = (time_t) (modf(wait, &seconds) * 1e9 + .5);
    t.tv_sec = (time_t) seconds;
  }

  wl_display_dispatch_pending(state.display);
  wl_display_dispatch_timeout(state.display, timeout);
}

// xdg_wm_base

static void xdg_wm_base_ping(void* data, struct xdg_wm_base* base, uint32_t serial) {
  xdg_wm_base_pong(state.xdgBase, serial);
}

static const struct xdg_wm_base_listener xdg_wm_base_listener = {
  .ping = xdg_wm_base_ping
};

// zwp_relative_pointer_v1

static void zwp_relative_pointer_v1_relative_motion(void* data, struct zwp_relative_pointer_v1* relativePointer, uint32_t timehi, uint32_t timelo, wl_fixed_t dx, wl_fixed_t dy, wl_fixed_t dxRaw, wl_fixed_t dyRaw) {
  state.relativeMouseX += wl_fixed_to_double(dxRaw);
  state.relativeMouseY += wl_fixed_to_double(dyRaw);
  state.callback(&(os_event) {
    .type = OS_EVENT_MOUSE_MOVE,
    .x = state.relativeMouseX,
    .y = state.relativeMouseY
  });
}

static const struct zwp_relative_pointer_v1_listener zwp_relative_pointer_v1_listener = {
  .relative_motion = zwp_relative_pointer_v1_relative_motion
};

// wl_pointer

static void updateCursor() {
  if (!state.pointer || state.pointerSurface != state.surface) {
    return;
  }

  if (state.mouseMode == OS_MOUSE_NORMAL && state.lockedPointer) {
    zwp_relative_pointer_v1_destroy(state.relativePointer);
    zwp_locked_pointer_v1_destroy(state.lockedPointer);
    state.relativePointer = NULL;
    state.lockedPointer = NULL;
  } else if (state.mouseMode == OS_MOUSE_RELATIVE && !state.lockedPointer && state.constrainer && state.relativePointerManager) {
    state.relativePointer = zwp_relative_pointer_manager_v1_get_relative_pointer(state.relativePointerManager, state.pointer);
    zwp_relative_pointer_v1_add_listener(state.relativePointer, &zwp_relative_pointer_v1_listener, NULL);
    state.lockedPointer = zwp_pointer_constraints_v1_lock_pointer(state.constrainer, state.surface, state.pointer, NULL, ZWP_POINTER_CONSTRAINTS_V1_LIFETIME_ONESHOT);
    state.relativeMouseX = state.mouseX;
    state.relativeMouseY = state.mouseY;
  }

  if (state.cursorShapeManager && !state.cursorShaper) {
    state.cursorShaper = wp_cursor_shape_manager_v1_get_pointer(state.cursorShapeManager, state.pointer);
  }

  if (state.cursorShaper) {
    if (state.lockedPointer) {
      wl_pointer_set_cursor(state.pointer, state.pointerEnterSerial, NULL, 0, 0);
    } else {
      wp_cursor_shape_device_v1_set_shape(state.cursorShaper, state.pointerEnterSerial, WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_DEFAULT);
    }
  }
}

static void wl_pointer_enter(void* data, struct wl_pointer* pointer, uint32_t serial, struct wl_surface* surface, wl_fixed_t x, wl_fixed_t y) {
  state.pointerSurface = surface;
  if (surface == state.surface) {
    state.hovered = true;
    state.pointerEnterSerial = serial;
    state.mouseX = wl_fixed_to_double(x);
    state.mouseY = wl_fixed_to_double(y);
    state.callback(&(os_event) { .type = OS_EVENT_HOVER, .hovered = true });
    updateCursor();
  }
}

static void wl_pointer_leave(void* data, struct wl_pointer* pointer, uint32_t serial, struct wl_surface* surface) {
  if (state.pointerSurface == state.surface) {
    state.hovered = false;
    state.callback(&(os_event) { .type = OS_EVENT_HOVER, .hovered = false });
    state.pointerSurface = NULL;
  }
}

static void wl_pointer_motion(void* data, struct wl_pointer* pointer, uint32_t time, wl_fixed_t x, wl_fixed_t y) {
  if (state.pointerSurface == state.surface) {
    state.mouseX = wl_fixed_to_double(x);
    state.mouseY = wl_fixed_to_double(y);
    state.callback(&(os_event) { .type = OS_EVENT_MOUSE_MOVE, .x = state.mouseX, .y = state.mouseY });
  }
}

static void wl_pointer_button(void* data, struct wl_pointer* pointer, uint32_t serial, uint32_t time, uint32_t button, uint32_t buttonState) {
  state.callback(&(os_event) {
    .type = buttonState == WL_POINTER_BUTTON_STATE_PRESSED ? OS_EVENT_MOUSE_DOWN : OS_EVENT_MOUSE_UP,
    .button = button - 0x110
  });
}

static void wl_pointer_axis(void* data, struct wl_pointer* pointer, uint32_t time, uint32_t axis, wl_fixed_t value) {
  state.callback(&(os_event) {
    .type = OS_EVENT_MOUSE_SCROLL,
    .x = axis == WL_POINTER_AXIS_HORIZONTAL_SCROLL ? wl_fixed_to_double(value) : 0.,
    .y = axis == WL_POINTER_AXIS_VERTICAL_SCROLL ? -wl_fixed_to_double(value) : 0.
  });
}

static void wl_pointer_frame(void* data, struct wl_pointer* pointer) {
  //
}

static void wl_pointer_axis_source(void* data, struct wl_pointer* pointer, uint32_t axis_source) {
  //
}

static void wl_pointer_axis_stop(void* data, struct wl_pointer* pointer, uint32_t time, uint32_t axis) {
  //
}

static void wl_pointer_axis_discrete(void* data, struct wl_pointer* pointer, uint32_t axis, int32_t discrete) {
  //
}

static void wl_pointer_axis_value120(void* data, struct wl_pointer* pointer, uint32_t axis, int32_t value120) {
  //
}

static void wl_pointer_axis_relative_direction(void* data, struct wl_pointer* pointer, uint32_t axis, uint32_t direction) {
  //
}

static void wl_pointer_warp(void* data, struct wl_pointer* pointer, wl_fixed_t x, wl_fixed_t y) {
  //
}

static struct wl_pointer_listener wl_pointer_listener = {
  .enter = wl_pointer_enter,
  .leave = wl_pointer_leave,
  .motion = wl_pointer_motion,
  .button = wl_pointer_button,
  .axis = wl_pointer_axis,
  .frame = wl_pointer_frame,
  .axis_source = wl_pointer_axis_source,
  .axis_stop = wl_pointer_axis_stop,
  .axis_value120 = wl_pointer_axis_value120,
  .axis_relative_direction = wl_pointer_axis_relative_direction,
  .warp = wl_pointer_warp
};

// wl_keyboard

static void wl_keyboard_keymap(void* ctx, struct wl_keyboard* keyboard, uint32_t format, int32_t fd, uint32_t size) {
  if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1) return;

  char* data = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
  if (data == MAP_FAILED) return;

  xkb.keymap_unref(state.keymap);
  xkb.state_unref(state.keystate);

  state.keymap = xkb.keymap_new_from_buffer(state.xkb, data, size, XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
  state.keystate = xkb.state_new(state.keymap);
  munmap(data, size);
  close(fd);
}

static void wl_keyboard_enter(void* data, struct wl_keyboard* keyboard, uint32_t serial, struct wl_surface* surface, struct wl_array* keys) {
  if (surface == state.surface && !state.focused) {
    state.focused = true;
    state.keyboardEnterSerial = serial;
    state.callback(&(os_event) { .type = OS_EVENT_FOCUS, .focused = true });
  }
}

static void wl_keyboard_leave(void* data, struct wl_keyboard* keyboard, uint32_t serial, struct wl_surface* surface) {
  if (surface == state.surface && state.focused) {
    state.focused = false;
    state.callback(&(os_event) { .type = OS_EVENT_FOCUS, .focused = false });
    xkb.compose_state_reset(state.compose);
  }
}

static void wl_keyboard_key(void* data, struct wl_keyboard* keyboard, uint32_t serial, uint32_t time, uint32_t scancode, uint32_t keyState) {
  os_key key;
  switch (scancode) {
    case KEY_ESC: key = OS_KEY_ESCAPE; break;
    case KEY_1: key = OS_KEY_1; break;
    case KEY_2: key = OS_KEY_2; break;
    case KEY_3: key = OS_KEY_3; break;
    case KEY_4: key = OS_KEY_4; break;
    case KEY_5: key = OS_KEY_5; break;
    case KEY_6: key = OS_KEY_6; break;
    case KEY_7: key = OS_KEY_7; break;
    case KEY_8: key = OS_KEY_8; break;
    case KEY_9: key = OS_KEY_9; break;
    case KEY_0: key = OS_KEY_0; break;
    case KEY_MINUS: key = OS_KEY_MINUS; break;
    case KEY_EQUAL: key = OS_KEY_EQUALS; break;
    case KEY_BACKSPACE: key = OS_KEY_BACKSPACE; break;
    case KEY_TAB: key = OS_KEY_TAB; break;
    case KEY_Q: key = OS_KEY_Q; break;
    case KEY_W: key = OS_KEY_W; break;
    case KEY_E: key = OS_KEY_E; break;
    case KEY_R: key = OS_KEY_R; break;
    case KEY_T: key = OS_KEY_T; break;
    case KEY_Y: key = OS_KEY_Y; break;
    case KEY_U: key = OS_KEY_U; break;
    case KEY_I: key = OS_KEY_I; break;
    case KEY_O: key = OS_KEY_O; break;
    case KEY_P: key = OS_KEY_P; break;
    case KEY_LEFTBRACE: key = OS_KEY_LEFT_BRACKET; break;
    case KEY_RIGHTBRACE: key = OS_KEY_RIGHT_BRACKET; break;
    case KEY_ENTER: key = OS_KEY_ENTER; break;
    case KEY_LEFTCTRL: key = OS_KEY_LEFT_CONTROL; break;
    case KEY_A: key = OS_KEY_A; break;
    case KEY_S: key = OS_KEY_S; break;
    case KEY_D: key = OS_KEY_D; break;
    case KEY_F: key = OS_KEY_F; break;
    case KEY_G: key = OS_KEY_G; break;
    case KEY_H: key = OS_KEY_H; break;
    case KEY_J: key = OS_KEY_J; break;
    case KEY_K: key = OS_KEY_K; break;
    case KEY_L: key = OS_KEY_L; break;
    case KEY_SEMICOLON: key = OS_KEY_SEMICOLON; break;
    case KEY_APOSTROPHE: key = OS_KEY_APOSTROPHE; break;
    case KEY_GRAVE: key = OS_KEY_BACKTICK; break;
    case KEY_LEFTSHIFT: key = OS_KEY_LEFT_SHIFT; break;
    case KEY_BACKSLASH: key = OS_KEY_BACKSLASH; break;
    case KEY_Z: key = OS_KEY_Z; break;
    case KEY_X: key = OS_KEY_X; break;
    case KEY_C: key = OS_KEY_C; break;
    case KEY_V: key = OS_KEY_V; break;
    case KEY_B: key = OS_KEY_B; break;
    case KEY_N: key = OS_KEY_N; break;
    case KEY_M: key = OS_KEY_M; break;
    case KEY_COMMA: key = OS_KEY_COMMA; break;
    case KEY_DOT: key = OS_KEY_PERIOD; break;
    case KEY_SLASH: key = OS_KEY_SLASH; break;
    case KEY_RIGHTSHIFT: key = OS_KEY_RIGHT_SHIFT; break;
    case KEY_LEFTALT: key = OS_KEY_LEFT_ALT; break;
    case KEY_SPACE: key = OS_KEY_SPACE; break;
    case KEY_CAPSLOCK: key = OS_KEY_CAPS_LOCK; break;
    case KEY_F1: key = OS_KEY_F1; break;
    case KEY_F2: key = OS_KEY_F2; break;
    case KEY_F3: key = OS_KEY_F3; break;
    case KEY_F4: key = OS_KEY_F4; break;
    case KEY_F5: key = OS_KEY_F5; break;
    case KEY_F6: key = OS_KEY_F6; break;
    case KEY_F7: key = OS_KEY_F7; break;
    case KEY_F8: key = OS_KEY_F8; break;
    case KEY_F9: key = OS_KEY_F9; break;
    case KEY_F10: key = OS_KEY_F10; break;
    case KEY_NUMLOCK: key = OS_KEY_NUM_LOCK; break;
    case KEY_SCROLLLOCK: key = OS_KEY_SCROLL_LOCK; break;
    case KEY_F11: key = OS_KEY_F11; break;
    case KEY_F12: key = OS_KEY_F12; break;
    case KEY_RIGHTCTRL: key = OS_KEY_RIGHT_CONTROL; break;
    case KEY_RIGHTALT: key = OS_KEY_RIGHT_ALT; break;
    case KEY_HOME: key = OS_KEY_HOME; break;
    case KEY_UP: key = OS_KEY_UP; break;
    case KEY_PAGEUP: key = OS_KEY_PAGE_UP; break;
    case KEY_LEFT: key = OS_KEY_LEFT; break;
    case KEY_RIGHT: key = OS_KEY_RIGHT; break;
    case KEY_END: key = OS_KEY_END; break;
    case KEY_DOWN: key = OS_KEY_DOWN; break;
    case KEY_PAGEDOWN: key = OS_KEY_PAGE_DOWN; break;
    case KEY_INSERT: key = OS_KEY_INSERT; break;
    case KEY_DELETE: key = OS_KEY_DELETE; break;
    case KEY_LEFTMETA: key = OS_KEY_LEFT_OS; break;
    case KEY_RIGHTMETA: key = OS_KEY_RIGHT_OS; break;
    default: key = OS_KEY_COUNT; break;
  }

  if (key < OS_KEY_COUNT) {
    state.callback(&(os_event) {
      .type = keyState == WL_KEYBOARD_KEY_STATE_RELEASED ? OS_EVENT_KEY_UP : OS_EVENT_KEY_DOWN,
      .key = key,
      .scancode = scancode,
      .repeat = keyState == WL_KEYBOARD_KEY_STATE_REPEATED
    });
  }

  if (keyState != WL_KEYBOARD_KEY_STATE_RELEASED) {
    xkb.compose_state_feed(state.compose, xkb.state_key_get_one_sym(state.keystate, scancode + 8));

    uint32_t codepoint = 0;
    switch (xkb.compose_state_get_status(state.compose)) {
      case XKB_COMPOSE_NOTHING: codepoint = xkb.state_key_get_utf32(state.keystate, scancode + 8); break;
      case XKB_COMPOSE_COMPOSED: codepoint = xkb.keysym_to_utf32(xkb.compose_state_get_one_sym(state.compose)); break;
      case XKB_COMPOSE_COMPOSING: break;
      case XKB_COMPOSE_CANCELLED: break;
      default: break;
    }

    if (codepoint) {
      state.callback(&(os_event) { .type = OS_EVENT_TEXT, .codepoint = codepoint });
    }
  }
}

static void wl_keyboard_modifiers(void* data, struct wl_keyboard* keyboard, uint32_t serial, uint32_t depressed, uint32_t latched, uint32_t locked, uint32_t group) {
  xkb.state_update_mask(state.keystate, depressed, latched, locked, 0, 0, group);
}

static void wl_keyboard_repeat_info(void* data, struct wl_keyboard* keyboard, int32_t rate, int32_t delay) {
  //
}

static struct wl_keyboard_listener wl_keyboard_listener = {
  .keymap = wl_keyboard_keymap,
  .enter = wl_keyboard_enter,
  .leave = wl_keyboard_leave,
  .key = wl_keyboard_key,
  .modifiers = wl_keyboard_modifiers,
  .repeat_info = wl_keyboard_repeat_info
};

// wl_seat

static void wl_seat_capabilities(void* data, struct wl_seat* seat, enum wl_seat_capability capabilities) {
  if ((capabilities & WL_SEAT_CAPABILITY_POINTER) && !state.pointer) {
    state.pointer = wl_seat_get_pointer(seat);
    wl_pointer_add_listener(state.pointer, &wl_pointer_listener, NULL);
  } else if ((~capabilities & WL_SEAT_CAPABILITY_POINTER) && state.pointer) {
    wl_pointer_release(state.pointer);
    state.pointer = NULL;
  }

  if ((capabilities & WL_SEAT_CAPABILITY_KEYBOARD) && !state.keyboard) {
    state.keyboard = wl_seat_get_keyboard(seat);
    wl_keyboard_add_listener(state.keyboard, &wl_keyboard_listener, NULL);
  } else if ((~capabilities & WL_SEAT_CAPABILITY_KEYBOARD) && state.keyboard) {
    wl_keyboard_release(state.keyboard);
    state.keyboard = NULL;
  }
}

static void wl_seat_name(void* data, struct wl_seat* seat, const char* name) {
  //
}

static const struct wl_seat_listener wl_seat_listener = {
  .capabilities = wl_seat_capabilities,
  .name = wl_seat_name
};

// wl_registry

static void wl_registry_global(void* data, struct wl_registry* registry, uint32_t name, const char* interface, uint32_t version) {
  if (!strcmp(interface, "wl_compositor")) {
    state.compositor = wl_registry_bind(registry, name, &wl_compositor_interface, MIN(7, version));
  } else if (!strcmp(interface, "xdg_wm_base")) {
    state.xdgBase = wl_registry_bind(registry, name, &xdg_wm_base_interface, MIN(7, version));
    xdg_wm_base_add_listener(state.xdgBase, &xdg_wm_base_listener, NULL);
  } else if (!strcmp(interface, "wl_seat") && !state.seat) {
    state.seat = wl_registry_bind(registry, name, &wl_seat_interface, MIN(11, version));
    wl_seat_add_listener(state.seat, &wl_seat_listener, NULL);
  } else if (!strcmp(interface, "wl_data_device_manager")) {
    state.dataDeviceManager = wl_registry_bind(registry, name, &wl_data_device_manager_interface, MIN(2, version));
  } else if (!strcmp(interface, "wp_viewporter")) {
    state.viewporter = wl_registry_bind(registry, name, &wp_viewporter_interface, 1);
  } else if (!strcmp(interface, "wp_fractional_scale_manager_v1")) {
    state.scaleManager = wl_registry_bind(registry, name, &wp_fractional_scale_manager_v1_interface, 1);
  } else if (!strcmp(interface, "zwp_pointer_constraints_v1")) {
    state.constrainer = wl_registry_bind(registry, name, &zwp_pointer_constraints_v1_interface, 1);
  } else if (!strcmp(interface, "zwp_relative_pointer_manager_v1")) {
    state.relativePointerManager = wl_registry_bind(registry, name, &zwp_relative_pointer_manager_v1_interface, 1);
  } else if (!strcmp(interface, "wp_cursor_shape_manager_v1")) {
    state.cursorShapeManager = wl_registry_bind(registry, name, &wp_cursor_shape_manager_v1_interface, 1);
  } else if (!strcmp(interface, "zxdg_decoration_manager_v1")) {
    state.decorationManager = wl_registry_bind(registry, name, &zxdg_decoration_manager_v1_interface, 1);
  }
}

static void wl_registry_global_remove(void* data, struct wl_registry* registry, uint32_t name) {
  //
}

static const struct wl_registry_listener wl_registry_listener = {
  wl_registry_global,
  wl_registry_global_remove
};

// xdg_surface

static void xdg_surface_configure(void* data, struct xdg_surface* surface, uint32_t serial) {
  xdg_surface_ack_configure(surface, serial);
}

static const struct xdg_surface_listener xdg_surface_listener = {
  .configure = xdg_surface_configure
};

// xdg_toplevel

static void resize() {
  if (state.viewport) {
    wp_viewport_set_destination(state.viewport, (int32_t) state.width, (int32_t) state.height);
  }

  state.callback(&(os_event) { .type = OS_EVENT_RESIZE, .width = state.width, .height = state.height });
}

static void xdg_toplevel_configure(void* data, struct xdg_toplevel* window, int32_t width, int32_t height, struct wl_array* states) {
  if (width > 0 && height > 0 && (state.width != width || state.height != height)) {
    state.width = width;
    state.height = height;
    resize();
  }

  bool fullscreen = false;
  bool visible = true;

  enum xdg_toplevel_state* windowState;
  wl_array_for_each(windowState, states) {
    switch (*windowState) {
      case XDG_TOPLEVEL_STATE_FULLSCREEN: fullscreen = true; break;
      case XDG_TOPLEVEL_STATE_SUSPENDED: visible = false; break;
      default: break;
    }
  }

  state.fullscreen = fullscreen;

  if (visible != state.visible) {
    state.visible = visible;
    state.callback(&(os_event) { .type = OS_EVENT_VISIBLE, .visible = visible });
  }
}

static void xdg_toplevel_close(void* data, struct xdg_toplevel* window) {
  state.callback(&(os_event) { .type = OS_EVENT_QUIT });
}

static void xdg_toplevel_configure_bounds(void* data, struct xdg_toplevel* toplevel, int32_t width, int32_t height) {
  //
}

static void xdg_toplevel_wm_capabilities(void* data, struct xdg_toplevel* toplevel, struct wl_array* capabilities) {
  //
}

static const struct xdg_toplevel_listener xdg_toplevel_listener = {
  .configure = xdg_toplevel_configure,
  .close = xdg_toplevel_close,
  .configure_bounds = xdg_toplevel_configure_bounds,
  .wm_capabilities = xdg_toplevel_wm_capabilities
};

// wp_fractional_scale_v1

static void wp_fractional_scale_v1_preferred_scale(void* data, struct wp_fractional_scale_v1* scaler, uint32_t scale) {
  if (!state.viewporter) return;

  if (!state.viewport) {
    state.viewport = wp_viewporter_get_viewport(state.viewporter, state.surface);
  }

  state.density = scale / 120.;
  resize();
}

static const struct wp_fractional_scale_v1_listener wp_fractional_scale_v1_listener = {
  .preferred_scale = wp_fractional_scale_v1_preferred_scale
};

bool os_window_open(const os_window_config* config) {
  if (state.display) {
    return true;
  }

  if (!state.wayland) {
    void* library = dlopen("libwayland-client.so", RTLD_NOW | RTLD_LOCAL);
    if (!library) return false;
    state.wayland = library;

    wl_proxy_marshal_flags = dlsym(library, "wl_proxy_marshal_flags");
    wl_proxy_destroy = dlsym(library, "wl_proxy_destroy");
    wl_proxy_add_listener = dlsym(library, "wl_proxy_add_listener");
    wl_proxy_set_user_data = dlsym(library, "wl_proxy_set_user_data");
    wl_proxy_get_user_data = dlsym(library, "wl_proxy_get_user_data");
    wl_proxy_get_version = dlsym(library, "wl_proxy_get_version");
    wl_display_connect = dlsym(library, "wl_display_connect");
    wl_display_disconnect = dlsym(library, "wl_display_disconnect");
    wl_display_dispatch_timeout = dlsym(library, "wl_display_dispatch_timeout");
    wl_display_dispatch_pending = dlsym(library, "wl_display_dispatch_pending");
    wl_display_get_error = dlsym(library, "wl_display_get_error");
    wl_display_roundtrip = dlsym(library, "wl_display_roundtrip");
    wl_display_prepare_read = dlsym(library, "wl_display_prepare_read");
  }

  if (!state.xkbcommon) {
    void* library = dlopen("libxkbcommon.so", RTLD_NOW | RTLD_LOCAL);
    if (!library) return false;
    state.xkbcommon = library;

    xkb.keysym_to_utf32 = dlsym(library, "xkb_keysym_to_utf32");
    xkb.context_new = dlsym(library, "xkb_context_new");
    xkb.context_unref = dlsym(library, "xkb_context_unref");
    xkb.keymap_new_from_buffer = dlsym(library, "xkb_keymap_new_from_buffer");
    xkb.keymap_unref = dlsym(library, "xkb_keymap_unref");
    xkb.state_new = dlsym(library, "xkb_state_new");
    xkb.state_unref = dlsym(library, "xkb_state_unref");
    xkb.state_update_mask = dlsym(library, "xkb_state_update_mask");
    xkb.state_key_get_utf32 = dlsym(library, "xkb_state_key_get_utf32");
    xkb.state_key_get_one_sym = dlsym(library, "xkb_state_key_get_one_sym");
    xkb.compose_table_new_from_locale = dlsym(library, "xkb_compose_table_new_from_locale");
    xkb.compose_table_unref = dlsym(library, "xkb_compose_table_unref");
    xkb.compose_state_new = dlsym(library, "xkb_compose_state_new");
    xkb.compose_state_unref = dlsym(library, "xkb_compose_state_unref");
    xkb.compose_state_feed = dlsym(library, "xkb_compose_state_feed");
    xkb.compose_state_reset = dlsym(library, "xkb_compose_state_reset");
    xkb.compose_state_get_status = dlsym(library, "xkb_compose_state_get_status");
    xkb.compose_state_get_one_sym = dlsym(library, "xkb_compose_state_get_one_sym");
  }

  state.xkb = xkb.context_new(XKB_CONTEXT_NO_DEFAULT_INCLUDES);
  if (!state.xkb) return false;

  const char* locale = getenv("LC_ALL");
  if (!locale || !*locale) locale = getenv("LC_CTYPE");
  if (!locale || !*locale) locale = getenv("LANG");
  if (!locale || !*locale) locale = "C";

  state.composeTable = xkb.compose_table_new_from_locale(state.xkb, locale, XKB_COMPOSE_COMPILE_NO_FLAGS);
  state.compose = xkb.compose_state_new(state.composeTable, XKB_COMPOSE_STATE_NO_FLAGS);

  state.display = wl_display_connect(NULL);
  if (!state.display) return false;

  state.registry = wl_display_get_registry(state.display);
  if (!state.registry) return false;

  wl_registry_add_listener(state.registry, &wl_registry_listener, NULL);
  wl_display_roundtrip(state.display);

  state.surface = wl_compositor_create_surface(state.compositor);
  if (!state.surface) return false;

  state.xdgSurface = xdg_wm_base_get_xdg_surface(state.xdgBase, state.surface);
  if (!state.xdgSurface) return false;

  xdg_surface_add_listener(state.xdgSurface, &xdg_surface_listener, NULL);

  state.window = xdg_surface_get_toplevel(state.xdgSurface);
  if (!state.window) return false;

  xdg_toplevel_add_listener(state.window, &xdg_toplevel_listener, NULL);
  xdg_toplevel_set_app_id(state.window, "lovr");
  xdg_toplevel_set_title(state.window, config->title);

  if (state.decorationManager) {
    state.decoration = zxdg_decoration_manager_v1_get_toplevel_decoration(state.decorationManager, state.window);
    zxdg_toplevel_decoration_v1_set_mode(state.decoration, ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
  }

  if (config->fullscreen) {
    xdg_toplevel_set_fullscreen(state.window, NULL);
    state.fullscreen = true;
  } else {
    xdg_toplevel_set_min_size(state.window, config->width, config->height);
    xdg_toplevel_set_max_size(state.window, config->width, config->height);
    state.width = config->width;
    state.height = config->height;
  }

  if (state.scaleManager) {
    state.scaler = wp_fractional_scale_manager_v1_get_fractional_scale(state.scaleManager, state.surface);
    wp_fractional_scale_v1_add_listener(state.scaler, &wp_fractional_scale_v1_listener, NULL);
  }

  if (state.dataDeviceManager && state.seat) {
    state.dataDevice = wl_data_device_manager_get_data_device(state.dataDeviceManager, state.seat);
    wl_data_device_add_listener(state.dataDevice, &wl_data_device_listener, NULL);
  }

  state.density = 1.f;
  state.visible = true;

  wl_surface_commit(state.surface);
  wl_display_roundtrip(state.display);

  return true;
}

bool os_window_is_open(void) {
  return state.window;
}

bool os_window_is_visible(void) {
  return state.visible;
}

bool os_window_is_hovered(void) {
  return state.hovered;
}

bool os_window_is_focused(void) {
  return state.focused;
}

bool os_window_is_fullscreen(void) {
  return state.fullscreen;
}

void os_window_set_fullscreen(bool fullscreen) {
  if (fullscreen) {
    xdg_toplevel_set_fullscreen(state.window, NULL);
    state.fullscreen = true;
  } else {
    xdg_toplevel_unset_fullscreen(state.window);
    state.fullscreen = false;
  }
}

void os_window_get_size(uint32_t* width, uint32_t* height) {
  if (state.window) {
    *width = state.width;
    *height = state.height;
  } else {
    *width = *height = 0;
  }
}

float os_window_get_pixel_density(void) {
  return state.density;
}

void os_window_message_box(const char* message) {
  //
}

void os_get_mouse_position(double* x, double* y) {
  *x = state.mouseX;
  *y = state.mouseY;
}

os_mouse_mode os_get_mouse_mode(void) {
  return state.mouseMode;
}

void os_set_mouse_mode(os_mouse_mode mode) {
  state.mouseMode = mode;
  updateCursor();
}

#endif

size_t os_get_home_directory(char* buffer, size_t size) {
  const char* path = getenv("HOME");

  if (!path) {
    struct passwd* entry = getpwuid(getuid());
    if (!entry) {
      return 0;
    }
    path = entry->pw_dir;
  }

  size_t length = strlen(path);
  if (length >= size) { return 0; }
  memcpy(buffer, path, length);
  buffer[length] = '\0';
  return length;
}

size_t os_get_data_directory(char* buffer, size_t size) {
  const char* xdg = getenv("XDG_DATA_HOME");

  if (xdg) {
    size_t length = strlen(xdg);
    if (length < size) {
      memcpy(buffer, xdg, length);
      buffer[length] = '\0';
      return length;
    }
  } else {
    size_t cursor = os_get_home_directory(buffer, size);
    if (cursor > 0) {
      buffer += cursor;
      size -= cursor;
      const char* suffix = "/.local/share";
      size_t length = strlen(suffix);
      if (length < size) {
        memcpy(buffer, suffix, length);
        buffer[length] = '\0';
        return cursor + length;
      }
    }
  }

  return 0;
}

size_t os_get_working_directory(char* buffer, size_t size) {
  return getcwd(buffer, size) ? strlen(buffer) : 0;
}

size_t os_get_executable_path(char* buffer, size_t size) {
  ssize_t length = readlink("/proc/self/exe", buffer, size - 1);
  if (length >= 0) {
    buffer[length] = '\0';
    return length;
  } else {
    return 0;
  }
}

size_t os_get_bundle_path(char* buffer, size_t size, const char** root) {
  *root = NULL;
  return os_get_executable_path(buffer, size);
}

#ifndef LOVR_USE_GLFW
uintptr_t os_get_wl_display(void) {
  return (uintptr_t) state.display;
}

uintptr_t os_get_wl_surface(void) {
  return (uintptr_t) state.surface;
}
#endif
