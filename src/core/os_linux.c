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
#include <wayland-client-protocol.h>

static struct {
  void* wayland;
  struct wl_display* display;
  struct wl_registry* registry;
  struct wl_compositor* compositor;
  struct wl_surface* surface;
  struct xdg_wm_base* xdgBase;
  struct xdg_surface* xdgSurface;
  struct xdg_toplevel* window;
  struct wl_seat* seat;
  struct wl_pointer* pointer;
  struct wl_surface* pointerSurface;
  struct wl_keyboard* keyboard;
  fn_event* callback;
  uint32_t width;
  uint32_t height;
  bool fullscreen;
  bool visible;
  double mouseX;
  double mouseY;
} state;
#endif

bool os_init(void) {
  return true;
}

void os_destroy(void) {
#ifdef LOVR_USE_GLFW
  glfwTerminate();
#else
  if (state.keyboard) wl_keyboard_release(state.keyboard);
  if (state.pointer) wl_pointer_release(state.pointer);
  if (state.seat) wl_seat_destroy(state.seat);
  if (state.window) xdg_toplevel_destroy(state.window);
  if (state.xdgSurface) xdg_surface_destroy(state.xdgSurface);
  if (state.xdgBase) xdg_wm_base_destroy(state.xdgBase);
  if (state.surface) wl_surface_destroy(state.surface);
  if (state.compositor) wl_compositor_release(state.compositor);
  if (state.registry) wl_registry_destroy(state.registry);
  if (state.display) wl_display_disconnect(state.display);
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
const char* os_get_clipboard_text(void) {
  return NULL;
}

void os_set_clipboard_text(const char* text) {
  //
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

// wl_pointer

static void wl_pointer_enter(void* data, struct wl_pointer* pointer, uint32_t serial, struct wl_surface* surface, wl_fixed_t x, wl_fixed_t y) {
  if (surface == state.surface) {
    state.callback(&(os_event) { .type = OS_EVENT_HOVER, .hovered = true });
  }
  state.pointerSurface = surface;
}

static void wl_pointer_leave(void* data, struct wl_pointer* pointer, uint32_t serial, struct wl_surface* surface) {
  if (state.pointerSurface == state.surface) {
    state.callback(&(os_event) { .type = OS_EVENT_HOVER, .hovered = true });
  }
  state.pointerSurface = NULL;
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
    .y = axis == WL_POINTER_AXIS_VERTICAL_SCROLL ? wl_fixed_to_double(value) : 0.
  });
}

static struct wl_pointer_listener wl_pointer_listener = {
  .enter = wl_pointer_enter,
  .leave = wl_pointer_leave,
  .motion = wl_pointer_motion,
  .button = wl_pointer_button,
  .axis = wl_pointer_axis
};

// wl_keyboard

static struct wl_keyboard_listener wl_keyboard_listener = {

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
    //wl_keyboard_add_listener(state.keyboard, &wl_keyboard_listener, NULL);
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
    state.seat = wl_registry_bind(registry, name, &wl_seat_interface, MIN(4, version));
    wl_seat_add_listener(state.seat, &wl_seat_listener, NULL);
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

static void xdg_toplevel_configure(void* data, struct xdg_toplevel* window, int32_t width, int32_t height, struct wl_array* states) {
  if (width > 0 && height > 0 && (state.width != width || state.height != height)) {
    state.width = width;
    state.height = height;
    state.callback(&(os_event) { .type = OS_EVENT_RESIZE, .width = width, .height = height });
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

  if (config->fullscreen) {
    xdg_toplevel_set_fullscreen(state.window, NULL);
    state.fullscreen = true;
  } else {
    xdg_toplevel_set_min_size(state.window, config->width, config->height);
    xdg_toplevel_set_max_size(state.window, config->width, config->height);
  }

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
  return false;
}

bool os_window_is_focused(void) {
  return false;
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
  return 1.f;
}

void os_window_message_box(const char* message) {
  //
}

void os_get_mouse_position(double* x, double* y) {
  *x = state.mouseX;
  *y = state.mouseY;
}

os_mouse_mode os_get_mouse_mode(void) {
  return OS_MOUSE_NORMAL;
}

void os_set_mouse_mode(os_mouse_mode mode) {
  //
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
