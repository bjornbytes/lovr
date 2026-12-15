#include <stdbool.h>
#include <stdint.h>

#pragma once

struct os_window_config;

typedef enum {
  MOUSE_NORMAL,
  MOUSE_RELATIVE
} MouseMode;

typedef enum {
  PERMISSION_AUDIO_CAPTURE,
  PERMISSION_HAND_TRACKING,
  PERMISSION_EYE_TRACKING,
  PERMISSION_BODY_TRACKING,
  PERMISSION_ANCHOR_TRACKING,
  PERMISSION_COUNT
} Permission;

typedef enum {
  PERMISSION_PENDING,
  PERMISSION_GRANTED,
  PERMISSION_DENIED
} PermissionStatus;

bool lovrSystemInit(void);
void lovrSystemDestroy(void);
const char* lovrSystemGetOS(void);
uint32_t lovrSystemGetCoreCount(void);
void lovrSystemOpenConsole(void);
PermissionStatus lovrSystemGetPermissionStatus(Permission permission);
bool lovrSystemRequestPermission(Permission permission);
bool lovrSystemOpenWindow(struct os_window_config* config);
bool lovrSystemIsWindowOpen(void);
bool lovrSystemIsWindowVisible(void);
bool lovrSystemIsWindowFocused(void);
bool lovrSystemIsWindowFullscreen(void);
void lovrSystemSetWindowFullscreen(bool fullscreen);
void lovrSystemGetWindowSize(uint32_t* width, uint32_t* height);
float lovrSystemGetWindowDensity(void);
void lovrSystemPollEvents(double timeout);
bool lovrSystemIsKeyDown(int keycode);
bool lovrSystemWasKeyPressed(int keycode);
bool lovrSystemWasKeyReleased(int keycode);
bool lovrSystemHasKeyRepeat(void);
void lovrSystemSetKeyRepeat(bool repeat);
void lovrSystemGetMousePosition(double* x, double* y);
bool lovrSystemIsMouseDown(int button);
bool lovrSystemWasMousePressed(int button);
bool lovrSystemWasMouseReleased(int button);
MouseMode lovrSystemGetMouseMode(void);
void lovrSystemSetMouseMode(MouseMode mode);
float lovrSystemGetScrollDelta(void);
const char* lovrSystemGetClipboardText(void);
void lovrSystemSetClipboardText(const char* text);
