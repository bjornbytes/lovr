#include "api.h"
#include "headset/headset.h"
#include "data/image.h"
#include "data/modelData.h"
#include "graphics/graphics.h"
#include "timer/timer.h"
#include "core/maf.h"
#include "util.h"
#include <stdlib.h>

StringEntry lovrControllerSkeletonMode[] = {
  [SKELETON_NONE] = ENTRY("none"),
  [SKELETON_CONTROLLER] = ENTRY("controller"),
  [SKELETON_NATURAL] = ENTRY("natural"),
  { 0 }
};

StringEntry lovrHeadsetOrigin[] = {
  [ORIGIN_LOCAL] = ENTRY("local"),
  [ORIGIN_FLOOR] = ENTRY("floor"),
  [ORIGIN_BOUNDS] = ENTRY("bounds"),
  [ORIGIN_WORLD] = ENTRY("world"),
  [ORIGIN_WINDOW] = ENTRY("window"),
  { 0 }
};

StringEntry lovrFoveationLevel[] = {
  [FOVEATION_NONE] = ENTRY("none"),
  [FOVEATION_LOW] = ENTRY("low"),
  [FOVEATION_MEDIUM] = ENTRY("medium"),
  [FOVEATION_HIGH] = ENTRY("high"),
  { 0 }
};

StringEntry lovrFoveationMode[] = {
  [FOVEATION_FIXED] = ENTRY("fixed"),
  [FOVEATION_EYE_TRACKED] = ENTRY("eyetracked"),
  { 0 }
};

StringEntry lovrPassthroughMode[] = {
  [PASSTHROUGH_OPAQUE] = ENTRY("opaque"),
  [PASSTHROUGH_BLEND] = ENTRY("blend"),
  [PASSTHROUGH_ADD] = ENTRY("add"),
  { 0 }
};

StringEntry lovrDevice[] = {
  [DEVICE_HEAD] = ENTRY("head"),
  [DEVICE_FLOOR] = ENTRY("floor"),
  [DEVICE_HAND_LEFT] = ENTRY("hand/left"),
  [DEVICE_HAND_RIGHT] = ENTRY("hand/right"),
  [DEVICE_HAND_LEFT_GRIP] = ENTRY("hand/left/grip"),
  [DEVICE_HAND_RIGHT_GRIP] = ENTRY("hand/right/grip"),
  [DEVICE_HAND_LEFT_POINT] = ENTRY("hand/left/point"),
  [DEVICE_HAND_RIGHT_POINT] = ENTRY("hand/right/point"),
  [DEVICE_HAND_LEFT_PINCH] = ENTRY("hand/left/pinch"),
  [DEVICE_HAND_RIGHT_PINCH] = ENTRY("hand/right/pinch"),
  [DEVICE_HAND_LEFT_POKE] = ENTRY("hand/left/poke"),
  [DEVICE_HAND_RIGHT_POKE] = ENTRY("hand/right/poke"),
  [DEVICE_HAND_LEFT_PALM] = ENTRY("hand/left/palm"),
  [DEVICE_HAND_RIGHT_PALM] = ENTRY("hand/right/palm"),
  [DEVICE_ELBOW_LEFT] = ENTRY("elbow/left"),
  [DEVICE_ELBOW_RIGHT] = ENTRY("elbow/right"),
  [DEVICE_SHOULDER_LEFT] = ENTRY("shoulder/left"),
  [DEVICE_SHOULDER_RIGHT] = ENTRY("shoulder/right"),
  [DEVICE_CHEST] = ENTRY("chest"),
  [DEVICE_WAIST] = ENTRY("waist"),
  [DEVICE_KNEE_LEFT] = ENTRY("knee/left"),
  [DEVICE_KNEE_RIGHT] = ENTRY("knee/right"),
  [DEVICE_FOOT_LEFT] = ENTRY("foot/left"),
  [DEVICE_FOOT_RIGHT] = ENTRY("foot/right"),
  [DEVICE_CAMERA] = ENTRY("camera"),
  [DEVICE_KEYBOARD] = ENTRY("keyboard"),
  [DEVICE_STYLUS] = ENTRY("stylus"),
  [DEVICE_EYE_LEFT] = ENTRY("eye/left"),
  [DEVICE_EYE_RIGHT] = ENTRY("eye/right"),
  [DEVICE_EYE_GAZE] = ENTRY("eye/gaze"),
  [DEVICE_BODY] = ENTRY("body"),
  { 0 }
};

StringEntry lovrDeviceButton[] = {
  [BUTTON_TRIGGER] = ENTRY("trigger"),
  [BUTTON_THUMBSTICK] = ENTRY("thumbstick"),
  [BUTTON_THUMBREST] = ENTRY("thumbrest"),
  [BUTTON_THUMBTAP] = ENTRY("thumbtap"),
  [BUTTON_TOUCHPAD] = ENTRY("touchpad"),
  [BUTTON_GRIP] = ENTRY("grip"),
  [BUTTON_MENU] = ENTRY("menu"),
  [BUTTON_A] = ENTRY("a"),
  [BUTTON_B] = ENTRY("b"),
  [BUTTON_X] = ENTRY("x"),
  [BUTTON_Y] = ENTRY("y"),
  [BUTTON_DPAD_UP] = ENTRY("dpup"),
  [BUTTON_DPAD_DOWN] = ENTRY("dpdown"),
  [BUTTON_DPAD_LEFT] = ENTRY("dpleft"),
  [BUTTON_DPAD_RIGHT] = ENTRY("dpright"),
  [BUTTON_SHOULDER] = ENTRY("shoulder"),
  [BUTTON_NIB] = ENTRY("nib"),
  { 0 }
};

StringEntry lovrDeviceAxis[] = {
  [AXIS_TRIGGER] = ENTRY("trigger"),
  [AXIS_THUMBSTICK] = ENTRY("thumbstick"),
  [AXIS_THUMBREST] = ENTRY("thumbrest"),
  [AXIS_TOUCHPAD] = ENTRY("touchpad"),
  [AXIS_GRIP] = ENTRY("grip"),
  [AXIS_NIB] = ENTRY("nib"),
  { 0 }
};

StringEntry lovrArucoDictionary[] = {
  [ARUCO_4x4_50] = ENTRY("4x4_50"),
  [ARUCO_4x4_100] = ENTRY("4x4_100"),
  [ARUCO_4x4_250] = ENTRY("4x4_250"),
  [ARUCO_4x4_1000] = ENTRY("4x4_1000"),
  [ARUCO_5x5_50] = ENTRY("5x5_50"),
  [ARUCO_5x5_100] = ENTRY("5x5_100"),
  [ARUCO_5x5_250] = ENTRY("5x5_250"),
  [ARUCO_5x5_1000] = ENTRY("5x5_1000"),
  [ARUCO_6x6_50] = ENTRY("6x6_50"),
  [ARUCO_6x6_100] = ENTRY("6x6_100"),
  [ARUCO_6x6_250] = ENTRY("6x6_250"),
  [ARUCO_6x6_1000] = ENTRY("6x6_1000"),
  [ARUCO_7x7_50] = ENTRY("7x7_50"),
  [ARUCO_7x7_100] = ENTRY("7x7_100"),
  [ARUCO_7x7_250] = ENTRY("7x7_250"),
  [ARUCO_7x7_1000] = ENTRY("7x7_1000"),
  { 0 }
};

StringEntry lovrAprilDictionary[] = {
  [APRIL_16H5] = ENTRY("16h5"),
  [APRIL_25H9] = ENTRY("25h9"),
  [APRIL_36H10] = ENTRY("36h10"),
  [APRIL_36H11] = ENTRY("36h11"),
  { 0 }
};

StringEntry lovrScannerType[] = {
  [SCANNER_POINT] = ENTRY("point"),
  [SCANNER_PLANE] = ENTRY("plane"),
  [SCANNER_QR] = ENTRY("qr"),
  [SCANNER_MICRO_QR] = ENTRY("microqr"),
  [SCANNER_ARUCO] = ENTRY("aruco"),
  [SCANNER_APRIL] = ENTRY("april"),
  [SCANNER_IMAGE] = ENTRY("image"),
  [SCANNER_OBJECT] = ENTRY("object"),
  [SCANNER_MESH] = ENTRY("mesh"),
  { 0 }
};

static Device luax_optdevice(lua_State* L, int index) {
  const char* str = luaL_optstring(L, 1, "head");
  if (!strcmp(str, "left")) {
    return DEVICE_HAND_LEFT;
  } else if (!strcmp(str, "right")) {
    return DEVICE_HAND_RIGHT;
  }
  return luax_checkenum(L, 1, Device, "head");
}

static int l_lovrHeadsetConnect(lua_State* L) {
  return luax_pushsuccess(L, lovrHeadsetConnect());
}

static int l_lovrHeadsetGetName(lua_State* L) {
  lua_pushstring(L, lovrHeadsetGetName());
  return 1;
}

static int l_lovrHeadsetGetDriver(lua_State* L) {
  lua_pushstring(L, lovrHeadsetGetDriver());
  return 1;
}

static int l_lovrHeadsetGetFeatures(lua_State* L) {
  HeadsetFeatures features = { 0 };
  lovrHeadsetGetFeatures(&features);
  lua_newtable(L);
  lua_pushboolean(L, features.anchor), lua_setfield(L, -2, "anchor");
  lua_pushboolean(L, features.anchorPersistence), lua_setfield(L, -2, "anchorPersistence");
  lua_pushboolean(L, features.battery), lua_setfield(L, -2, "battery");
  lua_pushboolean(L, features.bodyTracking), lua_setfield(L, -2, "bodyTracking");
  lua_pushboolean(L, features.controllerModel), lua_setfield(L, -2, "controllerModel");
  lua_pushboolean(L, features.controllerSkeleton), lua_setfield(L, -2, "controllerSkeleton");
  lua_pushboolean(L, features.cubeBackground), lua_setfield(L, -2, "cubeBackground");
  lua_pushboolean(L, features.depthSubmission), lua_setfield(L, -2, "depthSubmission");
  lua_pushboolean(L, features.equirectBackground), lua_setfield(L, -2, "equirectBackground");
  lua_pushboolean(L, features.eyeTracking), lua_setfield(L, -2, "eyeTracking");
  lua_pushboolean(L, features.foveation), lua_setfield(L, -2, "foveation");
  lua_pushboolean(L, features.foveationEyeTracked), lua_setfield(L, -2, "foveationEyeTracked");
  lua_pushboolean(L, features.handModel), lua_setfield(L, -2, "handModel");
  lua_pushboolean(L, features.handTracking), lua_setfield(L, -2, "handTracking");
  lua_pushboolean(L, features.handTrackingElbow), lua_setfield(L, -2, "handTrackingElbow");
  lua_pushboolean(L, features.keyboardTracking), lua_setfield(L, -2, "keyboardTracking");
  lua_pushboolean(L, features.layerColor), lua_setfield(L, -2, "layerColor");
  lua_pushboolean(L, features.layerCurve), lua_setfield(L, -2, "layerCurve");
  lua_pushboolean(L, features.layerDepthTest), lua_setfield(L, -2, "layerDepthTest");
  lua_pushboolean(L, features.layerFilter), lua_setfield(L, -2, "layerFilter");
  lua_pushboolean(L, features.overlay), lua_setfield(L, -2, "overlay");
  lua_pushboolean(L, features.passthrough), lua_setfield(L, -2, "passthrough");
  lua_pushboolean(L, features.proximity), lua_setfield(L, -2, "proximity");
  lua_pushboolean(L, features.refreshRate), lua_setfield(L, -2, "refreshRate");
  lua_pushboolean(L, features.viveTrackers), lua_setfield(L, -2, "viveTrackers");
  lua_pushboolean(L, features.window), lua_setfield(L, -2, "window");
  return 1;
}

static int l_lovrHeadsetIsScannerSupported(lua_State* L) {
  ScannerType type = luax_checkenum(L, 1, ScannerType, NULL);
  bool supported = lovrHeadsetIsScannerSupported(type);
  lua_pushboolean(L, supported);
  return 1;
}

static int l_lovrHeadsetGetOrigin(lua_State* L) {
  luax_pushenum(L, HeadsetOrigin, lovrHeadsetGetOrigin());
  return 1;
}

static int l_lovrHeadsetGetOriginPose(lua_State* L) {
  HeadsetOrigin origin = luax_checkenum(L, 1, HeadsetOrigin, NULL);
  float position[3], orientation[4], angle, ax, ay, az;
  if (lovrHeadsetGetOriginPose(origin, position, orientation)) {
    quat_getAngleAxis(orientation, &angle, &ax, &ay, &az);
    lua_pushnumber(L, position[0]);
    lua_pushnumber(L, position[1]);
    lua_pushnumber(L, position[2]);
    lua_pushnumber(L, angle);
    lua_pushnumber(L, ax);
    lua_pushnumber(L, ay);
    lua_pushnumber(L, az);
  } else {
    for (int i = 0; i < 7; i++) {
      lua_pushnumber(L, 0.);
    }
  }
  return 7;
}

static int l_lovrHeadsetGetWorldKey(lua_State* L) {
  uint8_t id[16];
  if (!lovrHeadsetGetWorldKey(id)) {
    lua_pushnil(L);
  } else {
    luaL_Buffer buffer;
    luaL_buffinit(L, &buffer);
    for (int i = 0; i < 16; i++) {
      for (int j = 0; j < 2; j++) {
        uint8_t nibble = j == 0 ? (id[i] >> 4) : (id[i] & 0xf);
        luaL_addchar(&buffer, nibble >= 0xa ? 'a' + nibble - 0xa : '0' + nibble);
      }
    }
    luaL_pushresult(&buffer);
  }
  return 1;
}

static int l_lovrHeadsetStart(lua_State* L) {
  return luax_pushsuccess(L, lovrHeadsetStart());
}

static int l_lovrHeadsetStop(lua_State* L) {
  lovrHeadsetStop();
  return 0;
}

static int l_lovrHeadsetIsActive(lua_State* L) {
  lua_pushboolean(L, lovrHeadsetIsActive());
  return 1;
}

static int l_lovrHeadsetIsVisible(lua_State* L) {
  bool main;
  bool visible = lovrHeadsetIsVisible(&main);
  lua_pushboolean(L, visible);
  lua_pushboolean(L, main);
  return 2;
}

static int l_lovrHeadsetIsFullscreen(lua_State* L) {
  lua_pushboolean(L, lovrHeadsetIsFullscreen());
  return 1;
}

static int l_lovrHeadsetSetFullscreen(lua_State* L) {
  bool fullscreen = lua_toboolean(L, 1);
  lovrHeadsetSetFullscreen(fullscreen);
  return 1;
}

static int l_lovrHeadsetIsFocused(lua_State* L) {
  lua_pushboolean(L, lovrHeadsetIsFocused());
  return 1;
}

static int l_lovrHeadsetIsMounted(lua_State* L) {
  lua_pushboolean(L, lovrHeadsetIsMounted());
  return 1;
}

static int l_lovrHeadsetPollEvents(lua_State* L) {
  luax_assert(L, lovrHeadsetPollEvents());
  return 0;
}

static int l_lovrHeadsetUpdate(lua_State* L) {
  luax_assert(L, lovrHeadsetUpdate());
  return 0;
}

static int l_lovrHeadsetGetDisplayWidth(lua_State* L) {
  uint32_t width, height;
  lovrHeadsetGetDisplayDimensions(&width, &height);
  lua_pushinteger(L, width);
  return 1;
}

static int l_lovrHeadsetGetDisplayHeight(lua_State* L) {
  uint32_t width, height;
  lovrHeadsetGetDisplayDimensions(&width, &height);
  lua_pushinteger(L, height);
  return 1;
}

static int l_lovrHeadsetGetDisplayDimensions(lua_State* L) {
  uint32_t width, height;
  lovrHeadsetGetDisplayDimensions(&width, &height);
  lua_pushinteger(L, width);
  lua_pushinteger(L, height);
  return 2;
}

static int l_lovrHeadsetGetRefreshRate(lua_State* L) {
  float refreshRate = lovrHeadsetGetRefreshRate();
  if (refreshRate == 0.f) {
    lua_pushnil(L);
  } else {
    lua_pushnumber(L, refreshRate);
  }
  return 1;
}

static int l_lovrHeadsetSetRefreshRate(lua_State* L) {
  float refreshRate = luax_checkfloat(L, 1);
  bool success = lovrHeadsetSetRefreshRate(refreshRate);
  lua_pushboolean(L, success);
  return 1;
}

static int l_lovrHeadsetGetRefreshRates(lua_State* L) {
  uint32_t count;
  const float* refreshRates = lovrHeadsetGetRefreshRates(&count);

  if (!refreshRates) {
    lua_pushnil(L);
  } else {
    lua_createtable(L, count, 0);
    for (uint32_t i = 0; i < count; i++) {
      lua_pushnumber(L, refreshRates[i]);
      lua_rawseti(L, -2, i + 1);
    }
  }

  return 1;
}

static int l_lovrHeadsetGetFoveation(lua_State* L) {
  FoveationLevel level;
  bool dynamic;
  FoveationMode mode;
  lovrHeadsetGetFoveation(&level, &dynamic, &mode);
  luax_pushenum(L, FoveationLevel, level);
  lua_pushboolean(L, dynamic);
  luax_pushenum(L, FoveationMode, mode);
  return 3;
}

static int l_lovrHeadsetSetFoveation(lua_State* L) {
  if (lua_isnoneornil(L, 1)) {
    bool success = lovrHeadsetSetFoveation(FOVEATION_NONE, false, FOVEATION_FIXED);
    lua_pushboolean(L, success);
    return 1;
  } else {
    FoveationLevel level = luax_checkenum(L, 1, FoveationLevel, NULL);
    bool dynamic = lua_isnoneornil(L, 2) ? true : lua_toboolean(L, 2);
    FoveationMode mode = luax_checkenum(L, 3, FoveationMode, "eyetracked");
    bool success = lovrHeadsetSetFoveation(level, dynamic, mode);
    lua_pushboolean(L, success);
    return 1;
  }
}

static int l_lovrHeadsetGetMask(lua_State* L) {
  Mesh* mesh;
  luax_assert(L, lovrHeadsetGetMask(&mesh));
  luax_pushtype(L, Mesh, mesh);
  return 1;
}

static int l_lovrHeadsetIsHDR(lua_State* L) {
  lua_pushboolean(L, lovrHeadsetIsHDR());
  return 1;
}

static int l_lovrHeadsetGetPassthrough(lua_State* L) {
  PassthroughMode mode = lovrHeadsetGetPassthrough();
  luax_pushenum(L, PassthroughMode, mode);
  return 1;
}

static int l_lovrHeadsetSetPassthrough(lua_State* L) {
  PassthroughMode mode;

  if (lua_isnoneornil(L, 1)) {
    mode = PASSTHROUGH_DEFAULT;
  } else if (lua_isboolean(L, 1)) {
    mode = lua_toboolean(L, 1) ? PASSTHROUGH_TRANSPARENT : PASSTHROUGH_OPAQUE;
  } else {
    mode = luax_checkenum(L, 1, PassthroughMode, NULL);
  }

  bool success = lovrHeadsetSetPassthrough(mode);
  lua_pushboolean(L, success);
  return 1;
}

static int l_lovrHeadsetGetPassthroughModes(lua_State* L) {
  lua_createtable(L, 0, 3);
  for (int i = 0; lovrPassthroughMode[i].length > 0; i++) {
    lua_pushlstring(L, lovrPassthroughMode[i].string, lovrPassthroughMode[i].length);
    lua_pushboolean(L, lovrHeadsetIsPassthroughSupported(i));
    lua_settable(L, -3);
  }
  return 1;
}

static int l_lovrHeadsetGetViewCount(lua_State* L) {
  lua_pushinteger(L, lovrHeadsetGetViewCount());
  return 1;
}

static int l_lovrHeadsetGetViewPose(lua_State* L) {
  float position[3], orientation[4];
  uint32_t view = luax_checku32(L, 1) - 1;
  if (!lovrHeadsetGetViewPose(view, position, orientation)) {
    lua_pushnil(L);
    return 1;
  }
  float angle, ax, ay, az;
  quat_getAngleAxis(orientation, &angle, &ax, &ay, &az);
  lua_pushnumber(L, position[0]);
  lua_pushnumber(L, position[1]);
  lua_pushnumber(L, position[2]);
  lua_pushnumber(L, angle);
  lua_pushnumber(L, ax);
  lua_pushnumber(L, ay);
  lua_pushnumber(L, az);
  return 7;
}

static int l_lovrHeadsetGetViewAngles(lua_State* L) {
  float left, right, up, down;
  uint32_t view = luax_checku32(L, 1) - 1;
  if (!lovrHeadsetGetViewAngles(view, &left, &right, &up, &down)) {
    lua_pushnil(L);
    return 1;
  }
  lua_pushnumber(L, left);
  lua_pushnumber(L, right);
  lua_pushnumber(L, up);
  lua_pushnumber(L, down);
  return 4;
}

static int l_lovrHeadsetGetClipDistance(lua_State* L) {
  float clipNear, clipFar;
  lovrHeadsetGetClipDistance(&clipNear, &clipFar);
  lua_pushnumber(L, clipNear);
  lua_pushnumber(L, clipFar);
  return 2;
}

static int l_lovrHeadsetSetClipDistance(lua_State* L) {
  float clipNear = luax_checkfloat(L, 1);
  float clipFar = luax_checkfloat(L, 2);
  lovrHeadsetSetClipDistance(clipNear, clipFar);
  return 0;
}

static int l_lovrHeadsetGetWindowWidth(lua_State* L) {
  float width, height, depth;
  luax_assert(L, lovrHeadsetGetWindowDimensions(&width, &height, &depth));
  lua_pushnumber(L, width);
  return 1;
}

static int l_lovrHeadsetGetWindowHeight(lua_State* L) {
  float width, height, depth;
  luax_assert(L, lovrHeadsetGetWindowDimensions(&width, &height, &depth));
  lua_pushnumber(L, height);
  return 1;
}

static int l_lovrHeadsetGetWindowDepth(lua_State* L) {
  float width, height, depth;
  luax_assert(L, lovrHeadsetGetWindowDimensions(&width, &height, &depth));
  lua_pushnumber(L, depth);
  return 1;
}

static int l_lovrHeadsetGetWindowDimensions(lua_State* L) {
  float width, height, depth;
  luax_assert(L, lovrHeadsetGetWindowDimensions(&width, &height, &depth));
  lua_pushnumber(L, width);
  lua_pushnumber(L, height);
  lua_pushnumber(L, depth);
  return 3;
}

static int l_lovrHeadsetGetBoundsWidth(lua_State* L) {
  float width, depth;
  lovrHeadsetGetBoundsDimensions(&width, &depth);
  lua_pushnumber(L, width);
  return 1;
}

static int l_lovrHeadsetGetBoundsDepth(lua_State* L) {
  float width, depth;
  lovrHeadsetGetBoundsDimensions(&width, &depth);
  lua_pushnumber(L, depth);
  return 1;
}

static int l_lovrHeadsetGetBoundsDimensions(lua_State* L) {
  float width, depth;
  lovrHeadsetGetBoundsDimensions(&width, &depth);
  lua_pushnumber(L, width);
  lua_pushnumber(L, depth);
  return 2;
}

static bool luax_getpose(lua_State* L, int index, float* position, float* orientation) {
  if (lua_type(L, index) == LUA_TUSERDATA) {
    Model* model = luax_checktype(L, index, Model);
    return lovrHeadsetGetModelPose(model, position, orientation);
  } else {
    Device device = luax_optdevice(L, index);
    return lovrHeadsetGetPose(device, position, orientation);
  }
}

static int l_lovrHeadsetIsTracked(lua_State* L) {
  float position[3], orientation[4];
  lua_pushboolean(L, luax_getpose(L, 1, position, orientation));
  return 1;
}

static int l_lovrHeadsetGetPose(lua_State* L) {
  float position[3], orientation[4];
  if (luax_getpose(L, 1, position, orientation)) {
    float angle, ax, ay, az;
    quat_getAngleAxis(orientation, &angle, &ax, &ay, &az);
    lua_pushnumber(L, position[0]);
    lua_pushnumber(L, position[1]);
    lua_pushnumber(L, position[2]);
    lua_pushnumber(L, angle);
    lua_pushnumber(L, ax);
    lua_pushnumber(L, ay);
    lua_pushnumber(L, az);
    return 7;
  }
  for (int i = 0; i < 7; i++) {
    lua_pushnumber(L, 0.);
  }
  return 7;
}

static int l_lovrHeadsetGetPosition(lua_State* L) {
  float position[3], orientation[4];
  if (luax_getpose(L, 1, position, orientation)) {
    lua_pushnumber(L, position[0]);
    lua_pushnumber(L, position[1]);
    lua_pushnumber(L, position[2]);
    return 3;
  }
  for (int i = 0; i < 3; i++) {
    lua_pushnumber(L, 0.);
  }
  return 3;
}

static int l_lovrHeadsetGetOrientation(lua_State* L) {
  float position[3], orientation[4];
  if (luax_getpose(L, 1, position, orientation)) {
    float angle, ax, ay, az;
    quat_getAngleAxis(orientation, &angle, &ax, &ay, &az);
    lua_pushnumber(L, angle);
    lua_pushnumber(L, ax);
    lua_pushnumber(L, ay);
    lua_pushnumber(L, az);
    return 4;
  }
  for (int i = 0; i < 4; i++) {
    lua_pushnumber(L, 0.);
  }
  return 4;
}

static int l_lovrHeadsetGetDirection(lua_State* L) {
  float position[3], orientation[4];
  if (luax_getpose(L, 1, position, orientation)) {
    float direction[3];
    quat_getDirection(orientation, direction);
    lua_pushnumber(L, direction[0]);
    lua_pushnumber(L, direction[1]);
    lua_pushnumber(L, direction[2]);
    return 3;
  }
  for (int i = 0; i < 3; i++) {
    lua_pushnumber(L, 0.);
  }
  return 3;
}

static int l_lovrHeadsetGetVelocity(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  float velocity[3], angularVelocity[3];
  if (lovrHeadsetGetVelocity(device, velocity, angularVelocity)) {
    lua_pushnumber(L, velocity[0]);
    lua_pushnumber(L, velocity[1]);
    lua_pushnumber(L, velocity[2]);
    return 3;
  }
  for (int i = 0; i < 3; i++) {
    lua_pushnumber(L, 0.);
  }
  return 3;
}

static int l_lovrHeadsetGetAngularVelocity(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  float velocity[3], angularVelocity[3];
  if (lovrHeadsetGetVelocity(device, velocity, angularVelocity)) {
    lua_pushnumber(L, angularVelocity[0]);
    lua_pushnumber(L, angularVelocity[1]);
    lua_pushnumber(L, angularVelocity[2]);
    return 3;
  }
  for (int i = 0; i < 3; i++) {
    lua_pushnumber(L, 0.);
  }
  return 3;
}

static int l_lovrHeadsetIsDown(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  DeviceButton button = luax_checkenum(L, 2, DeviceButton, NULL);
  bool down, changed;
  if (lovrHeadsetIsDown(device, button, &down, &changed)) {
    lua_pushboolean(L, down);
    return 1;
  }
  lua_pushnil(L);
  return 1;
}

static int l_lovrHeadsetWasPressed(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  DeviceButton button = luax_checkenum(L, 2, DeviceButton, NULL);
  bool down, changed;
  if (lovrHeadsetIsDown(device, button, &down, &changed)) {
    lua_pushboolean(L, down && changed);
    return 1;
  }
  lua_pushboolean(L, false);
  return 1;
}

static int l_lovrHeadsetWasReleased(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  DeviceButton button = luax_checkenum(L, 2, DeviceButton, NULL);
  bool down, changed;
  if (lovrHeadsetIsDown(device, button, &down, &changed)) {
    lua_pushboolean(L, !down && changed);
    return 1;
  }
  lua_pushboolean(L, false);
  return 1;
}

static int l_lovrHeadsetIsTouched(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  DeviceButton button = luax_checkenum(L, 2, DeviceButton, NULL);
  bool touched;
  if (lovrHeadsetIsTouched(device, button, &touched)) {
    lua_pushboolean(L, touched);
    return 1;
  }
  lua_pushnil(L);
  return 1;
}

static const int axisCounts[MAX_AXES] = {
  [AXIS_TRIGGER] = 1,
  [AXIS_THUMBSTICK] = 2,
  [AXIS_THUMBREST] = 1,
  [AXIS_TOUCHPAD] = 2,
  [AXIS_GRIP] = 1,
  [AXIS_NIB] = 1
};

static int l_lovrHeadsetGetAxis(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  DeviceAxis axis = luax_checkenum(L, 2, DeviceAxis, NULL);
  int count = axisCounts[axis];
  float value[4];
  if (lovrHeadsetGetAxis(device, axis, value)) {
    for (int i = 0; i < count; i++) {
      lua_pushnumber(L, value[i]);
    }
    return count;
  }
  for (int i = 0; i < count; i++) {
    lua_pushnumber(L, 0.);
  }
  return count;
}

static int l_lovrHeadsetGetSkeleton(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  uint32_t jointCount = (device == DEVICE_BODY) ? BODY_JOINT_COUNT : HAND_JOINT_COUNT;
  float poses[MAX(BODY_JOINT_COUNT, HAND_JOINT_COUNT) * 8];
  SkeletonSource source = SOURCE_UNKNOWN;
  if (lovrHeadsetGetSkeleton(device, poses, &source)) {
    if (!lua_istable(L, 2)) {
      lua_createtable(L, jointCount, 0);
    } else {
      lua_settop(L, 2);
    }

    for (uint32_t i = 0; i < jointCount; i++) {
      lua_createtable(L, 8, 0);

      float angle, ax, ay, az;
      float* pose = poses + i * 8;
      quat_getAngleAxis(pose + 4, &angle, &ax, &ay, &az);
      lua_pushnumber(L, pose[0]);
      lua_pushnumber(L, pose[1]);
      lua_pushnumber(L, pose[2]);
      lua_pushnumber(L, pose[3]);
      lua_pushnumber(L, angle);
      lua_pushnumber(L, ax);
      lua_pushnumber(L, ay);
      lua_pushnumber(L, az);
      lua_rawseti(L, -9, 8);
      lua_rawseti(L, -8, 7);
      lua_rawseti(L, -7, 6);
      lua_rawseti(L, -6, 5);
      lua_rawseti(L, -5, 4);
      lua_rawseti(L, -4, 3);
      lua_rawseti(L, -3, 2);
      lua_rawseti(L, -2, 1);

      lua_pushnumber(L, pose[3]);
      lua_setfield(L, -2, "radius");

      lua_rawseti(L, -2, i + 1);
    }

    if (source != SOURCE_UNKNOWN) {
      lua_pushboolean(L, source == SOURCE_CONTROLLER);
      lua_setfield(L, -2, "controller");
    }

    return 1;
  }
  lua_pushnil(L);
  return 1;
}

static int l_lovrHeadsetGetBattery(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  float level;
  bool charging;
  if (lovrHeadsetGetBattery(device, &level, &charging)) {
    lua_pushnumber(L, level);
    lua_pushboolean(L, charging);
    return 2;
  } else {
    lua_pushnil(L);
    return 1;
  }
}

static int l_lovrHeadsetVibrate(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  float strength = luax_optfloat(L, 2, 1.f);
  float duration = luax_optfloat(L, 3, .5f);
  float frequency = luax_optfloat(L, 4, 0.f);
  bool success = lovrHeadsetVibrate(device, strength, duration, frequency);
  lua_pushboolean(L, success);
  return 1;
}

static int l_lovrHeadsetStopVibration(lua_State* L) {
  Device device = luax_optdevice(L, 1);
  lovrHeadsetStopVibration(device);
  return 0;
}

static int l_lovrHeadsetGetModelKeys(lua_State* L) {
  uint32_t count;
  const uint64_t* keys = lovrHeadsetGetModelKeys(&count);
  lua_createtable(L, (int) count, 0);
  for (uint32_t i = 0; i < count; i++) {
    lua_pushlightuserdata(L, (void*) (uintptr_t) keys[i]);
    lua_rawseti(L, -2, i + 1);
  }
  return 1;
}

static bool luax_loadmodel(void** context) {
  uint64_t key = (uint64_t) (uintptr_t) *context;
  ModelData* modelData = lovrHeadsetNewModelData(key);
  if (!modelData) return false;

  ModelInfo info = {
    .data = modelData,
    .materials = true,
    .mipmaps = true
  };

  Model* model = lovrModelCreate(&info);
  lovrRelease(modelData, lovrModelDataDestroy);
  *context = model;
  return !!model;
}

static int luax_pushmodel(lua_State* L, bool success, void* context) {
  if (!success) return 0;
  luax_pushtype(L, Model, context);
  lovrRelease(context, lovrModelDestroy);
  return 1;
}

static int l_lovrHeadsetNewModel(lua_State* L) {
  uint64_t key;

  if (lua_islightuserdata(L, 1)) {
    key = (uint64_t) (uintptr_t) lua_topointer(L, 1);
  } else if (lua_type(L, 1) == LUA_TSTRING) { // Deprecated
    switch (luax_optdevice(L, 1)) {
      case DEVICE_HAND_LEFT: key = 1; break;
      case DEVICE_HAND_RIGHT: key = 2; break;
      default: return 0;
    }
  } else {
    return luax_typeerror(L, 1, "lightuserdata");
  }

  return luax_yieldjob(L, luax_loadmodel, luax_pushmodel, (void*) (uintptr_t) key, 1);
}

static int l_lovrHeadsetAnimate(lua_State* L) {
  Model* model = luax_checktype(L, 1, Model);
  lua_pushboolean(L, lovrHeadsetAnimate(model));
  return 1;
}

static void luax_checkimages(lua_State* L, int index, Image** images, uint32_t capacity, uint32_t* count, uint32_t* layers) {
  if (lua_istable(L, index)) {
    uint32_t length = luax_len(L, 1);
    luax_check(L, length <= capacity, "Too many images!");
    for (uint32_t i = 0; i < length; i++) {
      lua_rawgeti(L, 1, i + 1);
      Image* image = luax_checkimage(L, -1);
      luax_check(L, image, "Expected a table of Images");
      luax_check(L, i == 0 || lovrImageGetWidth(image, 0) == lovrImageGetWidth(images[0], 0), "Layer image sizes must match");
      luax_check(L, i == 0 || lovrImageGetHeight(image, 0) == lovrImageGetHeight(images[0], 0), "Layer image sizes must match");
      luax_check(L, lovrImageGetLayerCount(image) == 1, "When providing a table of Images, they can only have a single array layer");
      luax_check(L, lovrImageGetFormat(image) == FORMAT_RGBA8, "Currently, Layer images must be rgba8");
      images[i] = image;
      lua_pop(L, 1);
    }
    *layers = length;
    *count = length;
  } else {
    images[0] = luax_checkimage(L, 1);
    luax_check(L, lovrImageGetFormat(images[0]) == FORMAT_RGBA8, "Currently, Layer images must be rgba8");
    *layers = lovrImageGetLayerCount(images[0]);
    *count = 1;
  }
}

static int l_lovrHeadsetSetBackground(lua_State* L) {
  uint32_t width = 0;
  uint32_t height = 0;
  uint32_t layers = 0;
  Image* images[6];
  uint32_t imageCount = 0;
  Texture* texture = NULL;

  if (lua_isnoneornil(L, 1)) {
    lovrHeadsetSetBackground(0, 0, 0);
    return 0;
  } else if ((texture = luax_totype(L, 1, Texture)) != NULL) {
    const TextureInfo* info = lovrTextureGetInfo(texture);
    width = info->width;
    height = info->height;
    layers = info->layers;
  } else {
    luax_checkimages(L, 1, images, COUNTOF(images), &imageCount, &layers);
    luax_check(L, imageCount > 1, "Must have at least 1 image");
    width = lovrImageGetWidth(images[0], 0);
    height = lovrImageGetHeight(images[0], 0);
  }

  luax_check(L, layers == 1 || layers == 6, "Currently, background must have 1 or 6 layers");

  Texture* background = lovrHeadsetSetBackground(width, height, layers);

  if (!background) {
    for (uint32_t i = 0; i < imageCount; i++) {
      lovrRelease(images[i], lovrImageDestroy);
    }
    luax_assert(L, false);
  }

  if (texture) {
    uint32_t srcOffset[4] = { 0 };
    uint32_t dstOffset[4] = { 0 };
    uint32_t extent[3] = { width, height, layers };
    luax_assert(L, lovrTextureCopy(texture, background, srcOffset, dstOffset, extent));
  } else if (imageCount > 0) {
    for (uint32_t i = 0; i < imageCount; i++) {
      uint32_t texOffset[4] = { 0, 0, i, 0 };
      uint32_t imgOffset[4] = { 0, 0, 0, 0 };
      uint32_t extent[3] = { width, height, lovrImageGetLayerCount(images[i]) };
      luax_assert(L, lovrTextureSetPixels(background, images[i], texOffset, imgOffset, extent));
      lovrRelease(images[i], lovrImageDestroy);
    }
  }

  return 0;
}

static int l_lovrHeadsetGetLayers(lua_State* L) {
  bool main;
  uint32_t count;
  Layer** layers = lovrHeadsetGetLayers(&count, &main);
  lua_createtable(L, (int) count, 0);
  for (uint32_t i = 0; i < count; i++) {
    luax_pushtype(L, Layer, layers[i]);
    lua_rawseti(L, -2, (int) i + 1);
  }
  lua_pushboolean(L, main);
  lua_setfield(L, -2, "main");
  return 1;
}

static int l_lovrHeadsetSetLayers(lua_State* L) {
  Layer* layers[MAX_LAYERS];
  uint32_t count = 0;
  bool main = true;
  if (lua_type(L, 1) == LUA_TTABLE) {
    count = luax_len(L, 1);
    luax_check(L, count <= MAX_LAYERS, "Too many layers (max is %d)", MAX_LAYERS);
    for (uint32_t i = 0; i < count; i++) {
      lua_rawgeti(L, 1, (int) i + 1);
      layers[i] = luax_checktype(L, -1, Layer);
      lua_pop(L, 1);
    }
    lua_getfield(L, 1, "main");
    if (!lua_isnil(L, -1)) main = lua_toboolean(L, -1);
    lua_pop(L, 1);
  } else {
    count = lua_gettop(L);
    luax_check(L, count <= MAX_LAYERS, "Too many layers (max is %d)", MAX_LAYERS);
    for (uint32_t i = 0; i < count; i++) {
      layers[i] = luax_checktype(L, (int) i + 1, Layer);
    }
  }
  bool success = lovrHeadsetSetLayers(layers, count, main);
  luax_assert(L, success);
  return 0;
}

static int l_lovrHeadsetGetTexture(lua_State* L) {
  Texture* texture = NULL;
  bool success = lovrHeadsetGetTexture(&texture);
  luax_assert(L, success);
  luax_pushtype(L, Texture, texture);
  return 1;
}

static int l_lovrHeadsetGetDepthTexture(lua_State* L) {
  Texture* texture = NULL;
  bool success = lovrHeadsetGetDepthTexture(&texture);
  luax_assert(L, success);
  luax_pushtype(L, Texture, texture);
  return 1;
}

static int l_lovrHeadsetGetFoveationTexture(lua_State* L) {
  Texture* texture = NULL;
  bool success = lovrHeadsetGetFoveationTexture(&texture);
  luax_assert(L, success);
  luax_pushtype(L, Texture, texture);
  return 1;
}

static int l_lovrHeadsetGetPass(lua_State* L) {
  Pass* pass = NULL;
  bool success = lovrHeadsetGetPass(&pass);
  luax_assert(L, success);
  luax_pushtype(L, Pass, pass);
  return 1;
}

static int l_lovrHeadsetSubmit(lua_State* L) {
  luax_assert(L, lovrHeadsetSubmit());
  return 0;
}

static int l_lovrHeadsetSetPosition(lua_State* L) {
  Device device = luax_checkenum(L, 1, Device, NULL);
  float position[3], orientation[4];
  lovrHeadsetGetPose(device, position, orientation);
  luax_readvec3(L, 2, position, NULL);
  lovrHeadsetSetPose(device, position, orientation);
  return 0;
}

static int l_lovrHeadsetSetOrientation(lua_State* L) {
  Device device = luax_checkenum(L, 1, Device, NULL);
  float position[3], orientation[4];
  lovrHeadsetGetPose(device, position, orientation);
  luax_readquat(L, 2, orientation, NULL);
  lovrHeadsetSetPose(device, position, orientation);
  return 0;
}

static int l_lovrHeadsetSetPose(lua_State* L) {
  Device device = luax_checkenum(L, 1, Device, NULL);
  int index = 2;
  float position[3], orientation[4];
  index = luax_readvec3(L, index, position, NULL);
  index = luax_readquat(L, index, orientation, NULL);
  lovrHeadsetSetPose(device, position, orientation);
  return 0;
}

static int l_lovrHeadsetSetButton(lua_State* L) {
  Device device = luax_checkenum(L, 1, Device, NULL);
  DeviceButton button = luax_checkenum(L, 2, DeviceButton, NULL);
  bool down = lua_toboolean(L, 3);
  lovrHeadsetSetButton(device, button, down);
  return 0;
}

static int luax_pushscanner(lua_State* L, bool success, void* future) {
  if (!success) return 0;
  Scanner* scanner = lovrScannerCreateComplete(future);
  luax_pushtype(L, Scanner, scanner);
  return true;
}

static int l_lovrHeadsetNewScanner(lua_State* L) {
  ScannerInfo info = { 0 };

  info.type = luax_checkenum(L, 1, ScannerType, NULL);

  if (info.type == SCANNER_APRIL || info.type == SCANNER_ARUCO) {
    luaL_checktype(L, 2, LUA_TTABLE);
    lua_getfield(L, 2, "dictionary");
    luax_check(L, !lua_isnil(L, -1), "Marker dictionary is required");
    if (info.type == SCANNER_APRIL) {
      info.aprilDictionary = luax_checkenum(L, -1, AprilDictionary, NULL);
    } else {
      info.arucoDictionary = luax_checkenum(L, -1, ArucoDictionary, NULL);
    }
    lua_pop(L, 1);
  }

  if (lua_istable(L, 2)) {
    lua_getfield(L, 2, "width");
    info.width = luax_optfloat(L, -1, 0.f);
    lua_pop(L, 1);

    lua_getfield(L, 2, "images");
    if (info.type == SCANNER_IMAGE && lua_istable(L, -1)) {
      lua_pushnil(L);
      while (lua_next(L, -2) != 0) {
        info.imageCount++;
        lua_pop(L, 1);
      }

      info.images = lovrMalloc(info.imageCount * sizeof(ReferenceImage));

      int i = 0;
      bool valid = true;
      lua_pushnil(L);
      while (lua_next(L, -2) != 0) {
        ReferenceImage* image = &info.images[i];
        image->label = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : NULL;
        image->image = luax_totype(L, -1, Image);
        valid &= image->label && image->image;
        lua_pop(L, 1);
        i++;
      }

      if (!valid) {
        lovrFree(info.images);
        return luaL_error(L, "Scanner images should be a table with string keys and Image values");
      }
    }
    lua_pop(L, 1);

    lua_getfield(L, 2, "static");
    info.isStatic = lua_toboolean(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 2, "storage");
    info.storage = lua_toboolean(L, -1);
    lua_pop(L, 1);
  }

  Future* future = lovrScannerCreate(&info);
  lovrFree(info.images);
  luax_assert(L, future);

  return luax_yieldfuture(L, future, luax_pushscanner);
}

static int l_lovrHeadsetNewLayer(lua_State* L) {
  LayerInfo info = { .filter = true };

  int index;
  Image* images[2];
  uint32_t imageCount = 0;
  Texture* texture = NULL;
  uint32_t arraySize = 0;

  if (lua_type(L, 1) == LUA_TNUMBER) {
    info.width = luax_checku32(L, 1);
    info.height = luax_checku32(L, 2);
    arraySize = 1;
    index = 3;
  } else if ((texture = luax_totype(L, 1, Texture)) != NULL) {
    const TextureInfo* textureInfo = lovrTextureGetInfo(texture);
    luax_check(L, textureInfo->format == FORMAT_RGBA8, "Currently, Layer images must be rgba8");
    info.width = textureInfo->width;
    info.height = textureInfo->height;
    arraySize = textureInfo->layers;
    index = 2;
  } else {
    luax_checkimages(L, 2, images, COUNTOF(images), &imageCount, &arraySize);
    luax_check(L, imageCount > 1, "Must have at least 1 image");
    info.width = lovrImageGetWidth(images[0], 0);
    info.height = lovrImageGetHeight(images[0], 0);
    index = 2;
  }

  info.stereo = arraySize == 2;
  info.immutable = texture || imageCount > 0;

  if (lua_istable(L, index)) {
    lua_getfield(L, index, "stereo");
    if (!lua_isnil(L, -1)) info.stereo = lua_toboolean(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, index, "static");
    if (!lua_isnil(L, -1)) info.immutable = lua_toboolean(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, index, "transparent");
    if (!lua_isnil(L, -1)) info.transparent = lua_toboolean(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, index, "filter");
    if (!lua_isnil(L, -1)) info.filter = lua_toboolean(L, -1);
    lua_pop(L, 1);
  }

  if (texture || imageCount > 0) {
    uint32_t expected = 1 << info.stereo;
    luax_check(L, arraySize == expected, "Expected %d images for %s layer", expected, info.stereo ? "stereo" : "mono");
  }

  Layer* layer = lovrLayerCreate(&info);
  luax_assert(L, layer);

  if (texture || imageCount > 0) {
    Texture* layerTexture = lovrLayerGetTexture(layer);

    if (!layerTexture && imageCount > 0) {
      for (uint32_t i = 0; i < imageCount; i++) {
        lovrRelease(images[i], lovrImageDestroy);
      }
    }

    luax_assert(L, layerTexture);

    if (texture) {
      uint32_t srcOffset[4] = { 0 };
      uint32_t dstOffset[4] = { 0 };
      uint32_t extent[3] = { info.width, info.height, arraySize };
      luax_assert(L, lovrTextureCopy(texture, layerTexture, srcOffset, dstOffset, extent));
    } else if (imageCount > 0) {
      for (uint32_t i = 0; i < imageCount; i++) {
        uint32_t texOffset[4] = { 0, 0, i, 0 };
        uint32_t imgOffset[4] = { 0, 0, 0, 0 };
        uint32_t extent[3] = { info.width, info.height, lovrImageGetLayerCount(images[i]) };
        luax_assert(L, lovrTextureSetPixels(layerTexture, images[i], texOffset, imgOffset, extent));
        lovrRelease(images[i], lovrImageDestroy);
      }
    }
  }

  luax_pushtype(L, Layer, layer);
  lovrRelease(layer, lovrLayerDestroy);
  return 1;
}

static int l_lovrHeadsetGetHands(lua_State* L) {
  if (lua_istable(L, 1)) {
    lua_settop(L, 1);
  } else {
    lua_newtable(L);
  }

  int count = 0;
  float position[3], orientation[4];
  Device hands[] = { DEVICE_HAND_LEFT, DEVICE_HAND_RIGHT };
  for (size_t i = 0; i < COUNTOF(hands); i++) {
    if (lovrHeadsetGetPose(hands[i], position, orientation)) {
      luax_pushenum(L, Device, hands[i]);
      lua_rawseti(L, -2, ++count);
    }
  }
  lua_pushnil(L);
  lua_rawseti(L, -2, ++count);
  return 1;
}

// Deprecated

static int l_lovrHeadsetIsSeated(lua_State* L) {
  lua_pushboolean(L, lovrHeadsetGetOrigin() == ORIGIN_LOCAL);
  return 1;
}

static int l_lovrHeadsetGetDeltaTime(lua_State* L) {
  double dt = lovrHeadsetGetDeltaTime();
  lua_pushnumber(L, dt == 0. ? lovrTimerGetDelta() : dt);
  return 1;
}

static int l_lovrHeadsetGetTime(lua_State* L) {
  double t = lovrHeadsetGetDisplayTime();
  lua_pushnumber(L, t == 0. ? lovrTimerGetTime() : t);
  return 1;
}

static const luaL_Reg lovrHeadset[] = {
  { "connect", l_lovrHeadsetConnect },
  { "getName", l_lovrHeadsetGetName },
  { "getDriver", l_lovrHeadsetGetDriver },
  { "getFeatures", l_lovrHeadsetGetFeatures },
  { "isScannerSupported", l_lovrHeadsetIsScannerSupported },
  { "getOrigin", l_lovrHeadsetGetOrigin },
  { "getOriginPose", l_lovrHeadsetGetOriginPose },
  { "getWorldKey", l_lovrHeadsetGetWorldKey },
  { "start", l_lovrHeadsetStart },
  { "stop", l_lovrHeadsetStop },
  { "isActive", l_lovrHeadsetIsActive },
  { "isVisible", l_lovrHeadsetIsVisible },
  { "isFullscreen", l_lovrHeadsetIsFullscreen },
  { "setFullscreen", l_lovrHeadsetSetFullscreen },
  { "isFocused", l_lovrHeadsetIsFocused },
  { "isMounted", l_lovrHeadsetIsMounted },
  { "pollEvents", l_lovrHeadsetPollEvents },
  { "update", l_lovrHeadsetUpdate },
  { "getDisplayWidth", l_lovrHeadsetGetDisplayWidth },
  { "getDisplayHeight", l_lovrHeadsetGetDisplayHeight },
  { "getDisplayDimensions", l_lovrHeadsetGetDisplayDimensions },
  { "getRefreshRate", l_lovrHeadsetGetRefreshRate },
  { "setRefreshRate", l_lovrHeadsetSetRefreshRate },
  { "getRefreshRates", l_lovrHeadsetGetRefreshRates },
  { "getFoveation", l_lovrHeadsetGetFoveation },
  { "setFoveation", l_lovrHeadsetSetFoveation },
  { "getMask", l_lovrHeadsetGetMask },
  { "isHDR", l_lovrHeadsetIsHDR },
  { "getPassthrough", l_lovrHeadsetGetPassthrough },
  { "setPassthrough", l_lovrHeadsetSetPassthrough },
  { "getPassthroughModes", l_lovrHeadsetGetPassthroughModes },
  { "getViewCount", l_lovrHeadsetGetViewCount },
  { "getViewPose", l_lovrHeadsetGetViewPose },
  { "getViewAngles", l_lovrHeadsetGetViewAngles },
  { "getClipDistance", l_lovrHeadsetGetClipDistance },
  { "setClipDistance", l_lovrHeadsetSetClipDistance },
  { "getWindowWidth", l_lovrHeadsetGetWindowWidth },
  { "getWindowHeight", l_lovrHeadsetGetWindowHeight },
  { "getWindowDepth", l_lovrHeadsetGetWindowDepth },
  { "getWindowDimensions", l_lovrHeadsetGetWindowDimensions },
  { "getBoundsWidth", l_lovrHeadsetGetBoundsWidth },
  { "getBoundsDepth", l_lovrHeadsetGetBoundsDepth },
  { "getBoundsDimensions", l_lovrHeadsetGetBoundsDimensions },
  { "isTracked", l_lovrHeadsetIsTracked },
  { "getPose", l_lovrHeadsetGetPose },
  { "getPosition", l_lovrHeadsetGetPosition },
  { "getOrientation", l_lovrHeadsetGetOrientation },
  { "getDirection", l_lovrHeadsetGetDirection },
  { "getVelocity", l_lovrHeadsetGetVelocity },
  { "getAngularVelocity", l_lovrHeadsetGetAngularVelocity },
  { "isDown", l_lovrHeadsetIsDown },
  { "wasPressed", l_lovrHeadsetWasPressed },
  { "wasReleased", l_lovrHeadsetWasReleased },
  { "isTouched", l_lovrHeadsetIsTouched },
  { "getAxis", l_lovrHeadsetGetAxis },
  { "getSkeleton", l_lovrHeadsetGetSkeleton },
  { "getBattery", l_lovrHeadsetGetBattery },
  { "vibrate", l_lovrHeadsetVibrate },
  { "stopVibration", l_lovrHeadsetStopVibration },
  { "getModelKeys", l_lovrHeadsetGetModelKeys },
  { "newModel", l_lovrHeadsetNewModel },
  { "animate", l_lovrHeadsetAnimate },
  { "setBackground", l_lovrHeadsetSetBackground },
  { "getLayers", l_lovrHeadsetGetLayers },
  { "setLayers", l_lovrHeadsetSetLayers },
  { "getTexture", l_lovrHeadsetGetTexture },
  { "getDepthTexture", l_lovrHeadsetGetDepthTexture },
  { "getFoveationTexture", l_lovrHeadsetGetFoveationTexture },
  { "getPass", l_lovrHeadsetGetPass },
  { "submit", l_lovrHeadsetSubmit },
  { "setPosition", l_lovrHeadsetSetPosition },
  { "setOrientation", l_lovrHeadsetSetOrientation },
  { "setPose", l_lovrHeadsetSetPose },
  { "setButton", l_lovrHeadsetSetButton },
  { "newScanner", l_lovrHeadsetNewScanner },
  { "newLayer", l_lovrHeadsetNewLayer },
  { "getHands", l_lovrHeadsetGetHands },

  // Deprecated
  { "isSeated", l_lovrHeadsetIsSeated },
  { "getDeltaTime", l_lovrHeadsetGetDeltaTime },
  { "getTime", l_lovrHeadsetGetTime },

  { NULL, NULL }
};

extern int l_lovrScannerAnchors(lua_State* L);
extern int luax_anchoriterator(lua_State* L);

extern const luaL_Reg lovrScanner[];
extern const luaL_Reg lovrPointAnchor[];
extern const luaL_Reg lovrPlaneAnchor[];
extern const luaL_Reg lovrMarkerAnchor[];
extern const luaL_Reg lovrImageAnchor[];
extern const luaL_Reg lovrObjectAnchor[];
extern const luaL_Reg lovrMeshAnchor[];
extern const luaL_Reg lovrLayer[];

int luaopen_lovr_headset(lua_State* L) {
  lua_newtable(L);
  luax_register(L, lovrHeadset);
  luax_registertype(L, Scanner);
  luax_registertype(L, PointAnchor);
  luax_registertype(L, PlaneAnchor);
  luax_registertype(L, MarkerAnchor);
  luax_registertype(L, ImageAnchor);
  luax_registertype(L, ObjectAnchor);
  luax_registertype(L, MeshAnchor);
  luax_registertype(L, Layer);

  HeadsetConfig config = {
    .stencil = false,
    .antialias = true,
    .hdr = false,
    .supersample = 1.f,
    .dynamicResolution = false,
    .compressedFoveation = false,
    .submitDepth = true,
    .overlay = false,
    .overlayOrder = 0,
    .window.fullscreen = true,
    .origin = ORIGIN_FLOOR,
    .controllerSkeleton = SKELETON_CONTROLLER
  };

  luax_pushconf(L);
  if (lua_istable(L, -1)) {
    lua_getfield(L, -1, "headset");
    if (lua_istable(L, -1)) {
      lua_getfield(L, -1, "debug");
      config.debug = lua_toboolean(L, -1);
      lua_pop(L, 1);

      lua_getfield(L, -1, "stencil");
      config.stencil = lua_toboolean(L, -1);
      lua_pop(L, 1);

      lua_getfield(L, -1, "antialias");
      config.antialias = lua_isnil(L, -1) ? true : lua_toboolean(L, -1);
      lua_pop(L, 1);

      lua_getfield(L, -1, "hdr");
      config.hdr = lua_toboolean(L, -1);
      lua_pop(L, 1);

      lua_getfield(L, -1, "supersample");
      if (lua_type(L, -1) == LUA_TBOOLEAN) {
        config.supersample = lua_toboolean(L, -1) ? 2.f : 1.f;
      } else {
        config.supersample = luax_optfloat(L, -1, 1.f);
      }
      lua_pop(L, 1);

      lua_getfield(L, -1, "dynamicresolution");
      config.dynamicResolution = lua_toboolean(L, -1);
      lua_pop(L, 1);

      lua_getfield(L, -1, "compressedfoveation");
      config.compressedFoveation = lua_toboolean(L, -1);
      lua_pop(L, 1);

      lua_getfield(L, -1, "submitdepth");
      config.submitDepth = lua_toboolean(L, -1);
      lua_pop(L, 1);

      lua_getfield(L, -1, "overlay");
      config.overlay = lua_toboolean(L, -1);
      config.overlayOrder = lua_type(L, -1) == LUA_TNUMBER ? luax_optu32(L, -1, 0) : 0;
      lua_pop(L, 1);

      lua_getfield(L, -1, "window");
      if (lua_istable(L, -1)) {
        lua_getfield(L, -1, "width");
        config.window.width = luax_optfloat(L, -1, 0.);
        lua_pop(L, 1);

        lua_getfield(L, -1, "height");
        config.window.height = luax_optfloat(L, -1, 0.);
        lua_pop(L, 1);

        lua_getfield(L, -1, "depth");
        config.window.depth = luax_optfloat(L, -1, 0.);
        lua_pop(L, 1);

        lua_getfield(L, -1, "fullscreen");
        config.window.fullscreen = lua_isnil(L, -1) ? true : lua_toboolean(L, -1);
        lua_pop(L, 1);
      }
      lua_pop(L, 1);

      lua_getfield(L, -1, "seated");
      lua_getfield(L, -2, "origin");
      config.origin = lua_toboolean(L, -2) ? ORIGIN_LOCAL : luax_checkenum(L, -1, HeadsetOrigin, "floor");
      lua_pop(L, 2);

      lua_getfield(L, -1, "controllerskeleton");
      if (!lua_isnil(L, -1)) config.controllerSkeleton = luax_checkenum(L, -1, ControllerSkeletonMode, NULL);
      lua_pop(L, 1);

      lua_getfield(L, -1, "extensions");
      if (lua_istable(L, -1)) {
        int count = luax_len(L, -1);
        if (count > 0) {
          lua_getglobal(L, "table");
          lua_getfield(L, -1, "concat");
          if (lua_isfunction(L, -1)) {
            lua_pushvalue(L, -3);
            lua_pushliteral(L, "\0");
            lua_call(L, 2, 1);
            size_t length;
            const char* string = lua_tolstring(L, -1, &length);
            char* extensions = lovrMalloc(length);
            memcpy(extensions, string, length);
            config.extensionCount = count;
            config.extensions = extensions;
          }
          lua_pop(L, 2);
        }
      }
      lua_pop(L, 1);
    }
    lua_pop(L, 1);
  }
  lua_pop(L, 1);

  luaL_getmetatable(L, "Scanner");
  lua_pushcfunction(L, luax_anchoriterator);
  lua_pushcclosure(L, l_lovrScannerAnchors, 1);
  lua_setfield(L, -2, "anchors");
  lua_pop(L, 1);

  luax_assert(L, lovrHeadsetInit(&config));
  luax_atexit(L, lovrHeadsetDestroy);
  return 1;
}
