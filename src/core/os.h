#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#pragma once

typedef struct os_window_config {
  uint32_t width;
  uint32_t height;
  bool centered;
  bool fullscreen;
  bool resizable;
  const char* title;
  struct {
    void* data;
    uint32_t width;
    uint32_t height;
  } icon;
} os_window_config;

typedef enum {
  OS_MOUSE_NORMAL,
  OS_MOUSE_RELATIVE
} os_mouse_mode;

typedef enum {
  OS_KEY_A,
  OS_KEY_B,
  OS_KEY_C,
  OS_KEY_D,
  OS_KEY_E,
  OS_KEY_F,
  OS_KEY_G,
  OS_KEY_H,
  OS_KEY_I,
  OS_KEY_J,
  OS_KEY_K,
  OS_KEY_L,
  OS_KEY_M,
  OS_KEY_N,
  OS_KEY_O,
  OS_KEY_P,
  OS_KEY_Q,
  OS_KEY_R,
  OS_KEY_S,
  OS_KEY_T,
  OS_KEY_U,
  OS_KEY_V,
  OS_KEY_W,
  OS_KEY_X,
  OS_KEY_Y,
  OS_KEY_Z,
  OS_KEY_0,
  OS_KEY_1,
  OS_KEY_2,
  OS_KEY_3,
  OS_KEY_4,
  OS_KEY_5,
  OS_KEY_6,
  OS_KEY_7,
  OS_KEY_8,
  OS_KEY_9,
  OS_KEY_SPACE,
  OS_KEY_ENTER,
  OS_KEY_TAB,
  OS_KEY_ESCAPE,
  OS_KEY_BACKSPACE,
  OS_KEY_UP,
  OS_KEY_DOWN,
  OS_KEY_LEFT,
  OS_KEY_RIGHT,
  OS_KEY_HOME,
  OS_KEY_END,
  OS_KEY_PAGE_UP,
  OS_KEY_PAGE_DOWN,
  OS_KEY_INSERT,
  OS_KEY_DELETE,
  OS_KEY_F1,
  OS_KEY_F2,
  OS_KEY_F3,
  OS_KEY_F4,
  OS_KEY_F5,
  OS_KEY_F6,
  OS_KEY_F7,
  OS_KEY_F8,
  OS_KEY_F9,
  OS_KEY_F10,
  OS_KEY_F11,
  OS_KEY_F12,
  OS_KEY_BACKTICK,
  OS_KEY_MINUS,
  OS_KEY_EQUALS,
  OS_KEY_LEFT_BRACKET,
  OS_KEY_RIGHT_BRACKET,
  OS_KEY_BACKSLASH,
  OS_KEY_SEMICOLON,
  OS_KEY_APOSTROPHE,
  OS_KEY_COMMA,
  OS_KEY_PERIOD,
  OS_KEY_SLASH,
  OS_KEY_KP_0,
  OS_KEY_KP_1,
  OS_KEY_KP_2,
  OS_KEY_KP_3,
  OS_KEY_KP_4,
  OS_KEY_KP_5,
  OS_KEY_KP_6,
  OS_KEY_KP_7,
  OS_KEY_KP_8,
  OS_KEY_KP_9,
  OS_KEY_KP_DECIMAL,
  OS_KEY_KP_DIVIDE,
  OS_KEY_KP_MULTIPLY,
  OS_KEY_KP_SUBTRACT,
  OS_KEY_KP_ADD,
  OS_KEY_KP_ENTER,
  OS_KEY_KP_EQUALS,
  OS_KEY_LEFT_CONTROL,
  OS_KEY_LEFT_SHIFT,
  OS_KEY_LEFT_ALT,
  OS_KEY_LEFT_OS,
  OS_KEY_RIGHT_CONTROL,
  OS_KEY_RIGHT_SHIFT,
  OS_KEY_RIGHT_ALT,
  OS_KEY_RIGHT_OS,
  OS_KEY_CAPS_LOCK,
  OS_KEY_SCROLL_LOCK,
  OS_KEY_NUM_LOCK,
  OS_KEY_COUNT
} os_key;

typedef enum {
  BUTTON_PRESSED,
  BUTTON_RELEASED
} os_button_action;

typedef enum {
  OS_PERMISSION_AUDIO_CAPTURE,
  OS_PERMISSION_HAND_TRACKING,
  OS_PERMISSION_EYE_TRACKING,
  OS_PERMISSION_BODY_TRACKING,
  OS_PERMISSION_ANCHOR_TRACKING,
  OS_PERMISSION_COUNT
} os_permission;

typedef enum {
  OS_EVENT_QUIT,
  OS_EVENT_VISIBLE,
  OS_EVENT_HOVER,
  OS_EVENT_FOCUS,
  OS_EVENT_RESIZE,
  OS_EVENT_KEY_DOWN,
  OS_EVENT_KEY_UP,
  OS_EVENT_TEXT,
  OS_EVENT_MOUSE_DOWN,
  OS_EVENT_MOUSE_UP,
  OS_EVENT_MOUSE_MOVE,
  OS_EVENT_MOUSE_SCROLL,
  OS_EVENT_FILE_DROP,
  OS_EVENT_PERMISSION
} os_event_type;

typedef struct {
  os_event_type type;
  union {
    struct { bool visible; };
    struct { bool hovered; };
    struct { bool focused; };
    struct { uint32_t width, height; };
    struct { os_key key; uint32_t scancode; bool repeat; };
    struct { uint32_t codepoint; };
    struct { int button; };
    struct { double x, y; };
    struct { const char* path; };
    struct { os_permission permission; bool granted; };
  };
} os_event;

typedef void fn_event(os_event* event);

bool os_init(void);
void os_destroy(void);
const char* os_get_name(void);
uint32_t os_get_core_count(void);
void os_open_console(void);
double os_get_time(void);
void os_sleep(double seconds);
bool os_has_permission(os_permission permission);
void os_request_permission(os_permission permission);
const char* os_get_clipboard_text(void);
void os_set_clipboard_text(const char* text);

void os_thread_attach(void);
void os_thread_detach(void);
void os_thread_set_name(const char* name);

void os_on_event(fn_event* callback);
void os_poll_events(double timeout);

bool os_window_open(const os_window_config* config);
bool os_window_is_open(void);
bool os_window_is_visible(void);
bool os_window_is_hovered(void);
bool os_window_is_focused(void);
bool os_window_is_fullscreen(void);
void os_window_set_fullscreen(bool fullscreen);
void os_window_get_size(uint32_t* width, uint32_t* height);
float os_window_get_pixel_density(void);
void os_window_message_box(const char* message);

void os_get_mouse_position(double* x, double* y);
os_mouse_mode os_get_mouse_mode(void);
void os_set_mouse_mode(os_mouse_mode mode);

size_t os_get_home_directory(char* buffer, size_t size);
size_t os_get_data_directory(char* buffer, size_t size);
size_t os_get_working_directory(char* buffer, size_t size);
size_t os_get_executable_path(char* buffer, size_t size);
size_t os_get_bundle_path(char* buffer, size_t size, const char** root);

uintptr_t os_get_win32_window(void);
uintptr_t os_get_win32_instance(void);

uintptr_t os_get_ca_metal_layer(void);

uintptr_t os_get_xcb_connection(void);
uintptr_t os_get_xcb_window(void);

uintptr_t os_get_wl_display(void);
uintptr_t os_get_wl_surface(void);

void os_set_emscripten_loop(bool (*loop)(void*), void* arg);
