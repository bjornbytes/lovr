#include "system/system.h"
#include "event/event.h"
#include "graphics/graphics.h"
#include "core/os.h"
#include "util.h"
#include <stdatomic.h>
#include <string.h>

enum {
  DOWN = (1 << 0),
  PRESSED = (1 << 1),
  RELEASED = (1 << 2)
};

static atomic_uint ref;

static struct {
  PermissionStatus permissions[PERMISSION_COUNT];
  bool keyRepeat;
  uint8_t keyState[OS_KEY_COUNT];
  uint8_t nextKeyState[OS_KEY_COUNT];
  uint8_t mouseState[8];
  uint8_t nextMouseState[8];
  double mouseX;
  double mouseY;
  double scrollDelta;
} state;

static void onEvent(os_event* event) {
  switch (event->type) {
    case OS_EVENT_QUIT:
      lovrEventPush((Event) {
        .type = EVENT_QUIT,
        .data.quit.display = DISPLAY_WINDOW
      });
      break;
    case OS_EVENT_VISIBLE:
      lovrEventPush((Event) {
        .type = EVENT_VISIBLE,
        .data.visible.visible = event->visible,
        .data.visible.display = DISPLAY_WINDOW
      });
      break;
    case OS_EVENT_HOVER:
      if (event->hovered) {
        os_get_mouse_position(&state.mouseX, &state.mouseY);
      }
      break;
    case OS_EVENT_FOCUS:
      lovrEventPush((Event) {
        .type = EVENT_FOCUS,
        .data.focus.focused = event->focused,
        .data.focus.display = DISPLAY_WINDOW
      });
      break;
    case OS_EVENT_RESIZE:
      lovrEventPush((Event) {
        .type = EVENT_RESIZE,
        .data.resize.width = event->width * os_window_get_pixel_density(),
        .data.resize.height = event->height * os_window_get_pixel_density(),
        .data.resize.display = DISPLAY_WINDOW
      });
#ifndef LOVR_DISABLE_GRAPHICS
      lovrGraphicsResize();
#endif
      break;
    case OS_EVENT_KEY_DOWN:
      if (event->repeat && !state.keyRepeat) break;
      state.nextKeyState[event->key] |= DOWN | PRESSED;
      lovrEventPush((Event) {
        .type = EVENT_KEYPRESSED,
        .data.key.code = event->key,
        .data.key.scancode = event->scancode,
        .data.key.repeat = event->repeat
      });
      break;
    case OS_EVENT_KEY_UP:
      state.nextKeyState[event->key] |= RELEASED;
      state.nextKeyState[event->key] &= ~DOWN;
      lovrEventPush((Event) {
        .type = EVENT_KEYRELEASED,
        .data.key.code = event->key,
        .data.key.scancode = event->scancode
      });
      break;
    case OS_EVENT_TEXT:;
      Event e = { .type = EVENT_TEXTINPUT, .data.text.codepoint = event->codepoint };
      utf8_encode(event->codepoint, e.data.text.utf8);
      lovrEventPush(e);
      break;
    case OS_EVENT_MOUSE_DOWN:
      if ((size_t) event->button < COUNTOF(state.mouseState)) {
        state.nextMouseState[event->button] |= DOWN | PRESSED;
      }

      lovrEventPush((Event) {
        .type = EVENT_MOUSEPRESSED,
        .data.mouse.x = state.mouseX,
        .data.mouse.y = state.mouseY,
        .data.mouse.button = event->button
      });
      break;
    case OS_EVENT_MOUSE_UP:
      if ((size_t) event->button < COUNTOF(state.mouseState)) {
        state.nextMouseState[event->button] |= RELEASED;
        state.nextMouseState[event->button] &= ~DOWN;
      }

      lovrEventPush((Event) {
        .type = EVENT_MOUSERELEASED,
        .data.mouse.x = state.mouseX,
        .data.mouse.y = state.mouseY,
        .data.mouse.button = event->button
      });
      break;
    case OS_EVENT_MOUSE_MOVE:
      lovrEventPush((Event) {
        .type = EVENT_MOUSEMOVED,
        .data.mouse.x = event->x,
        .data.mouse.y = event->y,
        .data.mouse.dx = event->x - state.mouseX,
        .data.mouse.dy = event->y - state.mouseY
      });
      state.mouseX = event->x;
      state.mouseY = event->y;
      break;
    case OS_EVENT_MOUSE_SCROLL:
      state.scrollDelta += event->y;
      lovrEventPush((Event) {
        .type = EVENT_MOUSEWHEELMOVED,
        .data.wheel.x = event->x,
        .data.wheel.y = event->y,
      });
      break;
    case OS_EVENT_FILE_DROP:
      lovrEventPush((Event) {
        .type = EVENT_FILEDROPPED,
        .data.drop.path = (char*) event->path
      });
      break;
    case OS_EVENT_PERMISSION:
      state.permissions[event->permission] = event->granted ? PERMISSION_GRANTED : PERMISSION_DENIED;
      lovrEventPush((Event) {
        .type = EVENT_PERMISSION,
        .data.permission.permission = event->permission,
        .data.permission.granted = event->granted
      });
      break;
  }
}

bool lovrSystemInit(void) {
  if (!lovrModuleAcquire(&ref)) return true;
  os_get_mouse_position(&state.mouseX, &state.mouseY);
  os_on_event(onEvent);
  lovrModuleReady(&ref);
  return true;
}

void lovrSystemDestroy(void) {
  if (!lovrModuleRelease(&ref)) return;
  os_on_event(NULL);
  memset(&state, 0, sizeof(state));
  lovrModuleReset(&ref);
}

const char* lovrSystemGetOS(void) {
  return os_get_name();
}

void lovrSystemOpenConsole(void) {
  os_open_console();
}

uint32_t lovrSystemGetCoreCount(void) {
  return os_get_core_count();
}

PermissionStatus lovrSystemGetPermissionStatus(Permission permission) {
  if (os_has_permission((os_permission) permission)) {
    return PERMISSION_GRANTED;
  } else {
    return state.permissions[permission];
  }
}

bool lovrSystemRequestPermission(Permission permission) {
  if (os_has_permission((os_permission) permission)) {
    state.permissions[permission] = PERMISSION_GRANTED;
    return false;
  } else {
    state.permissions[permission] = PERMISSION_PENDING;
    os_request_permission((os_permission) permission);
    return true;
  }
}

bool lovrSystemOpenWindow(os_window_config* window) {
  lovrAssert(os_window_open(window), "Could not open window");
  os_get_mouse_position(&state.mouseX, &state.mouseY);
  return true;
}

bool lovrSystemIsWindowOpen(void) {
  return os_window_is_open();
}

bool lovrSystemIsWindowVisible(void) {
  return os_window_is_visible();
}

bool lovrSystemIsWindowFocused(void) {
  return os_window_is_focused();
}

bool lovrSystemIsWindowFullscreen(void) {
  return os_window_is_fullscreen();
}

void lovrSystemSetWindowFullscreen(bool fullscreen) {
  os_window_set_fullscreen(fullscreen);
}

void lovrSystemGetWindowSize(uint32_t* width, uint32_t* height) {
  os_window_get_size(width, height);
}

float lovrSystemGetWindowDensity(void) {
  return os_window_get_pixel_density();
}

void lovrSystemPollEvents(double timeout) {
  state.scrollDelta = 0.;
  os_poll_events(timeout);
  memcpy(state.keyState, state.nextKeyState, sizeof(state.keyState));
  memcpy(state.mouseState, state.nextMouseState, sizeof(state.mouseState));
  for (size_t i = 0; i < COUNTOF(state.keyState); i++) state.nextKeyState[i] &= DOWN;
  for (size_t i = 0; i < COUNTOF(state.mouseState); i++) state.nextMouseState[i] &= DOWN;
}

bool lovrSystemIsKeyDown(int keycode) {
  return state.keyState[keycode] & DOWN;
}

bool lovrSystemWasKeyPressed(int keycode) {
  return state.keyState[keycode] & PRESSED;
}

bool lovrSystemWasKeyReleased(int keycode) {
  return state.keyState[keycode] & RELEASED;
}

bool lovrSystemHasKeyRepeat(void) {
  return state.keyRepeat;
}

void lovrSystemSetKeyRepeat(bool repeat) {
  state.keyRepeat = repeat;
}

void lovrSystemGetMousePosition(double* x, double* y) {
  *x = state.mouseX;
  *y = state.mouseY;
}

bool lovrSystemIsMouseDown(int button) {
  if ((size_t) button > COUNTOF(state.mouseState)) return false;
  return state.mouseState[button] & DOWN;
}

bool lovrSystemWasMousePressed(int button) {
  if ((size_t) button > COUNTOF(state.mouseState)) return false;
  return state.mouseState[button] & PRESSED;
}

bool lovrSystemWasMouseReleased(int button) {
  if ((size_t) button > COUNTOF(state.mouseState)) return false;
  return state.mouseState[button] & RELEASED;
}

MouseMode lovrSystemGetMouseMode(void) {
  switch (os_get_mouse_mode()) {
    case OS_MOUSE_NORMAL: default: return MOUSE_NORMAL;
    case OS_MOUSE_RELATIVE: return MOUSE_RELATIVE;
  }
}

void lovrSystemSetMouseMode(MouseMode mode) {
  os_set_mouse_mode(mode == MOUSE_RELATIVE ? OS_MOUSE_RELATIVE : OS_MOUSE_NORMAL);

  if (mode == MOUSE_NORMAL) {
    os_get_mouse_position(&state.mouseX, &state.mouseY);
  }
}

// This is kind of a hacky thing for the simulator, since we're kinda bad at event dispatch
float lovrSystemGetScrollDelta(void) {
  return state.scrollDelta;
}

const char* lovrSystemGetClipboardText(void) {
  return os_get_clipboard_text();
}

void lovrSystemSetClipboardText(const char* text) {
  os_set_clipboard_text(text);
}
