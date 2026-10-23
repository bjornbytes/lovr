#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#pragma once

#define HAND_JOINT_COUNT 26
#define BODY_JOINT_COUNT 24
#define MAX_LAYERS 10

struct Future;
struct Image;
struct Mesh;
struct Model;
struct ModelData;
struct Texture;
struct Pass;

typedef struct Scanner Scanner;
typedef struct Anchor Anchor;
typedef struct Layer Layer;

typedef Anchor PointAnchor;
typedef Anchor PlaneAnchor;
typedef Anchor MarkerAnchor;
typedef Anchor ImageAnchor;
typedef Anchor ObjectAnchor;
typedef Anchor MeshAnchor;

typedef enum {
  SKELETON_NONE,
  SKELETON_CONTROLLER,
  SKELETON_NATURAL
} ControllerSkeletonMode;

typedef enum {
  ORIGIN_LOCAL,
  ORIGIN_FLOOR,
  ORIGIN_BOUNDS,
  ORIGIN_WORLD,
  ORIGIN_WINDOW,
  MAX_ORIGINS
} HeadsetOrigin;

typedef struct {
  bool debug;
  bool stencil;
  bool antialias;
  bool hdr;
  float supersample;
  bool dynamicResolution;
  bool compressedFoveation;
  bool submitDepth;
  bool overlay;
  uint32_t overlayOrder;
  struct {
    float width;
    float height;
    float depth;
    bool fullscreen;
  } window;
  HeadsetOrigin origin;
  ControllerSkeletonMode controllerSkeleton;
  uint32_t extensionCount;
  char* extensions;
} HeadsetConfig;

typedef struct {
  bool anchor;
  bool anchorPersistence;
  bool battery;
  bool bodyTracking;
  bool cubeBackground;
  bool controllerModel;
  bool controllerSkeleton;
  bool depthSubmission;
  bool equirectBackground;
  bool eyeTracking;
  bool foveation;
  bool foveationEyeTracked;
  bool handModel;
  bool handTracking;
  bool handTrackingElbow;
  bool keyboardTracking;
  bool layerColor;
  bool layerCurve;
  bool layerDepthTest;
  bool layerFilter;
  bool overlay;
  bool passthrough;
  bool proximity;
  bool refreshRate;
  bool viveTrackers;
  bool window;
} HeadsetFeatures;

typedef enum {
  FOVEATION_NONE,
  FOVEATION_LOW,
  FOVEATION_MEDIUM,
  FOVEATION_HIGH
} FoveationLevel;

typedef enum {
  FOVEATION_FIXED,
  FOVEATION_EYE_TRACKED
} FoveationMode;

typedef enum {
  PASSTHROUGH_OPAQUE,
  PASSTHROUGH_BLEND,
  PASSTHROUGH_ADD,
  PASSTHROUGH_DEFAULT = -1,
  PASSTHROUGH_TRANSPARENT = -2
} PassthroughMode;

typedef enum {
  DEVICE_HEAD,
  DEVICE_FLOOR,
  DEVICE_HAND_LEFT,
  DEVICE_HAND_RIGHT,
  DEVICE_HAND_LEFT_GRIP,
  DEVICE_HAND_RIGHT_GRIP,
  DEVICE_HAND_LEFT_POINT,
  DEVICE_HAND_RIGHT_POINT,
  DEVICE_HAND_LEFT_PINCH,
  DEVICE_HAND_RIGHT_PINCH,
  DEVICE_HAND_LEFT_POKE,
  DEVICE_HAND_RIGHT_POKE,
  DEVICE_HAND_LEFT_PALM,
  DEVICE_HAND_RIGHT_PALM,
  DEVICE_ELBOW_LEFT,
  DEVICE_ELBOW_RIGHT,
  DEVICE_SHOULDER_LEFT,
  DEVICE_SHOULDER_RIGHT,
  DEVICE_CHEST,
  DEVICE_WAIST,
  DEVICE_KNEE_LEFT,
  DEVICE_KNEE_RIGHT,
  DEVICE_FOOT_LEFT,
  DEVICE_FOOT_RIGHT,
  DEVICE_CAMERA,
  DEVICE_KEYBOARD,
  DEVICE_STYLUS,
  DEVICE_EYE_LEFT,
  DEVICE_EYE_RIGHT,
  DEVICE_EYE_GAZE,
  DEVICE_BODY,
  MAX_DEVICES
} Device;

typedef enum {
  BUTTON_TRIGGER,
  BUTTON_THUMBSTICK,
  BUTTON_THUMBREST,
  BUTTON_THUMBTAP,
  BUTTON_TOUCHPAD,
  BUTTON_GRIP,
  BUTTON_MENU,
  BUTTON_A,
  BUTTON_B,
  BUTTON_X,
  BUTTON_Y,
  BUTTON_DPAD_UP,
  BUTTON_DPAD_DOWN,
  BUTTON_DPAD_LEFT,
  BUTTON_DPAD_RIGHT,
  BUTTON_SHOULDER,
  BUTTON_NIB,
  MAX_BUTTONS
} DeviceButton;

typedef enum {
  AXIS_TRIGGER,
  AXIS_THUMBSTICK,
  AXIS_THUMBREST,
  AXIS_TOUCHPAD,
  AXIS_GRIP,
  AXIS_NIB,
  MAX_AXES
} DeviceAxis;

typedef enum {
  SOURCE_UNKNOWN,
  SOURCE_CONTROLLER,
  SOURCE_HAND
} SkeletonSource;

typedef enum {
  SCANNER_POINT,
  SCANNER_PLANE,
  SCANNER_QR,
  SCANNER_MICRO_QR,
  SCANNER_ARUCO,
  SCANNER_APRIL,
  SCANNER_IMAGE,
  SCANNER_OBJECT,
  SCANNER_MESH
} ScannerType;

bool lovrHeadsetInit(HeadsetConfig* config);
void lovrHeadsetDestroy(void);
bool lovrHeadsetConnect(void);
bool lovrHeadsetIsConnected(void);
const char* lovrHeadsetGetName(void);
const char* lovrHeadsetGetDriver(void);
void lovrHeadsetGetFeatures(HeadsetFeatures* features);
bool lovrHeadsetIsScannerSupported(ScannerType type);
HeadsetOrigin lovrHeadsetGetOrigin(void);
bool lovrHeadsetGetOriginPose(HeadsetOrigin origin, float position[3], float orientation[4]);
bool lovrHeadsetGetWorldKey(uint8_t id[16]);
bool lovrHeadsetStart(void);
void lovrHeadsetStop(void);
bool lovrHeadsetIsActive(void);
bool lovrHeadsetIsVisible(bool* main);
bool lovrHeadsetIsFullscreen(void);
void lovrHeadsetSetFullscreen(bool fullscreen);
bool lovrHeadsetIsFocused(void);
bool lovrHeadsetIsMounted(void);
bool lovrHeadsetPollEvents(void);
bool lovrHeadsetUpdate(void);
void lovrHeadsetGetDisplayDimensions(uint32_t* width, uint32_t* height);
float* lovrHeadsetGetRefreshRates(uint32_t* count);
float lovrHeadsetGetRefreshRate(void);
bool lovrHeadsetSetRefreshRate(float refreshRate);
void lovrHeadsetGetFoveation(FoveationLevel* level, bool* dynamic, FoveationMode* mode);
bool lovrHeadsetSetFoveation(FoveationLevel level, bool dynamic, FoveationMode mode);
const float* lovrHeadsetGetFoveationOffsets(void);
bool lovrHeadsetGetMask(struct Mesh** mesh);
bool lovrHeadsetIsHDR(void);
bool lovrHeadsetIsPassthroughSupported(PassthroughMode mode);
PassthroughMode lovrHeadsetGetPassthrough(void);
bool lovrHeadsetSetPassthrough(PassthroughMode mode);
uint32_t lovrHeadsetGetViewCount(void);
bool lovrHeadsetGetViewPose(uint32_t view, float* position, float* orientation);
bool lovrHeadsetGetViewAngles(uint32_t view, float* left, float* right, float* up, float* down);
void lovrHeadsetGetClipDistance(float* clipNear, float* clipFar);
void lovrHeadsetSetClipDistance(float clipNear, float clipFar);
bool lovrHeadsetGetWindowDimensions(float* width, float* height, float* depth);
void lovrHeadsetGetBoundsDimensions(float* width, float* depth);
bool lovrHeadsetGetPose(Device device, float* position, float* orientation);
bool lovrHeadsetGetVelocity(Device device, float* velocity, float* angularVelocity);
bool lovrHeadsetIsDown(Device device, DeviceButton button, bool* down, bool* changed);
bool lovrHeadsetIsTouched(Device device, DeviceButton button, bool* touched);
bool lovrHeadsetGetAxis(Device device, DeviceAxis axis, float* value);
bool lovrHeadsetGetSkeleton(Device device, float* poses, SkeletonSource* source);
bool lovrHeadsetGetBattery(Device device, float* level, bool* charging);
bool lovrHeadsetVibrate(Device device, float strength, float duration, float frequency);
void lovrHeadsetStopVibration(Device device);
uint64_t* lovrHeadsetGetModelKeys(uint32_t* count);
struct ModelData* lovrHeadsetNewModelData(uint64_t key);
bool lovrHeadsetGetModelPose(struct Model* model, float* position, float* orientation);
bool lovrHeadsetAnimate(struct Model* model);
struct Texture* lovrHeadsetSetBackground(uint32_t width, uint32_t height, uint32_t layers);
Layer** lovrHeadsetGetLayers(uint32_t* count, bool* main);
bool lovrHeadsetSetLayers(Layer** layers, uint32_t count, bool main);
bool lovrHeadsetGetTexture(struct Texture** texture);
bool lovrHeadsetGetDepthTexture(struct Texture** texture);
bool lovrHeadsetGetFoveationTexture(struct Texture** texture);
bool lovrHeadsetGetPass(struct Pass** pass);
bool lovrHeadsetSubmit(void);
void lovrHeadsetSetPose(Device device, float* position, float* orientation);
void lovrHeadsetSetButton(Device device, DeviceButton button, bool down);

// Scanner

typedef enum {
  ARUCO_4x4_50,
  ARUCO_4x4_100,
  ARUCO_4x4_250,
  ARUCO_4x4_1000,
  ARUCO_5x5_50,
  ARUCO_5x5_100,
  ARUCO_5x5_250,
  ARUCO_5x5_1000,
  ARUCO_6x6_50,
  ARUCO_6x6_100,
  ARUCO_6x6_250,
  ARUCO_6x6_1000,
  ARUCO_7x7_50,
  ARUCO_7x7_100,
  ARUCO_7x7_250,
  ARUCO_7x7_1000
} ArucoDictionary;

typedef enum {
  APRIL_16H5,
  APRIL_25H9,
  APRIL_36H10,
  APRIL_36H11
} AprilDictionary;

typedef struct {
  const char* label;
  struct Image* image;
} ReferenceImage;

typedef struct {
  ScannerType type;
  ArucoDictionary arucoDictionary;
  AprilDictionary aprilDictionary;
  float width;
  uint32_t imageCount;
  ReferenceImage* images;
  bool isStatic;
  bool storage;
} ScannerInfo;

struct Future* lovrScannerCreate(ScannerInfo* info);
Scanner* lovrScannerCreateComplete(struct Future* future);
void lovrScannerDestroy(void* ref);
ScannerType lovrScannerGetType(Scanner* scanner);
struct Future* lovrScannerScan(Scanner* scanner, bool background);
Anchor* lovrScannerGetAnchors(Scanner* scanner, Anchor* anchor);
bool lovrScannerUpdate(Scanner* scanner);

// Anchor

typedef enum {
  ANCHOR_POINT,
  ANCHOR_PLANE,
  ANCHOR_MARKER,
  ANCHOR_IMAGE,
  ANCHOR_OBJECT,
  ANCHOR_MESH
} AnchorType;

void lovrAnchorDestroy(void* ref);
bool lovrAnchorIsActive(Anchor* anchor);
bool lovrAnchorIsTracked(Anchor* anchor);
AnchorType lovrAnchorGetType(Anchor* anchor);
Anchor* lovrAnchorGetParent(Anchor* anchor);
void lovrAnchorGetPosition(Anchor* anchor, float* position);
void lovrAnchorGetOrientation(Anchor* anchor, float* orientation);
void lovrAnchorGetDimensions(Anchor* anchor, float* dimensions);

PointAnchor* lovrPointAnchorCreate(Scanner* scanner, float* position, float* orientation);
struct Future* lovrPointAnchorSave(PointAnchor* anchor);
struct Future* lovrPointAnchorDelete(PointAnchor* anchor);
const uint8_t* lovrPointAnchorGetID(PointAnchor* anchor, size_t* length);

const char* lovrPlaneAnchorGetLabel(PlaneAnchor* anchor, size_t* length);
bool lovrPlaneAnchorDidMeshChange(PlaneAnchor* anchor);
struct Mesh* lovrPlaneAnchorGetMesh(PlaneAnchor* anchor);
void lovrPlaneAnchorGetMeshPose(PlaneAnchor* anchor, float* position, float* orientation);
float* lovrPlaneAnchorGetVertices(PlaneAnchor* anchor, uint32_t* count);
uint16_t* lovrPlaneAnchorGetIndices(PlaneAnchor* anchor, uint32_t* count);

const char* lovrMarkerAnchorGetLabel(MarkerAnchor* anchor, size_t* length);

const char* lovrImageAnchorGetLabel(ImageAnchor* anchor, size_t* length);

const char* lovrObjectAnchorGetLabel(ObjectAnchor* anchor, size_t* length);

bool lovrMeshAnchorDidMeshChange(MeshAnchor* anchor);
struct Mesh* lovrMeshAnchorGetMesh(MeshAnchor* anchor);
void lovrMeshAnchorGetMeshPose(MeshAnchor* anchor, float* position, float* orientation);
float* lovrMeshAnchorGetVertices(MeshAnchor* anchor, uint32_t* count, float** normals);
uint32_t* lovrMeshAnchorGetIndices(MeshAnchor* anchor, uint32_t* count);

#define lovrPointAnchorDestroy lovrAnchorDestroy
#define lovrPlaneAnchorDestroy lovrAnchorDestroy
#define lovrMarkerAnchorDestroy lovrAnchorDestroy
#define lovrImageAnchorDestroy lovrAnchorDestroy
#define lovrObjectAnchorDestroy lovrAnchorDestroy
#define lovrMeshAnchorDestroy lovrAnchorDestroy

// Layer

typedef struct {
  uint32_t width;
  uint32_t height;
  bool stereo;
  bool immutable;
  bool transparent;
  bool filter;
} LayerInfo;

Layer* lovrLayerCreate(const LayerInfo* info);
void lovrLayerDestroy(void* ref);
Device lovrLayerGetOrigin(Layer* layer);
void lovrLayerSetOrigin(Layer* layer, Device device);
void lovrLayerGetPose(Layer* layer, float* position, float* orientation);
void lovrLayerSetPose(Layer* layer, float* position, float* orientation);
void lovrLayerGetDimensions(Layer* layer, float* width, float* height);
void lovrLayerSetDimensions(Layer* layer, float width, float height);
float lovrLayerGetCurve(Layer* layer);
bool lovrLayerSetCurve(Layer* layer, float curve);
void lovrLayerGetColor(Layer* layer, float color[4]);
void lovrLayerSetColor(Layer* layer, float color[4]);
void lovrLayerGetViewport(Layer* layer, int32_t* viewport);
void lovrLayerSetViewport(Layer* layer, int32_t* viewport);
struct Texture* lovrLayerGetTexture(Layer* layer);
struct Pass* lovrLayerGetPass(Layer* layer);

// Private

void lovrHeadsetGetVulkanPhysicalDevice(void* instance, uintptr_t physicalDevice);
uint32_t lovrHeadsetCreateVulkanInstance(void* instanceCreateInfo, void* allocator, uintptr_t instance, void* getInstanceProcAddr);
uint32_t lovrHeadsetCreateVulkanDevice(void* instance, void* deviceCreateInfo, void* allocatoor, uintptr_t device, void* getInstanceProcAddr);
double lovrHeadsetGetDisplayTime(void);
double lovrHeadsetGetDisplayPeriod(void);
double lovrHeadsetGetDeltaTime(void);
