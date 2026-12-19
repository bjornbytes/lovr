#include "headset/headset.h"
#include "actions.h"
#include "data/blob.h"
#include "data/image.h"
#include "data/modelData.h"
#include "event/event.h"
#include "graphics/graphics.h"
#include "math/math.h"
#include "system/system.h"
#include "core/maf.h"
#include "core/os.h"
#include "util.h"
#include <stdatomic.h>
#include <threads.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#if defined(_WIN32)
 #define XR_USE_PLATFORM_WIN32
 #define WIN32_LEAN_AND_MEAN
 #include <unknwn.h>
 #include <windows.h>
 #define XR_FOREACH_PLATFORM(X) X(xrConvertWin32PerformanceCounterToTimeKHR)
#else
 #include <time.h>
 #define XR_USE_TIMESPEC
 #if defined(__ANDROID__)
  #define XR_USE_PLATFORM_ANDROID
  void* os_get_java_vm(void);
  void* os_get_jni_context(void);
  #include <jni.h>
  #include <unistd.h>
  #define XR_FOREACH_PLATFORM(X)\
    X(xrConvertTimespecTimeToTimeKHR)\
    X(xrSetAndroidApplicationThreadKHR)
 #else
  #define XR_FOREACH_PLATFORM(X) X(xrConvertTimespecTimeToTimeKHR)
 #endif
#endif

#ifdef LOVR_VK
#define XR_USE_GRAPHICS_API_VULKAN
uintptr_t gpu_vk_get_instance(void);
uintptr_t gpu_vk_get_physical_device(void);
uintptr_t gpu_vk_get_device(void);
uintptr_t gpu_vk_get_queue(uint32_t* queueFamilyIndex, uint32_t* queueIndex);
#include <vulkan/vulkan.h>
#endif

#define XR_NO_PROTOTYPES
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

#define XR(f, s) do { XrResult r = f; if (XR_FAILED(r)) { xrthrow(r, s); return 0; } } while(0)
#define XRG(f, s, j) do { XrResult r = f; if (XR_FAILED(r)) { xrthrow(r, s); goto j; } } while(0)
#define SESSION_RUNNING(s) (state.extensions.spatialContainers ? s == XR_SESSION_STATE_IDLE : s >= XR_SESSION_STATE_READY && s <= XR_SESSION_STATE_FOCUSED)
#define MAX_IMAGES 4
#define MAX_HAND_JOINTS 27

#define XR_FOREACH(X)\
  X(xrDestroyInstance)\
  X(xrGetInstanceProperties)\
  X(xrCreateDebugUtilsMessengerEXT)\
  X(xrDestroyDebugUtilsMessengerEXT)\
  X(xrPollEvent)\
  X(xrResultToString)\
  X(xrGetSystem)\
  X(xrGetSystemProperties)\
  X(xrCreateVulkanInstanceKHR)\
  X(xrGetVulkanGraphicsDevice2KHR)\
  X(xrCreateVulkanDeviceKHR)\
  X(xrCreateSession)\
  X(xrDestroySession)\
  X(xrEnumerateReferenceSpaces)\
  X(xrCreateReferenceSpace)\
  X(xrGetReferenceSpaceBoundsRect)\
  X(xrCreateActionSpace)\
  X(xrLocateSpace)\
  X(xrDestroySpace)\
  X(xrEnumerateViewConfigurations)\
  X(xrEnumerateViewConfigurationViews)\
  X(xrEnumerateEnvironmentBlendModes)\
  X(xrEnumerateSwapchainFormats)\
  X(xrCreateSwapchain)\
  X(xrDestroySwapchain)\
  X(xrEnumerateSwapchainImages)\
  X(xrAcquireSwapchainImage)\
  X(xrWaitSwapchainImage)\
  X(xrReleaseSwapchainImage)\
  X(xrUpdateSwapchainFB)\
  X(xrBeginSession)\
  X(xrEndSession)\
  X(xrWaitFrame)\
  X(xrBeginFrame)\
  X(xrEndFrame)\
  X(xrLocateViews)\
  X(xrStringToPath)\
  X(xrCreateActionSet)\
  X(xrDestroyActionSet)\
  X(xrCreateAction)\
  X(xrDestroyAction)\
  X(xrSuggestInteractionProfileBindings)\
  X(xrGetCurrentInteractionProfile)\
  X(xrAttachSessionActionSets)\
  X(xrGetActionStateBoolean)\
  X(xrGetActionStateFloat)\
  X(xrGetActionStateVector2f)\
  X(xrGetActionStatePose)\
  X(xrSyncActions)\
  X(xrApplyHapticFeedback)\
  X(xrStopHapticFeedback)\
  X(xrGetVisibilityMaskKHR)\
  X(xrCreateHandTrackerEXT)\
  X(xrDestroyHandTrackerEXT)\
  X(xrLocateHandJointsEXT)\
  X(xrCreateRenderModelEXT)\
  X(xrDestroyRenderModelEXT)\
  X(xrGetRenderModelPropertiesEXT)\
  X(xrCreateRenderModelSpaceEXT)\
  X(xrCreateRenderModelAssetEXT)\
  X(xrDestroyRenderModelAssetEXT)\
  X(xrGetRenderModelAssetPropertiesEXT)\
  X(xrGetRenderModelAssetDataEXT)\
  X(xrGetRenderModelStateEXT)\
  X(xrEnumerateInteractionRenderModelIdsEXT)\
  X(xrCreateBodyTrackerBD)\
  X(xrDestroyBodyTrackerBD)\
  X(xrLocateBodyJointsBD)\
  X(xrGetHandMeshFB)\
  X(xrGetDisplayRefreshRateFB)\
  X(xrEnumerateDisplayRefreshRatesFB)\
  X(xrRequestDisplayRefreshRateFB)\
  X(xrQuerySystemTrackedKeyboardFB)\
  X(xrCreateKeyboardSpaceFB)\
  X(xrCreateFoveationProfileFB)\
  X(xrDestroyFoveationProfileFB)\
  X(xrCreatePassthroughFB)\
  X(xrDestroyPassthroughFB)\
  X(xrPassthroughStartFB)\
  X(xrPassthroughPauseFB)\
  X(xrCreatePassthroughLayerFB)\
  X(xrDestroyPassthroughLayerFB)\
  X(xrGetPassthroughPreferencesMETA)\
  X(xrGetRecommendedLayerResolutionMETA)\
  X(xrEnumerateColorSpacesSONY)\
  X(xrGetFoveationEyeTrackedStateMETA)\
  X(xrGetStationaryReferenceSpaceGenerationIdEXT)\
  X(xrCreateSpatialContainerEXT)\
  X(xrDestroySpatialContainerEXT)\
  X(xrCreateSpatialContainerSpaceEXT)\
  X(xrGetSpatialContainerStateEXT)\
  X(xrRequestSpatialContainerVisibleEXT)\
  X(xrRequestSpatialContainerBoundsModeEXT)\
  X(xrGetSpatialContainerBoundsEXT)\
  X(xrBeginSpatialContainerRenderingEXT)\
  X(xrEndSpatialContainerRenderingEXT)\
  X(xrLocateSpatialContainerViewsEXT)\
  X(xrPollFutureEXT)\
  X(xrCancelFutureEXT)\
  X(xrEnumerateSpatialCapabilitiesEXT)\
  X(xrEnumerateSpatialCapabilityComponentTypesEXT)\
  X(xrCreateSpatialContextAsyncEXT)\
  X(xrCreateSpatialContextCompleteEXT)\
  X(xrDestroySpatialContextEXT)\
  X(xrEnumerateSpatialCapabilityFeaturesEXT)\
  X(xrCreateSpatialDiscoverySnapshotAsyncEXT)\
  X(xrCreateSpatialDiscoverySnapshotCompleteEXT)\
  X(xrDestroySpatialSnapshotEXT)\
  X(xrQuerySpatialComponentDataEXT)\
  X(xrCreateSpatialEntityFromIdEXT)\
  X(xrDestroySpatialEntityEXT)\
  X(xrCreateSpatialUpdateSnapshotEXT)\
  X(xrGetSpatialBufferStringEXT)\
  X(xrGetSpatialBufferUint8EXT)\
  X(xrGetSpatialBufferUint16EXT)\
  X(xrGetSpatialBufferUint32EXT)\
  X(xrGetSpatialBufferVector2fEXT)\
  X(xrGetSpatialBufferVector3fEXT)\
  X(xrCreateSpatialAnchorEXT)\
  X(xrEnumerateSpatialPersistenceScopesEXT)\
  X(xrCreateSpatialPersistenceContextAsyncEXT)\
  X(xrCreateSpatialPersistenceContextCompleteEXT)\
  X(xrDestroySpatialPersistenceContextEXT)\
  X(xrPersistSpatialEntityAsyncEXT)\
  X(xrPersistSpatialEntityCompleteEXT)\
  X(xrUnpersistSpatialEntityAsyncEXT)\
  X(xrUnpersistSpatialEntityCompleteEXT)\
  X(xrCreateSpatialImageTrackingDatabaseAsyncEXT)\
  X(xrCreateSpatialImageTrackingDatabaseCompleteEXT)\
  X(xrDestroySpatialImageTrackingDatabaseEXT)

#define XR_DECLARE(fn) static PFN_##fn fn;
#define XR_LOAD(fn) xrGetInstanceProcAddr(state.instance, #fn, (PFN_xrVoidFunction*) &fn);
XRAPI_ATTR XrResult XRAPI_CALL xrGetInstanceProcAddr(XrInstance instance, const char* name, PFN_xrVoidFunction* function);
XRAPI_ATTR XrResult XRAPI_CALL xrEnumerateApiLayerProperties(uint32_t propertyCapacityInput, uint32_t* propertyCountOutput, XrApiLayerProperties* properties);
XRAPI_ATTR XrResult XRAPI_CALL xrEnumerateInstanceExtensionProperties(const char* layerName, uint32_t propertyCapacityInput, uint32_t* propertyCountOutput, XrExtensionProperties* properties);
XRAPI_ATTR XrResult XRAPI_CALL xrCreateInstance(const XrInstanceCreateInfo* createInfo, XrInstance* instance);
XR_FOREACH(XR_DECLARE)
XR_FOREACH_PLATFORM(XR_DECLARE)

enum {
  SWAPCHAIN_COLOR,
  SWAPCHAIN_DEPTH,
  SWAPCHAIN_BACKGROUND
};

enum {
  VIEW = (1 << 0),
  STEREO = (1 << 1),
  DEPTH = (1 << 2),
  CUBE = (1 << 3),
  STATIC = (1 << 4),
  FOVEATED = (1 << 5),
  HDR = (1 << 6)
};

typedef struct {
  XrSwapchain handle;
  uint32_t textureIndex;
  uint32_t textureCount;
  Texture* textures[MAX_IMAGES];
  Texture* foveationTextures[MAX_IMAGES];
  bool immutable;
  bool acquired;
} Swapchain;

typedef struct HeadsetFuture {
  Future inner;
  XrFutureEXT handle;
  bool (*callback)(XrFutureEXT future, void* context, bool* chained);
  void (*finalizer)(struct HeadsetFuture* future);
  void* context;
} HeadsetFuture;

struct Scanner {
  atomic_uint ref;
  Scanner* next;
  ScannerInfo info;
  HeadsetFuture future;
  XrSpatialContextEXT handle;
  XrSpatialPersistenceContextEXT storage;
  XrSpatialImageTrackingDatabaseEXT imageDatabase;
  XrSpatialReferenceImageEXT* referenceImages;
  XrSpatialReferenceImagePlaneEXT* planes;
  XrSpatialComponentTypeEXT* components;
  XrSpatialComponentTypeEXT* optionalComponents;
  uint32_t componentCount;
  uint32_t optionalComponentCount;
  uint32_t totalComponentCount;
  map_t anchorLookup;
  Anchor** anchors;
  uint32_t idCapacity;
  uint32_t entityCount;
  uint32_t entityCapacity;
  XrSpatialEntityEXT* entities;
  XrSpatialEntityIdEXT* entityIds;
  XrSpatialEntityTrackingStateEXT* entityStates;
  XrSpatialBounded2DDataEXT* bounds2D;
  XrBoxf* bounds3D;
  XrSpatialMeshDataEXT* meshes;
  XrSpatialPlaneSemanticLabelEXT* planeLabels;
  XrSpatialPlaneSemanticLabel2EXT* planeLabels2;
  XrSpatialMarkerDataEXT* markers;
  XrSpatialObjectSemanticLabelEXT* objectLabels;
  XrSpatialKeyboardSemanticLabelEXT* keyboardLabels;
  XrSpatialMouseSemanticLabelEXT* mouseLabels;
  XrPosef* anchorPoses;
  XrSpatialImage2DDataEXT* images;
  XrSpatialBufferEXT* meshNormals;
};

struct Anchor {
  atomic_uint ref;
  uint32_t slot;
  AnchorType type;
  Scanner* scanner;
  XrSpatialEntityIdEXT id;
  XrUuidEXT uuid;
  bool saved;
  XrSpatialEntityEXT handle;
  XrSpatialEntityTrackingStateEXT status;
  XrSpatialPlaneSemanticLabelEXT planeLabel;
  XrSpatialPlaneSemanticLabel2EXT planeLabel2;
  XrSpatialObjectSemanticLabelEXT objectLabel;
  XrSpatialKeyboardSemanticLabelEXT keyboardLabel;
  XrSpatialMouseSemanticLabelEXT mouseLabel;
  XrSpatialBufferIdEXT vertexBuffer;
  XrSpatialBufferIdEXT normalBuffer;
  size_t labelLength;
  char* label;
  float position[3];
  float orientation[4];
  float dimensions[3];
  bool meshChanged;
  bool meshDirty;
  Mesh* mesh;
  XrPosef meshPose;
  uint32_t vertexCount;
  uint32_t normalCount;
  uint32_t indexCount;
  void* vertices;
  void* indices;
  void* normals;
};

struct Layer {
  atomic_uint ref;
  LayerInfo info;
  Swapchain swapchain;
  Device origin;
  float curve;
  Pass* pass;
  union {
    XrCompositionLayerBaseHeader header;
    XrCompositionLayerQuad quad;
    XrCompositionLayerCylinderKHR cylinder;
  };
  XrCompositionLayerColorScaleBiasKHR color;
  XrCompositionLayerDepthTestFB depthTest;
  XrCompositionLayerSettingsFB settings;
};

typedef struct {
  XrRenderModelEXT handle;
  XrRenderModelPropertiesEXT properties;
  XrRenderModelNodeStateEXT* nodeStates;
  uint32_t* nodes;
  XrSpace space;
} RenderModel;

typedef struct {
  bool initialized;
  float poses[MAX_DEVICES][7];
  uint32_t lastButtons[MAX_DEVICES];
  uint32_t buttons[MAX_DEVICES];
  Texture* texture;
  Pass* pass;
} Simulator;

typedef struct {
  bool anchors;
  bool anchorLoading;
  bool anchorSaving;
  bool battery;
  bool bodyTracking;
  bool cosmosController;
  bool debug;
  bool depth;
  bool dynamicResolution;
  bool focus3Controller;
  bool foveatedInset;
  bool foveation;
  bool foveationConfig;
  bool foveationEyeTracked;
  bool foveationVulkan;
  bool frameController;
  bool future;
  bool gaze;
  bool genericController;
  bool handInteraction;
  bool handTracking;
  bool handTrackingDataSource;
  bool handTrackingElbow;
  bool handTrackingMesh;
  bool handTrackingMotionRange;
  bool hdr;
  bool headless;
  bool imageTracking;
  bool interactionRenderModel;
  bool keyboardTracking;
  bool layerAutoFilter;
  bool layerColor;
  bool layerCube;
  bool layerCurve;
  bool layerDepthTest;
  bool layerEquirect;
  bool layerEquirect2;
  bool layerSettings;
  bool localFloor;
  bool markerTracking;
  bool microgestures;
  bool ml2Controller;
  bool mxInk;
  bool objectTracking;
  bool overlay;
  bool palmPose;
  bool passthroughPreferences;
  bool picoController;
  bool picoUltraController;
  bool planeLabel2;
  bool planeTracking;
  bool presence;
  bool questPassthrough;
  bool renderModel;
  bool resize;
  bool reverbController;
  bool spatialContainers;
  bool spatialContainerRendering;
  bool spatialEntity;
  bool swapchainUpdate;
  bool refreshRate;
  bool threadHint;
  bool touchPro;
  bool uuid;
  bool visibilityMask;
  bool viveTrackers;
  bool vulkanSwapchainInfo;
  bool world;
} xr_extensions;

static atomic_uint ref;

static struct {
  XrInstance instance;
  XrSystemId system;
  XrInstanceProperties instanceProperties;
  XrSystemProperties systemProperties;
  XrDebugUtilsMessengerEXT messenger;
  XrViewConfigurationType viewConfiguration;
  uint32_t viewCount;
  XrView views[4];
  XrViewState viewState;
  XrEnvironmentBlendMode* blendModes;
  XrEnvironmentBlendMode blendMode;
  uint32_t blendModeCount;
  XrActionSet actionSet;
  XrAction actions[MAX_ACTIONS];
  XrPath actionFilters[MAX_DEVICES];
  arr_t(HeadsetFuture) futures;

  XrSession session;
  XrSessionState sessionState;
  XrFrameState frameState;
  XrSpace origin;
  XrSpace origins[MAX_ORIGINS];
  XrSpace spaces[MAX_DEVICES];
  XrTime lastDisplayTime;
  XrTime epoch;
  bool waited;
  bool began;
  bool mounted;
  bool mainSessionVisible;

  uint32_t width;
  uint32_t height;
  uint32_t renderWidth;
  uint32_t renderHeight;
  float clipNear;
  float clipFar;
  float* refreshRates;
  uint32_t refreshRateCount;
  FoveationLevel foveationLevel;
  FoveationMode foveationMode;
  float foveationOffsets[4];
  bool foveationDynamic;
  bool maskDirty;
  Mesh* mask;

  Pass* pass;
  Swapchain swapchains[3];
  XrCompositionLayerProjection layer;
  XrCompositionLayerProjectionView layerViews[4];
  XrCompositionLayerDepthInfoKHR depthInfo[4];
  union {
    XrCompositionLayerBaseHeader header;
    XrCompositionLayerCubeKHR cube;
    XrCompositionLayerEquirectKHR equirect;
    XrCompositionLayerEquirect2KHR equirect2;
  } background;
  XrCompositionLayerPassthroughFB passthroughLayer;
  XrPassthroughLayerFB passthroughLayerHandle;
  XrPassthroughFB passthrough;
  bool passthroughActive;
  Layer* layers[MAX_LAYERS];
  uint32_t layerCount;
  bool showMainLayer;
  TextureFormat depthFormat;
  bool hdr;

  XrHandTrackerEXT handTrackers[2];
  XrBodyTrackerBD bodyTracker;

  XrRenderModelIdEXT* modelKeys;
  RenderModel* models;
  uint32_t modelCount;
  mtx_t modelLock;

  XrSpatialContainerEXT window;
  bool shouldWindowRender;
  bool windowActive;

  XrSpatialCapabilityEXT* spatialCapabilities;
  uint32_t spatialCapabilityCount;
  Scanner* scanners;

  Simulator simulator;
  HeadsetConfig config;
  xr_extensions extensions;
} state;

// Helpers

static bool lovrSwapchainInit(Swapchain* swapchain, uint32_t width, uint32_t height, uint32_t flags);
static void lovrSwapchainDestroy(Swapchain* swapchain);
static Texture* lovrSwapchainAcquire(Swapchain* swapchain);
static bool lovrSwapchainRelease(Swapchain* swapchain);

static void disconnect(void);
static void xrthrow(XrResult result, const char* symbol);
static XrBool32 onMessage(XrDebugUtilsMessageSeverityFlagsEXT severity, XrDebugUtilsMessageTypeFlagsEXT type, const XrDebugUtilsMessengerCallbackDataEXT* data, void* userdata);
static bool hasExtension(XrExtensionProperties* extensions, uint32_t count, const char* extension);
static XrTime getCurrentXrTime(void);
static bool updateViewSize(void);
static bool createSwapchains(void);
static bool createFloorSpace(XrTime time);
static XrAction getPoseActionForDevice(Device device);
static XrHandTrackerEXT getHandTracker(Device device);
static XrBodyTrackerBD getBodyTracker(void);
static bool loadControllerModels(void);
static XrSpatialContainerStateEXT getWindowState(void);
static void initFuture(HeadsetFuture* future, XrFutureEXT handle, bool (*callback)(XrFutureEXT, void*, bool*), void (*finalizer)(HeadsetFuture*), void* context);

// Entry

bool lovrHeadsetInit(HeadsetConfig* config) {
  if (!lovrModuleAcquire(&ref)) {
    lovrFree(config->extensions);
    return true;
  }

  state.config = *config;

  if (!state.simulator.initialized) {
    if (state.config.origin != ORIGIN_LOCAL) {
      state.simulator.poses[DEVICE_HEAD][1] = 1.7f;
    }

    // Normalize simulator quaternions
    for (uint32_t i = 0; i < MAX_DEVICES; i++) {
      quat_identity(state.simulator.poses[i] + 3);
    }

    state.simulator.initialized = true;
  }

  lovrHeadsetSetClipDistance(.01f, 0.f);
  lovrModuleReady(&ref);
  return true;
}

void lovrHeadsetDestroy(void) {
  if (!lovrModuleRelease(&ref)) return;
  lovrHeadsetStop();
  disconnect();
  lovrFree(state.config.extensions);
  Simulator simulator = state.simulator; // Keep simulator state between restarts, for convenience
  memset(&state, 0, sizeof(state));
  state.simulator = simulator;
  lovrModuleReset(&ref);
}

bool lovrHeadsetConnect(void) {
  if (state.system) {
    return true;
  }

  HeadsetConfig* config = &state.config;

  XrResult result;

  // Loader

#if defined(__ANDROID__)
  static PFN_xrInitializeLoaderKHR xrInitializeLoaderKHR;
  XR_LOAD(xrInitializeLoaderKHR);
  lovrAssert(xrInitializeLoaderKHR, "Failed to initialize loader");

  XrLoaderInitInfoAndroidKHR loaderInfo = {
    .type = XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR,
    .applicationVM = os_get_java_vm(),
    .applicationContext = os_get_jni_context()
  };

  if (XR_FAILED(xrInitializeLoaderKHR((XrLoaderInitInfoBaseHeaderKHR*) &loaderInfo))) {
    return true;
  }
#elif defined(__linux__) || defined(__APPLE__)
  if (!config->debug) {
    setenv("XR_LOADER_DEBUG", "none", 0);
  }
#elif defined(_WIN32)
  if (!config->debug && GetEnvironmentVariable("XR_LOADER_DEBUG", NULL, 0) == 0 && GetLastError() == ERROR_ENVVAR_NOT_FOUND) {
    SetEnvironmentVariable("XR_LOADER_DEBUG", "none");
  }
#endif

  // Extensions

  uint32_t extensionCount = 0;
  XR(xrEnumerateInstanceExtensionProperties(NULL, 0, &extensionCount, NULL), "xrEnumerateInstanceExtensionProperties");

  XrExtensionProperties* extensionProperties = lovrCalloc(extensionCount * sizeof(*extensionProperties));
  for (uint32_t i = 0; i < extensionCount; i++) extensionProperties[i].type = XR_TYPE_EXTENSION_PROPERTIES;
  xrEnumerateInstanceExtensionProperties(NULL, extensionCount, &extensionCount, extensionProperties);

  if (config->debug) {
    lovrLog(LOG_DEBUG, "XR", "Supported OpenXR extensions:", extensionCount);
    for (uint32_t i = 0; i < extensionCount; i++) {
      lovrLog(LOG_DEBUG, "XR", "[%2d]: %s", i, extensionProperties[i].extensionName);
    }
  }

  // Extensions with feature == NULL must be present.  The enable flag can be used to
  // conditionally enable extensions based on config, platform, etc.
  struct { const char* name; bool* feature; bool enable; } extensions[] = {
#ifdef __ANDROID__
    { "XR_KHR_android_create_instance", NULL, true },
    { "XR_KHR_android_thread_settings", &state.extensions.threadHint, true },
#endif
    { "XR_KHR_composition_layer_color_scale_bias", &state.extensions.layerColor, true },
    { "XR_KHR_composition_layer_cylinder", &state.extensions.layerCurve, true },
    { "XR_KHR_composition_layer_cube", &state.extensions.layerCube, true },
    { "XR_KHR_composition_layer_depth", &state.extensions.depth, config->submitDepth },
    { "XR_KHR_composition_layer_equirect", &state.extensions.layerEquirect, true },
    { "XR_KHR_composition_layer_equirect2", &state.extensions.layerEquirect2, true },
#ifndef _WIN32
    { "XR_KHR_convert_timespec_time", NULL, true },
#endif
    { "XR_KHR_generic_controller", &state.extensions.genericController, true },
    { "XR_KHR_visibility_mask", &state.extensions.visibilityMask, true },
#ifdef LOVR_VK
    { "XR_KHR_vulkan_enable2", NULL, true },
#endif
#ifdef _WIN32
    { "XR_KHR_win32_convert_performance_counter_time", NULL, true },
#endif
    { "XR_EXT_debug_utils", &state.extensions.debug, true },
    { "XR_EXT_eye_gaze_interaction", &state.extensions.gaze, true },
    { "XR_EXT_future", &state.extensions.future, true },
    { "XR_EXT_hand_interaction", &state.extensions.handInteraction, true },
    { "XR_EXT_hand_joints_motion_range", &state.extensions.handTrackingMotionRange, true },
    { "XR_EXT_hand_tracking", &state.extensions.handTracking, true },
    { "XR_EXT_hand_tracking_data_source", &state.extensions.handTrackingDataSource, true },
    { "XR_EXT_hp_mixed_reality_controller", &state.extensions.reverbController, true },
    { "XR_EXT_interaction_profile_battery_state_display", &state.extensions.battery, true },
    { "XR_EXT_interaction_render_model", &state.extensions.interactionRenderModel, true },
    { "XR_EXT_local_floor", &state.extensions.localFloor, true },
    { "XR_EXT_palm_pose", &state.extensions.palmPose, true },
    { "XR_EXT_render_model", &state.extensions.renderModel, true },
    { "XR_EXT_spatial_anchor", &state.extensions.anchors, true },
    { "XR_EXT_spatial_container", &state.extensions.spatialContainers, true },
    { "XR_EXT_spatial_container_self_rendering", &state.extensions.spatialContainerRendering, true },
    { "XR_EXT_spatial_entity", &state.extensions.spatialEntity, true },
    { "XR_EXT_spatial_image_tracking", &state.extensions.imageTracking, true },
    { "XR_EXT_spatial_marker_tracking", &state.extensions.markerTracking, true },
    { "XR_EXT_spatial_object_tracking", &state.extensions.objectTracking, true },
    { "XR_EXT_spatial_persistence", &state.extensions.anchorLoading, true },
    { "XR_EXT_spatial_persistence_operations", &state.extensions.anchorSaving, true },
    { "XR_EXT_spatial_plane_semantic_label2", &state.extensions.planeLabel2, true },
    { "XR_EXT_spatial_plane_tracking", &state.extensions.planeTracking, true },
    { "XR_EXT_stationary_reference_space", &state.extensions.world, true },
    { "XR_EXT_user_presence", &state.extensions.presence, true },
    { "XR_EXT_uuid", &state.extensions.uuid, true },
    { "XR_EXT_view_configuration_views_change", &state.extensions.resize, true },
    { "XR_BD_body_tracking", &state.extensions.bodyTracking, true },
    { "XR_BD_controller_interaction", &state.extensions.picoController, true },
    { "XR_BD_ultra_controller_interaction", &state.extensions.picoUltraController, true },
    { "XR_FB_composition_layer_depth_test", &state.extensions.layerDepthTest, true },
    { "XR_FB_composition_layer_settings", &state.extensions.layerSettings, true },
    { "XR_FB_display_refresh_rate", &state.extensions.refreshRate, true },
    { "XR_FB_foveation", &state.extensions.foveation, true },
    { "XR_FB_foveation_configuration", &state.extensions.foveationConfig, true },
    { "XR_FB_foveation_vulkan", &state.extensions.foveationVulkan, true },
    { "XR_FB_hand_tracking_mesh", &state.extensions.handTrackingMesh, true },
    { "XR_FB_keyboard_tracking", &state.extensions.keyboardTracking, true },
    { "XR_FB_passthrough", &state.extensions.questPassthrough, true },
    { "XR_FB_swapchain_update_state", &state.extensions.swapchainUpdate, true },
    { "XR_HTC_vive_cosmos_controller_interaction", &state.extensions.cosmosController, true },
    { "XR_HTC_vive_focus3_controller_interaction", &state.extensions.focus3Controller, true },
    { "XR_FB_touch_controller_pro", &state.extensions.touchPro, true },
    { "XR_LOGITECH_mx_ink_stylus_interaction", &state.extensions.mxInk, true },
    { "XR_META_automatic_layer_filter", &state.extensions.layerAutoFilter, true },
    { "XR_META_foveation_eye_tracked", &state.extensions.foveationEyeTracked, true },
    { "XR_META_hand_tracking_microgestures", &state.extensions.microgestures, true },
    { "XR_META_passthrough_preferences", &state.extensions.passthroughPreferences, true },
    { "XR_META_recommended_layer_resolution", &state.extensions.dynamicResolution, config->dynamicResolution },
    { "XR_META_vulkan_swapchain_create_info", &state.extensions.vulkanSwapchainInfo, true },
    { "XR_ML_ml2_controller_interaction", &state.extensions.ml2Controller, true },
    { "XR_MND_headless", &state.extensions.headless, true },
    { "XR_SONY_swapchain_color_space", &state.extensions.hdr, config->hdr },
    { "XR_ULTRALEAP_hand_tracking_forearm", &state.extensions.handTrackingElbow, true },
    { "XR_VALVE_frame_controller_interaction", &state.extensions.frameController, true },
    { "XR_VARJO_quad_views", &state.extensions.foveatedInset, true },
    { "XR_EXTX_overlay", &state.extensions.overlay, config->overlay },
    { "XR_HTCX_vive_tracker_interaction", &state.extensions.viveTrackers, true }
  };

  uint32_t enabledExtensionCount = 0;
  const char** enabledExtensionNames = lovrMalloc((COUNTOF(extensions) + state.config.extensionCount) * sizeof(char*));

  for (uint32_t i = 0; i < COUNTOF(extensions); i++) {
    if (!extensions[i].enable) continue;
    if (!extensions[i].feature || hasExtension(extensionProperties, extensionCount, extensions[i].name)) {
      enabledExtensionNames[enabledExtensionCount++] = extensions[i].name;
      if (extensions[i].feature) *extensions[i].feature = true;
    }
  }

  // Custom user-requested extensions
  const char* extension = state.config.extensions;
  for (uint32_t i = 0; i < state.config.extensionCount; i++) {
    if (hasExtension(extensionProperties, extensionCount, extension)) {
      enabledExtensionNames[enabledExtensionCount++] = extension;
    }
    extension += strlen(extension) + 1;
  }

  if (!state.extensions.spatialContainerRendering) {
    state.extensions.spatialContainers = false;
  }

  // Spatial containers don't work well with headless mode
  if (state.extensions.spatialContainers) {
    state.extensions.headless = false;
  }

  lovrFree(extensionProperties);

  // Instance

#ifdef __ANDROID__
  XrInstanceCreateInfoAndroidKHR androidInfo = {
    .type = XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR,
    .applicationVM = os_get_java_vm(),
    .applicationActivity = os_get_jni_context(),
    .next = NULL
  };
#endif

  XrInstanceCreateInfo instanceInfo = {
    .type = XR_TYPE_INSTANCE_CREATE_INFO,
#ifdef __ANDROID__
    .next = &androidInfo,
#endif
    .applicationInfo.engineName = "LÖVR",
    .applicationInfo.engineVersion = (LOVR_VERSION_MAJOR << 24) + (LOVR_VERSION_MINOR << 16) + LOVR_VERSION_PATCH,
    .applicationInfo.applicationName = "LÖVR",
    .applicationInfo.applicationVersion = 0,
    .applicationInfo.apiVersion = XR_API_VERSION_1_0,
    .enabledExtensionCount = enabledExtensionCount,
    .enabledExtensionNames = enabledExtensionNames
  };

  XRG(xrCreateInstance(&instanceInfo, &state.instance), "xrCreateInstance", fail);
  lovrFree(enabledExtensionNames);

  XR_FOREACH(XR_LOAD)
  XR_FOREACH_PLATFORM(XR_LOAD)

  if (state.extensions.debug) {
    XrDebugUtilsMessengerCreateInfoEXT messengerInfo = {
      .type = XR_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
      .messageSeverities =
        (config->debug ? XR_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT : 0) |
        (config->debug ? XR_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT : 0 ) |
        XR_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        XR_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
      .messageTypes =
        XR_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
        (config->debug ? XR_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT : 0) |
        XR_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT |
        XR_DEBUG_UTILS_MESSAGE_TYPE_CONFORMANCE_BIT_EXT,
      .userCallback = onMessage
    };

    xrCreateDebugUtilsMessengerEXT(state.instance, &messengerInfo, &state.messenger);
  }

  state.instanceProperties.type = XR_TYPE_INSTANCE_PROPERTIES;
  xrGetInstanceProperties(state.instance, &state.instanceProperties);

  // System

  XrSystemGetInfo systemInfo = {
    .type = XR_TYPE_SYSTEM_GET_INFO,
    .formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY
  };

  // Prefer a head-mounted display, but fall back to a handheld display when the
  // runtime does not offer an HMD, so both form factors are supported.
  result = xrGetSystem(state.instance, &systemInfo, &state.system);
  if (result == XR_ERROR_FORM_FACTOR_UNSUPPORTED) {
    systemInfo.formFactor = XR_FORM_FACTOR_HANDHELD_DISPLAY;
    result = xrGetSystem(state.instance, &systemInfo, &state.system);
  }
  XRG(result, "xrGetSystem", fail);

  state.systemProperties.type = XR_TYPE_SYSTEM_PROPERTIES;
  XrSystemEyeGazeInteractionPropertiesEXT eyeGazeProperties = { .type = XR_TYPE_SYSTEM_EYE_GAZE_INTERACTION_PROPERTIES_EXT };
  XrSystemHandTrackingPropertiesEXT handTrackingProperties = { .type = XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT };
  XrSystemBodyTrackingPropertiesBD bodyTrackingProperties = { .type = XR_TYPE_SYSTEM_BODY_TRACKING_PROPERTIES_BD };
  XrSystemKeyboardTrackingPropertiesFB keyboardTrackingProperties = { .type = XR_TYPE_SYSTEM_KEYBOARD_TRACKING_PROPERTIES_FB };
  XrSystemUserPresencePropertiesEXT presenceProperties = { .type = XR_TYPE_SYSTEM_USER_PRESENCE_PROPERTIES_EXT };
  XrSystemPassthroughProperties2FB passthroughProperties = { .type = XR_TYPE_SYSTEM_PASSTHROUGH_PROPERTIES2_FB };
  XrSystemFoveationEyeTrackedPropertiesMETA foveationEyeTrackedProperties = { .type = XR_TYPE_SYSTEM_FOVEATION_EYE_TRACKED_PROPERTIES_META };

  if (state.extensions.gaze) {
    eyeGazeProperties.next = state.systemProperties.next;
    state.systemProperties.next = &eyeGazeProperties;
  }

  if (state.extensions.handTracking) {
    handTrackingProperties.next = state.systemProperties.next;
    state.systemProperties.next = &handTrackingProperties;
  }

  if (state.extensions.bodyTracking) {
    bodyTrackingProperties.next = state.systemProperties.next;
    state.systemProperties.next = &bodyTrackingProperties;
  }

  if (state.extensions.keyboardTracking) {
    keyboardTrackingProperties.next = state.systemProperties.next;
    state.systemProperties.next = &keyboardTrackingProperties;
  }

  if (state.extensions.presence) {
    presenceProperties.next = state.systemProperties.next;
    state.systemProperties.next = &presenceProperties;
  }

  if (state.extensions.questPassthrough) {
    passthroughProperties.next = state.systemProperties.next;
    state.systemProperties.next = &passthroughProperties;
  }

  if (state.extensions.foveationEyeTracked) {
    foveationEyeTrackedProperties.next = state.systemProperties.next;
    state.systemProperties.next = &foveationEyeTrackedProperties;
  }

  XRG(xrGetSystemProperties(state.instance, state.system, &state.systemProperties), "xrGetSystemProperties", fail);
  state.extensions.gaze = eyeGazeProperties.supportsEyeGazeInteraction;
  state.extensions.handTracking = handTrackingProperties.supportsHandTracking;
  state.extensions.bodyTracking = bodyTrackingProperties.supportsBodyTracking;
  state.extensions.keyboardTracking = keyboardTrackingProperties.supportsKeyboardTracking;
  state.extensions.presence = presenceProperties.supportsUserPresence;
  state.extensions.questPassthrough = passthroughProperties.capabilities & XR_PASSTHROUGH_CAPABILITY_BIT_FB;
  state.extensions.foveationEyeTracked = foveationEyeTrackedProperties.supportsFoveationEyeTracked;

  // View Configuration

  XrViewConfigurationType supportedViewConfigurations[] = {
    XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO_WITH_FOVEATED_INSET,
    XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
    XR_VIEW_CONFIGURATION_TYPE_PRIMARY_MONO
  };

  uint32_t viewConfigurationCount;
  XrViewConfigurationType viewConfigurations[4];
  XRG(xrEnumerateViewConfigurations(state.instance, state.system, 4, &viewConfigurationCount, viewConfigurations), "xrEnumerateViewConfigurations", fail);

  for (uint32_t i = 0; !state.viewConfiguration && i < COUNTOF(supportedViewConfigurations); i++) {
    for (uint32_t j = 0; j < viewConfigurationCount; j++) {
      if (viewConfigurations[j] == supportedViewConfigurations[i]) {
        state.viewConfiguration = supportedViewConfigurations[i];
        break;
      }
    }
  }

  lovrAssertGoto(fail, state.viewConfiguration, "No supported view configuration available");

  if (!updateViewSize()) {
    goto fail;
  }

  // Blend Modes

  XRG(xrEnumerateEnvironmentBlendModes(state.instance, state.system, state.viewConfiguration, 0, &state.blendModeCount, NULL), "xrEnumerateEnvironmentBlendModes", fail);
  state.blendModes = lovrMalloc(state.blendModeCount * sizeof(XrEnvironmentBlendMode));
  XRG(xrEnumerateEnvironmentBlendModes(state.instance, state.system, state.viewConfiguration, state.blendModeCount, &state.blendModeCount, state.blendModes), "xrEnumerateEnvironmentBlendModes", fail);
  state.blendMode = state.blendModes[0];

  // Scanner types, persistence scopes

  if (state.extensions.spatialEntity) {
    XRG(xrEnumerateSpatialCapabilitiesEXT(state.instance, state.system, 0, &state.spatialCapabilityCount, NULL), "xrEnumerateSpatialCapabilitiesEXT", fail);
    state.spatialCapabilities = lovrMalloc(state.spatialCapabilityCount * sizeof(XrSpatialCapabilityEXT));
    XRG(xrEnumerateSpatialCapabilitiesEXT(state.instance, state.system, state.spatialCapabilityCount, &state.spatialCapabilityCount, state.spatialCapabilities), "xrEnumerateSpatialCapabilitiesEXT", fail);

    if (state.extensions.anchorSaving) {
      uint32_t scopeCount;
      XRG(xrEnumerateSpatialPersistenceScopesEXT(state.instance, state.system, 0, &scopeCount, NULL), "xrEnumerateSpatialPersistenceScopesEXT", fail);
      XrSpatialPersistenceScopeEXT* scopes = lovrMalloc(scopeCount * sizeof(XrSpatialPersistenceScopeEXT));
      XRG(xrEnumerateSpatialPersistenceScopesEXT(state.instance, state.system, scopeCount, &scopeCount, scopes), "xrEnumerateSpatialPersistenceScopesEXT", fail);

      state.extensions.anchorSaving = false;
      for (uint32_t i = 0; i < scopeCount; i++) {
        if (scopes[i] == XR_SPATIAL_PERSISTENCE_SCOPE_LOCAL_ANCHORS_EXT) {
          state.extensions.anchorSaving = true;
          break;
        }
      }

      lovrFree(scopes);
    }
  }

  // Actions

  XrActionSetCreateInfo actionSetInfo = {
    .type = XR_TYPE_ACTION_SET_CREATE_INFO,
    .localizedActionSetName = "Default",
    .actionSetName = "default"
  };

  XRG(xrCreateActionSet(state.instance, &actionSetInfo, &state.actionSet), "xrCreateActionSet", fail);

  // Subaction paths, for filtering actions by device
  XRG(xrStringToPath(state.instance, "/user/hand/left", &state.actionFilters[DEVICE_HAND_LEFT]), "xrStringToPath", fail);
  XRG(xrStringToPath(state.instance, "/user/hand/right", &state.actionFilters[DEVICE_HAND_RIGHT]), "xrStringToPath", fail);

  state.actionFilters[DEVICE_HAND_LEFT_GRIP] = state.actionFilters[DEVICE_HAND_LEFT];
  state.actionFilters[DEVICE_HAND_LEFT_POINT] = state.actionFilters[DEVICE_HAND_LEFT];
  state.actionFilters[DEVICE_HAND_LEFT_PINCH] = state.actionFilters[DEVICE_HAND_LEFT];
  state.actionFilters[DEVICE_HAND_LEFT_POKE] = state.actionFilters[DEVICE_HAND_LEFT];
  state.actionFilters[DEVICE_HAND_LEFT_PALM] = state.actionFilters[DEVICE_HAND_LEFT];
  state.actionFilters[DEVICE_HAND_RIGHT_GRIP] = state.actionFilters[DEVICE_HAND_RIGHT];
  state.actionFilters[DEVICE_HAND_RIGHT_POINT] = state.actionFilters[DEVICE_HAND_RIGHT];
  state.actionFilters[DEVICE_HAND_RIGHT_PINCH] = state.actionFilters[DEVICE_HAND_RIGHT];
  state.actionFilters[DEVICE_HAND_RIGHT_POKE] = state.actionFilters[DEVICE_HAND_RIGHT];
  state.actionFilters[DEVICE_HAND_RIGHT_PALM] = state.actionFilters[DEVICE_HAND_RIGHT];

  if (state.extensions.viveTrackers) {
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/left_elbow", &state.actionFilters[DEVICE_ELBOW_LEFT]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/right_elbow", &state.actionFilters[DEVICE_ELBOW_RIGHT]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/left_shoulder", &state.actionFilters[DEVICE_SHOULDER_LEFT]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/right_shoulder", &state.actionFilters[DEVICE_SHOULDER_RIGHT]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/chest", &state.actionFilters[DEVICE_CHEST]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/waist", &state.actionFilters[DEVICE_WAIST]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/left_knee", &state.actionFilters[DEVICE_KNEE_LEFT]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/right_knee", &state.actionFilters[DEVICE_KNEE_RIGHT]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/left_foot", &state.actionFilters[DEVICE_FOOT_LEFT]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/right_foot", &state.actionFilters[DEVICE_FOOT_RIGHT]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/camera", &state.actionFilters[DEVICE_CAMERA]), "xrStringToPath", fail);
    XRG(xrStringToPath(state.instance, "/user/vive_tracker_htcx/role/keyboard", &state.actionFilters[DEVICE_KEYBOARD]), "xrStringToPath", fail);
  }

  XrPath hands[] = {
    state.actionFilters[DEVICE_HAND_LEFT],
    state.actionFilters[DEVICE_HAND_RIGHT]
  };

  XrPath trackers[] = {
    state.actionFilters[DEVICE_ELBOW_LEFT],
    state.actionFilters[DEVICE_ELBOW_RIGHT],
    state.actionFilters[DEVICE_SHOULDER_LEFT],
    state.actionFilters[DEVICE_SHOULDER_RIGHT],
    state.actionFilters[DEVICE_CHEST],
    state.actionFilters[DEVICE_WAIST],
    state.actionFilters[DEVICE_KNEE_LEFT],
    state.actionFilters[DEVICE_KNEE_RIGHT],
    state.actionFilters[DEVICE_FOOT_LEFT],
    state.actionFilters[DEVICE_FOOT_RIGHT],
    state.actionFilters[DEVICE_CAMERA],
    state.actionFilters[DEVICE_KEYBOARD]
  };

  XrActionCreateInfo actionInfo[] = {
    { 0 },
    { 0, NULL, "grip_pose",        XR_ACTION_TYPE_POSE_INPUT,       2, hands, "Grip Pose" },
    { 0, NULL, "pointer_pose",     XR_ACTION_TYPE_POSE_INPUT,       2, hands, "Pointer Pose" },
    { 0, NULL, "pinch_pose",       XR_ACTION_TYPE_POSE_INPUT,       2, hands, "Pinch Pose" },
    { 0, NULL, "poke_pose",        XR_ACTION_TYPE_POSE_INPUT,       2, hands, "Poke Pose" },
    { 0, NULL, "palm_pose",        XR_ACTION_TYPE_POSE_INPUT,       2, hands, "Palm Pose" },
    { 0, NULL, "tracker_pose",     XR_ACTION_TYPE_POSE_INPUT,       12, trackers, "Tracker Pose" },
    { 0, NULL, "stylus_pose",      XR_ACTION_TYPE_POSE_INPUT,       0, NULL, "Stylus Pose" },
    { 0, NULL, "gaze_pose",        XR_ACTION_TYPE_POSE_INPUT,       0, NULL, "Gaze Pose" },
    { 0, NULL, "trigger_down",     XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Trigger Down" },
    { 0, NULL, "trigger_touch",    XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Trigger Touch" },
    { 0, NULL, "trigger_axis" ,    XR_ACTION_TYPE_FLOAT_INPUT,      2, hands, "Trigger Axis" },
    { 0, NULL, "trackpad_down" ,   XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Trackpad Down" },
    { 0, NULL, "trackpad_touch",   XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Trackpad Touch" },
    { 0, NULL, "trackpad_axis",    XR_ACTION_TYPE_VECTOR2F_INPUT,   2, hands, "Trackpad Axis" },
    { 0, NULL, "thumbstick_down",  XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Thumbstick Down" },
    { 0, NULL, "thumbstick_touch", XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Thumbstick Touch" },
    { 0, NULL, "thumbstick_axis" , XR_ACTION_TYPE_VECTOR2F_INPUT,   2, hands, "Thumbstick Axis" },
    { 0, NULL, "thumbrest_touch",  XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Thumbrest Touch" },
    { 0, NULL, "thumbrest_axis",   XR_ACTION_TYPE_FLOAT_INPUT,      2, hands, "Thumbtap Down" },
    { 0, NULL, "thumbtap_down",    XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Thumbrest Axis" },
    { 0, NULL, "menu_down",        XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Menu Down" },
    { 0, NULL, "menu_touch",       XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Menu Touch" },
    { 0, NULL, "grip_down",        XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Grip Down" },
    { 0, NULL, "grip_touch",       XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Grip Touch" },
    { 0, NULL, "grip_axis",        XR_ACTION_TYPE_FLOAT_INPUT,      2, hands, "Grip Axis" },
    { 0, NULL, "a_down",           XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "A Down" },
    { 0, NULL, "a_touch",          XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "A Touch" },
    { 0, NULL, "b_down",           XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "B Down" },
    { 0, NULL, "b_touch",          XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "B Touch" },
    { 0, NULL, "x_down",           XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "X Down" },
    { 0, NULL, "x_touch",          XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "X Touch" },
    { 0, NULL, "y_down",           XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Y Down" },
    { 0, NULL, "y_touch",          XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Y Touch" },
    { 0, NULL, "dpad_up_down",     XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "DPad Up Down" },
    { 0, NULL, "dpad_up_touch",    XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "DPad Up Touch" },
    { 0, NULL, "dpad_down_down",   XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "DPad Down Down" },
    { 0, NULL, "dpad_down_touch",  XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "DPad Down Touch" },
    { 0, NULL, "dpad_left_down",   XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "DPad Left Down" },
    { 0, NULL, "dpad_left_touch",  XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "DPad Left Touch" },
    { 0, NULL, "dpad_right_down",  XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "DPad Right Down" },
    { 0, NULL, "dpad_right_touch", XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "DPad Right Touch" },
    { 0, NULL, "bumper_down",      XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Bumper Down" },
    { 0, NULL, "bumper_touch",     XR_ACTION_TYPE_BOOLEAN_INPUT,    2, hands, "Bumper Touch" },
    { 0, NULL, "nib_down",         XR_ACTION_TYPE_BOOLEAN_INPUT,    0, NULL, "Nib Down" },
    { 0, NULL, "nib_force",        XR_ACTION_TYPE_FLOAT_INPUT,      0, NULL, "Nib Force" },
    { 0, NULL, "vibrate",          XR_ACTION_TYPE_VIBRATION_OUTPUT, 2, hands, "Vibrate" },
    { 0, NULL, "stylus_vibrate",   XR_ACTION_TYPE_VIBRATION_OUTPUT, 0, NULL, "Stylus Vibrate" }
  };

  static_assert(COUNTOF(actionInfo) == MAX_ACTIONS, "Unbalanced action table!");

  if (!state.extensions.viveTrackers) {
    actionInfo[ACTION_TRACKER_POSE].countSubactionPaths = 0;
  }

  if (!state.extensions.gaze) {
    actionInfo[ACTION_GAZE_POSE].countSubactionPaths = 0;
  }

  for (uint32_t i = 0; i < MAX_ACTIONS; i++) {
    if (i == ACTION_NONE) continue;
    actionInfo[i].type = XR_TYPE_ACTION_CREATE_INFO;
    XRG(xrCreateAction(state.actionSet, &actionInfo[i], &state.actions[i]), "xrCreateAction", fail);
  }

  uint32_t bindingCount[MAX_PROFILES] = { 0 };

  for (uint32_t i = 0; i < MAX_PROFILES; i++) {
    for (uint32_t j = 0; lovrActionBindings[i][j].path; j++) {
      bindingCount[i]++;
    }
  }

  // Don't suggest bindings for unsupported input profiles

  if (!state.extensions.genericController) {
    bindingCount[PROFILE_GENERIC] = 0;
  }

  if (!state.extensions.ml2Controller) {
    bindingCount[PROFILE_ML2] = 0;
  }

  if (!state.extensions.picoController) {
    bindingCount[PROFILE_PICO_NEO3] = 0;
    bindingCount[PROFILE_PICO4] = 0;
  }

  if (!state.extensions.picoUltraController) {
    bindingCount[PROFILE_PICO_ULTRA] = 0;
  }

  if (!state.extensions.viveTrackers) {
    bindingCount[PROFILE_TRACKER] = 0;
  }

  if (!state.extensions.mxInk) {
    bindingCount[PROFILE_MX_INK] = 0;
  }

  if (!state.extensions.gaze) {
    bindingCount[PROFILE_GAZE] = 0;
  }

  if (!state.extensions.handInteraction) {
    bindingCount[PROFILE_HAND] = 0;
  }

  if (!state.extensions.touchPro) {
    bindingCount[PROFILE_TOUCH_PRO] = 0;
  }

  if (!state.extensions.frameController) {
    bindingCount[PROFILE_FRAME] = 0;
  }

  if (!state.extensions.reverbController) {
    bindingCount[PROFILE_HP] = 0;
  }

  if (!state.extensions.cosmosController) {
    bindingCount[PROFILE_COSMOS] = 0;
  }

  if (!state.extensions.focus3Controller) {
    bindingCount[PROFILE_FOCUS3] = 0;
  }

  // Remove bindings for unsupported extensions

  #define REMOVE_BINDINGS(bindings, length, index, count)\
    if (index < length - count) memmove(&bindings[index], &bindings[index + count], (length - index - count) * sizeof(Binding));

  if (!state.extensions.handInteraction) {
    for (uint32_t i = 0; i < MAX_PROFILES; i++) {
      for (uint32_t j = 0; j < bindingCount[i]; j++) {
        if (lovrActionBindings[i][j].action == ACTION_PINCH_POSE || lovrActionBindings[i][j].action == ACTION_POKE_POSE) {
          REMOVE_BINDINGS(lovrActionBindings[i], bindingCount[i], j, 2);
          bindingCount[i] -= 2;
          i--;
          break;
        }
      }
    }
  }

  if (!state.extensions.palmPose) {
    for (uint32_t i = 0; i < MAX_PROFILES; i++) {
      for (uint32_t j = 0; j < bindingCount[i]; j++) {
        if (lovrActionBindings[i][j].action == ACTION_PALM_POSE) {
          REMOVE_BINDINGS(lovrActionBindings[i], bindingCount[i], j, 2);
          bindingCount[i] -= 2;
          break;
        }
      }
    }
  }

  if (!state.extensions.microgestures) {
    for (uint32_t i = 0; i < bindingCount[PROFILE_HAND]; i++) {
      if (lovrActionBindings[PROFILE_HAND][i].action == ACTION_DPAD_UP_DOWN) {
        REMOVE_BINDINGS(lovrActionBindings[PROFILE_HAND], bindingCount[PROFILE_HAND], i, 10);
        bindingCount[PROFILE_HAND] -= 10;
        break;
      }
    }
  }

  XrPath path;
  XrActionSuggestedBinding suggestedBindings[64];
  for (uint32_t i = 0; i < MAX_PROFILES; i++) {
    if (bindingCount[i] == 0) continue;

    for (uint32_t j = 0; j < bindingCount[i]; j++) {
      XRG(xrStringToPath(state.instance, lovrActionBindings[i][j].path, &path), "xrStringToPath", fail);
      suggestedBindings[j].action = state.actions[lovrActionBindings[i][j].action];
      suggestedBindings[j].binding = path;
    }

    XRG(xrStringToPath(state.instance, lovrInteractionProfilePaths[i], &path), "xrStringToPath", fail);

    result = (xrSuggestInteractionProfileBindings(state.instance, &(XrInteractionProfileSuggestedBinding) {
      .type = XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING,
      .interactionProfile = path,
      .countSuggestedBindings = bindingCount[i],
      .suggestedBindings = suggestedBindings
    }));

    if (XR_FAILED(result)) {
      lovrLog(LOG_WARN, "XR", "Failed to suggest input bindings for %s", lovrInteractionProfilePaths[i]);
    }
  }

  state.frameState.type = XR_TYPE_FRAME_STATE;
  return true;
fail:
  disconnect();
  return false;
}

bool lovrHeadsetIsConnected(void) {
  return state.system;
}

const char* lovrHeadsetGetName(void) {
  return state.system ? state.systemProperties.systemName : NULL;
}

const char* lovrHeadsetGetDriver(void) {
  return state.instance ? state.instanceProperties.runtimeName : NULL;
}

void lovrHeadsetGetFeatures(HeadsetFeatures* features) {
  features->anchor = state.extensions.spatialEntity;
  features->anchorPersistence = state.extensions.anchorSaving;
  features->battery = state.extensions.battery;
  features->bodyTracking = state.extensions.bodyTracking;
  features->controllerModel = state.extensions.renderModel;
  features->controllerSkeleton = state.extensions.handTrackingDataSource && state.extensions.handTrackingMotionRange;
  features->cubeBackground = state.extensions.layerCube;
  features->depthSubmission = state.extensions.depth;
  features->equirectBackground = state.extensions.layerEquirect || state.extensions.layerEquirect2;
  features->eyeTracking = state.extensions.gaze;
  features->foveation = state.extensions.foveation;
  features->foveationEyeTracked = state.extensions.foveationEyeTracked;
  features->handModel = state.extensions.handTrackingMesh;
  features->handTracking = state.extensions.handTracking;
  features->handTrackingElbow = state.extensions.handTrackingElbow;
  features->keyboardTracking = state.extensions.keyboardTracking;
  features->layerColor = state.extensions.layerColor;
  features->layerCurve = state.extensions.layerCurve;
  features->layerDepthTest = state.extensions.layerDepthTest;
  features->layerFilter = state.extensions.layerSettings && state.extensions.layerAutoFilter;
  features->overlay = state.extensions.overlay;
  features->passthrough = lovrHeadsetIsPassthroughSupported(PASSTHROUGH_BLEND) || lovrHeadsetIsPassthroughSupported(PASSTHROUGH_ADD);
  features->proximity = state.extensions.presence;
  features->refreshRate = state.extensions.refreshRate;
  features->viveTrackers = state.extensions.viveTrackers;
  features->window = state.extensions.spatialContainers;
}

bool lovrHeadsetIsScannerSupported(ScannerType type) {
  XrSpatialCapabilityEXT lookup[] = {
    [SCANNER_POINT] = XR_SPATIAL_CAPABILITY_ANCHOR_EXT,
    [SCANNER_PLANE] = XR_SPATIAL_CAPABILITY_PLANE_TRACKING_EXT,
    [SCANNER_QR] = XR_SPATIAL_CAPABILITY_MARKER_TRACKING_QR_CODE_EXT,
    [SCANNER_MICRO_QR] = XR_SPATIAL_CAPABILITY_MARKER_TRACKING_MICRO_QR_CODE_EXT,
    [SCANNER_ARUCO] = XR_SPATIAL_CAPABILITY_MARKER_TRACKING_ARUCO_MARKER_EXT,
    [SCANNER_APRIL] = XR_SPATIAL_CAPABILITY_MARKER_TRACKING_APRIL_TAG_EXT,
    [SCANNER_IMAGE] = XR_SPATIAL_CAPABILITY_IMAGE_TRACKING_EXT,
    [SCANNER_OBJECT] = XR_SPATIAL_CAPABILITY_OBJECT_TRACKING_EXT,
    [SCANNER_MESH] = XR_SPATIAL_CAPABILITY_MESH_TRACKING_EXT
  };

  if (!state.extensions.spatialEntity || !state.spatialCapabilities) return false;

  for (uint32_t i = 0; i < state.spatialCapabilityCount; i++) {
    if (state.spatialCapabilities[i] == lookup[type]) {
      return true;
    }
  }

  return false;
}

HeadsetOrigin lovrHeadsetGetOrigin(void) {
  return state.config.origin;
}

bool lovrHeadsetGetOriginPose(HeadsetOrigin origin, float position[3], float orientation[4]) {
  if (!state.origins[origin]) return false;
  XrSpaceLocation location = { .type = XR_TYPE_SPACE_LOCATION };
  xrLocateSpace(state.origins[origin], state.origin, state.frameState.predictedDisplayTime, &location);
  memcpy(position, &location.pose.position, 3 * sizeof(float));
  memcpy(orientation, &location.pose.orientation, 4 * sizeof(float));
  return location.locationFlags & (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT);
}

bool lovrHeadsetGetWorldKey(uint8_t id[16]) {
  if (!state.session || !state.extensions.world) return false;
  XrStationaryReferenceSpaceGenerationIdGetInfoEXT info = { .type = XR_TYPE_STATIONARY_REFERENCE_SPACE_GENERATION_ID_GET_INFO_EXT };
  XrStationaryReferenceSpaceGenerationIdResultEXT data = { .type = XR_TYPE_STATIONARY_REFERENCE_SPACE_GENERATION_ID_RESULT_EXT };
  if (XR_FAILED(xrGetStationaryReferenceSpaceGenerationIdEXT(state.session, &info, &data))) return false;
  memcpy(id, &data.generationId, 16);
  return true;
}

bool lovrHeadsetStart(void) {
  if (!lovrHeadsetIsConnected()) {
    return lovrSetError("not connected");
  }

  if (state.session) {
    return lovrSetError("already started");
  }

#ifdef LOVR_DISABLE_GRAPHICS
  bool hasGraphics = false;
#else
  bool hasGraphics = lovrGraphicsIsInitialized();
#endif

  { // Session
    XrSessionCreateInfo info = {
      .type = XR_TYPE_SESSION_CREATE_INFO,
      .systemId = state.system
    };

#if !defined(LOVR_DISABLE_GRAPHICS) && defined(LOVR_VK)
    XrGraphicsBindingVulkanKHR graphicsBinding = {
      .type = XR_TYPE_GRAPHICS_BINDING_VULKAN_KHR,
      .next = info.next
    };

    XrGraphicsRequirementsVulkanKHR requirements = {
      .type = XR_TYPE_GRAPHICS_REQUIREMENTS_VULKAN_KHR
    };

    if (hasGraphics) {
      PFN_xrGetVulkanGraphicsRequirements2KHR xrGetVulkanGraphicsRequirements2KHR;
      XR_LOAD(xrGetVulkanGraphicsRequirements2KHR);

      XR(xrGetVulkanGraphicsRequirements2KHR(state.instance, state.system, &requirements), "xrGetVulkanGraphicsRequirements2KHR");
      if (XR_VERSION_MAJOR(requirements.minApiVersionSupported) > 1 || XR_VERSION_MINOR(requirements.minApiVersionSupported) > 1) {
        return lovrSetError("OpenXR Vulkan version not supported");
      }

      graphicsBinding.instance = (VkInstance) gpu_vk_get_instance();
      graphicsBinding.physicalDevice = (VkPhysicalDevice) gpu_vk_get_physical_device();
      graphicsBinding.device = (VkDevice) gpu_vk_get_device();
      gpu_vk_get_queue(&graphicsBinding.queueFamilyIndex, &graphicsBinding.queueIndex);
      info.next = &graphicsBinding;
    }
#endif

    lovrAssert(hasGraphics || state.extensions.headless, "Graphics module is not available, and headless mode is not supported");

#ifdef XR_EXTX_overlay
    XrSessionCreateInfoOverlayEXTX overlayInfo = {
      .type = XR_TYPE_SESSION_CREATE_INFO_OVERLAY_EXTX,
      .next = info.next,
      .sessionLayersPlacement = state.config.overlayOrder
    };

    if (state.extensions.overlay) {
      info.next = &overlayInfo;
    }
#endif

    XrSessionCreateInfoSpatialContainersEXT spatialContainerInfo = {
      .type = XR_TYPE_SESSION_CREATE_INFO_SPATIAL_CONTAINERS_EXT
    };

    if (state.extensions.spatialContainers) {
      spatialContainerInfo.next = info.next;
      info.next = &spatialContainerInfo;
    }

    XrSessionActionSetsAttachInfo attachInfo = {
      .type = XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO,
      .countActionSets = 1,
      .actionSets = &state.actionSet
    };

    XR(xrCreateSession(state.instance, &info, &state.session), "xrCreateSession");
    XRG(xrAttachSessionActionSets(state.session, &attachInfo), "xrAttachSessionActionSets", stop);

#ifdef __ANDROID__
    if (state.extensions.threadHint) {
      XRG(xrSetAndroidApplicationThreadKHR(state.session, XR_ANDROID_THREAD_TYPE_APPLICATION_MAIN_KHR, gettid()), "xrSetAndroidApplicationThreadKHR", stop);
    }
#endif
  }

  { // Spaaace
    XrReferenceSpaceCreateInfo referenceSpaceInfo = {
      .type = XR_TYPE_REFERENCE_SPACE_CREATE_INFO,
      .poseInReferenceSpace = { { 0.f, 0.f, 0.f, 1.f }, { 0.f, 0.f, 0.f } }
    };

    // Head
    referenceSpaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
    XRG(xrCreateReferenceSpace(state.session, &referenceSpaceInfo, &state.spaces[DEVICE_HEAD]), "xrCreateReferenceSpace", stop);

    // Local origin
    referenceSpaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    XRG(xrCreateReferenceSpace(state.session, &referenceSpaceInfo, &state.origins[ORIGIN_LOCAL]), "xrCreateReferenceSpace", stop);

    // Stage origin (may not be supported)
    referenceSpaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_STAGE;
    xrCreateReferenceSpace(state.session, &referenceSpaceInfo, &state.origins[ORIGIN_BOUNDS]);
    state.spaces[DEVICE_FLOOR] = state.origins[ORIGIN_BOUNDS]; // Deprecated

    // Floorigin (emulated when necessary)
    if (state.extensions.localFloor) {
      referenceSpaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL_FLOOR_EXT;
      XRG(xrCreateReferenceSpace(state.session, &referenceSpaceInfo, &state.origins[ORIGIN_FLOOR]), "xrCreateReferenceSpace", stop);
    } else if (!createFloorSpace(getCurrentXrTime())) {
      goto stop;
    }

    // World origin (may not be supported)
    if (state.extensions.world) {
      referenceSpaceInfo.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_STATIONARY_EXT;
      xrCreateReferenceSpace(state.session, &referenceSpaceInfo, &state.origins[ORIGIN_WORLD]);
    }

    // Action spaces
    XrActionSpaceCreateInfo actionSpaceInfo = {
      .type = XR_TYPE_ACTION_SPACE_CREATE_INFO,
      .poseInActionSpace = { { 0.f, 0.f, 0.f, 1.f }, { 0.f, 0.f, 0.f } }
    };

    for (uint32_t i = 0; i < MAX_DEVICES; i++) {
      actionSpaceInfo.action = getPoseActionForDevice(i);
      actionSpaceInfo.subactionPath = state.actionFilters[i];

      if (!actionSpaceInfo.action) {
        continue;
      }

      XRG(xrCreateActionSpace(state.session, &actionSpaceInfo, &state.spaces[i]), "xrCreateActionSpace", stop);
    }
  }

  // Swapchain
  if (hasGraphics) {
    state.depthFormat = state.config.stencil ? FORMAT_D32FS8 : FORMAT_D32F;

    if (!lovrGraphicsGetFormatSupport(state.depthFormat, TEXTURE_FEATURE_RENDER)) {
      state.depthFormat = state.config.stencil ? FORMAT_D24S8 : FORMAT_D24;
    }

    state.pass = lovrPassCreate("Headset");

    if (!state.pass) {
      goto stop;
    }

#ifdef LOVR_VK
    int64_t nativeColorFormat = VK_FORMAT_R8G8B8A8_SRGB;
    int64_t nativeColorFormatHDR = VK_FORMAT_A2B10G10R10_UNORM_PACK32;
    int64_t nativeDepthFormat;

    switch (state.depthFormat) {
      case FORMAT_D24: nativeDepthFormat = VK_FORMAT_X8_D24_UNORM_PACK32; break;
      case FORMAT_D32F: nativeDepthFormat = VK_FORMAT_D32_SFLOAT; break;
      case FORMAT_D24S8: nativeDepthFormat = VK_FORMAT_D24_UNORM_S8_UINT; break;
      case FORMAT_D32FS8: nativeDepthFormat = VK_FORMAT_D32_SFLOAT_S8_UINT; break;
      default: lovrUnreachable();
    }
#endif

    int64_t formats[128];
    uint32_t formatCount;
    XRG(xrEnumerateSwapchainFormats(state.session, COUNTOF(formats), &formatCount, formats), "xrEnumerateSwapchainFormats", stop);

    bool supportsColor = false;
    bool supportsDepth = false;

    for (uint32_t i = 0; i < formatCount && (!supportsColor || !supportsDepth); i++) {
      if (formats[i] == nativeColorFormat) {
        supportsColor = true;
      } else if (formats[i] == nativeDepthFormat) {
        supportsDepth = true;
      }
    }

    state.hdr = false;

    if (state.extensions.hdr) {
      XrColorSpacesEnumerateInfoSONY colorSpaceInfo = {
        .type = XR_TYPE_COLOR_SPACES_ENUMERATE_INFO_SONY,
        .format = nativeColorFormatHDR
      };

      uint32_t colorSpaceCount = 0;
      XrColorSpaceSONY colorSpaces[16];

      if (XR_SUCCEEDED(xrEnumerateColorSpacesSONY(state.session, &colorSpaceInfo, COUNTOF(colorSpaces), &colorSpaceCount, colorSpaces))) {
        for (uint32_t i = 0; i < colorSpaceCount; i++) {
          if (colorSpaces[i] == XR_COLOR_SPACE_BT2020_PQ_SONY) {
            state.hdr = true;
            break;
          }
        }
      }
    }

    GraphicsFeatures features;
    lovrGraphicsGetFeatures(&features);
    lovrAssertGoto(stop, supportsColor, "This VR runtime does not support sRGB rgba8 textures");
    if (!supportsDepth || !features.depthResolve) state.extensions.depth = false;

    if (!features.foveation) {
      state.extensions.foveation = false;
    }

    if (!createSwapchains()) {
      goto stop;
    }
  }

  if (state.extensions.keyboardTracking) {
    XrKeyboardTrackingQueryFB queryInfo = {
      .type = XR_TYPE_KEYBOARD_TRACKING_QUERY_FB,
      .flags = XR_KEYBOARD_TRACKING_QUERY_LOCAL_BIT_FB
    };

    XrKeyboardTrackingDescriptionFB keyboard;
    XrResult result = xrQuerySystemTrackedKeyboardFB(state.session, &queryInfo, &keyboard);

    if (result == XR_SUCCESS && (keyboard.flags & XR_KEYBOARD_TRACKING_EXISTS_BIT_FB)) {
      XrKeyboardSpaceCreateInfoFB spaceInfo = {
        .type = XR_TYPE_KEYBOARD_SPACE_CREATE_INFO_FB,
        .trackedKeyboardId = keyboard.trackedKeyboardId
      };

      XRG(xrCreateKeyboardSpaceFB(state.session, &spaceInfo, &state.spaces[DEVICE_KEYBOARD]), "xrCreateKeyboardSpaceFB", stop);
    } else {
      state.extensions.keyboardTracking = false;
    }
  }

  // On Quest, ask for the default passthrough mode at startup (will check preference and enable
  // passthrough if needed)
  if (state.extensions.passthroughPreferences && state.extensions.questPassthrough) {
    lovrHeadsetSetPassthrough(PASSTHROUGH_DEFAULT);
  }

  if (state.extensions.refreshRate) {
    XRG(xrEnumerateDisplayRefreshRatesFB(state.session, 0, &state.refreshRateCount, NULL), "xrEnumerateDisplayRefreshRatesFB", stop);
    state.refreshRates = lovrMalloc(state.refreshRateCount * sizeof(float));
    XRG(xrEnumerateDisplayRefreshRatesFB(state.session, state.refreshRateCount, &state.refreshRateCount, state.refreshRates), "xrEnumerateDisplayRefreshRatesFB", stop);
  }

  if (state.extensions.handTrackingMesh && !state.extensions.renderModel) {
    state.modelCount = 2;
    state.modelKeys = lovrMalloc(state.modelCount * sizeof(XrRenderModelIdEXT));
    state.modelKeys[0] = 1;
    state.modelKeys[1] = 2;
    state.models = lovrCalloc(state.modelCount * sizeof(XrRenderModelIdEXT));
    lovrEventPush((Event) { .type = EVENT_MODELSCHANGED });
  }

  if (state.extensions.renderModel) {
    mtx_init(&state.modelLock, mtx_plain);
  }

  if (state.extensions.bodyTracking) {
    XrBodyTrackerCreateInfoBD info = {
      .type = XR_TYPE_BODY_TRACKER_CREATE_INFO_BD,
      .jointSet = XR_BODY_JOINT_SET_FULL_BODY_JOINTS_BD
    };

    if (XR_FAILED(xrCreateBodyTrackerBD(state.session, &info, &state.bodyTracker))) {
      lovrLog(LOG_WARN, "XR", "Failed to create body tracker");
      state.bodyTracker = XR_NULL_HANDLE;
    }
  }

  if (state.extensions.spatialContainers) {
    XrSpatialContainerCreateInfoEXT containerInfo = {
      .type = XR_TYPE_SPATIAL_CONTAINER_CREATE_INFO_EXT,
      .graphicsPresentation = XR_SPATIAL_CONTAINER_GRAPHICS_PRESENTATION_SELF_RENDERING_EXT,
      .suggestedBounds = { state.config.window.width, state.config.window.height, state.config.window.depth }
    };

    XRG(xrCreateSpatialContainerEXT(state.session, &containerInfo, &state.window), "xrCreateSpatialContainerEXT", stop);

    XrSpatialContainerSpaceCreateInfoEXT spaceInfo = {
      .type = XR_TYPE_SPATIAL_CONTAINER_SPACE_CREATE_INFO_EXT,
      .spatialContainer = state.window
    };

    XrSpatialContainerBoundsModeRequestInfoEXT fullscreenInfo = {
      .type = XR_TYPE_SPATIAL_CONTAINER_BOUNDS_MODE_REQUEST_INFO_EXT,
      .boundsMode = state.config.window.fullscreen ?
        XR_SPATIAL_CONTAINER_BOUNDS_MODE_IMMERSIVE_EXT :
        XR_SPATIAL_CONTAINER_BOUNDS_MODE_BOUNDED_EXT
    };

    XrSpatialContainerVisibleRequestInfoEXT visibilityInfo = {
      .type = XR_TYPE_SPATIAL_CONTAINER_VISIBLE_REQUEST_INFO_EXT,
      .visible = true
    };

    XRG(xrCreateSpatialContainerSpaceEXT(state.session, &spaceInfo, &state.origins[ORIGIN_WINDOW]), "xrCreateSpatialContainerSpaceEXT", stop);
    XRG(xrRequestSpatialContainerBoundsModeEXT(state.window, &fullscreenInfo), "xrRequestSpatialContainerBoundsModeEXT", stop);
    XRG(xrRequestSpatialContainerVisibleEXT(state.window, &visibilityInfo), "xrRequestSpatialContainerVisibleEXT", stop);
  }

  if (!state.origins[state.config.origin]) state.config.origin = ORIGIN_FLOOR;
  state.origin = state.origins[state.config.origin];

  arr_init(&state.futures);

  state.showMainLayer = true;
  state.maskDirty = true;
  return true;
stop:
  lovrHeadsetStop();
  return false;
}

void lovrHeadsetStop(void) {
  if (!state.session) {
    lovrRelease(state.simulator.texture, lovrTextureDestroy);
    lovrRelease(state.simulator.pass, lovrPassDestroy);
    state.simulator.texture = NULL;
    state.simulator.pass = NULL;
    return;
  }

  if (state.extensions.spatialContainers && state.window) xrDestroySpatialContainerEXT(state.window);
  state.window = XR_NULL_HANDLE;

  state.began = false;
  state.waited = false;
  state.mounted = false;
  state.frameState.predictedDisplayTime = 0;
  state.frameState.predictedDisplayPeriod = 0;
  state.frameState.shouldRender = XR_FALSE;
  state.lastDisplayTime = 0;
  state.epoch = 0;

  for (size_t i = 0; i < state.futures.length; i++) {
    lovrFutureDestroy(&state.futures.data[i].inner);
  }
  arr_free(&state.futures);

  lovrFree(state.refreshRates);
  state.refreshRateCount = 0;
  state.refreshRates = NULL;

  for (uint32_t i = 0; i < state.layerCount; i++) {
    lovrRelease(state.layers[i], lovrLayerDestroy);
    state.layers[i] = NULL;
  }
  state.layerCount = 0;

  for (size_t i = 0; i < COUNTOF(state.swapchains); i++) {
    lovrSwapchainDestroy(&state.swapchains[i]);
  }
  lovrRelease(state.pass, lovrPassDestroy);
  state.pass = NULL;

  lovrRelease(state.mask, lovrMeshDestroy);
  state.mask = NULL;

  if (state.extensions.spatialEntity) {
    while (state.scanners) {
      Scanner* scanner = state.scanners;
      state.scanners = scanner->next;

      for (uint32_t i = 0; i < scanner->entityCapacity; i++) {
        if (scanner->anchors[i]) {
          scanner->anchors[i]->status = XR_SPATIAL_ENTITY_TRACKING_STATE_STOPPED_EXT;
        }
      }

      if (scanner->handle) xrDestroySpatialContextEXT(scanner->handle);
      scanner->handle = XR_NULL_HANDLE;
    }
  }

  if (state.extensions.renderModel) {
    mtx_destroy(&state.modelLock);
    for (uint32_t i = 0; i < state.modelCount; i++) {
      if (state.models[i].handle) xrDestroyRenderModelEXT(state.models[i].handle);
      if (state.models[i].space) xrDestroySpace(state.models[i].space);
      lovrFree(state.models[i].nodeStates);
      lovrFree(state.models[i].nodes);
    }
  }
  lovrFree(state.modelKeys);
  lovrFree(state.models);
  state.modelCount = 0;
  state.modelKeys = NULL;
  state.models = NULL;

  if (state.handTrackers[0]) xrDestroyHandTrackerEXT(state.handTrackers[0]);
  if (state.handTrackers[1]) xrDestroyHandTrackerEXT(state.handTrackers[1]);

  if (state.bodyTracker) xrDestroyBodyTrackerBD(state.bodyTracker);

  if (state.passthrough) xrDestroyPassthroughFB(state.passthrough);
  if (state.passthroughLayerHandle) xrDestroyPassthroughLayerFB(state.passthroughLayerHandle);
  state.passthroughActive = false;

  for (size_t i = 0; i < MAX_DEVICES; i++) {
    if (state.spaces[i]) {
      xrDestroySpace(state.spaces[i]);
      state.spaces[i] = XR_NULL_HANDLE;
    }
  }

  for (size_t i = 0; i < COUNTOF(state.origins); i++) {
    if (state.origins[i]) xrDestroySpace(state.origins[i]);
    state.origins[i] = XR_NULL_HANDLE;
  }
  state.origin = XR_NULL_HANDLE;

  if (state.session) xrDestroySession(state.session);
  state.sessionState = XR_SESSION_STATE_UNKNOWN;
  state.session = XR_NULL_HANDLE;
}

bool lovrHeadsetIsActive(void) {
  return state.session;
}

bool lovrHeadsetIsVisible(bool* main) {
  *main = state.mainSessionVisible;
  if (state.window) {
    return getWindowState().visible;
  } else {
    return state.sessionState >= XR_SESSION_STATE_VISIBLE;
  }
}

bool lovrHeadsetIsFullscreen(void) {
  if (state.window) {
    return getWindowState().boundsMode == XR_SPATIAL_CONTAINER_BOUNDS_MODE_IMMERSIVE_EXT;
  } else {
    return true;
  }
}

void lovrHeadsetSetFullscreen(bool fullscreen) {
  if (state.window) {
    XrSpatialContainerBoundsModeRequestInfoEXT fullscreenInfo = {
      .type = XR_TYPE_SPATIAL_CONTAINER_BOUNDS_MODE_REQUEST_INFO_EXT,
      .boundsMode = fullscreen ?
        XR_SPATIAL_CONTAINER_BOUNDS_MODE_IMMERSIVE_EXT :
        XR_SPATIAL_CONTAINER_BOUNDS_MODE_BOUNDED_EXT
    };

    xrRequestSpatialContainerBoundsModeEXT(state.window, &fullscreenInfo);
  }
}

bool lovrHeadsetIsFocused(void) {
  if (state.window) {
    return getWindowState().interactable;
  } else {
    return state.sessionState == XR_SESSION_STATE_FOCUSED;
  }
}

bool lovrHeadsetIsMounted(void) {
  return state.extensions.presence ? state.mounted : true;
}

bool lovrHeadsetPollEvents(void) {
  if (!state.session) return true;

  XrEventDataBuffer e; // Not using designated initializers here to avoid an implicit 4k zero
  e.type = XR_TYPE_EVENT_DATA_BUFFER;
  e.next = NULL;

  while (xrPollEvent(state.instance, &e) == XR_SUCCESS) {
    switch (e.type) {
      case XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED: {
        XrEventDataSessionStateChanged* event = (XrEventDataSessionStateChanged*) &e;

        switch (event->state) {
          case XR_SESSION_STATE_READY:
            XR(xrBeginSession(state.session, &(XrSessionBeginInfo) {
              .type = XR_TYPE_SESSION_BEGIN_INFO,
              .primaryViewConfigurationType = state.viewConfiguration
            }), "xrBeginSession");
            break;

          case XR_SESSION_STATE_STOPPING:
            XR(xrEndSession(state.session), "xrEndSession");
            state.mounted = false;
            break;

          case XR_SESSION_STATE_EXITING:
          case XR_SESSION_STATE_LOSS_PENDING:
            lovrHeadsetStop();
            lovrEventPush((Event) {
              .type = EVENT_QUIT,
              .data.quit.status = event->state == XR_SESSION_STATE_LOSS_PENDING,
              .data.quit.display = DISPLAY_HEADSET
            });
            break;

          default: break;
        }

        bool wasVisible = state.sessionState >= XR_SESSION_STATE_VISIBLE;
        bool isVisible = event->state >= XR_SESSION_STATE_VISIBLE;
        if (wasVisible != isVisible) {
          lovrEventPush((Event) { .type = EVENT_VISIBLE, .data.visible.visible = isVisible });
        }

        bool wasFocused = state.sessionState == XR_SESSION_STATE_FOCUSED;
        bool isFocused = event->state == XR_SESSION_STATE_FOCUSED;
        if (wasFocused != isFocused) {
          lovrEventPush((Event) {
            .type = EVENT_FOCUS,
            .data.focus.focused = isFocused,
            .data.focus.display = DISPLAY_HEADSET
          });
        }

        state.sessionState = event->state;
        break;
      }
      case XR_TYPE_EVENT_DATA_MAIN_SESSION_VISIBILITY_CHANGED_EXTX: {
        XrEventDataMainSessionVisibilityChangedEXTX* event = (XrEventDataMainSessionVisibilityChangedEXTX*) &e;
        state.mainSessionVisible = event->visible;
        break;
      }
      case XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING: {
        XrEventDataReferenceSpaceChangePending* event = (XrEventDataReferenceSpaceChangePending*) &e;
        if (!state.extensions.localFloor && (event->referenceSpaceType == XR_REFERENCE_SPACE_TYPE_LOCAL || event->referenceSpaceType == XR_REFERENCE_SPACE_TYPE_STAGE)) {
          createFloorSpace(event->changeTime);
        }

        if (event->referenceSpaceType == XR_REFERENCE_SPACE_TYPE_LOCAL) {
          lovrEventPush((Event) { .type = EVENT_RECENTER });
        } else if (event->referenceSpaceType == XR_REFERENCE_SPACE_TYPE_STATIONARY_EXT) {
          lovrEventPush((Event) { .type = EVENT_RELOCATE });
        }
        break;
      }
      case XR_TYPE_EVENT_DATA_VISIBILITY_MASK_CHANGED_KHR:
        state.maskDirty = true;
        break;
      case XR_TYPE_EVENT_DATA_USER_PRESENCE_CHANGED_EXT: {
        XrEventDataUserPresenceChangedEXT* event = (XrEventDataUserPresenceChangedEXT*) &e;
        state.mounted = event->isUserPresent;
        lovrEventPush((Event) { .type = EVENT_MOUNT, .data.mount.mounted = state.mounted });
        break;
      }
      case XR_TYPE_EVENT_DATA_INTERACTION_RENDER_MODELS_CHANGED_EXT:
        if (!loadControllerModels()) {
          return false;
        }
        lovrEventPush((Event) { .type = EVENT_MODELSCHANGED });
        break;
      case XR_TYPE_EVENT_DATA_VIEW_CONFIGURATION_VIEWS_CHANGED_EXT: {
        XrEventDataViewConfigurationViewsChangedEXT* event = (XrEventDataViewConfigurationViewsChangedEXT*) &e;
        if (event->systemId == state.system && event->viewConfigurationType == state.viewConfiguration) {
          updateViewSize();
          if (!createSwapchains()) {
            return false;
          }
        }
        break;
      }
      case XR_TYPE_EVENT_DATA_SPATIAL_CONTAINER_VISIBLE_CHANGED_EXT: {
        XrEventDataSpatialContainerVisibleChangedEXT* event = (XrEventDataSpatialContainerVisibleChangedEXT*) &e;

        if (event->visible) {
          XrSpatialContainerBeginInfoEXT beginfo = {
            .type = XR_TYPE_SPATIAL_CONTAINER_BEGIN_INFO_EXT,
            .spatialContainer = state.window,
            .primaryViewConfigurationType = state.viewConfiguration
          };
          XR(xrBeginSpatialContainerRenderingEXT(state.session, &beginfo), "xrBeginSpatialContainerRenderingEXT");
        } else {
          XrSpatialContainerEndInfoEXT endInfo = {
            .type = XR_TYPE_SPATIAL_CONTAINER_END_INFO_EXT,
            .spatialContainer = state.window
          };
          XR(xrEndSpatialContainerRenderingEXT(state.session, &endInfo), "xrEndSpatialContainerRenderingEXT");
        }

        state.windowActive = event->visible;

        lovrEventPush((Event) {
          .type = EVENT_VISIBLE,
          .data.visible.visible = event->visible,
          .data.visible.display = DISPLAY_HEADSET
        });
        break;
      }
      case XR_TYPE_EVENT_DATA_SPATIAL_CONTAINER_INTERACTABLE_CHANGED_EXT: {
        XrEventDataSpatialContainerInteractableChangedEXT* event = (XrEventDataSpatialContainerInteractableChangedEXT*) &e;
        lovrEventPush((Event) {
          .type = EVENT_FOCUS,
          .data.focus.focused = event->interactable,
          .data.focus.display = DISPLAY_HEADSET
        });
        break;
      }
      case XR_TYPE_EVENT_DATA_SPATIAL_CONTAINER_BOUNDS_CHANGED_EXT: {
        XrEventDataSpatialContainerBoundsChangedEXT* event = (XrEventDataSpatialContainerBoundsChangedEXT*) &e;
        lovrEventPush((Event) {
          .type = EVENT_RESIZE,
          .data.resize.width = event->bounds.width,
          .data.resize.height = event->bounds.height,
          .data.resize.depth = event->bounds.depth,
          .data.resize.display = DISPLAY_HEADSET
        });
        break;
      }
      case XR_TYPE_EVENT_DATA_SPATIAL_CONTAINER_CLOSED_EXT: {
        XrEventDataSpatialContainerClosedEXT* event = (XrEventDataSpatialContainerClosedEXT*) &e;
        if (state.window) {
          if (state.windowActive) {
            state.windowActive = false;
            xrEndSpatialContainerRenderingEXT(state.session, &(XrSpatialContainerEndInfoEXT) {
              .type = XR_TYPE_SPATIAL_CONTAINER_END_INFO_EXT,
              .spatialContainer = state.window
            });
          }
          xrDestroySpatialContainerEXT(state.window);
          state.window = XR_NULL_HANDLE;
          lovrEventPush((Event) {
            .type = EVENT_QUIT,
            .data.quit.status = 0,
            .data.quit.display = DISPLAY_HEADSET
          });
        }
        break;
      }
      case XR_TYPE_EVENT_DATA_SPATIAL_DISCOVERY_RECOMMENDED_EXT: {
        XrEventDataSpatialDiscoveryRecommendedEXT* event = (XrEventDataSpatialDiscoveryRecommendedEXT*) &e;
        for (Scanner* scanner = state.scanners; scanner; scanner = scanner->next) {
          if (scanner->handle == event->spatialContext) {
            lovrEventPush((Event) { .type = EVENT_SCAN, .data.scan.scanner = scanner });
            break;
          }
        }
        break;
      }
      default: break;
    }
    e.type = XR_TYPE_EVENT_DATA_BUFFER;
  }

  return true;
}

bool lovrHeadsetUpdate(void) {
  if (!state.session) {
    memcpy(state.simulator.lastButtons, state.simulator.buttons, sizeof(state.simulator.buttons));
    return true;
  }

  if (state.waited) {
    return true;
  }

  if (SESSION_RUNNING(state.sessionState)) {
    state.lastDisplayTime = state.frameState.predictedDisplayTime;
    XR(xrWaitFrame(state.session, NULL, &state.frameState), "xrWaitFrame");
    state.waited = true;

    if (state.epoch == 0) {
      state.epoch = state.frameState.predictedDisplayTime - state.frameState.predictedDisplayPeriod;
      state.lastDisplayTime = state.epoch;
    }

    XrActiveActionSet activeSets[] = {
      { state.actionSet, XR_NULL_PATH }
    };

    XrActionsSyncInfo syncInfo = {
      .type = XR_TYPE_ACTIONS_SYNC_INFO,
      .countActiveActionSets = COUNTOF(activeSets),
      .activeActionSets = activeSets
    };

    XR(xrSyncActions(state.session, &syncInfo), "xrSyncActions");

    // Locate views
    if (state.windowActive) {
      XrSpatialContainerViewLocateInfoEXT viewLocateInfo = {
        .type = XR_TYPE_SPATIAL_CONTAINER_VIEW_LOCATE_INFO_EXT,
        .viewConfigurationType = state.viewConfiguration,
        .space = state.origin,
        .spatialContainer = state.window
      };

      XrSpatialContainerViewStateEXT viewState = { .type = XR_TYPE_SPATIAL_CONTAINER_VIEW_STATE_EXT };

      XrSpatialContainerViewsLocateInfoEXT viewsLocateInfo = {
        .type = XR_TYPE_SPATIAL_CONTAINER_VIEWS_LOCATE_INFO_EXT,
        .displayTime = state.frameState.predictedDisplayTime,
        .viewLocateInfoCount = 1,
        .viewLocateInfos = &viewLocateInfo
      };

      for (uint32_t i = 0; i < state.viewCount; i++) {
        state.views[i].type = XR_TYPE_VIEW;
        state.views[i].next = NULL;
      }

      XR(xrLocateSpatialContainerViewsEXT(state.session, &viewsLocateInfo, 1, &viewState, state.viewCount, state.views), "xrLocateSpatialContainerViewsEXT");

      state.viewState.viewStateFlags = viewState.viewStateFlags;
      state.frameState.shouldRender = viewState.shouldSubmitLayers;

      if (viewState.shouldSubmitLayers && !lovrHeadsetIsFullscreen()) {
        state.renderWidth = viewState.recommendedImageExtent.width;
        state.renderHeight = viewState.recommendedImageExtent.height;
      }
    } else if (!state.extensions.spatialContainers && state.frameState.shouldRender) {
      XrViewLocateInfo viewLocateInfo = {
        .type = XR_TYPE_VIEW_LOCATE_INFO,
        .viewConfigurationType = state.viewConfiguration,
        .displayTime = state.frameState.predictedDisplayTime,
        .space = state.origin
      };

      for (uint32_t i = 0; i < state.viewCount; i++) {
        state.views[i].type = XR_TYPE_VIEW;
        state.views[i].next = NULL;
      }

      uint32_t viewCount = state.viewCount;
      state.viewState = (XrViewState) { .type = XR_TYPE_VIEW_STATE };
      xrLocateViews(state.session, &viewLocateInfo, &state.viewState, state.viewCount, &state.viewCount, state.views);
    } else {
      state.viewState.viewStateFlags = 0;
    }

    // Dynamic resolution
    if (state.frameState.shouldRender && state.extensions.dynamicResolution && lovrHeadsetIsFullscreen()) {
      XrRecommendedLayerResolutionGetInfoMETA info = {
        .type = XR_TYPE_RECOMMENDED_LAYER_RESOLUTION_GET_INFO_META,
        .layer = (XrCompositionLayerBaseHeader*) &state.layer,
        .predictedDisplayTime = state.frameState.predictedDisplayTime
      };

      XrRecommendedLayerResolutionMETA resolution = { .type = XR_TYPE_RECOMMENDED_LAYER_RESOLUTION_META };

      if (XR_SUCCEEDED(xrGetRecommendedLayerResolutionMETA(state.session, &info, &resolution)) && resolution.isValid) {
        state.renderWidth = resolution.recommendedImageDimensions.width;
        state.renderHeight = resolution.recommendedImageDimensions.height;
      } else {
        // If there's no recommended dynamic resolution, we freak out, disable it, and switch back
        // to using the recommended resolution from the view configuration (note that the swapchain
        // is guaranteed to be big enough)
        state.extensions.dynamicResolution = false;
        updateViewSize();
        state.renderWidth = state.width;
        state.renderHeight = state.height;
      }
    }

    for (size_t i = 0; i < state.futures.length; i++) {
      HeadsetFuture* future = &state.futures.data[i];
      if (lovrFuturePoll(&future->inner)) {
        bool success = future->inner.status == FUTURE_COMPLETE;
        lovrFutureDestroy(&future->inner);
        arr_swapsplice(&state.futures, i--);
        if (!success) return false;
      }
    }
  }

  // Throttle when session is idle (but not too much, a desktop window might be rendering stuff)
  if (state.sessionState == XR_SESSION_STATE_IDLE && !state.extensions.spatialContainers) {
    os_sleep(.001);
  }

  return true;
}

void lovrHeadsetGetDisplayDimensions(uint32_t* width, uint32_t* height) {
  if (state.session) {
    *width = state.renderWidth;
    *height = state.renderHeight;
  } else {
    lovrSystemGetWindowSize(width, height);
    *width *= state.config.supersample;
    *height *= state.config.supersample;
  }
}

float lovrHeadsetGetRefreshRate(void) {
  float refreshRate;
  if (state.session && state.extensions.refreshRate && XR_SUCCEEDED(xrGetDisplayRefreshRateFB(state.session, &refreshRate))) {
    return refreshRate;
  }
  return 0.f;
}

bool lovrHeadsetSetRefreshRate(float refreshRate) {
  if (!state.extensions.refreshRate || !state.session) return false;
  return XR_SUCCEEDED(xrRequestDisplayRefreshRateFB(state.session, refreshRate));
}

float* lovrHeadsetGetRefreshRates(uint32_t* count) {
  *count = state.refreshRateCount;
  return state.refreshRates;
}

void lovrHeadsetGetFoveation(FoveationLevel* level, bool* dynamic, FoveationMode* mode) {
  *level = state.foveationLevel;
  *dynamic = state.foveationDynamic;
  *mode = state.foveationMode;
}

static bool updateFoveationProfile(FoveationLevel level, bool dynamic, FoveationMode mode) {
  XrFoveationLevelProfileCreateInfoFB profileInfo = {
    .type = XR_TYPE_FOVEATION_LEVEL_PROFILE_CREATE_INFO_FB
  };

  switch (level) {
    case FOVEATION_NONE: profileInfo.level = XR_FOVEATION_LEVEL_NONE_FB; break;
    case FOVEATION_LOW: profileInfo.level = XR_FOVEATION_LEVEL_LOW_FB; break;
    case FOVEATION_MEDIUM: profileInfo.level = XR_FOVEATION_LEVEL_MEDIUM_FB; break;
    case FOVEATION_HIGH: profileInfo.level = XR_FOVEATION_LEVEL_HIGH_FB; break;
    default: break;
  }

  if (dynamic) {
    profileInfo.dynamic = XR_FOVEATION_DYNAMIC_LEVEL_ENABLED_FB;
  } else {
    profileInfo.dynamic = XR_FOVEATION_DYNAMIC_DISABLED_FB;
  }

  XrFoveationEyeTrackedProfileCreateInfoMETA eyeTrackedInfo = { .type = XR_TYPE_FOVEATION_EYE_TRACKED_PROFILE_CREATE_INFO_META };

  if (mode == FOVEATION_EYE_TRACKED) {
    profileInfo.next = &eyeTrackedInfo;
  }

  XrFoveationProfileCreateInfoFB info = {
    .type = XR_TYPE_FOVEATION_PROFILE_CREATE_INFO_FB,
    .next = &profileInfo
  };

  XrFoveationProfileFB profile;
  if (XR_FAILED(xrCreateFoveationProfileFB(state.session, &info, &profile))) {
    return false;
  }

  XrSwapchainStateFoveationFB foveationState = {
    .type = XR_TYPE_SWAPCHAIN_STATE_FOVEATION_FB,
    .profile = profile
  };

  if (XR_FAILED(xrUpdateSwapchainFB(state.swapchains[SWAPCHAIN_COLOR].handle, (XrSwapchainStateBaseHeaderFB*) &foveationState))) {
    xrDestroyFoveationProfileFB(profile);
    return false;
  }

  xrDestroyFoveationProfileFB(profile);

  return true;
}

bool lovrHeadsetSetFoveation(FoveationLevel level, bool dynamic, FoveationMode mode) {
  if (!state.session || !state.extensions.foveation) {
    return level == FOVEATION_NONE;
  }

  if (state.foveationLevel == level && state.foveationDynamic == dynamic && state.foveationMode == mode) {
    return true;
  }

  if (mode == FOVEATION_EYE_TRACKED && (!state.extensions.foveationEyeTracked || level == FOVEATION_NONE)) {
    mode = FOVEATION_FIXED;
  }

  if (!updateFoveationProfile(level, dynamic, mode)) {
    return false;
  }

  state.foveationLevel = level;
  state.foveationDynamic = dynamic;
  state.foveationMode = mode;

  return true;
}

const float* lovrHeadsetGetFoveationOffsets(void) {
  if (!state.session || !state.extensions.foveationEyeTracked || state.foveationMode != FOVEATION_EYE_TRACKED) {
    return NULL;
  }

  if (!updateFoveationProfile(state.foveationLevel, state.foveationDynamic, state.foveationMode)) {
    return NULL;
  }

  XrFoveationEyeTrackedStateMETA foveationState = { .type = XR_TYPE_FOVEATION_EYE_TRACKED_STATE_META };
  XR(xrGetFoveationEyeTrackedStateMETA(state.session, &foveationState), "xrGetFoveationEyeTrackedStateMETA");

  if (!(foveationState.flags & XR_FOVEATION_EYE_TRACKED_STATE_VALID_BIT_META)) {
    return NULL;
  }

  return memcpy(state.foveationOffsets, &foveationState.foveationCenter[0].x, 4 * sizeof(float));
}

bool lovrHeadsetGetMask(Mesh** mesh) {
  if (!state.maskDirty) {
    *mesh = state.mask;
    return true;
  }

  if (!state.extensions.visibilityMask) {
    state.maskDirty = false;
    *mesh = NULL;
    return true;
  }

  XrViewConfigurationType viewConfig = state.viewConfiguration;
  XrVisibilityMaskTypeKHR type = XR_VISIBILITY_MASK_TYPE_HIDDEN_TRIANGLE_MESH_KHR;
  XrVisibilityMaskKHR info = { .type = XR_TYPE_VISIBILITY_MASK_KHR };

  uint32_t vertexCount = 0;
  uint32_t indexCount = 0;

  for (uint32_t i = 0; i < state.viewCount; i++) {
    XR(xrGetVisibilityMaskKHR(state.session, viewConfig, i, type, &info), "xrGetVisibilityMask");
    lovrCheck(UINT32_MAX - vertexCount >= info.vertexCountOutput, "Too many mask vertices");
    lovrCheck(UINT32_MAX - indexCount >= info.indexCountOutput, "Too many mask indices");
    vertexCount += info.vertexCountOutput;
    indexCount += info.indexCountOutput;
  }

  if (vertexCount == 0) {
    *mesh = NULL;
    return true;
  }

  if (!state.mask || lovrMeshGetVertexFormat(state.mask)->length < vertexCount) {
    state.mask = lovrMeshCreate(&(MeshInfo) {
      .vertexFormat = &(DataField) {
        .name = "VertexPosition",
        .type = TYPE_F32x3,
        .length = vertexCount,
        .stride = 12
      }
    }, NULL);

    if (!state.mask) {
      return false;
    }
  }

  float* vertices = lovrMeshSetVertices(state.mask, 0, vertexCount);
  info.vertices = (void*) vertices;
  info.indices = lovrMeshSetIndices(state.mask, indexCount, TYPE_U32);
  info.vertexCapacityInput = vertexCount;
  info.indexCapacityInput = indexCount;

  if (!info.vertices || !info.indices) {
    lovrRelease(state.mask, lovrMeshDestroy);
    state.mask = NULL;
    return false;
  }

  uint32_t baseVertex = 0;
  for (uint32_t i = 0; i < state.viewCount; i++) {
    if (XR_FAILED(xrGetVisibilityMaskKHR(state.session, viewConfig, i, type, &info))) {
      lovrRelease(state.mask, lovrMeshDestroy);
      state.mask = NULL;
      return false;
    }

    info.vertexCapacityInput -= info.vertexCountOutput;
    info.indexCapacityInput -= info.indexCountOutput;

    // Each vertex from OpenXR is 2 floats, but we store them as vec3 with z == view index
    for (uint32_t j = 0; j < info.vertexCountOutput; j++) {
      uint32_t index = info.vertexCountOutput - j - 1;
      float* dst = vertices + 3 * index;
      float* src = vertices + 2 * index;
      dst[2] = (float) i;
      dst[1] = src[1];
      dst[0] = src[0];
    }

    if (i > 0) {
      for (uint32_t j = 0; j < info.indexCountOutput; j++) {
        info.indices[j] += baseVertex;
      }
    }

    baseVertex += info.vertexCountOutput;
    vertices += 3 * info.vertexCountOutput;
    info.vertices = (void*) vertices;
    info.indices += info.indexCountOutput;
  }

  lovrMeshSetDrawRange(state.mask, 0, indexCount);
  state.maskDirty = false;
  *mesh = state.mask;
  return true;
}

bool lovrHeadsetIsHDR(void) {
  return state.hdr;
}

static XrEnvironmentBlendMode convertPassthroughMode(PassthroughMode mode) {
  switch (mode) {
    case PASSTHROUGH_OPAQUE: return XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    case PASSTHROUGH_BLEND: return XR_ENVIRONMENT_BLEND_MODE_ALPHA_BLEND;
    case PASSTHROUGH_ADD: return XR_ENVIRONMENT_BLEND_MODE_ADDITIVE;
    default: lovrUnreachable();
  }
}

PassthroughMode lovrHeadsetGetPassthrough(void) {
  if (!state.session) {
    return PASSTHROUGH_OPAQUE;
  }

  if (state.extensions.questPassthrough) {
    return state.passthroughActive ? PASSTHROUGH_BLEND : PASSTHROUGH_OPAQUE;
  }

  switch (state.blendMode) {
    case XR_ENVIRONMENT_BLEND_MODE_OPAQUE: return PASSTHROUGH_OPAQUE;
    case XR_ENVIRONMENT_BLEND_MODE_ALPHA_BLEND: return PASSTHROUGH_BLEND;
    case XR_ENVIRONMENT_BLEND_MODE_ADDITIVE: return PASSTHROUGH_ADD;
    default: lovrUnreachable();
  }
}

bool lovrHeadsetSetPassthrough(PassthroughMode mode) {
  if (!state.session) return false;

  if (state.extensions.questPassthrough) {
    if (mode == PASSTHROUGH_ADD) {
      return false;
    }

    if (mode == PASSTHROUGH_DEFAULT && state.extensions.passthroughPreferences) {
      XrPassthroughPreferencesMETA preferences = {
        .type = XR_TYPE_PASSTHROUGH_PREFERENCES_META
      };

      xrGetPassthroughPreferencesMETA(state.session, &preferences);

      if (preferences.flags & XR_PASSTHROUGH_PREFERENCE_DEFAULT_TO_ACTIVE_BIT_META) {
        mode = PASSTHROUGH_BLEND;
      } else {
        mode = PASSTHROUGH_OPAQUE;
      }
    }

    bool enable = mode == PASSTHROUGH_BLEND || mode == PASSTHROUGH_TRANSPARENT;

    if (state.passthroughActive == enable) {
      return true;
    }

    if (!state.passthrough) {
      XrPassthroughCreateInfoFB info = { .type = XR_TYPE_PASSTHROUGH_CREATE_INFO_FB };

      if (XR_FAILED(xrCreatePassthroughFB(state.session, &info, &state.passthrough))) {
        return false;
      }

      XrPassthroughLayerCreateInfoFB layerInfo = {
        .type = XR_TYPE_PASSTHROUGH_LAYER_CREATE_INFO_FB,
        .passthrough = state.passthrough,
        .purpose = XR_PASSTHROUGH_LAYER_PURPOSE_RECONSTRUCTION_FB,
        .flags = XR_PASSTHROUGH_IS_RUNNING_AT_CREATION_BIT_FB
      };

      if (XR_FAILED(xrCreatePassthroughLayerFB(state.session, &layerInfo, &state.passthroughLayerHandle))) {
        xrDestroyPassthroughFB(state.passthrough);
        state.passthrough = NULL;
        return false;
      }

      state.passthroughLayer = (XrCompositionLayerPassthroughFB) {
        .type = XR_TYPE_COMPOSITION_LAYER_PASSTHROUGH_FB,
        .layerHandle = state.passthroughLayerHandle
      };
    }

    if (enable) {
      if (XR_SUCCEEDED(xrPassthroughStartFB(state.passthrough))) {
        state.passthroughActive = true;
        return true;
      }
    } else {
      if (XR_SUCCEEDED(xrPassthroughPauseFB(state.passthrough))) {
        state.passthroughActive = false;
        return true;
      }
    }

    return false;
  }

  if (mode == PASSTHROUGH_DEFAULT) {
    state.blendMode = state.blendModes[0];
    return true;
  } else if (mode == PASSTHROUGH_TRANSPARENT) {
    for (uint32_t i = 0; i < state.blendModeCount; i++) {
      switch (state.blendModes[i]) {
        case XR_ENVIRONMENT_BLEND_MODE_ADDITIVE:
        case XR_ENVIRONMENT_BLEND_MODE_ALPHA_BLEND:
          state.blendMode = state.blendModes[i];
          return true;
        default: continue;
      }
    }
  } else {
    XrEnvironmentBlendMode blendMode = convertPassthroughMode(mode);
    for (uint32_t i = 0; i < state.blendModeCount; i++) {
      if (state.blendModes[i] == blendMode) {
        state.blendMode = state.blendModes[i];
        return true;
      }
    }
  }

  return false;
}

bool lovrHeadsetIsPassthroughSupported(PassthroughMode mode) {
  if (state.extensions.questPassthrough && mode == PASSTHROUGH_BLEND) {
    return true;
  }

  XrEnvironmentBlendMode blendMode = convertPassthroughMode(mode);
  for (uint32_t i = 0; i < state.blendModeCount; i++) {
    if (state.blendModes[i] == blendMode) {
      return true;
    }
  }

  return false;
}

uint32_t lovrHeadsetGetViewCount(void) {
  return state.session ? state.viewCount : 1;
}

bool lovrHeadsetGetViewPose(uint32_t view, float* position, float* orientation) {
  if (!state.session) {
    vec3_init(position, state.simulator.poses[DEVICE_HEAD]);
    quat_init(orientation, state.simulator.poses[DEVICE_HEAD] + 3);
    return view == 0;
  }

  if (!state.viewState.viewStateFlags || view >= state.viewCount) {
    return false;
  }

  if (state.viewState.viewStateFlags & XR_VIEW_STATE_POSITION_VALID_BIT) {
    memcpy(position, &state.views[view].pose.position.x, 3 * sizeof(float));
  } else {
    memset(position, 0, 3 * sizeof(float));
  }

  if (state.viewState.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT) {
    memcpy(orientation, &state.views[view].pose.orientation.x, 4 * sizeof(float));
  } else {
    quat_identity(orientation);
  }

  return true;
}

bool lovrHeadsetGetViewAngles(uint32_t view, float* left, float* right, float* up, float* down) {
  if (!state.session) {
    uint32_t width, height;
    lovrHeadsetGetDisplayDimensions(&width, &height);
    float aspect = (float) width / height;
    float fov = .6f;
    *left = atanf(tanf(fov) * aspect);
    *right = atanf(tanf(fov) * aspect);
    *up = fov;
    *down = fov;
    return view == 0;
  }

  if (!state.viewState.viewStateFlags || view >= state.viewCount) {
    return false;
  }

  *left = -state.views[view].fov.angleLeft;
  *right = state.views[view].fov.angleRight;
  *up = state.views[view].fov.angleUp;
  *down = -state.views[view].fov.angleDown;
  return true;
}

void lovrHeadsetGetClipDistance(float* clipNear, float* clipFar) {
  *clipNear = state.clipNear;
  *clipFar = state.clipFar;
}

void lovrHeadsetSetClipDistance(float clipNear, float clipFar) {
  state.clipNear = clipNear;
  state.clipFar = clipFar;
}

bool lovrHeadsetGetWindowDimensions(float* width, float* height, float* depth) {
  if (state.window) {
    XrSpatialContainerBoundsGetInfoEXT info = { .type = XR_TYPE_SPATIAL_CONTAINER_BOUNDS_GET_INFO_EXT };
    XrSpatialContainerBoundsEXT bounds = { .type = XR_TYPE_SPATIAL_CONTAINER_BOUNDS_EXT };
    XR(xrGetSpatialContainerBoundsEXT(state.window, &info, &bounds), "xrGetSpatialContainerBoundsEXT");
    *width = bounds.bounds.width;
    *height = bounds.bounds.height;
    *depth = bounds.bounds.depth;
  } else {
    *width = *height = *depth = 0.f;
  }
  return true;
}

void lovrHeadsetGetBoundsDimensions(float* width, float* depth) {
  XrExtent2Df bounds;
  if (state.session && XR_SUCCEEDED(xrGetReferenceSpaceBoundsRect(state.session, XR_REFERENCE_SPACE_TYPE_STAGE, &bounds))) {
    *width = bounds.width;
    *depth = bounds.height;
  } else {
    *width = 0.f;
    *depth = 0.f;
  }
}

bool lovrHeadsetGetPose(Device device, float* position, float* orientation) {
  if (!state.session) {
    vec3_init(position, state.simulator.poses[device] + 0);
    quat_init(orientation, state.simulator.poses[device] + 3);
    return true;
  }

  if (state.frameState.predictedDisplayTime <= 0) {
    return false;
  }

  XrAction action = getPoseActionForDevice(device);
  XrActionStatePose poseState = { .type = XR_TYPE_ACTION_STATE_POSE };

  // If there's a pose action for this device, see if the action is active before locating its space
  // (because Oculus runtimes had a bug that forced checking the action before locating the space)
  if (action) {
    XrActionStateGetInfo info = {
      .type = XR_TYPE_ACTION_STATE_GET_INFO,
      .action = action,
      .subactionPath = state.actionFilters[device]
    };

    if (XR_FAILED(xrGetActionStatePose(state.session, &info, &poseState))) {
      return false;
    }
  }

  // If there's no space, or the pose action isn't active, fall back to hand tracking for some devices
  if (!state.spaces[device] || (action && !poseState.isActive)) {
    if (state.extensions.handTrackingElbow && (device == DEVICE_ELBOW_LEFT || device == DEVICE_ELBOW_RIGHT)) {
      XrHandTrackerEXT tracker = getHandTracker(device == DEVICE_ELBOW_LEFT ? DEVICE_HAND_LEFT : DEVICE_HAND_RIGHT);

      if (!tracker) {
        return false;
      }

      XrHandJointsLocateInfoEXT info = {
        .type = XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT,
        .baseSpace = state.origin,
        .time = state.frameState.predictedDisplayTime
      };

      XrHandJointLocationEXT joints[MAX_HAND_JOINTS];
      XrHandJointLocationsEXT hand = {
        .type = XR_TYPE_HAND_JOINT_LOCATIONS_EXT,
        .jointCount = 26 + state.extensions.handTrackingElbow,
        .jointLocations = joints
      };

      if (XR_FAILED(xrLocateHandJointsEXT(tracker, &info, &hand))) {
        return false;
      }

      XrPosef* pose;
      pose = &joints[XR_HAND_FOREARM_JOINT_ELBOW_ULTRALEAP].pose;
      memcpy(orientation, &pose->orientation, 4 * sizeof(float));
      memcpy(position, &pose->position, 3 * sizeof(float));
      return hand.isActive;
    }

    return false;
  }

  XrSpaceLocation location = { .type = XR_TYPE_SPACE_LOCATION };
  xrLocateSpace(state.spaces[device], state.origin, state.frameState.predictedDisplayTime, &location);
  memcpy(orientation, &location.pose.orientation, 4 * sizeof(float));
  memcpy(position, &location.pose.position, 3 * sizeof(float));
  return location.locationFlags & (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT);
}

bool lovrHeadsetGetVelocity(Device device, float* linearVelocity, float* angularVelocity) {
  if (!state.session || !state.spaces[device] || state.frameState.predictedDisplayTime <= 0) {
    return false;
  }

  XrSpaceVelocity velocity = { .type = XR_TYPE_SPACE_VELOCITY };
  XrSpaceLocation location = { .type = XR_TYPE_SPACE_LOCATION, .next = &velocity };
  xrLocateSpace(state.spaces[device], state.origin, state.frameState.predictedDisplayTime, &location);
  memcpy(linearVelocity, &velocity.linearVelocity, 3 * sizeof(float));
  memcpy(angularVelocity, &velocity.angularVelocity, 3 * sizeof(float));
  return velocity.velocityFlags & (XR_SPACE_VELOCITY_LINEAR_VALID_BIT | XR_SPACE_VELOCITY_ANGULAR_VALID_BIT);
}

bool lovrHeadsetIsDown(Device device, DeviceButton button, bool* down, bool* changed) {
  if (!state.session) {
    uint32_t mask = 1u << button;
    *down = state.simulator.buttons[device] & mask;
    *changed = (state.simulator.lastButtons[device] & mask) ^ (state.simulator.buttons[device] & mask);
    return true;
  }

  static const uint8_t actions[MAX_DEVICES][MAX_BUTTONS] = {
    [DEVICE_HAND_LEFT] = {
      [BUTTON_TRIGGER] = ACTION_TRIGGER_DOWN,
      [BUTTON_THUMBSTICK] = ACTION_THUMBSTICK_DOWN,
      [BUTTON_THUMBTAP] = ACTION_THUMBTAP_DOWN,
      [BUTTON_TOUCHPAD] = ACTION_TRACKPAD_DOWN,
      [BUTTON_MENU] = ACTION_MENU_DOWN,
      [BUTTON_GRIP] = ACTION_GRIP_DOWN,
      [BUTTON_A] = ACTION_A_DOWN,
      [BUTTON_B] = ACTION_B_DOWN,
      [BUTTON_X] = ACTION_X_DOWN,
      [BUTTON_Y] = ACTION_Y_DOWN,
      [BUTTON_DPAD_UP] = ACTION_DPAD_UP_DOWN,
      [BUTTON_DPAD_DOWN] = ACTION_DPAD_DOWN_DOWN,
      [BUTTON_DPAD_LEFT] = ACTION_DPAD_LEFT_DOWN,
      [BUTTON_DPAD_RIGHT] = ACTION_DPAD_RIGHT_DOWN,
      [BUTTON_SHOULDER] = ACTION_SHOULDER_DOWN,
      [BUTTON_NIB] = ACTION_NIB_DOWN
    },
    [DEVICE_HAND_RIGHT] = {
      [BUTTON_TRIGGER] = ACTION_TRIGGER_DOWN,
      [BUTTON_THUMBSTICK] = ACTION_THUMBSTICK_DOWN,
      [BUTTON_THUMBTAP] = ACTION_THUMBTAP_DOWN,
      [BUTTON_TOUCHPAD] = ACTION_TRACKPAD_DOWN,
      [BUTTON_MENU] = ACTION_MENU_DOWN,
      [BUTTON_GRIP] = ACTION_GRIP_DOWN,
      [BUTTON_A] = ACTION_A_DOWN,
      [BUTTON_B] = ACTION_B_DOWN,
      [BUTTON_X] = ACTION_X_DOWN,
      [BUTTON_Y] = ACTION_Y_DOWN,
      [BUTTON_DPAD_UP] = ACTION_DPAD_UP_DOWN,
      [BUTTON_DPAD_DOWN] = ACTION_DPAD_DOWN_DOWN,
      [BUTTON_DPAD_LEFT] = ACTION_DPAD_LEFT_DOWN,
      [BUTTON_DPAD_RIGHT] = ACTION_DPAD_RIGHT_DOWN,
      [BUTTON_SHOULDER] = ACTION_SHOULDER_DOWN,
      [BUTTON_NIB] = ACTION_NIB_DOWN
    },
    [DEVICE_STYLUS] = {
      [BUTTON_GRIP] = ACTION_GRIP_DOWN,
      [BUTTON_A] = ACTION_A_DOWN,
      [BUTTON_B] = ACTION_B_DOWN,
      [BUTTON_NIB] = ACTION_NIB_DOWN
    }
  };

  XrActionStateGetInfo info = {
    .type = XR_TYPE_ACTION_STATE_GET_INFO,
    .action = state.actions[actions[device][button]],
    .subactionPath = state.actionFilters[device]
  };

  if (!info.action) {
    return false;
  }

  XrActionStateBoolean actionState = { .type = XR_TYPE_ACTION_STATE_BOOLEAN };
  if (XR_FAILED(xrGetActionStateBoolean(state.session, &info, &actionState))) {
    return false;
  }

  *down = actionState.currentState;
  *changed = actionState.changedSinceLastSync;
  return actionState.isActive;
}

bool lovrHeadsetIsTouched(Device device, DeviceButton button, bool* touched) {
  if (!state.session) return false;

  static const uint8_t actions[MAX_DEVICES][MAX_BUTTONS] = {
    [DEVICE_HAND_LEFT] = {
      [BUTTON_TRIGGER] = ACTION_TRIGGER_TOUCH,
      [BUTTON_THUMBSTICK] = ACTION_THUMBSTICK_TOUCH,
      [BUTTON_THUMBREST] = ACTION_THUMBREST_TOUCH,
      [BUTTON_TOUCHPAD] = ACTION_TRACKPAD_TOUCH,
      [BUTTON_MENU] = ACTION_MENU_TOUCH,
      [BUTTON_GRIP] = ACTION_GRIP_TOUCH,
      [BUTTON_A] = ACTION_A_TOUCH,
      [BUTTON_B] = ACTION_B_TOUCH,
      [BUTTON_X] = ACTION_X_TOUCH,
      [BUTTON_Y] = ACTION_Y_TOUCH,
      [BUTTON_DPAD_UP] = ACTION_DPAD_UP_TOUCH,
      [BUTTON_DPAD_DOWN] = ACTION_DPAD_DOWN_TOUCH,
      [BUTTON_DPAD_LEFT] = ACTION_DPAD_LEFT_TOUCH,
      [BUTTON_DPAD_RIGHT] = ACTION_DPAD_RIGHT_TOUCH,
      [BUTTON_SHOULDER] = ACTION_SHOULDER_TOUCH
    },
    [DEVICE_HAND_RIGHT] = {
      [BUTTON_TRIGGER] = ACTION_TRIGGER_TOUCH,
      [BUTTON_THUMBSTICK] = ACTION_THUMBSTICK_TOUCH,
      [BUTTON_THUMBREST] = ACTION_THUMBREST_TOUCH,
      [BUTTON_TOUCHPAD] = ACTION_TRACKPAD_TOUCH,
      [BUTTON_MENU] = ACTION_MENU_TOUCH,
      [BUTTON_GRIP] = ACTION_GRIP_TOUCH,
      [BUTTON_A] = ACTION_A_TOUCH,
      [BUTTON_B] = ACTION_B_TOUCH,
      [BUTTON_X] = ACTION_X_TOUCH,
      [BUTTON_Y] = ACTION_Y_TOUCH,
      [BUTTON_DPAD_UP] = ACTION_DPAD_UP_TOUCH,
      [BUTTON_DPAD_DOWN] = ACTION_DPAD_DOWN_TOUCH,
      [BUTTON_DPAD_LEFT] = ACTION_DPAD_LEFT_TOUCH,
      [BUTTON_DPAD_RIGHT] = ACTION_DPAD_RIGHT_TOUCH,
      [BUTTON_SHOULDER] = ACTION_SHOULDER_TOUCH
    }
  };

  XrActionStateGetInfo info = {
    .type = XR_TYPE_ACTION_STATE_GET_INFO,
    .action = state.actions[actions[device][button]],
    .subactionPath = state.actionFilters[device]
  };

  if (!info.action) {
    return false;
  }

  XrActionStateBoolean actionState = { .type = XR_TYPE_ACTION_STATE_BOOLEAN };
  if (XR_FAILED(xrGetActionStateBoolean(state.session, &info, &actionState))) {
    return false;
  }

  *touched = actionState.currentState;
  return actionState.isActive;
}

bool lovrHeadsetGetAxis(Device device, DeviceAxis axis, float* value) {
  if (!state.session) return false;

  static const uint8_t actions[MAX_DEVICES][MAX_AXES] = {
    [DEVICE_HAND_LEFT] = {
      [AXIS_TRIGGER] = ACTION_TRIGGER_AXIS,
      [AXIS_THUMBSTICK] = ACTION_THUMBSTICK_AXIS,
      [AXIS_THUMBREST] = ACTION_THUMBREST_AXIS,
      [AXIS_TOUCHPAD] = ACTION_TRACKPAD_AXIS,
      [AXIS_GRIP] = ACTION_GRIP_AXIS,
      [AXIS_NIB] = ACTION_NIB_FORCE
    },
    [DEVICE_HAND_RIGHT] = {
      [AXIS_TRIGGER] = ACTION_TRIGGER_AXIS,
      [AXIS_THUMBSTICK] = ACTION_THUMBSTICK_AXIS,
      [AXIS_THUMBREST] = ACTION_THUMBREST_AXIS,
      [AXIS_TOUCHPAD] = ACTION_TRACKPAD_AXIS,
      [AXIS_GRIP] = ACTION_GRIP_AXIS,
      [AXIS_NIB] = ACTION_NIB_FORCE
    },
    [DEVICE_STYLUS] = {
      [AXIS_GRIP] = ACTION_GRIP_AXIS,
      [AXIS_NIB] = ACTION_NIB_FORCE
    }
  };

  if (!actions[device][axis]) {
    return false;
  }

  XrActionStateGetInfo info = {
    .type = XR_TYPE_ACTION_STATE_GET_INFO,
    .action = state.actions[actions[device][axis]],
    .subactionPath = state.actionFilters[device]
  };

  if (axis == AXIS_THUMBSTICK || axis == AXIS_TOUCHPAD) {
    XrActionStateVector2f actionState = { .type = XR_TYPE_ACTION_STATE_VECTOR2F };
    if (XR_FAILED(xrGetActionStateVector2f(state.session, &info, &actionState))) {
      return false;
    }

    value[0] = actionState.currentState.x;
    value[1] = actionState.currentState.y;
    return actionState.isActive;
  } else {
    XrActionStateFloat actionState = { .type = XR_TYPE_ACTION_STATE_FLOAT };

    if (XR_FAILED(xrGetActionStateFloat(state.session, &info, &actionState))) {
      return false;
    }

    *value = actionState.currentState;
    return actionState.isActive;
  }
}

bool lovrHeadsetGetSkeleton(Device device, float* poses, SkeletonSource* source) {
  if (device == DEVICE_BODY) {
    XrBodyTrackerBD tracker = getBodyTracker();

    if (!tracker || state.frameState.predictedDisplayTime <= 0) {
      return false;
    }

    XrBodyJointsLocateInfoBD locateInfo = {
      .type = XR_TYPE_BODY_JOINTS_LOCATE_INFO_BD,
      .baseSpace = state.origin,
      .time = state.frameState.predictedDisplayTime
    };

    XrBodyJointLocationBD joints[XR_BODY_JOINT_COUNT_BD];
    XrBodyJointLocationsBD locations = {
      .type = XR_TYPE_BODY_JOINT_LOCATIONS_BD,
      .jointLocationCount = XR_BODY_JOINT_COUNT_BD,
      .jointLocations = joints
    };

    if (XR_FAILED(xrLocateBodyJointsBD(tracker, &locateInfo, &locations))) {
      return false;
    }

    float* pose = poses;
    for (uint32_t i = 0; i < BODY_JOINT_COUNT; i++) {
      memset(pose, 0, 8 * sizeof(float));

      if (joints[i].locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT) {
        memcpy(pose, &joints[i].pose.position.x, 3 * sizeof(float));
      }
      if (joints[i].locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT) {
        memcpy(pose + 4, &joints[i].pose.orientation.x, 4 * sizeof(float));
      }

      pose += 8;
    }

    if (source) {
      *source = SOURCE_UNKNOWN;
    }

    return true;
  }

  XrHandTrackerEXT tracker = getHandTracker(device);

  if (!tracker || state.frameState.predictedDisplayTime <= 0) {
    return false;
  }

  XrHandJointsLocateInfoEXT info = {
    .type = XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT,
    .baseSpace = state.origin,
    .time = state.frameState.predictedDisplayTime
  };

  XrHandJointsMotionRangeInfoEXT motionRange = {
    .type = XR_TYPE_HAND_JOINTS_MOTION_RANGE_INFO_EXT,
    .handJointsMotionRange = state.config.controllerSkeleton == SKELETON_CONTROLLER ?
      XR_HAND_JOINTS_MOTION_RANGE_CONFORMING_TO_CONTROLLER_EXT :
      XR_HAND_JOINTS_MOTION_RANGE_UNOBSTRUCTED_EXT
  };

  if (state.extensions.handTrackingMotionRange) {
    motionRange.next = info.next;
    info.next = &motionRange;
  }

  XrHandJointLocationEXT joints[MAX_HAND_JOINTS];
  XrHandJointLocationsEXT hand = {
    .type = XR_TYPE_HAND_JOINT_LOCATIONS_EXT,
    .jointCount = 26 + state.extensions.handTrackingElbow,
    .jointLocations = joints
  };

  XrHandTrackingDataSourceStateEXT sourceState = {
    .type = XR_TYPE_HAND_TRACKING_DATA_SOURCE_STATE_EXT
  };

  if (state.extensions.handTrackingDataSource) {
    sourceState.next = hand.next;
    hand.next = &sourceState;
  }

  if (XR_FAILED(xrLocateHandJointsEXT(tracker, &info, &hand)) || !hand.isActive) {
    return false;
  }

  float* pose = poses;
  for (uint32_t i = 0; i < HAND_JOINT_COUNT; i++) {
    memcpy(pose, &joints[i].pose.position.x, 3 * sizeof(float));
    pose[3] = joints[i].radius;
    memcpy(pose + 4, &joints[i].pose.orientation.x, 4 * sizeof(float));
    pose += 8;
  }

  if (state.extensions.handTrackingDataSource) {
    *source = sourceState.dataSource == XR_HAND_TRACKING_DATA_SOURCE_CONTROLLER_EXT ? SOURCE_CONTROLLER : SOURCE_HAND;
  } else {
    *source = SOURCE_UNKNOWN;
  }

  return true;
}

bool lovrHeadsetGetBattery(Device device, float* level, bool* charging) {
  if (!state.extensions.battery) {
    return false;
  }

  XrBatteryStateDisplayEXT battery = {
    .type = XR_TYPE_BATTERY_STATE_DISPLAY_EXT
  };

  XrInteractionProfileState profile = {
    .type = XR_TYPE_INTERACTION_PROFILE_STATE,
    .next = &battery
  };

  XrPath path = state.actionFilters[device];

  if (XR_FAILED(xrGetCurrentInteractionProfile(state.session, path, &profile))) {
    return false;
  }

  if (~battery.stateFlags & (XR_BATTERY_STATE_DISPLAY_STATE_VALID_BIT_EXT | XR_BATTERY_STATE_DISPLAY_STATE_NO_BATTERY_BIT_EXT)) {
    return false;
  }

  *level = battery.batteryLevel;
  *charging = !!(battery.stateFlags & XR_BATTERY_STATE_DISPLAY_STATE_CHARGING_BIT_EXT);
  return true;
}

bool lovrHeadsetVibrate(Device device, float power, float duration, float frequency) {
  static const uint8_t actions[MAX_DEVICES] = {
    [DEVICE_HAND_LEFT] = ACTION_HAND_VIBRATE,
    [DEVICE_HAND_RIGHT] = ACTION_HAND_VIBRATE,
    [DEVICE_STYLUS] = ACTION_STYLUS_VIBRATE
  };

  if (!state.session || !actions[device]) {
    return false;
  }

  XrHapticActionInfo info = {
    .type = XR_TYPE_HAPTIC_ACTION_INFO,
    .action = state.actions[actions[device]],
    .subactionPath = state.actionFilters[device]
  };

  XrHapticVibration vibration = {
    .type = XR_TYPE_HAPTIC_VIBRATION,
    .duration = (XrDuration) (duration * 1e9f + .5f),
    .frequency = frequency,
    .amplitude = power
  };

  return XR_SUCCEEDED(xrApplyHapticFeedback(state.session, &info, (XrHapticBaseHeader*) &vibration));
}

void lovrHeadsetStopVibration(Device device) {
  static const uint8_t actions[MAX_DEVICES] = {
    [DEVICE_HAND_LEFT] = ACTION_HAND_VIBRATE,
    [DEVICE_HAND_RIGHT] = ACTION_HAND_VIBRATE,
    [DEVICE_STYLUS] = ACTION_STYLUS_VIBRATE
  };

  if (!state.session || !actions[device]) {
    return;
  }

  XrHapticActionInfo info = {
    .type = XR_TYPE_HAPTIC_ACTION_INFO,
    .action = state.actions[actions[device]],
    .subactionPath = state.actionFilters[device]
  };

  xrStopHapticFeedback(state.session, &info);
}

uint64_t* lovrHeadsetGetModelKeys(uint32_t* count) {
  *count = state.modelCount;
  return state.modelKeys;
}

static ModelData* newModelDataEXT(uint64_t key) {
  XrUuidEXT cacheId;
  uint32_t nodeCount;
  bool found = false;

  mtx_lock(&state.modelLock);
  for (uint32_t i = 0; i < state.modelCount; i++) {
    if (state.modelKeys[i] == key) {
      cacheId = state.models[i].properties.cacheId;
      nodeCount = state.models[i].properties.animatableNodeCount;
      found = true;
      break;
    }
  }
  mtx_unlock(&state.modelLock);

  if (!found) {
    return NULL;
  }

  XrRenderModelAssetCreateInfoEXT assetInfo = {
    .type = XR_TYPE_RENDER_MODEL_ASSET_CREATE_INFO_EXT,
    .cacheId = cacheId
  };

  XrRenderModelAssetEXT asset;
  XR(xrCreateRenderModelAssetEXT(state.session, &assetInfo, &asset), "xrCreateRenderModelAssetEXT");

  XrRenderModelAssetPropertiesGetInfoEXT propertyInfo = { .type = XR_TYPE_RENDER_MODEL_ASSET_PROPERTIES_GET_INFO_EXT };
  XrRenderModelAssetNodePropertiesEXT* nodeProperties = lovrMalloc(nodeCount * sizeof(XrRenderModelAssetNodePropertiesEXT));

  XrRenderModelAssetPropertiesEXT assetProperties = {
    .type = XR_TYPE_RENDER_MODEL_ASSET_PROPERTIES_EXT,
    .nodePropertyCount = nodeCount,
    .nodeProperties = nodeProperties
  };

  XrResult result = xrGetRenderModelAssetPropertiesEXT(asset, &propertyInfo, &assetProperties);

  if (XR_FAILED(result)) {
    xrthrow(result, "xrGetRenderModelAssetPropertiesEXT");
    xrDestroyRenderModelAssetEXT(asset);
    lovrFree(nodeProperties);
    return NULL;
  }

  XrRenderModelAssetDataGetInfoEXT dataInfo = { .type = XR_TYPE_RENDER_MODEL_ASSET_DATA_GET_INFO_EXT };
  XrRenderModelAssetDataEXT data = { .type = XR_TYPE_RENDER_MODEL_ASSET_DATA_EXT };
  XR(xrGetRenderModelAssetDataEXT(asset, &dataInfo, &data), "xrGetRenderModelAssetDataEXT");

  data.bufferCapacityInput = data.bufferCountOutput;
  data.buffer = lovrMalloc(data.bufferCountOutput);

  XR(xrGetRenderModelAssetDataEXT(asset, &dataInfo, &data), "xrGetRenderModelAssetDataEXT");
  Blob* blob = lovrBlobCreate(data.buffer, data.bufferCountOutput, "Headset Render Model Data");
  xrDestroyRenderModelAssetEXT(asset);

  ModelData* modelData = lovrModelDataCreate(blob, NULL);
  lovrRelease(blob, lovrBlobDestroy);

  if (!modelData) {
    lovrFree(nodeProperties);
    return NULL;
  }

  modelData->meta.id = key;

  // Fill out node lookup
  mtx_lock(&state.modelLock);
  for (uint32_t i = 0; i < state.modelCount; i++) {
    if (state.modelKeys[i] == key) {
      for (uint32_t n = 0; n < nodeCount; n++) {
        const char* name = nodeProperties[n].uniqueName;
        uint32_t hash = (uint32_t) hash64(name, strlen(name));
        for (uint32_t m = 0; m < modelData->meta.nodeCount; m++) {
          if (modelData->meta.nodeLookup[m] == hash) {
            state.models[i].nodes[n] = m;
            break;
          }
        }
      }
      break;
    }
  }
  lovrFree(nodeProperties);
  mtx_unlock(&state.modelLock);

  return modelData;
}

static ModelData* newModelDataFB(uint64_t key) {
  Device device = key == 1 ? DEVICE_HAND_LEFT : DEVICE_HAND_RIGHT;
  XrHandTrackerEXT tracker = getHandTracker(device);

  if (!tracker) {
    return NULL;
  }

  // First, figure out how much data there is
  XrHandTrackingMeshFB mesh = { .type = XR_TYPE_HAND_TRACKING_MESH_FB };
  XrResult result = xrGetHandMeshFB(tracker, &mesh);

  if (XR_FAILED(result)) {
    return NULL;
  }

  uint32_t jointCount = mesh.jointCapacityInput = mesh.jointCountOutput;
  uint32_t vertexCount = mesh.vertexCapacityInput = mesh.vertexCountOutput;
  uint32_t indexCount = mesh.indexCapacityInput = mesh.indexCountOutput;

  // Sum all the sizes to get the total amount of memory required
  size_t sizes[9];
  size_t totalSize = 0;
  size_t alignment = 8;
  totalSize += sizes[0] = ALIGN(jointCount * sizeof(XrPosef), alignment);
  totalSize += sizes[1] = ALIGN(jointCount * sizeof(float), alignment);
  totalSize += sizes[2] = ALIGN(jointCount * sizeof(XrHandJointEXT), alignment);
  totalSize += sizes[3] = ALIGN(vertexCount * sizeof(XrVector3f), alignment);
  totalSize += sizes[4] = ALIGN(vertexCount * sizeof(XrVector3f), alignment);
  totalSize += sizes[5] = ALIGN(vertexCount * sizeof(XrVector2f), alignment);
  totalSize += sizes[6] = ALIGN(vertexCount * sizeof(XrVector4sFB), alignment);
  totalSize += sizes[7] = ALIGN(vertexCount * sizeof(XrVector4f), alignment);
  totalSize += sizes[8] = ALIGN(indexCount * sizeof(int16_t), alignment);

  // Allocate
  char* meshData = lovrMalloc(totalSize);

  // Write offseted pointers to the mesh struct, to be filled in by the second call
  size_t offset = 0;
  mesh.jointBindPoses = (XrPosef*) (meshData + offset), offset += sizes[0];
  mesh.jointRadii = (float*) (meshData + offset), offset += sizes[1];
  mesh.jointParents = (XrHandJointEXT*) (meshData + offset), offset += sizes[2];
  mesh.vertexPositions = (XrVector3f*) (meshData + offset), offset += sizes[3];
  mesh.vertexNormals = (XrVector3f*) (meshData + offset), offset += sizes[4];
  mesh.vertexUVs = (XrVector2f*) (meshData + offset), offset += sizes[5];
  mesh.vertexBlendIndices = (XrVector4sFB*) (meshData + offset), offset += sizes[6];
  mesh.vertexBlendWeights = (XrVector4f*) (meshData + offset), offset += sizes[7];
  mesh.indices = (int16_t*) (meshData + offset), offset += sizes[8];
  if (offset != totalSize) lovrUnreachable();

  // Populate the data
  result = xrGetHandMeshFB(tracker, &mesh);
  if (XR_FAILED(result)) {
    lovrFree(meshData);
    return NULL;
  }

  ModelData* model = lovrCalloc(sizeof(ModelData));
  model->ref = 1;
  model->meta.id = key;
  model->meta.meshCount = 1;
  model->meta.partCount = 1;
  model->meta.skinCount = 1;
  model->meta.nodeCount = 2 + jointCount;
  model->meta.jointCount = jointCount;
  model->meta.vertexCount = vertexCount;
  model->meta.indexCount = indexCount;
  model->meta.skinnedVertexCount = vertexCount;
  model->meta.animatedVertexCount = vertexCount;
  model->meta.indexSize = 2;
  lovrModelDataAllocate(model);

  XrVector3f* positions = mesh.vertexPositions;
  XrVector3f* normals = mesh.vertexNormals;
  XrVector2f* uvs = mesh.vertexUVs;

  for (uint32_t i = 0; i < vertexCount; i++) {
    model->vertices[i] = (ModelVertex) {
      .position = { positions[i].x, positions[i].y, positions[i].z },
      .normal =
        ((((uint32_t) (int32_t) (normals[i].x * 511.f)) & 0x3ff) <<  0) |
        ((((uint32_t) (int32_t) (normals[i].y * 511.f)) & 0x3ff) << 10) |
        ((((uint32_t) (int32_t) (normals[i].z * 511.f)) & 0x3ff) << 20),
      .uv = { uvs[i].x, uvs[i].y },
      .color = { 0xff, 0xff, 0xff, 0xff }
    };
  }

  XrVector4sFB* joints = mesh.vertexBlendIndices;
  XrVector4f* weights = mesh.vertexBlendWeights;

  for (uint32_t i = 0; i < vertexCount; i++) {
    model->skinData[i] = (SkinData) {
      .joints = { (uint8_t) joints[i].x, (uint8_t) joints[i].y, (uint8_t) joints[i].z, (uint8_t) joints[i].w },
      .weights = { weights[i].x * 255.f + .5f, weights[i].y * 255.f + .5f, weights[i].z * 255.f + .5f, weights[i].w * 255.f + .5f },
    };
  }

  ModelMetadata* meta = &model->meta;

  memcpy(model->indices, mesh.indices, meta->indexCount * meta->indexSize);

  meta->meshes[0].parts = meta->parts;
  meta->meshes[0].partCount = 1;
  meta->meshes[0].vertexOffset = 0;
  meta->meshes[0].vertexCount = vertexCount;
  meta->meshes[0].indexOffset = 0;
  meta->meshes[0].indexCount = indexCount;
  meta->meshes[0].skinDataOffset = 0;

  meta->parts[0].start = 0;
  meta->parts[0].count = indexCount;
  meta->parts[0].baseVertex = 0;

  meta->skins[0] = (ModelSkin) {
    .jointCount = meta->jointCount,
    .joints = meta->joints,
    .inverseBindMatrices = meta->inverseBindMatrices
  };

  // The nodes in the Model correspond directly to the joints in the skin, for convenience
  for (uint32_t i = 0; i < meta->jointCount; i++) {
    meta->joints[i] = i;

    uint32_t parent = mesh.jointParents[i];

    // Joint node
    meta->nodes[i] = (ModelNode) {
      .transform.translation = { 0.f, 0.f, 0.f },
      .transform.rotation = { 0.f, 0.f, 0.f, 1.f },
      .transform.scale = { 1.f, 1.f, 1.f },
      .child = ~0u,
      .sibling = ~0u,
      .parent = parent < meta->jointCount ? parent : ~0u,
      .mesh = ~0u,
      .skin = ~0u
    };

    if (parent < meta->jointCount) {
      meta->nodes[i].sibling = meta->nodes[parent].child;
      meta->nodes[parent].child = i;
    }

    // Inverse bind matrix
    XrPosef* pose = &mesh.jointBindPoses[i];
    float* inverseBindMatrix = meta->inverseBindMatrices + 16 * i;
    mat4_fromPose(inverseBindMatrix, &pose->position.x, &pose->orientation.x);
    mat4_invert(inverseBindMatrix);
  }

  // Add a node that holds the skinned mesh
  meta->nodes[meta->jointCount] = (ModelNode) {
    .transform.translation = { 0.f, 0.f, 0.f },
    .transform.rotation = { 0.f, 0.f, 0.f, 1.f },
    .transform.scale = { 1.f, 1.f, 1.f },
    .child = ~0u,
    .sibling = ~0u,
    .parent = ~0u,
    .mesh = 0,
    .skin = 0
  };

  // The root node has the mesh node and root joint as children
  meta->rootNode = meta->jointCount + 1;
  meta->nodes[meta->rootNode] = (ModelNode) {
    .hasMatrix = true,
    .transform = { MAT4_IDENTITY },
    .child = ~0u,
    .sibling = ~0u,
    .parent = ~0u,
    .mesh = ~0u,
    .skin = ~0u
  };

  // Add the 2 children to the root node
  meta->nodes[meta->rootNode].child = XR_HAND_JOINT_WRIST_EXT;
  meta->nodes[XR_HAND_JOINT_WRIST_EXT].sibling = meta->jointCount;
  meta->nodes[XR_HAND_JOINT_WRIST_EXT].parent = meta->rootNode;
  meta->nodes[meta->jointCount].parent = meta->rootNode;

  lovrModelDataFinalize(model);

  return model;
}

ModelData* lovrHeadsetNewModelData(uint64_t key) {
  if (state.extensions.renderModel) {
    return newModelDataEXT(key);
  } else if (state.extensions.handTrackingMesh) {
    return newModelDataFB(key);
  } else {
    return NULL;
  }
}

bool lovrHeadsetGetModelPose(Model* model, float* position, float* orientation) {
  if (state.extensions.renderModel) {
    uint64_t key = lovrModelGetMetadata(model)->id;

    mtx_lock(&state.modelLock);

    for (uint32_t i = 0; i < state.modelCount; i++) {
      if (state.modelKeys[i] != key) {
        continue;
      }

      RenderModel* renderModel = &state.models[i];
      XrSpaceLocation location = { .type = XR_TYPE_SPACE_LOCATION };
      xrLocateSpace(renderModel->space, state.origin, state.frameState.predictedDisplayTime, &location);
      memcpy(orientation, &location.pose.orientation, 4 * sizeof(float));
      memcpy(position, &location.pose.position, 3 * sizeof(float));
      mtx_unlock(&state.modelLock);
      return location.locationFlags & (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT);
    }

    mtx_unlock(&state.modelLock);
    return false;
  } else if (state.extensions.handTrackingMesh) {
    Device device = lovrModelGetMetadata(model)->id == 1 ? DEVICE_HAND_LEFT : DEVICE_HAND_RIGHT;
    return lovrHeadsetGetPose(device, position, orientation);
  }

  return false;
}

static bool animateEXT(Model* model) {
  uint64_t key = lovrModelGetMetadata(model)->id;

  mtx_lock(&state.modelLock);

  for (uint32_t i = 0; i < state.modelCount; i++) {
    if (state.modelKeys[i] != key) {
      continue;
    }

    RenderModel* renderModel = &state.models[i];

    XrRenderModelStateGetInfoEXT request = {
      .type = XR_TYPE_RENDER_MODEL_STATE_GET_INFO_EXT,
      .displayTime = state.frameState.predictedDisplayTime
    };

    XrRenderModelStateEXT modelState = {
      .type = XR_TYPE_RENDER_MODEL_STATE_EXT,
      .nodeStateCount = renderModel->properties.animatableNodeCount,
      .nodeStates = renderModel->nodeStates
    };

    XRG(xrGetRenderModelStateEXT(renderModel->handle, &request, &modelState), "xrGetRenderModelStateEXT", fail);

    lovrModelResetNodeTransforms(model);

    for (uint32_t n = 0; n < modelState.nodeStateCount; n++) {
      XrRenderModelNodeStateEXT nodeState = renderModel->nodeStates[n];

      if (renderModel->nodes[n] == ~0u) {
        continue;
      }

      float position[3], orientation[4];
      vec3_init(position, &nodeState.nodePose.position.x);
      quat_init(orientation, &nodeState.nodePose.orientation.x);
      lovrModelSetNodeTransform(model, renderModel->nodes[n], position, NULL, orientation, ORIGIN_PARENT);
      lovrModelSetNodeVisible(model, renderModel->nodes[n], nodeState.isVisible);
    }

    mtx_unlock(&state.modelLock);
    return true;
  }

fail:
  mtx_unlock(&state.modelLock);
  return false;
}

static bool animateFB(Model* model) {
  Device device = lovrModelGetMetadata(model)->id == 1 ? DEVICE_HAND_LEFT : DEVICE_HAND_RIGHT;
  XrHandTrackerEXT tracker = state.handTrackers[device == DEVICE_HAND_RIGHT];

  XrHandJointsLocateInfoEXT locateInfo = {
    .type = XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT,
    .baseSpace = state.spaces[device],
    .time = state.frameState.predictedDisplayTime
  };

  XrHandJointLocationEXT joints[MAX_HAND_JOINTS];
  XrHandJointLocationsEXT hand = {
    .type = XR_TYPE_HAND_JOINT_LOCATIONS_EXT,
    .jointCount = 26 + state.extensions.handTrackingElbow,
    .jointLocations = joints
  };

  if (XR_FAILED(xrLocateHandJointsEXT(tracker, &locateInfo, &hand)) || !hand.isActive) {
    return false;
  }

  lovrModelResetNodeTransforms(model);

  // This is kinda brittle, ideally we would use the jointParents from the actual mesh object
  uint32_t jointParents[HAND_JOINT_COUNT] = {
    XR_HAND_JOINT_WRIST_EXT,
    ~0u,
    XR_HAND_JOINT_WRIST_EXT,
    XR_HAND_JOINT_THUMB_METACARPAL_EXT,
    XR_HAND_JOINT_THUMB_PROXIMAL_EXT,
    XR_HAND_JOINT_THUMB_DISTAL_EXT,
    XR_HAND_JOINT_WRIST_EXT,
    XR_HAND_JOINT_INDEX_METACARPAL_EXT,
    XR_HAND_JOINT_INDEX_PROXIMAL_EXT,
    XR_HAND_JOINT_INDEX_INTERMEDIATE_EXT,
    XR_HAND_JOINT_INDEX_DISTAL_EXT,
    XR_HAND_JOINT_WRIST_EXT,
    XR_HAND_JOINT_MIDDLE_METACARPAL_EXT,
    XR_HAND_JOINT_MIDDLE_PROXIMAL_EXT,
    XR_HAND_JOINT_MIDDLE_INTERMEDIATE_EXT,
    XR_HAND_JOINT_MIDDLE_DISTAL_EXT,
    XR_HAND_JOINT_WRIST_EXT,
    XR_HAND_JOINT_RING_METACARPAL_EXT,
    XR_HAND_JOINT_RING_PROXIMAL_EXT,
    XR_HAND_JOINT_RING_INTERMEDIATE_EXT,
    XR_HAND_JOINT_RING_DISTAL_EXT,
    XR_HAND_JOINT_WRIST_EXT,
    XR_HAND_JOINT_LITTLE_METACARPAL_EXT,
    XR_HAND_JOINT_LITTLE_PROXIMAL_EXT,
    XR_HAND_JOINT_LITTLE_INTERMEDIATE_EXT,
    XR_HAND_JOINT_LITTLE_DISTAL_EXT
  };

  float position[3], orientation[4], scale[3] = { 1.f, 1.f, 1.f };
  for (uint32_t i = 0; i < HAND_JOINT_COUNT; i++) {
    if (jointParents[i] == ~0u) {
      XrPosef* pose = &joints[i].pose;
      lovrModelSetNodeTransform(model, i, &pose->position.x, scale, &pose->orientation.x, 1.f);
    } else {
      XrPosef* parent = &joints[jointParents[i]].pose;
      XrPosef* pose = &joints[i].pose;

      // Convert global pose to parent-local pose (premultiply with inverse of parent pose)
      // TODO there should be maf for this
      vec3_init(position, &pose->position.x);
      vec3_sub(position, &parent->position.x);

      quat_init(orientation, &parent->orientation.x);
      quat_conjugate(orientation);

      quat_rotate(orientation, position);
      quat_mul(orientation, orientation, &pose->orientation.x);

      lovrModelSetNodeTransform(model, i, position, scale, orientation, 1.f);
    }
  }

  return true;
}

bool lovrHeadsetAnimate(Model* model) {
  if (state.extensions.renderModel) {
    return animateEXT(model);
  } else if (state.extensions.handTrackingMesh) {
    return animateFB(model);
  }

  return false;
}

Texture* lovrHeadsetSetBackground(uint32_t width, uint32_t height, uint32_t layers) {
  Swapchain* swapchain = &state.swapchains[SWAPCHAIN_BACKGROUND];

  if (width == 0 && height == 0) {
    lovrSwapchainDestroy(swapchain);
    memset(swapchain, 0, sizeof(Swapchain));
    return NULL;
  }

  lovrCheck(state.extensions.layerCube || layers != 6, "This headset does not support cubemap backgrounds");
  lovrCheck(state.extensions.layerEquirect || state.extensions.layerEquirect2 || layers != 1, "This headset does not support equirectangular backgrounds");

  if (!lovrSwapchainInit(swapchain, width, height, STATIC | (layers == 6 ? CUBE : 0))) {
    return NULL;
  }

  if (!lovrSwapchainAcquire(swapchain)) {
    lovrSwapchainDestroy(swapchain);
    memset(swapchain, 0, sizeof(Swapchain));
    return NULL;
  }

  if (layers == 6) {
    state.background.cube = (XrCompositionLayerCubeKHR) {
      .type = XR_TYPE_COMPOSITION_LAYER_CUBE_KHR,
      .eyeVisibility = XR_EYE_VISIBILITY_BOTH,
      .swapchain = swapchain->handle,
      .orientation.w = 1.f
    };
  } else if (state.extensions.layerEquirect2) {
    state.background.equirect2 = (XrCompositionLayerEquirect2KHR) {
      .type = XR_TYPE_COMPOSITION_LAYER_EQUIRECT2_KHR,
      .eyeVisibility = XR_EYE_VISIBILITY_BOTH,
      .subImage = { swapchain->handle, { { 0, 0 }, { width, height } }, 0 },
      .pose.orientation.w = 1.f,
      .centralHorizontalAngle = 2.f * (float) M_PI,
      .upperVerticalAngle = (float) M_PI * .5f,
      .lowerVerticalAngle = (float) -M_PI * .5f
    };
  } else {
    state.background.equirect = (XrCompositionLayerEquirectKHR) {
      .type = XR_TYPE_COMPOSITION_LAYER_EQUIRECT_KHR,
      .eyeVisibility = XR_EYE_VISIBILITY_BOTH,
      .subImage = { swapchain->handle, { { 0, 0 }, { width, height } }, 0 },
      .pose.orientation.w = 1.f,
      .scale = { 1.f, 1.f }
    };
  }

  return state.swapchains[SWAPCHAIN_BACKGROUND].textures[0];
}

Layer** lovrHeadsetGetLayers(uint32_t* count, bool* main) {
  *count = state.layerCount;
  *main = state.showMainLayer;
  return state.layers;
}

bool lovrHeadsetSetLayers(Layer** layers, uint32_t count, bool main) {
  uint32_t total = 0;

  for (uint32_t i = 0; i < count; i++) {
    total += layers[i]->info.stereo ? 2 : 1;
  }

  lovrCheck(total <= MAX_LAYERS, "Too many layers");

  for (uint32_t i = 0; i < state.layerCount; i++) {
    lovrRelease(state.layers[i], lovrLayerDestroy);
  }

  state.layerCount = count;
  for (uint32_t i = 0; i < count; i++) {
    lovrRetain(layers[i]);
    state.layers[i] = layers[i];
  }

  state.showMainLayer = main;

  return true;
}

bool lovrHeadsetGetTexture(Texture** texture) {
  if (!state.session) {
    uint32_t width, height;
    lovrHeadsetGetDisplayDimensions(&width, &height);

    if (width == 0 || height == 0) {
      *texture = NULL;
      return true;
    }

    const TextureInfo* info = state.simulator.texture ? lovrTextureGetInfo(state.simulator.texture) : NULL;

    if (!info || info->width != width || info->height != height) {
      lovrRelease(state.simulator.texture, lovrTextureDestroy);

      state.simulator.texture = lovrTextureCreate(&(TextureInfo) {
        .type = TEXTURE_2D,
        .format = FORMAT_RGBA8,
        .srgb = true,
        .width = width,
        .height = height,
        .layers = 1,
        .mipmaps = 1,
        .samples = 1,
        .usage = TEXTURE_RENDER | TEXTURE_TRANSFER | TEXTURE_SAMPLE,
        .label = "Simulator"
      });

      if (!state.simulator.texture) {
        return false;
      }
    }

    *texture = state.simulator.texture;
    return true;
  }

  if (!SESSION_RUNNING(state.sessionState)) {
    *texture = NULL;
    return true;
  }

  if (!state.began) {
    XrFrameBeginInfo beginfo = { .type = XR_TYPE_FRAME_BEGIN_INFO };
    XR(xrBeginFrame(state.session, &beginfo), "xrBeginFrame");
    state.began = true;
  }

  if (!state.frameState.shouldRender) {
    *texture = NULL;
    return true;
  }

  *texture = lovrSwapchainAcquire(&state.swapchains[SWAPCHAIN_COLOR]);
  return *texture != NULL;
}

bool lovrHeadsetGetDepthTexture(Texture** texture) {
  if (!SESSION_RUNNING(state.sessionState) || !state.extensions.depth) {
    *texture = NULL;
    return true;
  }

  if (!state.began) {
    XrFrameBeginInfo beginfo = { .type = XR_TYPE_FRAME_BEGIN_INFO };
    XR(xrBeginFrame(state.session, &beginfo), "xrBeginFrame");
    state.began = true;
  }

  if (!state.frameState.shouldRender) {
    *texture = NULL;
    return true;
  }

  *texture = lovrSwapchainAcquire(&state.swapchains[SWAPCHAIN_DEPTH]);
  return *texture != NULL;
}

bool lovrHeadsetGetFoveationTexture(Texture** texture) {
  *texture = NULL;

  if (!state.foveationLevel) {
    return true;
  }

  Texture* color;
  if (!lovrHeadsetGetTexture(&color)) {
    return false;
  }

  if (color) {
    *texture = state.swapchains[SWAPCHAIN_COLOR].foveationTextures[state.swapchains[SWAPCHAIN_COLOR].textureIndex];
  }

  return true;
}

bool lovrHeadsetGetPass(Pass** pass) {
  if (!state.session) {
    Texture* texture;
    if (!lovrHeadsetGetTexture(&texture)) {
      return false;
    }

    if (!texture) {
      *pass = NULL;
      return true;
    }

    if (!state.simulator.pass) {
      if ((state.simulator.pass = lovrPassCreate("Simulator")) == NULL) {
        return false;
      }

      state.depthFormat = state.config.stencil ? FORMAT_D32FS8 : FORMAT_D32F;
      if (!lovrGraphicsGetFormatSupport(state.depthFormat, TEXTURE_FEATURE_RENDER)) {
        state.depthFormat = state.config.stencil ? FORMAT_D24S8 : FORMAT_D24;
      }
    }

    Canvas canvas = {
      .color[0].texture = texture,
      .depthFormat = state.depthFormat,
      .samples = state.config.antialias ? 4 : 1
    };

    if (!lovrPassSetCanvas(state.simulator.pass, &canvas)) {
      return false;
    }

    float background[4][4];
    LoadAction loads[4] = { LOAD_CLEAR };
    lovrGraphicsGetBackgroundColor(background[0]);
    lovrPassSetClear(state.simulator.pass, loads, background, LOAD_CLEAR, 0.f);

    float position[3], orientation[4], viewMatrix[16];
    lovrHeadsetGetViewPose(0, position, orientation);
    mat4_fromPose(viewMatrix, position, orientation);
    mat4_invert(viewMatrix);

    float left, right, up, down, projection[16];
    lovrHeadsetGetViewAngles(0, &left, &right, &up, &down);
    mat4_fov(projection, left, right, up, down, state.clipNear, state.clipFar);

    lovrPassSetViewMatrix(state.simulator.pass, 0, viewMatrix);
    lovrPassSetProjection(state.simulator.pass, 0, projection);

    *pass = state.simulator.pass;
    return true;
  }

  if (state.began) {
    *pass = state.frameState.shouldRender ? state.pass : NULL;
    return true;
  }

  Canvas canvas = {
    .depthFormat = state.depthFormat,
    .samples = state.config.antialias ? 4 : 1
  };

  bool success =
    lovrHeadsetGetTexture(&canvas.color[0].texture) &&
    lovrHeadsetGetDepthTexture(&canvas.depth.texture) &&
    lovrHeadsetGetFoveationTexture(&canvas.foveation);

  if (!success) {
    return false;
  }

  if (!canvas.color[0].texture) {
    *pass = NULL;
    return true;
  }

  if (!lovrPassSetCanvas(state.pass, &canvas)) {
    return false;
  }

  float background[4][4];
  LoadAction loads[4] = { LOAD_CLEAR };
  lovrGraphicsGetBackgroundColor(background[0]);
  lovrPassSetClear(state.pass, loads, background, LOAD_CLEAR, 0.f);

  if (state.renderWidth != state.width || state.renderHeight != state.height) {
    lovrPassSetViewport(state.pass, (float[6]) { 0.f, 0.f, (float) state.renderWidth, (float) state.renderHeight, 0.f, 1.f });
    lovrPassSetScissor(state.pass, (uint32_t[4]) { 0, 0, state.renderWidth, state.renderHeight });
  }

  for (uint32_t i = 0; i < state.viewCount; i++) {
    state.layerViews[i].pose = state.views[i].pose;
    state.layerViews[i].fov = state.views[i].fov;

    float viewMatrix[16];
    float projection[16];

    if (state.viewState.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT) {
      mat4_fromQuat(viewMatrix, &state.views[i].pose.orientation.x);
    } else {
      mat4_identity(viewMatrix);
    }

    if (state.viewState.viewStateFlags & XR_VIEW_STATE_POSITION_VALID_BIT) {
      memcpy(viewMatrix + 12, &state.views[i].pose.position.x, 3 * sizeof(float));
    }

    mat4_invert(viewMatrix);
    lovrPassSetViewMatrix(state.pass, i, viewMatrix);

    if (state.viewState.viewStateFlags != 0) {
      XrFovf* fov = &state.views[i].fov;
      mat4_fov(projection, -fov->angleLeft, fov->angleRight, fov->angleUp, -fov->angleDown, state.clipNear, state.clipFar);
      lovrPassSetProjection(state.pass, i, projection);
    }
  }

  *pass = state.pass;
  return true;
}

bool lovrHeadsetSubmit(void) {
  if (!SESSION_RUNNING(state.sessionState)) {
    state.waited = false;
    return true;
  }

  if (!state.began) {
    XrFrameBeginInfo beginfo = { .type = XR_TYPE_FRAME_BEGIN_INFO };
    XR(xrBeginFrame(state.session, &beginfo), "xrBeginFrame");
    state.began = true;
  }

  XrCompositionLayerBaseHeader const* layers[MAX_LAYERS + 3];

  union {
    XrCompositionLayerQuad quad;
    XrCompositionLayerCylinderKHR cylinder;
  } stereoLayers[MAX_LAYERS];

  XrCompositionLayerDepthTestFB depthTestInfo = {
    .type = XR_TYPE_COMPOSITION_LAYER_DEPTH_TEST_FB,
    .depthMask = XR_TRUE,
    .compareOp = XR_COMPARE_OP_LESS_OR_EQUAL_FB
  };

  XrFrameEndInfo info = {
    .type = XR_TYPE_FRAME_END_INFO,
    .displayTime = state.frameState.predictedDisplayTime,
    .environmentBlendMode = state.blendMode,
    .layers = layers
  };

  if (state.frameState.shouldRender) {
    lovrSwapchainRelease(&state.swapchains[SWAPCHAIN_COLOR]);
    lovrSwapchainRelease(&state.swapchains[SWAPCHAIN_DEPTH]);
    lovrSwapchainRelease(&state.swapchains[SWAPCHAIN_BACKGROUND]);

    // Passthrough layer
    if (state.passthroughActive) {
      layers[info.layerCount++] = (const XrCompositionLayerBaseHeader*) &state.passthroughLayer;
    }

    // Background layer
    if (state.swapchains[SWAPCHAIN_BACKGROUND].handle) {
      layers[info.layerCount++] = (const XrCompositionLayerBaseHeader*) &state.background.header;
      state.background.header.space = state.origin;
    }

    // Main layer
    if (state.showMainLayer) {
      state.layer.next = NULL;

      for (uint32_t i = 0; i < state.viewCount; i++) {
        state.layerViews[i].subImage.imageRect.extent.width = state.renderWidth;
        state.layerViews[i].subImage.imageRect.extent.height = state.renderHeight;
        state.depthInfo[i].subImage.imageRect = state.layerViews[i].subImage.imageRect;
      }

      if (state.extensions.layerDepthTest && state.extensions.depth && state.layerCount > 0) {
        depthTestInfo.next = state.layer.next;
        state.layer.next = &depthTestInfo;
      }

      if (state.extensions.depth) {
        for (uint32_t i = 0; i < state.viewCount; i++) {
          if (state.clipFar == 0.f) {
            state.depthInfo[i].nearZ = +INFINITY;
            state.depthInfo[i].farZ = state.clipNear;
          } else {
            state.depthInfo[i].nearZ = state.clipNear;
            state.depthInfo[i].farZ = state.clipFar;
          }
        }
      }

      if (state.extensions.overlay || state.passthroughActive || state.blendMode != XR_ENVIRONMENT_BLEND_MODE_OPAQUE || state.layerCount > 0) {
        state.layer.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
      } else {
        state.layer.layerFlags = 0;
      }

      state.layer.space = state.origin;

      layers[info.layerCount++] = (const XrCompositionLayerBaseHeader*) &state.layer;
    }

    // Quad layers
    for (uint32_t i = 0; i < state.layerCount; i++) {
      Layer* layer = state.layers[i];

      layers[info.layerCount++] = (const XrCompositionLayerBaseHeader*) &layer->header;
      layer->header.space = layer->origin >= MAX_DEVICES ? state.origin : state.spaces[layer->origin];
      lovrSwapchainRelease(&layer->swapchain);

      // Stereo layers require 2 composition layers (gr?).  We make a temporary copy of the layer's
      // data and change it to show up in the right eye with the second texture array layer.
      if (layer->info.stereo) {
        layers[info.layerCount++] = (const XrCompositionLayerBaseHeader*) &stereoLayers[i];

        if (layer->curve == 0.f) {
          stereoLayers[i].quad = layer->quad;
          stereoLayers[i].quad.eyeVisibility = XR_EYE_VISIBILITY_RIGHT;
          stereoLayers[i].quad.subImage.imageArrayIndex = 1;
        } else {
          stereoLayers[i].cylinder = layer->cylinder;
          stereoLayers[i].cylinder.eyeVisibility = XR_EYE_VISIBILITY_RIGHT;
          stereoLayers[i].cylinder.subImage.imageArrayIndex = 1;
        }
      }
    }
  }

  // Window
  XrSpatialContainerLayerFrameEndInfoEXT windowInfo = {
    .type = XR_TYPE_SPATIAL_CONTAINER_LAYER_FRAME_END_INFO_EXT,
    .containerLayers = &(XrSpatialContainerLayerEXT) {
      .type = XR_TYPE_SPATIAL_CONTAINER_LAYER_EXT,
      .spatialContainer = state.window,
      .retainPreviousSubmission = !state.frameState.shouldRender,
      .layerCount = state.frameState.shouldRender ? info.layerCount : 0,
      .layers = layers
    },
    .containerLayerCount = state.windowActive
  };

  XrSpatialContainerCompositionLayerViewConfigurationEXT windowViewInfo = {
    .type = XR_TYPE_SPATIAL_CONTAINER_COMPOSITION_LAYER_VIEW_CONFIGURATION_EXT,
    .viewConfigurationType = state.viewConfiguration
  };

  if (state.windowActive) {
    info.layerCount = 0;
    state.layer.next = &windowViewInfo;
    windowInfo.next = info.next;
    info.next = &windowInfo;
  }

  // Submit!
  XR(xrEndFrame(state.session, &info), "xrEndFrame");
  state.began = false;
  state.waited = false;
  return true;
}

void lovrHeadsetSetPose(Device device, float* position, float* orientation) {
  vec3_init(state.simulator.poses[device] + 0, position);
  quat_init(state.simulator.poses[device] + 3, orientation);
}

void lovrHeadsetSetButton(Device device, DeviceButton button, bool down) {
  state.simulator.buttons[device] &= ~(1u << button);
  state.simulator.buttons[device] |= down << button;
}

// Scanner

static void releaseScanner(HeadsetFuture* future) {
  lovrRelease(future->context, lovrScannerDestroy);
}

static void releaseScannerAndFree(HeadsetFuture* future) {
  lovrRelease(future->context, lovrScannerDestroy);
  lovrFree(future);
}

static Anchor* lovrScannerAddAnchor(Scanner* scanner, uint32_t slot, XrSpatialEntityIdEXT id, XrSpatialEntityEXT handle) {
  if (slot >= scanner->entityCapacity) {
    uint32_t capacity = scanner->entityCapacity;

    while (capacity <= slot) {
      capacity = MAX(capacity * 2, 1);
    }

    scanner->anchors = lovrRealloc(scanner->anchors, capacity * sizeof(Anchor*));
    scanner->entities = lovrRealloc(scanner->entities, capacity * sizeof(XrSpatialEntityEXT));
    scanner->entityStates = lovrRealloc(scanner->entityStates, capacity * sizeof(XrSpatialEntityTrackingStateEXT));

    for (uint32_t c = 0; c < scanner->totalComponentCount; c++) {
      switch (scanner->components[c]) {
        case XR_SPATIAL_COMPONENT_TYPE_BOUNDED_2D_EXT: scanner->bounds2D = lovrRealloc(scanner->bounds2D, capacity * sizeof(scanner->bounds2D[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_BOUNDED_3D_EXT: scanner->bounds3D = lovrRealloc(scanner->bounds3D, capacity * sizeof(scanner->bounds3D[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_MESH_3D_EXT: scanner->meshes = lovrRealloc(scanner->meshes, capacity * sizeof(scanner->meshes[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_MESH_2D_EXT: scanner->meshes = lovrRealloc(scanner->meshes, capacity * sizeof(scanner->meshes[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_PLANE_SEMANTIC_LABEL_EXT: scanner->planeLabels = lovrRealloc(scanner->planeLabels, capacity * sizeof(scanner->planeLabels[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_PLANE_SEMANTIC_LABEL2_EXT: scanner->planeLabels2 = lovrRealloc(scanner->planeLabels2, capacity * sizeof(scanner->planeLabels2[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_MARKER_EXT: scanner->markers = lovrRealloc(scanner->markers, capacity * sizeof(scanner->markers[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_OBJECT_SEMANTIC_LABEL_EXT: scanner->objectLabels = lovrRealloc(scanner->objectLabels, capacity * sizeof(scanner->objectLabels[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_KEYBOARD_SEMANTIC_LABEL_EXT: scanner->keyboardLabels = lovrRealloc(scanner->keyboardLabels, capacity * sizeof(scanner->keyboardLabels[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_MOUSE_SEMANTIC_LABEL_EXT: scanner->mouseLabels = lovrRealloc(scanner->mouseLabels, capacity * sizeof(scanner->mouseLabels[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_ANCHOR_EXT: scanner->anchorPoses = lovrRealloc(scanner->anchorPoses, capacity * sizeof(scanner->anchorPoses[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_IMAGE_2D_EXT: scanner->images = lovrRealloc(scanner->images, capacity * sizeof(scanner->images[0])); break;
        case XR_SPATIAL_COMPONENT_TYPE_MESH_3D_NORMALS_EXT: scanner->meshNormals = lovrRealloc(scanner->meshNormals, capacity * sizeof(scanner->meshNormals[0])); break;
        default: break;
      }
    }

    for (uint32_t s = scanner->entityCapacity; s < capacity; s++) {
      scanner->anchors[s] = NULL;
    }

    scanner->entityCapacity = capacity;
  }

  if (scanner->anchors[slot]) {
    lovrUnreachable();
  }

  Anchor* anchor = lovrCalloc(sizeof(Anchor));
  anchor->ref = 1;
  anchor->slot = slot;
  anchor->id = id;
  anchor->handle = handle;
  anchor->scanner = scanner;
  scanner->anchors[slot] = anchor;

  switch (scanner->info.type) {
    case SCANNER_POINT: anchor->type = ANCHOR_POINT; break;
    case SCANNER_PLANE: anchor->type = ANCHOR_PLANE; break;
    case SCANNER_QR: anchor->type = ANCHOR_MARKER; break;
    case SCANNER_MICRO_QR: anchor->type = ANCHOR_MARKER; break;
    case SCANNER_ARUCO: anchor->type = ANCHOR_MARKER; break;
    case SCANNER_APRIL: anchor->type = ANCHOR_MARKER; break;
    case SCANNER_IMAGE: anchor->type = ANCHOR_IMAGE; break;
    case SCANNER_OBJECT: anchor->type = ANCHOR_OBJECT; break;
    case SCANNER_MESH: anchor->type = ANCHOR_MESH; break;
    default: lovrUnreachable();
  }

  uint64_t hash = hash64(&id, sizeof(id));
  scanner->entities[scanner->entityCount++] = handle;
  map_set(&scanner->anchorLookup, hash, (uint64_t) (uintptr_t) anchor);

  if (scanner->info.type != SCANNER_POINT) {
    lovrEventPush((Event) { .type = EVENT_ANCHORFOUND, .data.anchor.anchor = anchor });
  }

  return anchor;
}

static bool onDiscoverySnapshotCreated(XrFutureEXT future, void* context, bool* chained) {
  Scanner* scanner = context;

  // When a Scanner is created with { load = true }, it does an initial discovery scan that loads
  // existing anchors from storage.  These scans need to query the PERSISTENCE component to get ids.
  bool load = future == scanner->future.handle;

  XrCreateSpatialDiscoverySnapshotCompletionInfoEXT completionInfo = {
    .type = XR_TYPE_CREATE_SPATIAL_DISCOVERY_SNAPSHOT_COMPLETION_INFO_EXT,
    .baseSpace = state.origin,
    .time = state.frameState.predictedDisplayTime,
    .future = future
  };

  XrCreateSpatialDiscoverySnapshotCompletionEXT completion = { .type = XR_TYPE_CREATE_SPATIAL_DISCOVERY_SNAPSHOT_COMPLETION_EXT };
  XR(xrCreateSpatialDiscoverySnapshotCompleteEXT(scanner->handle, &completionInfo, &completion), "xrCreateSpatialDiscoverySnapshotCompleteEXT");
  XR(completion.futureResult, "xrCreateSpatialDiscoverySnapshotAsyncEXT future");

  XrSpatialSnapshotEXT snapshot = completion.snapshot;
  XrSpatialComponentDataQueryConditionEXT condition = { .type = XR_TYPE_SPATIAL_COMPONENT_DATA_QUERY_CONDITION_EXT };
  XrSpatialComponentPersistenceListEXT persistenceList = { .type = XR_TYPE_SPATIAL_COMPONENT_PERSISTENCE_LIST_EXT };
  XrSpatialPersistenceDataEXT* persistenceData = NULL;
  XrSpatialComponentDataQueryResultEXT data = {
    .type = XR_TYPE_SPATIAL_COMPONENT_DATA_QUERY_RESULT_EXT,
    .entityIdCapacityInput = scanner->idCapacity,
    .entityIds = scanner->entityIds
  };

  XrResult result = xrQuerySpatialComponentDataEXT(snapshot, &condition, &data);

  if (data.entityIdCountOutput > scanner->idCapacity) {
    scanner->idCapacity = data.entityIdCapacityInput = data.entityIdCountOutput;
    scanner->entityIds = data.entityIds = lovrRealloc(scanner->entityIds, scanner->idCapacity * sizeof(XrSpatialEntityIdEXT));

    XrSpatialComponentTypeEXT persistence = XR_SPATIAL_COMPONENT_TYPE_PERSISTENCE_EXT;

    if (load) {
      condition.componentTypeCount = 1;
      condition.componentTypes = &persistence;
      persistenceData = lovrMalloc(data.entityIdCountOutput * sizeof(XrSpatialPersistenceDataEXT));
      persistenceList.persistDataCount = data.entityIdCountOutput;
      persistenceList.persistData = persistenceData;
      persistenceList.next = data.next;
      data.next = &persistenceList;
    }

    result = xrQuerySpatialComponentDataEXT(snapshot, &condition, &data);
  }

  xrDestroySpatialSnapshotEXT(snapshot);
  XR(result, "xrQuerySpatialComponentDataEXT");

  uint32_t slot = 0;
  for (uint32_t i = 0; i < data.entityIdCountOutput; i++) {
    XrSpatialEntityIdEXT id = scanner->entityIds[i];
    uint64_t hash = hash64(&id, sizeof(id));
    uint64_t entry = map_get(&scanner->anchorLookup, hash);
    if (entry != MAP_NIL) continue;

    // Find an unused anchor slot to reuse, if possible
    while (slot < scanner->entityCapacity && scanner->anchors[slot]) {
      slot++;
    }

    XrSpatialEntityEXT handle;
    XrSpatialEntityFromIdCreateInfoEXT info = { .type = XR_TYPE_SPATIAL_ENTITY_FROM_ID_CREATE_INFO_EXT, .entityId = id };
    XR(xrCreateSpatialEntityFromIdEXT(scanner->handle, &info, &handle), "xrCreateSpatialEntityFromIdEXT");

    Anchor* anchor = lovrScannerAddAnchor(scanner, slot, id, handle);

    if (load) {
      anchor->uuid = persistenceData[i].persistUuid;
      anchor->saved = true;
    }
  }

  lovrFree(persistenceData);

  return true;
}

static bool onSpatialContextCreated(XrFutureEXT future, void* context, bool* chained) {
  Scanner* scanner = context;
  XrCreateSpatialContextCompletionEXT completion = { .type = XR_TYPE_CREATE_SPATIAL_CONTEXT_COMPLETION_EXT };
  XR(xrCreateSpatialContextCompleteEXT(state.session, future, &completion), "xrCreateSpatialContextCompleteEXT");
  XR(completion.futureResult, "xrCreateSpatialContextAsyncEXT future");
  scanner->handle = completion.spatialContext;

  // If the scanner has storage enabled, do an initial discovery scan to load anchors from storage
  if (scanner->info.storage && scanner->storage) {
    XrSpatialDiscoverySnapshotCreateInfoEXT info = { .type = XR_TYPE_SPATIAL_DISCOVERY_SNAPSHOT_CREATE_INFO_EXT };
    XR(xrCreateSpatialDiscoverySnapshotAsyncEXT(scanner->handle, &info, &future), "xrCreateSpatialDiscoverySnapshotAsyncEXT");
    initFuture(&scanner->future, future, onDiscoverySnapshotCreated, releaseScanner, scanner);
    *chained = true;
  }

  return true;
}

// Launches the future to create the spatial context.  If the spatial context doesn't need to wait
// for any other async handles (persistence context or image tracking database), then this can be
// called right away in lovrScannerCreate.  Otherwise, it's called by onPersistenceContextCreated
// or onImageDatabaseCreated and chained onto the Scanner's future.
static bool createSpatialContext(Scanner* scanner, XrFutureEXT* future) {
  ScannerInfo* info = &scanner->info;

  XrSpatialCapabilityConfigurationBaseHeaderEXT base = { 0 };
  XrSpatialCapabilityConfigurationArucoMarkerEXT arucoConfig = { .type = XR_TYPE_SPATIAL_CAPABILITY_CONFIGURATION_ARUCO_MARKER_EXT };
  XrSpatialCapabilityConfigurationAprilTagEXT aprilConfig = { .type = XR_TYPE_SPATIAL_CAPABILITY_CONFIGURATION_APRIL_TAG_EXT };
  XrSpatialCapabilityConfigurationImageTrackingEXT imageConfig = { .type = XR_TYPE_SPATIAL_CAPABILITY_CONFIGURATION_IMAGE_TRACKING_EXT };
  XrSpatialCapabilityConfigurationBaseHeaderEXT* header = &base;

  switch (info->type) {
    case SCANNER_POINT:
      base.type = XR_TYPE_SPATIAL_CAPABILITY_CONFIGURATION_ANCHOR_EXT;
      base.capability = XR_SPATIAL_CAPABILITY_ANCHOR_EXT;
      break;
    case SCANNER_PLANE:
      base.type = XR_TYPE_SPATIAL_CAPABILITY_CONFIGURATION_PLANE_TRACKING_EXT;
      base.capability = XR_SPATIAL_CAPABILITY_PLANE_TRACKING_EXT;
      break;
    case SCANNER_QR:
      base.type = XR_TYPE_SPATIAL_CAPABILITY_CONFIGURATION_QR_CODE_EXT;
      base.capability = XR_SPATIAL_CAPABILITY_MARKER_TRACKING_QR_CODE_EXT;
      break;
    case SCANNER_MICRO_QR:
      base.type = XR_TYPE_SPATIAL_CAPABILITY_CONFIGURATION_MICRO_QR_CODE_EXT;
      base.capability = XR_SPATIAL_CAPABILITY_MARKER_TRACKING_MICRO_QR_CODE_EXT;
      break;
    case SCANNER_ARUCO:
      header = (XrSpatialCapabilityConfigurationBaseHeaderEXT*) &arucoConfig;
      header->capability = XR_SPATIAL_CAPABILITY_MARKER_TRACKING_ARUCO_MARKER_EXT;
      switch (info->arucoDictionary) {
        case ARUCO_4x4_50: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_4X4_50_EXT; break;
        case ARUCO_4x4_100: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_4X4_100_EXT; break;
        case ARUCO_4x4_250: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_4X4_250_EXT; break;
        case ARUCO_4x4_1000: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_4X4_1000_EXT; break;
        case ARUCO_5x5_50: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_5X5_50_EXT; break;
        case ARUCO_5x5_100: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_5X5_100_EXT; break;
        case ARUCO_5x5_250: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_5X5_250_EXT; break;
        case ARUCO_5x5_1000: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_5X5_1000_EXT; break;
        case ARUCO_6x6_50: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_6X6_50_EXT; break;
        case ARUCO_6x6_100: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_6X6_100_EXT; break;
        case ARUCO_6x6_250: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_6X6_250_EXT; break;
        case ARUCO_6x6_1000: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_6X6_1000_EXT; break;
        case ARUCO_7x7_50: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_7X7_50_EXT; break;
        case ARUCO_7x7_100: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_7X7_100_EXT; break;
        case ARUCO_7x7_250: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_7X7_250_EXT; break;
        case ARUCO_7x7_1000: arucoConfig.arUcoDict = XR_SPATIAL_MARKER_ARUCO_DICT_7X7_1000_EXT; break;
        default: break;
      }
      break;
    case SCANNER_APRIL:
      header = (XrSpatialCapabilityConfigurationBaseHeaderEXT*) &aprilConfig;
      header->capability = XR_SPATIAL_CAPABILITY_MARKER_TRACKING_APRIL_TAG_EXT;
      switch (info->aprilDictionary) {
        case APRIL_16H5: aprilConfig.aprilDict = XR_SPATIAL_MARKER_APRIL_TAG_DICT_16H5_EXT; break;
        case APRIL_25H9: aprilConfig.aprilDict = XR_SPATIAL_MARKER_APRIL_TAG_DICT_25H9_EXT; break;
        case APRIL_36H10: aprilConfig.aprilDict = XR_SPATIAL_MARKER_APRIL_TAG_DICT_36H10_EXT; break;
        case APRIL_36H11: aprilConfig.aprilDict = XR_SPATIAL_MARKER_APRIL_TAG_DICT_36H11_EXT; break;
        default: break;
      }
      break;
    case SCANNER_IMAGE:
      header = (XrSpatialCapabilityConfigurationBaseHeaderEXT*) &imageConfig;
      header->capability = XR_SPATIAL_CAPABILITY_IMAGE_TRACKING_EXT;
      imageConfig.imageTrackingDatabaseCount = 1;
      imageConfig.imageTrackingDatabases = &scanner->imageDatabase;
      break;
    case SCANNER_OBJECT:
      base.type = XR_TYPE_SPATIAL_CAPABILITY_CONFIGURATION_OBJECT_TRACKING_EXT;
      base.capability = XR_SPATIAL_CAPABILITY_OBJECT_TRACKING_EXT;
      break;
    case SCANNER_MESH:
      base.type = XR_TYPE_SPATIAL_CAPABILITY_CONFIGURATION_MESH_TRACKING_EXT;
      base.capability = XR_SPATIAL_CAPABILITY_MESH_TRACKING_EXT;
      break;
    default: lovrUnreachable();
  }

  // Features
  uint32_t featureCount;
  XR(xrEnumerateSpatialCapabilityFeaturesEXT(state.instance, state.system, header->capability, 0, &featureCount, NULL), "xrEnumerateSpatialCapabilityFeaturesEXT");
  XrSpatialCapabilityFeatureEXT* features = lovrMalloc(featureCount * sizeof(XrSpatialCapabilityFeatureEXT));
  XR(xrEnumerateSpatialCapabilityFeaturesEXT(state.instance, state.system, header->capability, featureCount, &featureCount, features), "xrEnumerateSpatialCapabilityFeaturesEXT");

  // Chain any relevant/supported features
  XrSpatialMarkerSizeEXT markerSize;
  XrSpatialMarkerStaticOptimizationEXT staticMarkers;
  for (uint32_t i = 0; i < featureCount; i++) {
    switch (features[i]) {
      case XR_SPATIAL_CAPABILITY_FEATURE_MARKER_TRACKING_FIXED_SIZE_MARKERS_EXT:
        if (info->width > 0.f) {
          markerSize.type = XR_TYPE_SPATIAL_MARKER_SIZE_EXT;
          markerSize.next = header->next;
          markerSize.markerSideLength = info->width;
          header->next = &markerSize;
        }
        break;
      case XR_SPATIAL_CAPABILITY_FEATURE_MARKER_TRACKING_STATIC_MARKERS_EXT:
        if (info->isStatic) {
          staticMarkers.type = XR_TYPE_SPATIAL_MARKER_STATIC_OPTIMIZATION_EXT;
          staticMarkers.next = header->next;
          staticMarkers.optimizeForStaticMarker = true;
          header->next = &staticMarkers;
        }
        break;
      default: break;
    }
  }

  lovrFree(features);

  // Components
  XrSpatialCapabilityComponentTypesEXT componentInfo = { .type = XR_TYPE_SPATIAL_CAPABILITY_COMPONENT_TYPES_EXT };
  XR(xrEnumerateSpatialCapabilityComponentTypesEXT(state.instance, state.system, header->capability, &componentInfo), "xrEnumerateSpatialCapabilityComponentTypesEXT");
  uint32_t componentCount = componentInfo.componentTypeCapacityInput = componentInfo.componentTypeCountOutput;
  XrSpatialComponentTypeEXT* components = componentInfo.componentTypes = lovrMalloc((componentCount + 1) * sizeof(XrSpatialComponentTypeEXT));
  XR(xrEnumerateSpatialCapabilityComponentTypesEXT(state.instance, state.system, header->capability, &componentInfo), "xrEnumerateSpatialCapabilityComponentTypesEXT");

  uint32_t guaranteedComponentCount = 0;
  uint32_t optionalComponentCount = 0;
  uint32_t end = componentCount;

  // Make a list of components we care about, grouping them by guaranteed/optional status
  for (uint32_t i = 0; i < end; i++) {
    switch (components[i]) {
      // Guaranteed (move to beginning)
      case XR_SPATIAL_COMPONENT_TYPE_BOUNDED_2D_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_BOUNDED_3D_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_MESH_3D_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_MARKER_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_ANCHOR_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_IMAGE_2D_EXT: {
        XrSpatialComponentTypeEXT temp = components[guaranteedComponentCount];
        components[guaranteedComponentCount] = components[i];
        components[i] = temp;
        guaranteedComponentCount++;
        break;
      }
      // Optional (move to end)
      case XR_SPATIAL_COMPONENT_TYPE_MESH_2D_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_PLANE_SEMANTIC_LABEL_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_PLANE_SEMANTIC_LABEL2_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_OBJECT_SEMANTIC_LABEL_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_KEYBOARD_SEMANTIC_LABEL_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_MOUSE_SEMANTIC_LABEL_EXT:
      case XR_SPATIAL_COMPONENT_TYPE_MESH_3D_NORMALS_EXT: {
        XrSpatialComponentTypeEXT temp = components[end - 1];
        components[end - 1] = components[i];
        components[i] = temp;
        optionalComponentCount++;
        end--;
        i--;
        break;
      }
      // Ignored (skip)
      default: break;
    }
  }

  // Shift the optional components so they are contiguous with the guaranteed components
  if (optionalComponentCount > 0) {
    memmove(components + guaranteedComponentCount, components + end, optionalComponentCount * sizeof(*components));
  }

  scanner->componentCount = guaranteedComponentCount;
  scanner->optionalComponentCount = optionalComponentCount;
  scanner->totalComponentCount = guaranteedComponentCount + optionalComponentCount;
  scanner->components = components;
  scanner->optionalComponents = components + guaranteedComponentCount;

  header->enabledComponentCount = scanner->totalComponentCount;
  header->enabledComponents = components;

  // Spatial Context
  XrSpatialContextCreateInfoEXT createInfo = {
    .type = XR_TYPE_SPATIAL_CONTEXT_CREATE_INFO_EXT,
    .capabilityConfigCount = 1,
    .capabilityConfigs = (const XrSpatialCapabilityConfigurationBaseHeaderEXT*[1]) { header }
  };

  // Persistence Context
  XrSpatialContextPersistenceConfigEXT persistenceConfig = {
    .type = XR_TYPE_SPATIAL_CONTEXT_PERSISTENCE_CONFIG_EXT,
    .persistenceContextCount = 1,
    .persistenceContexts = &scanner->storage
  };

  if (scanner->storage) {
    // Enable the PERSISTENCE component on the scanner, but keep the scanner's component count the
    // same, since PERSISTENCE is only needed for the initial scan that loads anchors from storage,
    // not for other scans/updates.
    components[header->enabledComponentCount++] = XR_SPATIAL_COMPONENT_TYPE_PERSISTENCE_EXT;
    persistenceConfig.next = createInfo.next;
    createInfo.next = &persistenceConfig;
  }

  XR(xrCreateSpatialContextAsyncEXT(state.session, &createInfo, future), "xrCreateSpatialContextAsyncEXT");
  return true;
}

// Called when the persistence context is ready, creates the spatial context
static bool onPersistenceContextCreated(XrFutureEXT future, void* context, bool* chained) {
  Scanner* scanner = context;

  XrCreateSpatialPersistenceContextCompletionEXT completion = { .type = XR_TYPE_CREATE_SPATIAL_PERSISTENCE_CONTEXT_COMPLETION_EXT };
  XR(xrCreateSpatialPersistenceContextCompleteEXT(state.session, future, &completion), "xrCreateSpatialPersistenceContextCompleteEXT");
  XR(completion.futureResult, "xrCreateSpatialPersistenceContextAsyncEXT future");
  scanner->storage = completion.persistenceContext;

  if (!createSpatialContext(scanner, &scanner->future.handle)) {
    return false;
  }

  initFuture(&scanner->future, scanner->future.handle, onSpatialContextCreated, releaseScanner, scanner);
  *chained = true;
  return true;
}

// Called when the image database is ready, creates the spatial context
static bool onImageDatabaseCreated(XrFutureEXT future, void* context, bool* chained) {
  Scanner* scanner = context;

  XrCreateSpatialImageTrackingDatabaseCompletionEXT completion = { .type = XR_TYPE_CREATE_SPATIAL_IMAGE_TRACKING_DATABASE_COMPLETION_EXT };
  XR(xrCreateSpatialImageTrackingDatabaseCompleteEXT(state.session, future, &completion), "xrCreateSpatialImageTrackingDatabaseCompleteEXT");
  XR(completion.futureResult, "xrCreateSpatialImageTrackingDatabaseAsyncEXT future");
  scanner->imageDatabase = completion.database;

  // If the future fails, the whole scanner is destroyed, which also releases the images
  for (uint32_t i = 0; i < scanner->info.imageCount; i++) {
    lovrRelease(scanner->info.images[i].image, lovrImageDestroy);
    scanner->info.images[i].image = NULL;
  }

  if (!createSpatialContext(scanner, &scanner->future.handle)) {
    return false;
  }

  initFuture(&scanner->future, scanner->future.handle, onSpatialContextCreated, releaseScanner, scanner);
  *chained = true;
  return true;
}

Future* lovrScannerCreate(ScannerInfo* info) {
  lovrAssert(state.session, "A headset session must be active to create a Scanner");
  lovrCheck(lovrHeadsetIsScannerSupported(info->type), "This scanner type is not supported");
  lovrCheck(info->type != SCANNER_IMAGE || info->imageCount > 0, "Image Scanner must have at least one image");

  Scanner* scanner = lovrCalloc(sizeof(Scanner));
  scanner->ref = 1;
  scanner->info = *info;
  map_init(&scanner->anchorLookup, 0);
  scanner->next = state.scanners;
  state.scanners = scanner;

  if (info->type == SCANNER_POINT && info->storage && state.extensions.anchorLoading) {
    XrSpatialPersistenceContextCreateInfoEXT contextInfo = {
      .type = XR_TYPE_SPATIAL_PERSISTENCE_CONTEXT_CREATE_INFO_EXT,
      .scope = XR_SPATIAL_PERSISTENCE_SCOPE_LOCAL_ANCHORS_EXT
    };

    XrFutureEXT future;
    XRG(xrCreateSpatialPersistenceContextAsyncEXT(state.session, &contextInfo, &future), "xrCreateSpatialPersistenceContextAsyncEXT", fail);
    initFuture(&scanner->future, future, onPersistenceContextCreated, releaseScanner, scanner);
  } else if (info->type == SCANNER_IMAGE) {
    scanner->referenceImages = lovrMalloc(info->imageCount * sizeof(XrSpatialReferenceImageEXT));
    scanner->planes = lovrMalloc(info->imageCount * 4 * sizeof(XrSpatialReferenceImagePlaneEXT));
    scanner->info.images = lovrCalloc(info->imageCount * sizeof(ReferenceImage));

    for (uint32_t i = 0; i < info->imageCount; i++) {
      Image* image = info->images[i].image;
      uint32_t width = lovrImageGetWidth(image, 0);
      uint32_t height = lovrImageGetHeight(image, 0);
      uint8_t* pixels = lovrImageGetLayerData(image, 0, 0);
      lovrCheckGoto(fail, lovrImageGetFormat(image) == FORMAT_RGBA8, "Images must be rgba8");

      scanner->referenceImages[i] = (XrSpatialReferenceImageEXT) {
        .type = XR_TYPE_SPATIAL_REFERENCE_IMAGE_EXT,
        .width = width,
        .height = height,
        .format = XR_SPATIAL_REFERENCE_IMAGE_FORMAT_RGBA_8888_EXT,
        .planeCount = 4,
        .planes = scanner->planes + 4 * i
      };

      for (uint32_t p = 0; p < 4; p++) {
        scanner->planes[4 * i + p] = (XrSpatialReferenceImagePlaneEXT) {
          .bufferSize = width * height * 4 - p,
          .buffer = pixels + p,
          .rowStride = width * 4,
          .pixelStride = 4
        };
      }

      scanner->info.images[i].image = info->images[i].image;
      scanner->info.images[i].label = lovrStrdup(info->images[i].label);
      lovrRetain(image);
    }

    XrSpatialImageTrackingDatabaseCreateInfoEXT databaseInfo = {
      .type = XR_TYPE_SPATIAL_IMAGE_TRACKING_DATABASE_CREATE_INFO_EXT,
      .spatialReferenceImageCount = info->imageCount,
      .spatialReferenceImages = scanner->referenceImages
    };

    uint32_t featureCount;
    XrSpatialCapabilityEXT capability = XR_SPATIAL_CAPABILITY_IMAGE_TRACKING_EXT;
    XRG(xrEnumerateSpatialCapabilityFeaturesEXT(state.instance, state.system, capability, 0, &featureCount, NULL), "xrEnumerateSpatialCapabilityFeaturesEXT", fail);
    XrSpatialCapabilityFeatureEXT* features = lovrMalloc(featureCount * sizeof(XrSpatialCapabilityFeatureEXT));
    XRG(xrEnumerateSpatialCapabilityFeaturesEXT(state.instance, state.system, capability, featureCount, &featureCount, features), "xrEnumerateSpatialCapabilityFeaturesEXT", fail);

    XrSpatialImageStaticOptimizationEXT staticImages;
    XrSpatialImageSizeEXT imageSize;
    bool automaticSize = false;

    for (uint32_t i = 0; i < featureCount; i++) {
      switch (features[i]) {
        case XR_SPATIAL_CAPABILITY_FEATURE_IMAGE_TRACKING_STATIC_IMAGES_EXT:
          if (info->isStatic) {
            staticImages.type = XR_TYPE_SPATIAL_IMAGE_STATIC_OPTIMIZATION_EXT;
            staticImages.next = databaseInfo.next;
            staticImages.optimizeForStaticImage = true;
            databaseInfo.next = &staticImages;
          }
          break;
        case XR_SPATIAL_CAPABILITY_FEATURE_IMAGE_TRACKING_FIXED_SIZE_IMAGES_EXT:
          if (info->width > 0.f) {
            imageSize.type = XR_TYPE_SPATIAL_IMAGE_SIZE_EXT;
            imageSize.next = databaseInfo.next;
            imageSize.physicalWidth = info->width;
            databaseInfo.next = &imageSize;
          }
          break;
        case XR_SPATIAL_CAPABILITY_FEATURE_IMAGE_TRACKING_AUTOMATIC_SIZE_IMAGES_EXT:
          automaticSize = true;
          break;
        default: break;
      }
    }

    lovrFree(features);

    lovrAssertGoto(fail, automaticSize || info->width > 0.f, "This runtime requires a width to be provided in newScanner");

    XrFutureEXT future;
    XRG(xrCreateSpatialImageTrackingDatabaseAsyncEXT(state.session, &databaseInfo, &future), "xrCreateSpatialImageTrackingDatabaseAsyncEXT", fail);
    initFuture(&scanner->future, future, onImageDatabaseCreated, releaseScanner, scanner);
  } else {
    if (!createSpatialContext(scanner, &scanner->future.handle)) {
      goto fail;
    }

    initFuture(&scanner->future, scanner->future.handle, onSpatialContextCreated, releaseScanner, scanner);
  }

  return &scanner->future.inner;
fail:
  lovrScannerDestroy(scanner);
  return NULL;
}

Scanner* lovrScannerCreateComplete(Future* future) {
  return ((HeadsetFuture*) future)->context;
}

void lovrScannerDestroy(void* ref) {
  Scanner* scanner = ref;

  for (Scanner** list = &state.scanners; *list; list = &(*list)->next) {
    if (*list == scanner) {
      *list = scanner->next;
      break;
    }
  }

  for (uint32_t i = 0; i < scanner->entityCapacity; i++) {
    if (!scanner->anchors[i]) continue;
    Anchor* anchor = scanner->anchors[i];
    xrDestroySpatialEntityEXT(anchor->handle);
    anchor->handle = NULL;
    anchor->scanner = NULL;
    anchor->status = XR_SPATIAL_ENTITY_TRACKING_STATE_STOPPED_EXT;
    lovrRelease(scanner->anchors[i], lovrAnchorDestroy);
    scanner->anchors[i] = NULL;
  }

  map_free(&scanner->anchorLookup);

  if (scanner->handle) xrDestroySpatialContextEXT(scanner->handle);
  if (scanner->storage) xrDestroySpatialPersistenceContextEXT(scanner->storage);
  if (scanner->imageDatabase) xrDestroySpatialImageTrackingDatabaseEXT(scanner->imageDatabase);

  if (scanner->info.images) {
    for (uint32_t i = 0; i < scanner->info.imageCount; i++) {
      lovrRelease(scanner->info.images[i].image, lovrImageDestroy);
      lovrFree((char*) scanner->info.images[i].label);
    }
    lovrFree(scanner->info.images);
  }

  lovrFree(scanner->referenceImages);
  lovrFree(scanner->planes);
  lovrFree(scanner->components);
  lovrFree(scanner->anchors);
  lovrFree(scanner->entities);
  lovrFree(scanner->entityIds);
  lovrFree(scanner->entityStates);
  lovrFree(scanner->bounds2D);
  lovrFree(scanner->bounds3D);
  lovrFree(scanner->meshes);
  lovrFree(scanner->planeLabels);
  lovrFree(scanner->planeLabels2);
  lovrFree(scanner->markers);
  lovrFree(scanner->objectLabels);
  lovrFree(scanner->keyboardLabels);
  lovrFree(scanner->mouseLabels);
  lovrFree(scanner->anchorPoses);
  lovrFree(scanner->images);
  lovrFree(scanner->meshNormals);
  lovrFree(scanner);
}

ScannerType lovrScannerGetType(Scanner* scanner) {
  return scanner->info.type;
}

Future* lovrScannerScan(Scanner* scanner, bool background) {
  lovrCheck(scanner->handle, "Scanner has been destroyed");

  XrFutureEXT handle;
  XrSpatialDiscoverySnapshotCreateInfoEXT createInfo = { .type = XR_TYPE_SPATIAL_DISCOVERY_SNAPSHOT_CREATE_INFO_EXT };
  XR(xrCreateSpatialDiscoverySnapshotAsyncEXT(scanner->handle, &createInfo, &handle), "xrCreateSpatialDiscoverySnapshotAsyncEXT");

  HeadsetFuture* future;
  void (*finalizer)(HeadsetFuture*);

  if (background) {
    arr_expand(&state.futures, 1);
    future = &state.futures.data[state.futures.length++];
    finalizer = releaseScanner;
  } else {
    future = lovrCalloc(sizeof(HeadsetFuture));
    finalizer = releaseScannerAndFree;
  }

  initFuture(future, handle, onDiscoverySnapshotCreated, finalizer, scanner);
  lovrRetain(scanner);
  return &future->inner;
}

Anchor* lovrScannerGetAnchors(Scanner* scanner, Anchor* anchor) {
  if (scanner->handle) {
    for (uint32_t slot = anchor ? anchor->slot + 1 : 0; slot < scanner->entityCapacity; slot++) {
      if (scanner->anchors[slot] && lovrAnchorIsActive(scanner->anchors[slot])) {
        return scanner->anchors[slot];
      }
    }
  }
  return NULL;
}

static bool queryComponents(Scanner* scanner, XrSpatialSnapshotEXT snapshot, XrSpatialComponentTypeEXT* components, uint32_t componentCount) {
  XrSpatialComponentDataQueryConditionEXT condition = {
    .type = XR_TYPE_SPATIAL_COMPONENT_DATA_QUERY_CONDITION_EXT,
    .componentTypeCount = componentCount,
    .componentTypes = components
  };

  XrSpatialComponentDataQueryResultEXT data = {
    .type = XR_TYPE_SPATIAL_COMPONENT_DATA_QUERY_RESULT_EXT,
    .entityIdCapacityInput = scanner->idCapacity,
    .entityIds = scanner->entityIds,
    .entityStateCapacityInput = scanner->idCapacity,
    .entityStates = scanner->entityStates
  };

  XrSpatialComponentBounded2DListEXT bounds2D;
  XrSpatialComponentBounded3DListEXT bounds3D;
  XrSpatialComponentMesh3DListEXT mesh3D;
  XrSpatialComponentMesh2DListEXT mesh2D;
  XrSpatialComponentPlaneSemanticLabelListEXT planeLabels;
  XrSpatialComponentPlaneSemanticLabel2ListEXT planeLabels2;
  XrSpatialComponentMarkerListEXT markers;
  XrSpatialComponentObjectSemanticLabelListEXT objectLabels;
  XrSpatialComponentKeyboardSemanticLabelListEXT keyboardLabels;
  XrSpatialComponentMouseSemanticLabelListEXT mouseLabels;
  XrSpatialComponentAnchorListEXT anchors;
  XrSpatialComponentImage2DListEXT images;
  XrSpatialComponentMesh3DNormalsListEXT normals;

  for (uint32_t i = 0; i < componentCount; i++) {
    switch (components[i]) {
      case XR_SPATIAL_COMPONENT_TYPE_BOUNDED_2D_EXT:
        bounds2D.type = XR_TYPE_SPATIAL_COMPONENT_BOUNDED_2D_LIST_EXT;
        bounds2D.boundCount = scanner->entityCapacity;
        bounds2D.bounds = scanner->bounds2D;
        bounds2D.next = data.next;
        data.next = &bounds2D;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_BOUNDED_3D_EXT:
        bounds3D.type = XR_TYPE_SPATIAL_COMPONENT_BOUNDED_3D_LIST_EXT;
        bounds3D.boundCount = scanner->entityCapacity;
        bounds3D.bounds = scanner->bounds3D;
        bounds3D.next = data.next;
        data.next = &bounds3D;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_MESH_3D_EXT:
        mesh3D.type = XR_TYPE_SPATIAL_COMPONENT_MESH_3D_LIST_EXT;
        mesh3D.meshCount = scanner->entityCapacity;
        mesh3D.meshes = scanner->meshes;
        mesh3D.next = data.next;
        data.next = &mesh3D;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_MESH_2D_EXT:
        mesh2D.type = XR_TYPE_SPATIAL_COMPONENT_MESH_2D_LIST_EXT;
        mesh2D.meshCount = scanner->entityCapacity;
        mesh2D.meshes = scanner->meshes;
        mesh2D.next = data.next;
        data.next = &mesh2D;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_PLANE_SEMANTIC_LABEL_EXT:
        planeLabels.type = XR_TYPE_SPATIAL_COMPONENT_PLANE_SEMANTIC_LABEL_LIST_EXT;
        planeLabels.semanticLabelCount = scanner->entityCapacity;
        planeLabels.semanticLabels = scanner->planeLabels;
        planeLabels.next = data.next;
        data.next = &planeLabels;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_PLANE_SEMANTIC_LABEL2_EXT:
        planeLabels2.type = XR_TYPE_SPATIAL_COMPONENT_PLANE_SEMANTIC_LABEL2_LIST_EXT;
        planeLabels2.semanticLabelCount = scanner->entityCapacity;
        planeLabels2.semanticLabels = scanner->planeLabels2;
        planeLabels2.next = data.next;
        data.next = &planeLabels2;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_MARKER_EXT:
        markers.type = XR_TYPE_SPATIAL_COMPONENT_MARKER_LIST_EXT;
        markers.markerCount = scanner->entityCapacity;
        markers.markers = scanner->markers;
        markers.next = data.next;
        data.next = &markers;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_OBJECT_SEMANTIC_LABEL_EXT:
        objectLabels.type = XR_TYPE_SPATIAL_COMPONENT_OBJECT_SEMANTIC_LABEL_LIST_EXT;
        objectLabels.semanticLabelCount = scanner->entityCapacity;
        objectLabels.semanticLabels = scanner->objectLabels;
        objectLabels.next = data.next;
        data.next = &objectLabels;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_KEYBOARD_SEMANTIC_LABEL_EXT:
        keyboardLabels.type = XR_TYPE_SPATIAL_COMPONENT_KEYBOARD_SEMANTIC_LABEL_LIST_EXT;
        keyboardLabels.semanticLabelCount = scanner->entityCapacity;
        keyboardLabels.semanticLabels = scanner->keyboardLabels;
        keyboardLabels.next = data.next;
        data.next = &keyboardLabels;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_MOUSE_SEMANTIC_LABEL_EXT:
        mouseLabels.type = XR_TYPE_SPATIAL_COMPONENT_MOUSE_SEMANTIC_LABEL_LIST_EXT;
        mouseLabels.semanticLabelCount = scanner->entityCapacity;
        mouseLabels.semanticLabels = scanner->mouseLabels;
        mouseLabels.next = data.next;
        data.next = &mouseLabels;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_ANCHOR_EXT:
        anchors.type = XR_TYPE_SPATIAL_COMPONENT_ANCHOR_LIST_EXT;
        anchors.locationCount = scanner->entityCapacity;
        anchors.locations = scanner->anchorPoses;
        anchors.next = data.next;
        data.next = &anchors;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_IMAGE_2D_EXT:
        images.type = XR_TYPE_SPATIAL_COMPONENT_IMAGE_2D_LIST_EXT;
        images.imageCount = scanner->entityCapacity;
        images.images = scanner->images;
        images.next = data.next;
        data.next = &images;
        break;
      case XR_SPATIAL_COMPONENT_TYPE_MESH_3D_NORMALS_EXT:
        normals.type = XR_TYPE_SPATIAL_COMPONENT_MESH_3D_NORMALS_LIST_EXT;
        normals.meshNormalsCount = scanner->entityCapacity;
        normals.meshNormals = scanner->meshNormals;
        normals.next = data.next;
        data.next = &normals;
        break;
      default: break;
    }
  }

  XR(xrQuerySpatialComponentDataEXT(snapshot, &condition, &data), "xrQuerySpatialComponentDataEXT");

  for (uint32_t i = 0; i < data.entityIdCountOutput; i++) {
    uint64_t hash = hash64(&scanner->entityIds[i], sizeof(XrSpatialEntityIdEXT));
    uint64_t entry = map_get(&scanner->anchorLookup, hash);
    Anchor* anchor = (Anchor*) (uintptr_t) entry;
    if (entry == MAP_NIL) continue;

    // Remove STOPPED anchors
    if (data.entityStates[i] == XR_SPATIAL_ENTITY_TRACKING_STATE_STOPPED_EXT && anchor->status != data.entityStates[i]) {
      lovrEventPush((Event) { .type = EVENT_ANCHORLOST, .data.anchor.anchor = anchor });

      for (uint32_t j = 0; j < scanner->entityCount; j++) {
        if (scanner->entities[j] == anchor->handle) {
          scanner->entities[j] = scanner->entities[--scanner->entityCount];
          xrDestroySpatialEntityEXT(anchor->handle);
          anchor->handle = XR_NULL_HANDLE;
          break;
        }
      }

      map_set(&scanner->anchorLookup, hash64(&anchor->id, sizeof(anchor->id)), MAP_NIL);
      scanner->anchors[anchor->slot] = NULL;
      lovrRelease(anchor, lovrAnchorDestroy);
      continue;
    }

    anchor->status = data.entityStates[i];

    // Data is only valid if the entity is tracked
    if (anchor->status != XR_SPATIAL_ENTITY_TRACKING_STATE_TRACKING_EXT) {
      continue;
    }

    // It's unfortunate that we have to copy data to each anchor here,
    // but OpenXR doesn't return entities in a consistent order...
    for (uint32_t c = 0; c < componentCount; c++) {
      switch (components[c]) {
        case XR_SPATIAL_COMPONENT_TYPE_BOUNDED_2D_EXT:
          memcpy(anchor->position, &scanner->bounds2D[i].center.position.x, 3 * sizeof(float));
          memcpy(anchor->orientation, &scanner->bounds2D[i].center.orientation.x, 4 * sizeof(float));
          memcpy(anchor->dimensions, &scanner->bounds2D[i].extents, 2 * sizeof(float));
          break;
        case XR_SPATIAL_COMPONENT_TYPE_BOUNDED_3D_EXT:
          memcpy(anchor->position, &scanner->bounds3D[i].center.position.x, 3 * sizeof(float));
          memcpy(anchor->orientation, &scanner->bounds3D[i].center.orientation.x, 4 * sizeof(float));
          memcpy(anchor->dimensions, &scanner->bounds3D[i].extents, 3 * sizeof(float));
          break;
        case XR_SPATIAL_COMPONENT_TYPE_MESH_3D_EXT:
        case XR_SPATIAL_COMPONENT_TYPE_MESH_2D_EXT: {
          XrSpatialMeshDataEXT* mesh = &scanner->meshes[i];

          anchor->meshPose = mesh->origin;

          // Assuming the mesh only changes if the vertex buffer changes
          if (mesh->vertexBuffer.bufferId == anchor->vertexBuffer) {
            break;
          }

          anchor->vertexBuffer = mesh->vertexBuffer.bufferId;
          anchor->meshChanged = true;
          anchor->meshDirty = true;

          // Vertices

          XrSpatialBufferGetInfoEXT bufferInfo = {
            .type = XR_TYPE_SPATIAL_BUFFER_GET_INFO_EXT,
            .bufferId = mesh->vertexBuffer.bufferId
          };

          uint32_t count;
          uint32_t dimensions;
          if (mesh->vertexBuffer.bufferType == XR_SPATIAL_BUFFER_TYPE_VECTOR3F_EXT) {
            XR(xrGetSpatialBufferVector3fEXT(snapshot, &bufferInfo, 0, &count, NULL), "xrGetSpatialBufferVector3fEXT");
            dimensions = 3;
          } else if (mesh->vertexBuffer.bufferType == XR_SPATIAL_BUFFER_TYPE_VECTOR2F_EXT) {
            XR(xrGetSpatialBufferVector2fEXT(snapshot, &bufferInfo, 0, &count, NULL), "xrGetSpatialBufferVector2fEXT");
            dimensions = 2;
          } else {
            return lovrSetError("Invalid mesh buffer type");
          }

          if (count > anchor->vertexCount) {
            anchor->vertexCount = count;
            anchor->vertices = lovrRealloc(anchor->vertices, anchor->vertexCount * dimensions * sizeof(float));
          }

          if (mesh->vertexBuffer.bufferType == XR_SPATIAL_BUFFER_TYPE_VECTOR3F_EXT) {
            XR(xrGetSpatialBufferVector3fEXT(snapshot, &bufferInfo, anchor->vertexCount, &anchor->vertexCount, anchor->vertices), "xrGetSpatialBufferVector3fEXT");
          } else {
            XR(xrGetSpatialBufferVector2fEXT(snapshot, &bufferInfo, anchor->vertexCount, &anchor->vertexCount, anchor->vertices), "xrGetSpatialBufferVector2fEXT");
          }

          // Indices

          uint32_t indexSize;
          bufferInfo.bufferId = mesh->indexBuffer.bufferId;
          if (mesh->indexBuffer.bufferType == XR_SPATIAL_BUFFER_TYPE_UINT32_EXT) {
            XR(xrGetSpatialBufferUint32EXT(snapshot, &bufferInfo, 0, &count, NULL), "xrGetSpatialBufferUint32EXT");
            indexSize = 4;
          } else {
            XR(xrGetSpatialBufferUint16EXT(snapshot, &bufferInfo, 0, &count, NULL), "xrGetSpatialBufferUint16EXT");
            indexSize = 2;
          }

          if (count > anchor->indexCount) {
            anchor->indexCount = count;
            anchor->indices = lovrRealloc(anchor->indices, anchor->indexCount * indexSize);
          }

          if (mesh->indexBuffer.bufferType == XR_SPATIAL_BUFFER_TYPE_UINT32_EXT) {
            XR(xrGetSpatialBufferUint32EXT(snapshot, &bufferInfo, anchor->indexCount, &anchor->indexCount, anchor->indices), "xrGetSpatialBufferUint32EXT");
          } else {
            XR(xrGetSpatialBufferUint16EXT(snapshot, &bufferInfo, anchor->indexCount, &anchor->indexCount, anchor->indices), "xrGetSpatialBufferUint16EXT");
          }

          break;
        }
        case XR_SPATIAL_COMPONENT_TYPE_PLANE_SEMANTIC_LABEL_EXT:
          anchor->planeLabel = scanner->planeLabels[i];
          break;
        case XR_SPATIAL_COMPONENT_TYPE_PLANE_SEMANTIC_LABEL2_EXT:
          anchor->planeLabel2 = scanner->planeLabels2[i];
          break;
        case XR_SPATIAL_COMPONENT_TYPE_MARKER_EXT: {
          XrSpatialMarkerDataEXT* marker = &scanner->markers[i];

          if (anchor->label) {
            break; // TODO dynamic labels?
          }

          bool qr =
            marker->capability == XR_SPATIAL_CAPABILITY_MARKER_TRACKING_QR_CODE_EXT ||
            marker->capability == XR_SPATIAL_CAPABILITY_MARKER_TRACKING_MICRO_QR_CODE_EXT;

          if (!qr) {
            // This is just anchor->label = tostring(marker->markerId), too lazy to use snprintf
            anchor->label = lovrMalloc(16);
            char* s = anchor->label;
            uint32_t id = marker->markerId;
            do { *s++ = '0' + id % 10; } while (id /= 10);
            *s = '\0';
            s = anchor->label;
            anchor->labelLength = strlen(s);
            char c;
            for (uint32_t j = 0, k = anchor->labelLength - 1; j < k; j++, k--) {
              c = s[j];
              s[j] = s[k];
              s[k] = c;
            }
            break;
          }

          XrSpatialBufferGetInfoEXT bufferInfo = {
            .type = XR_TYPE_SPATIAL_BUFFER_GET_INFO_EXT,
            .bufferId = marker->data.bufferId
          };

          uint32_t size;
          XrResult result;
          if (marker->data.bufferType == XR_SPATIAL_BUFFER_TYPE_STRING_EXT) {
            XR(xrGetSpatialBufferStringEXT(snapshot, &bufferInfo, 0, &size, NULL), "xrGetSpatialBufferStringEXT");
            if (size == 0) break;
            anchor->label = lovrMalloc(size);
            result = xrGetSpatialBufferStringEXT(snapshot, &bufferInfo, size, &size, anchor->label);
            anchor->labelLength = size - 1;
          } else if (marker->data.bufferType == XR_SPATIAL_BUFFER_TYPE_UINT8_EXT) {
            XR(xrGetSpatialBufferUint8EXT(snapshot, &bufferInfo, 0, &size, NULL), "xrGetSpatialBufferUint8EXT");
            anchor->label = lovrMalloc(size);
            result = xrGetSpatialBufferUint8EXT(snapshot, &bufferInfo, size, &size, (uint8_t*) anchor->label);
            anchor->labelLength = size;
          } else {
            break;
          }

          if (XR_FAILED(result)) {
            xrthrow(result, "xrGetSpatialBuffer*EXT");
            lovrFree(anchor->label);
            anchor->label = NULL;
            return false;
          }

          break;
        }
        case XR_SPATIAL_COMPONENT_TYPE_OBJECT_SEMANTIC_LABEL_EXT:
          anchor->objectLabel = scanner->objectLabels[i];
          break;
        case XR_SPATIAL_COMPONENT_TYPE_KEYBOARD_SEMANTIC_LABEL_EXT:
          anchor->keyboardLabel = scanner->keyboardLabels[i];
          break;
        case XR_SPATIAL_COMPONENT_TYPE_MOUSE_SEMANTIC_LABEL_EXT:
          anchor->mouseLabel = scanner->mouseLabels[i];
          break;
        case XR_SPATIAL_COMPONENT_TYPE_ANCHOR_EXT:
          memcpy(anchor->position, &scanner->anchorPoses[i].position.x, 3 * sizeof(float));
          memcpy(anchor->orientation, &scanner->anchorPoses[i].orientation.x, 4 * sizeof(float));
          break;
        case XR_SPATIAL_COMPONENT_TYPE_IMAGE_2D_EXT:
          anchor->label = (char*) scanner->info.images[scanner->images[i].referenceImageIndex].label;
          anchor->labelLength = strlen(anchor->label);
          break;
        case XR_SPATIAL_COMPONENT_TYPE_MESH_3D_NORMALS_EXT: {
          XrSpatialBufferEXT* buffer = &scanner->meshNormals[i];

          if (buffer->bufferId == anchor->normalBuffer) {
            break;
          }

          anchor->normalBuffer = buffer->bufferId;
          anchor->meshChanged = true;
          anchor->meshDirty = true;

          XrSpatialBufferGetInfoEXT bufferInfo = {
            .type = XR_TYPE_SPATIAL_BUFFER_GET_INFO_EXT,
            .bufferId = buffer->bufferId
          };

          uint32_t count;
          XR(xrGetSpatialBufferVector3fEXT(snapshot, &bufferInfo, 0, &count, NULL), "xrGetSpatialBufferVector3fEXT");

          if (count > anchor->normalCount) {
            anchor->normalCount = count;
            anchor->normals = lovrRealloc(anchor->normals, anchor->normalCount * 3 * sizeof(float));
          }

          XR(xrGetSpatialBufferVector3fEXT(snapshot, &bufferInfo, anchor->normalCount, &anchor->normalCount, anchor->normals), "xrGetSpatialBufferVector3fEXT");
          break;
        }
        default:break;
      }
    }
  }

  return true;
}

bool lovrScannerUpdate(Scanner* scanner) {
  if (!scanner->handle || scanner->entityCount == 0) {
    return true;
  }

  XrSpatialSnapshotEXT snapshot;

  XrSpatialUpdateSnapshotCreateInfoEXT info = {
    .type = XR_TYPE_SPATIAL_UPDATE_SNAPSHOT_CREATE_INFO_EXT,
    .entityCount = scanner->entityCount,
    .entities = scanner->entities,
    .baseSpace = state.origin,
    .time = state.frameState.predictedDisplayTime
  };

  XR(xrCreateSpatialUpdateSnapshotEXT(scanner->handle, &info, &snapshot), "xrCreateSpatialUpdateSnapshotEXT");

  if (scanner->idCapacity < scanner->entityCount) {
    scanner->idCapacity = scanner->entityCount;
    scanner->entityIds = lovrRealloc(scanner->entityIds, scanner->idCapacity * sizeof(XrSpatialEntityIdEXT));
  }

  for (uint32_t i = 0; i < scanner->entityCapacity; i++) {
    if (scanner->anchors[i]) {
      scanner->anchors[i]->meshChanged = false;
    }
  }

  if (!queryComponents(scanner, snapshot, scanner->components, scanner->componentCount)) {
    xrDestroySpatialSnapshotEXT(snapshot);
    return false;
  }

  for (uint32_t i = 0; i < scanner->optionalComponentCount; i++) {
    if (!queryComponents(scanner, snapshot, scanner->optionalComponents + i, 1)) {
      xrDestroySpatialSnapshotEXT(snapshot);
      return false;
    }
  }

  xrDestroySpatialSnapshotEXT(snapshot);
  return true;
}

// Anchor

PointAnchor* lovrPointAnchorCreate(Scanner* scanner, float* position, float* orientation) {
  lovrAssert(state.session, "A headset session must be active to create an Anchor");
  lovrCheck(scanner->info.type == SCANNER_POINT, "Invalid scanner type (only point scanners can create anchors)");

  XrSpatialAnchorCreateInfoEXT info = {
    .type = XR_TYPE_SPATIAL_ANCHOR_CREATE_INFO_EXT,
    .baseSpace = state.origin,
    .time = state.frameState.predictedDisplayTime,
    .pose.position = { position[0], position[1], position[2] },
    .pose.orientation = { orientation[0], orientation[1], orientation[2], orientation[3] }
  };

  XrSpatialEntityIdEXT id;
  XrSpatialEntityEXT handle;
  XR(xrCreateSpatialAnchorEXT(scanner->handle, &info, &id, &handle), "xrCreateSpatialAnchorEXT");
  return lovrScannerAddAnchor(scanner, scanner->entityCount, id, handle);
}

void lovrAnchorDestroy(void* ref) {
  Anchor* anchor = ref;
  // Anchors are only destroyed if their Scanner is destroyed or they reach the STOPPED state, and
  // both of those already clean up the Anchor appropriately.
  lovrRelease(anchor->mesh, lovrMeshDestroy);
  lovrFree(anchor->vertices);
  lovrFree(anchor->normals);
  lovrFree(anchor->indices);
  lovrFree(anchor->label);
  lovrFree(anchor);
}

bool lovrAnchorIsActive(Anchor* anchor) {
  return anchor->status != XR_SPATIAL_ENTITY_TRACKING_STATE_STOPPED_EXT;
}

bool lovrAnchorIsTracked(Anchor* anchor) {
  return anchor->status == XR_SPATIAL_ENTITY_TRACKING_STATE_TRACKING_EXT;
}

AnchorType lovrAnchorGetType(Anchor* anchor) {
  return anchor->type;
}

void lovrAnchorGetPosition(Anchor* anchor, float* position) {
  vec3_init(position, anchor->position);
}

void lovrAnchorGetOrientation(Anchor* anchor, float* orientation) {
  quat_init(orientation, anchor->orientation);
}

int lovrAnchorGetDimensions(Anchor* anchor, float* dimensions) {
  vec3_init(dimensions, anchor->dimensions);
  return anchor->type == ANCHOR_OBJECT || anchor->type == ANCHOR_MESH ? 3 : 2;
}

const char* lovrAnchorGetLabel(Anchor* anchor, size_t* length) {
  const char* label;

  switch (anchor->type) {
    case ANCHOR_POINT:
      if (anchor->label) {
        *length = anchor->labelLength;
        return anchor->label;
      } else {
        *length = 0;
        return NULL;
      }
      break;
    case ANCHOR_PLANE:
      switch (anchor->planeLabel2) {
        case XR_SPATIAL_PLANE_SEMANTIC_LABEL2_FLOOR_EXT: label = "floor"; break;
        case XR_SPATIAL_PLANE_SEMANTIC_LABEL2_WALL_EXT: label = "wall"; break;
        case XR_SPATIAL_PLANE_SEMANTIC_LABEL2_CEILING_EXT: label = "ceiling"; break;
        case XR_SPATIAL_PLANE_SEMANTIC_LABEL2_TABLE_EXT: label = "table"; break;
        case XR_SPATIAL_PLANE_SEMANTIC_LABEL2_DOOR_EXT: label = "door"; break;
        case XR_SPATIAL_PLANE_SEMANTIC_LABEL2_WINDOW_EXT: label = "window"; break;
        default: break;
      }
      switch (anchor->planeLabel) {
        case XR_SPATIAL_PLANE_SEMANTIC_LABEL_FLOOR_EXT: label = "floor"; break;
        case XR_SPATIAL_PLANE_SEMANTIC_LABEL_WALL_EXT: label = "wall"; break;
        case XR_SPATIAL_PLANE_SEMANTIC_LABEL_CEILING_EXT: label = "ceiling"; break;
        case XR_SPATIAL_PLANE_SEMANTIC_LABEL_TABLE_EXT: label = "table"; break;
        default: break;
      }
      *length = 0;
      return NULL;
    case ANCHOR_MARKER:
      *length = anchor->labelLength;
      return anchor->label;
    case ANCHOR_IMAGE:
      *length = anchor->labelLength;
      return anchor->label;
    case ANCHOR_OBJECT:
      if (anchor->keyboardLabel == XR_SPATIAL_KEYBOARD_SEMANTIC_LABEL_KEYBOARD_EXT) {
        label = "keyboard";
      } else if (anchor->mouseLabel == XR_SPATIAL_MOUSE_SEMANTIC_LABEL_MOUSE_EXT) {
        label = "mouse";
      } else {
        switch (anchor->objectLabel) {
          case XR_SPATIAL_OBJECT_SEMANTIC_LABEL_SOFA_EXT: label = "couch"; break;
          case XR_SPATIAL_OBJECT_SEMANTIC_LABEL_BED_EXT: label = "bed"; break;
          case XR_SPATIAL_OBJECT_SEMANTIC_LABEL_CHAIR_EXT: label = "chair"; break;
          case XR_SPATIAL_OBJECT_SEMANTIC_LABEL_TABLE_EXT: label = "table"; break;
          case XR_SPATIAL_OBJECT_SEMANTIC_LABEL_LAMP_EXT: label = "lamp"; break;
          case XR_SPATIAL_OBJECT_SEMANTIC_LABEL_PLANT_EXT: label = "plant"; break;
          case XR_SPATIAL_OBJECT_SEMANTIC_LABEL_DISPLAY_SCREEN_EXT: label = "screen"; break;
          case XR_SPATIAL_OBJECT_SEMANTIC_LABEL_WALL_ART_EXT: label = "art"; break;
          case XR_SPATIAL_OBJECT_SEMANTIC_LABEL_CABINET_EXT: label = "cabinet"; break;
          default: return *length = 0, NULL;
        }
      }
      break;
    default:
      *length = 0;
      return NULL;
  }

  *length = strlen(label);
  return label;
}

bool lovrAnchorDidMeshChange(Anchor* anchor) {
  return anchor->meshChanged;
}

Mesh* lovrAnchorGetMesh(Anchor* anchor) {
  if (anchor->meshDirty) {
    void* data = NULL;

    if (!anchor->mesh || anchor->vertexCount > lovrMeshGetVertexFormat(anchor->mesh)->length) {
      DataField format[3];

      if (anchor->type == ANCHOR_PLANE) {
        format[0] = (DataField) { .length = anchor->vertexCount, .stride = 20, .fields = &format[1], .fieldCount = 2 };
        format[1] = (DataField) { .name = "VertexPosition", .type = TYPE_F32x2, .offset = 0 };
        format[2] = (DataField) { .name = "VertexNormal", .type = TYPE_F32x3, .offset = 8 };
      } else {
        format[0] = (DataField) { .length = anchor->vertexCount, .stride = 24, .fields = &format[1], .fieldCount = 2 };
        format[1] = (DataField) { .name = "VertexPosition", .type = TYPE_F32x3, .offset = 0 };
        format[2] = (DataField) { .name = "VertexNormal", .type = TYPE_F32x3, .offset = 12 };
      }

      MeshInfo info = {
        .vertexFormat = format,
        .storage = MESH_GPU
      };

      Mesh* mesh = lovrMeshCreate(&info, &data);
      if (!mesh) return NULL;

      lovrMeshSetMaterial(mesh, anchor->mesh ? lovrMeshGetMaterial(anchor->mesh) : NULL);
      lovrRelease(anchor->mesh, lovrMeshDestroy);
      anchor->mesh = mesh;
    } else {
      data = lovrMeshSetVertices(anchor->mesh, 0, anchor->vertexCount);
    }

    if (!data) {
      return NULL;
    }

    float* dst = data;
    float* src = anchor->vertices;

    if (anchor->type == ANCHOR_PLANE) {
      for (uint32_t i = 0; i < anchor->vertexCount; i++) {
        dst[5 * i + 0] = src[2 * i + 0];
        dst[5 * i + 1] = src[2 * i + 1];
        dst[5 * i + 2] = 0.f;
        dst[5 * i + 3] = 0.f;
        dst[5 * i + 4] = 1.f;
      }
    } else {
      for (uint32_t i = 0; i < anchor->vertexCount; i++) {
        dst[6 * i + 0] = src[3 * i + 0];
        dst[6 * i + 1] = src[3 * i + 1];
        dst[6 * i + 2] = src[3 * i + 2];
        float* normal = dst + 6 * i + 3;
        if (anchor->normals) {
          memcpy(normal, (float*) anchor->normals + 3 * i, 3 * sizeof(float));
        } else {
          vec3_set(normal, 0.f, 0.f, 0.f);
        }
      }
    }

    lovrBufferFlush(lovrMeshGetVertexBuffer(anchor->mesh));

    DataType indexType = anchor->type == ANCHOR_PLANE ? TYPE_U16 : TYPE_U32;
    void* indices = lovrMeshSetIndices(anchor->mesh, anchor->indexCount, indexType);

    if (!indices) {
      return NULL;
    }

    uint32_t indexSize = indexType == TYPE_U16 ? 2 : 4;
    memcpy(indices, anchor->indices, anchor->indexCount * indexSize);
    lovrBufferFlush(lovrMeshGetIndexBuffer(anchor->mesh));

    lovrMeshSetDrawRange(anchor->mesh, 0, anchor->indexCount);
    anchor->meshDirty = false;
  }

  return anchor->mesh;
}

void lovrAnchorGetMeshPose(Anchor* anchor, float* position, float* orientation) {
  vec3_init(position, &anchor->meshPose.position.x);
  quat_init(orientation, &anchor->meshPose.orientation.x);
}

float* lovrAnchorGetVertices(Anchor* anchor, uint32_t* count, float** normals) {
  *count = anchor->vertexCount;
  if (normals) *normals = anchor->normals;
  return anchor->vertices;
}

void* lovrAnchorGetIndices(Anchor* anchor, uint32_t* count) {
  *count = anchor->indexCount;
  return anchor->indices;
}

static void freeAnchorFuture(HeadsetFuture* future) {
  Anchor* anchor = future->context;
  lovrRelease(anchor->scanner, lovrScannerDestroy);
  lovrRelease(anchor, lovrAnchorDestroy);
  lovrFree(future);
}

static bool onAnchorSaved(XrFutureEXT future, void* context, bool* chained) {
  Anchor* anchor = context;
  lovrAssert(anchor->scanner, "Scanner was destroyed");
  XrPersistSpatialEntityCompletionEXT completion = { .type = XR_TYPE_PERSIST_SPATIAL_ENTITY_COMPLETION_EXT };
  XR(xrPersistSpatialEntityCompleteEXT(anchor->scanner->storage, future, &completion), "xrPersistSpatialEntityCompleteEXT");
  XR(completion.futureResult, "xrPersistSpatialEntityAsyncEXT future");

  if (completion.persistResult == XR_SPATIAL_PERSISTENCE_CONTEXT_RESULT_ENTITY_NOT_TRACKING_EXT) {
    return lovrSetError("not tracking");
  } else if (completion.persistResult < 0) {
    return lovrSetError("unknown error");
  }

  anchor->uuid = completion.persistUuid;
  anchor->saved = true;

  if (!anchor->label) {
    anchor->labelLength = 32;
    anchor->label = lovrMalloc(anchor->labelLength);
  }

  size_t cursor = 0;
  for (size_t i = 0; i < anchor->labelLength; i++) {
    uint8_t byte = anchor->uuid.data[i];
    for (int j = 0; j < 2; j++) {
      uint8_t nibble = j == 0 ? (byte >> 4) & 0xf : byte & 0xf;
      if (nibble >= 0xa) {
        anchor->label[cursor++] = 'a' + (nibble - 0xa);
      } else {
        anchor->label[cursor++] = '0' + nibble;
      }
    }
  }

  return true;
}

Future* lovrPointAnchorSave(PointAnchor* anchor) {
  lovrCheck(anchor->scanner && anchor->scanner->storage, "Scanner must be created with 'storage' flag to save anchors");

  XrSpatialEntityPersistInfoEXT info = {
    .type = XR_TYPE_SPATIAL_ENTITY_PERSIST_INFO_EXT,
    .spatialContext = anchor->scanner->handle,
    .spatialEntityId = anchor->id
  };

  XrFutureEXT handle;
  XR(xrPersistSpatialEntityAsyncEXT(anchor->scanner->storage, &info, &handle), "xrPersistSpatialEntityAsyncEXT");

  HeadsetFuture* future = lovrMalloc(sizeof(HeadsetFuture));
  initFuture(future, handle, onAnchorSaved, freeAnchorFuture, anchor);
  lovrRetain(anchor->scanner);
  lovrRetain(anchor);
  return &future->inner;
}

static bool onAnchorDeleted(XrFutureEXT future, void* context, bool* chained) {
  Anchor* anchor = context;
  lovrAssert(anchor->scanner, "Scanner was destroyed");
  XrUnpersistSpatialEntityCompletionEXT completion = { .type = XR_TYPE_UNPERSIST_SPATIAL_ENTITY_COMPLETION_EXT };
  XR(xrUnpersistSpatialEntityCompleteEXT(anchor->scanner->storage, future, &completion), "xrUnpersistSpatialEntityCompleteEXT");
  XR(completion.futureResult, "xrUnpersistSpatialEntityAsyncEXT future");

  if (completion.unpersistResult == XR_SPATIAL_PERSISTENCE_CONTEXT_RESULT_PERSIST_UUID_NOT_FOUND_EXT) {
    return lovrSetError("not found");
  } else if (completion.unpersistResult < 0) {
    return lovrSetError("unknown error");
  }

  anchor->saved = false;
  lovrFree(anchor->label);
  anchor->label = NULL;
  return true;
}

Future* lovrPointAnchorDelete(PointAnchor* anchor) {
  lovrCheck(anchor->scanner && anchor->scanner->storage, "Scanner must be created with 'storage' flag to delete anchors");
  lovrCheck(anchor->saved, "not saved");

  XrSpatialEntityUnpersistInfoEXT info = {
    .type = XR_TYPE_SPATIAL_ENTITY_UNPERSIST_INFO_EXT,
    .persistUuid = anchor->uuid
  };

  XrFutureEXT handle;
  XR(xrUnpersistSpatialEntityAsyncEXT(anchor->scanner->storage, &info, &handle), "xrUnpersistSpatialEntityAsyncEXT");

  HeadsetFuture* future = lovrMalloc(sizeof(HeadsetFuture));
  initFuture(future, handle, onAnchorDeleted, freeAnchorFuture, anchor);
  lovrRetain(anchor->scanner);
  lovrRetain(anchor);
  return &future->inner;
}

// Layer

Layer* lovrLayerCreate(const LayerInfo* info) {
  lovrAssert(state.session, "A headset session must be active to create a Layer");

  Layer* layer = lovrCalloc(sizeof(Layer));
  layer->ref = 1;
  layer->info = *info;
  layer->origin = ~0u;

  uint32_t flags = (info->stereo ? STEREO : 0) | (info->immutable ? STATIC : 0);

  if (!lovrSwapchainInit(&layer->swapchain, info->width, info->height, flags)) {
    lovrLayerDestroy(layer);
    return NULL;
  }

  layer->quad = (XrCompositionLayerQuad) {
    .type = XR_TYPE_COMPOSITION_LAYER_QUAD,
    .layerFlags = info->transparent ? XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT : 0,
    .eyeVisibility = info->stereo ? XR_EYE_VISIBILITY_LEFT : XR_EYE_VISIBILITY_BOTH,
    .subImage = { layer->swapchain.handle, { { 0, 0 }, { info->width, info->height } }, 0 },
    .pose.orientation.w = 1.f,
    .size = { 1.f, 1.f }
  };

  if (state.extensions.layerColor) {
    layer->color.type = XR_TYPE_COMPOSITION_LAYER_COLOR_SCALE_BIAS_KHR;
    layer->color.next = layer->header.next;
    layer->color.colorScale.r = 1.f;
    layer->color.colorScale.g = 1.f;
    layer->color.colorScale.b = 1.f;
    layer->color.colorScale.a = 1.f;
    layer->header.next = &layer->color;
  }

  if (state.extensions.layerDepthTest) {
    layer->depthTest.type = XR_TYPE_COMPOSITION_LAYER_DEPTH_TEST_FB;
    layer->depthTest.next = layer->header.next;
    layer->depthTest.depthMask = XR_TRUE;
    layer->depthTest.compareOp = XR_COMPARE_OP_LESS_OR_EQUAL_FB;
    layer->header.next = &layer->depthTest;
  }

  if (info->filter && state.extensions.layerSettings && state.extensions.layerAutoFilter) {
    layer->settings.type = XR_TYPE_COMPOSITION_LAYER_SETTINGS_FB;
    layer->settings.next = layer->header.next;
    layer->settings.layerFlags |= XR_COMPOSITION_LAYER_SETTINGS_NORMAL_SUPER_SAMPLING_BIT_FB;
    layer->settings.layerFlags |= XR_COMPOSITION_LAYER_SETTINGS_QUALITY_SUPER_SAMPLING_BIT_FB;
    layer->settings.layerFlags |= XR_COMPOSITION_LAYER_SETTINGS_NORMAL_SHARPENING_BIT_FB;
    layer->settings.layerFlags |= XR_COMPOSITION_LAYER_SETTINGS_QUALITY_SHARPENING_BIT_FB;
    layer->settings.layerFlags |= XR_COMPOSITION_LAYER_SETTINGS_AUTO_LAYER_FILTER_BIT_META;
    layer->header.next = &layer->settings;
  }

  // Avoid submission of un-acquired swapchain
  if (!lovrSwapchainAcquire(&layer->swapchain)) {
    lovrLayerDestroy(layer);
    return NULL;
  }

  return layer;
}

void lovrLayerDestroy(void* ref) {
  Layer* layer = ref;
  lovrSwapchainDestroy(&layer->swapchain);
  lovrRelease(layer->pass, lovrPassDestroy);
  lovrFree(layer);
}

Device lovrLayerGetOrigin(Layer* layer) {
  return layer->origin;
}

void lovrLayerSetOrigin(Layer* layer, Device device) {
  layer->origin = device;
}

void lovrLayerGetPose(Layer* layer, float* position, float* orientation) {
  if (layer->curve == 0.f) {
    memcpy(position, &layer->quad.pose.position.x, 3 * sizeof(float));
    memcpy(orientation, &layer->quad.pose.orientation.x, 4 * sizeof(float));
  } else {
    memcpy(position, &layer->cylinder.pose.position, 3 * sizeof(float));
    memcpy(orientation, &layer->cylinder.pose.orientation.x, 4 * sizeof(float));
    float direction[3] = { 0.f, 0.f, -1.f };
    quat_rotate(orientation, direction);
    vec3_scale(direction, layer->cylinder.radius);
    vec3_add(position, direction);
  }
}

void lovrLayerSetPose(Layer* layer, float* position, float* orientation) {
  if (layer->curve == 0.f) {
    memcpy(&layer->quad.pose.position.x, position, 3 * sizeof(float));
    memcpy(&layer->quad.pose.orientation.x, orientation, 4 * sizeof(float));
  } else {
    memcpy(&layer->cylinder.pose.position.x, position, 3 * sizeof(float));
    memcpy(&layer->cylinder.pose.orientation.x, orientation, 4 * sizeof(float));
    float direction[3] = { 0.f, 0.f, 1.f };
    quat_rotate(orientation, direction);
    vec3_scale(direction, layer->cylinder.radius);
    vec3_add(&layer->cylinder.pose.position.x, direction);
  }
}

void lovrLayerGetDimensions(Layer* layer, float* width, float* height) {
  if (layer->curve == 0.f) {
    *width = layer->quad.size.width;
    *height = layer->quad.size.height;
  } else {
    *width = layer->cylinder.radius * layer->cylinder.centralAngle;
    *height = layer->cylinder.radius * layer->cylinder.centralAngle / layer->cylinder.aspectRatio;
  }
}

void lovrLayerSetDimensions(Layer* layer, float width, float height) {
  if (layer->curve == 0.f) {
    layer->quad.size.width = width;
    layer->quad.size.height = height;
  } else {
    layer->cylinder.centralAngle = width / layer->cylinder.radius;
    layer->cylinder.aspectRatio = width / height;
  }
}

float lovrLayerGetCurve(Layer* layer) {
  return layer->curve;
}

bool lovrLayerSetCurve(Layer* layer, float curve) {
  if (!state.extensions.layerCurve) return true;
  if (curve < 1e-3) curve = 0.f;

  XrPosef quadPose;
  lovrLayerGetPose(layer, &quadPose.position.x, &quadPose.orientation.x);

  float width, height;
  lovrLayerGetDimensions(layer, &width, &height);

  bool wasCylinder = layer->curve > 0.f;
  layer->curve = curve;

  if (curve > 0.f) {
    if (!wasCylinder) {
      layer->cylinder = (XrCompositionLayerCylinderKHR) {
        .type = XR_TYPE_COMPOSITION_LAYER_CYLINDER_KHR,
        .layerFlags = layer->quad.layerFlags,
        .eyeVisibility = layer->quad.eyeVisibility,
        .subImage = layer->quad.subImage,
        .aspectRatio = width / height
      };
    }

    float minRadius = width / (2.f * (float) M_PI);
    layer->cylinder.radius = MAX(1.f / curve, minRadius);
    layer->cylinder.centralAngle = width / layer->cylinder.radius;
    lovrLayerSetPose(layer, &quadPose.position.x, &quadPose.orientation.x);
  } else if (wasCylinder) {
    layer->quad = (XrCompositionLayerQuad) {
      .type = XR_TYPE_COMPOSITION_LAYER_QUAD,
      .layerFlags = layer->cylinder.layerFlags,
      .eyeVisibility = layer->cylinder.eyeVisibility,
      .subImage = layer->cylinder.subImage,
      .pose = quadPose,
      .size.width = layer->cylinder.radius * layer->cylinder.centralAngle,
      .size.height = layer->cylinder.radius * layer->cylinder.centralAngle / layer->cylinder.aspectRatio
    };
  }

  return true;
}

void lovrLayerGetColor(Layer* layer, float color[4]) {
  color[0] = lovrMathLinearToGamma(layer->color.colorScale.r);
  color[1] = lovrMathLinearToGamma(layer->color.colorScale.g);
  color[2] = lovrMathLinearToGamma(layer->color.colorScale.b);
  color[3] = layer->color.colorScale.a;
}

void lovrLayerSetColor(Layer* layer, float color[4]) {
  layer->color.colorScale.r = lovrMathGammaToLinear(color[0]);
  layer->color.colorScale.g = lovrMathGammaToLinear(color[1]);
  layer->color.colorScale.b = lovrMathGammaToLinear(color[2]);
  layer->color.colorScale.a = color[3];
}

void lovrLayerGetViewport(Layer* layer, int32_t* viewport) {
  viewport[0] = layer->quad.subImage.imageRect.offset.x;
  viewport[1] = layer->quad.subImage.imageRect.offset.y;
  viewport[2] = layer->quad.subImage.imageRect.extent.width;
  viewport[3] = layer->quad.subImage.imageRect.extent.height;
}

void lovrLayerSetViewport(Layer* layer, int32_t* viewport) {
  XrSwapchainSubImage* subimage = layer->curve == 0.f ? &layer->quad.subImage : &layer->cylinder.subImage;
  subimage->imageRect.offset.x = viewport[0];
  subimage->imageRect.offset.y = viewport[1];
  subimage->imageRect.extent.width = viewport[2] ? viewport[2] : layer->info.width - viewport[0];
  subimage->imageRect.extent.height = viewport[3] ? viewport[3] : layer->info.height - viewport[1];
}

Texture* lovrLayerGetTexture(Layer* layer) {
  return lovrSwapchainAcquire(&layer->swapchain);
}

Pass* lovrLayerGetPass(Layer* layer) {
  Texture* texture = lovrLayerGetTexture(layer);
  if (!texture) return NULL;

  if (!layer->pass) {
    if ((layer->pass = lovrPassCreate(NULL)) == NULL) {
      return NULL;
    }

    float background[4][4] = { 0 };
    LoadAction loads[4] = { LOAD_CLEAR };
    lovrPassSetClear(layer->pass, loads, background, LOAD_CLEAR, 0.f);
  }

  Canvas canvas = {
    .color[0].texture = texture,
    .depthFormat = state.depthFormat,
    .samples = state.config.antialias ? 4 : 1
  };

  if (!lovrPassSetCanvas(layer->pass, &canvas)) {
    return NULL;
  }

  float viewMatrix[16] = MAT4_IDENTITY;
  float projection[16];
  mat4_orthographic(projection, 0, layer->info.width, 0, layer->info.height, -1.f, 1.f);

  for (uint32_t i = 0; i < 1u << layer->info.stereo; i++) {
    lovrPassSetViewMatrix(layer->pass, i, viewMatrix);
    lovrPassSetProjection(layer->pass, i, projection);
  }

  return layer->pass;
}

// Private

void lovrHeadsetGetVulkanPhysicalDevice(void* instance, uintptr_t physicalDevice) {
  XrVulkanGraphicsDeviceGetInfoKHR info = {
    .type = XR_TYPE_VULKAN_GRAPHICS_DEVICE_GET_INFO_KHR,
    .systemId = state.system,
    .vulkanInstance = (VkInstance) instance
  };

  XrResult result = xrGetVulkanGraphicsDevice2KHR(state.instance, &info, (VkPhysicalDevice*) physicalDevice);

  if (XR_FAILED(result)) {
    *((VkPhysicalDevice*) physicalDevice) = 0;
  }
}

uint32_t lovrHeadsetCreateVulkanInstance(void* instanceCreateInfo, void* allocator, uintptr_t instance, void* getInstanceProcAddr) {
  XrVulkanInstanceCreateInfoKHR info = {
    .type = XR_TYPE_VULKAN_INSTANCE_CREATE_INFO_KHR,
    .systemId = state.system,
    .pfnGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr) getInstanceProcAddr,
    .vulkanCreateInfo = instanceCreateInfo,
    .vulkanAllocator = allocator
  };

  VkResult vkResult;
  XrResult result = xrCreateVulkanInstanceKHR(state.instance, &info, (VkInstance*) instance, &vkResult);

  if (XR_FAILED(result)) {
    return VK_ERROR_INITIALIZATION_FAILED;
  }

  return vkResult;
}

uint32_t lovrHeadsetCreateVulkanDevice(void* instance, void* deviceCreateInfo, void* allocator, uintptr_t device, void* getInstanceProcAddr) {
  XrVulkanDeviceCreateInfoKHR info = {
    .type = XR_TYPE_VULKAN_DEVICE_CREATE_INFO_KHR,
    .systemId = state.system,
    .pfnGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr) getInstanceProcAddr,
    .vulkanPhysicalDevice = (VkPhysicalDevice) gpu_vk_get_physical_device(),
    .vulkanCreateInfo = deviceCreateInfo,
    .vulkanAllocator = allocator
  };

  VkResult result;
  XR(xrCreateVulkanDeviceKHR(state.instance, &info, (VkDevice*) device, &result), "xrCreateVulkanDeviceKHR");
  return result;
}

double lovrHeadsetGetDisplayTime(void) {
  return SESSION_RUNNING(state.sessionState) ? (state.frameState.predictedDisplayTime - state.epoch) / 1e9 : 0.;
}

double lovrHeadsetGetDisplayPeriod(void) {
  return SESSION_RUNNING(state.sessionState) ? state.frameState.predictedDisplayPeriod : 0.;
}

double lovrHeadsetGetDeltaTime(void) {
  return SESSION_RUNNING(state.sessionState) ? (state.frameState.predictedDisplayTime - state.lastDisplayTime) / 1e9 : 0.;
}

// Helpers

static bool lovrSwapchainInit(Swapchain* swapchain, uint32_t width, uint32_t height, uint32_t flags) {
  bool view = flags & VIEW;
  bool stereo = flags & STEREO;
  bool depth = flags & DEPTH;
  bool cube = flags & CUBE;
  bool immutable = flags & STATIC;
  bool foveated = flags & FOVEATED && state.extensions.foveation;
  bool subsampled = foveated && state.extensions.vulkanSwapchainInfo && state.config.compressedFoveation;
  bool hdr = flags & HDR && state.hdr;

  XrSwapchainCreateInfo info = {
    .type = XR_TYPE_SWAPCHAIN_CREATE_INFO,
    .createFlags = immutable ? XR_SWAPCHAIN_CREATE_STATIC_IMAGE_BIT : 0,
    .width = width,
    .height = height,
    .sampleCount = 1,
    .faceCount = cube ? 6 : 1,
    .arraySize = view ? state.viewCount : 1 << stereo,
    .mipCount = 1
  };

  XrSwapchainCreateInfoFoveationFB foveation = {
    .type = XR_TYPE_SWAPCHAIN_CREATE_INFO_FOVEATION_FB,
#ifdef LOVR_VK
    .flags = XR_SWAPCHAIN_CREATE_FOVEATION_FRAGMENT_DENSITY_MAP_BIT_FB
#endif
  };

  if (foveated) {
    foveation.next = (void*) info.next;
    info.next = &foveation;
  }

  XrVulkanSwapchainCreateInfoMETA vulkanCreateInfo = {
    .type = XR_TYPE_VULKAN_SWAPCHAIN_CREATE_INFO_META,
    .additionalCreateFlags =
      (foveated && subsampled ? VK_IMAGE_CREATE_SUBSAMPLED_BIT_EXT : 0) |
      (foveated && state.extensions.foveationEyeTracked ? VK_IMAGE_CREATE_FRAGMENT_DENSITY_MAP_OFFSET_BIT_EXT : 0)
  };

  if (state.extensions.vulkanSwapchainInfo && vulkanCreateInfo.additionalCreateFlags) {
    vulkanCreateInfo.next = info.next;
    info.next = &vulkanCreateInfo;
  }

  XrSwapchainCreateInfoColorSpaceSONY colorSpace = {
    .type = XR_TYPE_SWAPCHAIN_CREATE_INFO_COLOR_SPACE_SONY,
    .colorSpace = XR_COLOR_SPACE_BT2020_PQ_SONY
  };

  if (hdr) {
    colorSpace.next = info.next;
    info.next = &colorSpace;
  }

  if (depth) {
    info.usageFlags = XR_SWAPCHAIN_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
#ifdef LOVR_VK
    switch (state.depthFormat) {
      case FORMAT_D24: info.format = VK_FORMAT_X8_D24_UNORM_PACK32; break;
      case FORMAT_D32F: info.format = VK_FORMAT_D32_SFLOAT; break;
      case FORMAT_D24S8: info.format = VK_FORMAT_D24_UNORM_S8_UINT; break;
      case FORMAT_D32FS8: info.format = VK_FORMAT_D32_SFLOAT_S8_UINT; break;
      default: lovrUnreachable();
    }
#endif
  } else {
    info.usageFlags |= XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
    if (!subsampled) {
      info.usageFlags |= XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
      info.usageFlags |= XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
    }
#ifdef LOVR_VK
    info.format = hdr ? VK_FORMAT_A2B10G10R10_UNORM_PACK32 : VK_FORMAT_R8G8B8A8_SRGB;
#endif
  }

  XR(xrCreateSwapchain(state.session, &info, &swapchain->handle), "xrCreateSwapchain");

#ifdef LOVR_VK
  XrSwapchainImageFoveationVulkanFB foveationImages[MAX_IMAGES];
  XrSwapchainImageVulkanKHR images[MAX_IMAGES];
  for (uint32_t i = 0; i < MAX_IMAGES; i++) {
    images[i] = (XrSwapchainImageVulkanKHR) { .type = XR_TYPE_SWAPCHAIN_IMAGE_VULKAN_KHR };

    if (foveated) {
      foveationImages[i] = (XrSwapchainImageFoveationVulkanFB) { .type = XR_TYPE_SWAPCHAIN_IMAGE_FOVEATION_VULKAN_FB };
      images[i].next = &foveationImages[i];
    }
  }
#else
#error "Unsupported graphics backend"
#endif

  uint32_t textureCount = 0;
  XR(xrEnumerateSwapchainImages(swapchain->handle, MAX_IMAGES, &textureCount, (XrSwapchainImageBaseHeader*) images), "xrEnumerateSwapchainImages");

  for (uint32_t i = 0; i < textureCount; i++, swapchain->textureCount++) {
    swapchain->textures[i] = lovrTextureCreate(&(TextureInfo) {
      .type = cube ? TEXTURE_CUBE : (stereo || view ? TEXTURE_ARRAY : TEXTURE_2D),
      .format = depth ? state.depthFormat : hdr ? FORMAT_RGB10A2 : FORMAT_RGBA8,
      .srgb = !depth && !hdr,
      .width = width,
      .height = height,
      .layers = view ? state.viewCount : ((cube ? 6 : 1) << stereo),
      .usage = TEXTURE_RENDER | (subsampled || depth ? 0 : TEXTURE_TRANSFER | TEXTURE_SAMPLE),
      .handle = (uintptr_t) images[i].image,
      .label = "OpenXR Swapchain",
      .xr = true
    });

    if (!swapchain->textures[i]) {
      lovrSwapchainDestroy(swapchain);
      return false;
    }

#ifdef LOVR_VK
    if (foveated) {
      swapchain->foveationTextures[i] = lovrTextureCreate(&(TextureInfo) {
        .type = stereo || view ? TEXTURE_ARRAY : TEXTURE_2D,
        .format = FORMAT_RG8,
        .width = foveationImages[i].width,
        .height = foveationImages[i].height,
        .layers = state.viewCount,
        .usage = TEXTURE_FOVEATION,
        .handle = (uintptr_t) foveationImages[i].image,
        .label = "OpenXR Foveation Texture"
      });
    }
#endif
  }

  swapchain->immutable = immutable;

  return true;
}

static void lovrSwapchainDestroy(Swapchain* swapchain) {
  if (!swapchain->handle) return;
  for (uint32_t i = 0; i < swapchain->textureCount; i++) {
    lovrRelease(swapchain->textures[i], lovrTextureDestroy);
  }
  swapchain->textureCount = 0;
  xrDestroySwapchain(swapchain->handle);
  swapchain->handle = XR_NULL_HANDLE;
}

static Texture* lovrSwapchainAcquire(Swapchain* swapchain) {
  if (!swapchain->acquired) {
    if (swapchain->immutable && swapchain->textureIndex == ~0u) {
      lovrSetError("Static Layers can only be updated once");
      return NULL;
    }

    XrSwapchainImageWaitInfo waitInfo = { XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO, .timeout = XR_INFINITE_DURATION };
    XR(xrAcquireSwapchainImage(swapchain->handle, NULL, &swapchain->textureIndex), "xrAcquireSwapchainImage");

    for (;;) {
      XrResult result = xrWaitSwapchainImage(swapchain->handle, &waitInfo);
      if (XR_FAILED(result)) {
        lovrLog(LOG_WARN, "XR", "OpenXR failed to wait on swapchain image (%d)", result);
      } else {
        swapchain->acquired = true;
        break;
      }
    }
  }

  return swapchain->textures[swapchain->textureIndex];
}

static bool lovrSwapchainRelease(Swapchain* swapchain) {
  if (swapchain->handle && swapchain->acquired) {
    XR(xrReleaseSwapchainImage(swapchain->handle, NULL), "xrReleaseSwapchainImage");
    swapchain->textureIndex = ~0u; // Mark as released, for immutable swapchains >.>
    swapchain->acquired = false;
  }
  return true;
}

static void disconnect(void) {
  memset(&state.extensions, 0, sizeof(state.extensions));
  lovrHeadsetStop();
  lovrFree(state.spatialCapabilities);
  if (state.actionSet) xrDestroyActionSet(state.actionSet);
  if (state.messenger) xrDestroyDebugUtilsMessengerEXT(state.messenger);
  if (state.instance) xrDestroyInstance(state.instance);
  state.actionSet = XR_NULL_HANDLE;
  state.messenger = XR_NULL_HANDLE;
  state.system = XR_NULL_SYSTEM_ID;
  state.instance = XR_NULL_HANDLE;
}

static void xrthrow(XrResult result, const char* symbol) {
  char name[XR_MAX_RESULT_STRING_SIZE];
  if (state.instance && XR_SUCCEEDED(xrResultToString(state.instance, result, name))) {
    lovrSetError("OpenXR Error: %s returned %s", symbol, name);
  } else {
    lovrSetError("OpenXR Error: %s returned %d", symbol, result);
  }
}

static XrBool32 onMessage(XrDebugUtilsMessageSeverityFlagsEXT severity, XrDebugUtilsMessageTypeFlagsEXT type, const XrDebugUtilsMessengerCallbackDataEXT* data, void* userdata) {
  int level = LOG_DEBUG;
  if (severity & XR_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT) level = LOG_DEBUG;
  if (severity & XR_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) level = LOG_INFO;
  if (severity & XR_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) level = LOG_WARN;
  if (severity & XR_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) level = LOG_ERROR;
  if (data->functionName) {
    lovrLog(level, "XR", "%s: %s", data->functionName, data->message);
  } else {
    lovrLog(level, "XR", "%s", data->message);
  }
  return XR_FALSE;
}

static bool hasExtension(XrExtensionProperties* extensions, uint32_t count, const char* extension) {
  for (uint32_t i = 0; i < count; i++) {
    if (!strcmp(extensions[i].extensionName, extension)) {
      return true;
    }
  }
  return false;
}

static XrTime getCurrentXrTime(void) {
  XrTime time;
#ifdef _WIN32
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  XR(xrConvertWin32PerformanceCounterToTimeKHR(state.instance, &t, &time), "xrConvertWin32PerformanceCounterToTimeKHR");
#else
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  XR(xrConvertTimespecTimeToTimeKHR(state.instance, &t, &time), "xrConvertTimespecTimeToTimeKHR");
#endif
  return time;
}

static bool updateViewSize(void) {
  XrViewConfigurationView views[4] = {
    [0].type = XR_TYPE_VIEW_CONFIGURATION_VIEW,
    [1].type = XR_TYPE_VIEW_CONFIGURATION_VIEW,
    [2].type = XR_TYPE_VIEW_CONFIGURATION_VIEW,
    [3].type = XR_TYPE_VIEW_CONFIGURATION_VIEW
  };

  XR(xrEnumerateViewConfigurationViews(state.instance, state.system, state.viewConfiguration, 0, &state.viewCount, NULL), "xrEnumerateViewConfigurationViews");
  XR(xrEnumerateViewConfigurationViews(state.instance, state.system, state.viewConfiguration, COUNTOF(views), &state.viewCount, views), "xrEnumerateViewConfigurationViews");

  uint32_t maxWidth = ~0u;
  uint32_t maxHeight = ~0u;
  uint32_t recommendedWidth = 0;
  uint32_t recommendedHeight = 0;

  for (uint32_t i = 0; i < state.viewCount; i++) {
    maxWidth = MIN(maxWidth, views[i].maxImageRectWidth);
    maxHeight = MIN(maxHeight, views[i].maxImageRectHeight);
    recommendedWidth = MAX(recommendedWidth, views[i].recommendedImageRectWidth);
    recommendedHeight = MAX(recommendedHeight, views[i].recommendedImageRectHeight);
  }

  // If dynamic resolution is active, ask it for the recommended maximum swapchain size.
  // It's usually bigger than the recommended size in the view configuration.
  if (state.extensions.dynamicResolution) {
    XrRecommendedLayerResolutionGetInfoMETA info = {
      .type = XR_TYPE_RECOMMENDED_LAYER_RESOLUTION_GET_INFO_META,
      .layer = (XrCompositionLayerBaseHeader*) &(XrCompositionLayerProjection) {
        .type = XR_TYPE_COMPOSITION_LAYER_PROJECTION,
        .viewCount = state.viewCount,
        .views = (XrCompositionLayerProjectionView[4]) {
          [0].type = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW,
          [1].type = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW,
          [2].type = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW,
          [3].type = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW
        }
      },
      .predictedDisplayTime = state.frameState.predictedDisplayTime
    };

    XrRecommendedLayerResolutionMETA resolution = { .type = XR_TYPE_RECOMMENDED_LAYER_RESOLUTION_META };

    if (XR_SUCCEEDED(xrGetRecommendedLayerResolutionMETA(state.session, &info, &resolution)) && resolution.isValid) {
      state.width = MAX(recommendedWidth, (uint32_t) resolution.recommendedImageDimensions.width);
      state.height = MAX(recommendedHeight, (uint32_t) resolution.recommendedImageDimensions.height);
    } else {
      state.extensions.dynamicResolution = false;
      state.width = recommendedWidth;
      state.height = recommendedHeight;
    }
  } else if (state.extensions.resize) {
    state.width = recommendedWidth;
    state.height = recommendedHeight;
  } else {
    state.width = MIN(recommendedWidth * state.config.supersample, maxWidth);
    state.height = MIN(recommendedHeight * state.config.supersample, maxHeight);
  }

  state.renderWidth = state.width;
  state.renderHeight = state.height;

  return true;
}

static bool createSwapchains(void) {
  lovrSwapchainDestroy(&state.swapchains[SWAPCHAIN_COLOR]);
  lovrSwapchainDestroy(&state.swapchains[SWAPCHAIN_DEPTH]);

  if (!lovrSwapchainInit(&state.swapchains[SWAPCHAIN_COLOR], state.width, state.height, VIEW | FOVEATED | HDR)) {
    return false;
  }

  if (state.extensions.depth && !lovrSwapchainInit(&state.swapchains[SWAPCHAIN_DEPTH], state.width, state.height, VIEW | DEPTH)) {
    return false;
  }

  // Pre-initialize layer structs

  state.layer = (XrCompositionLayerProjection) {
    .type = XR_TYPE_COMPOSITION_LAYER_PROJECTION,
    .viewCount = state.viewCount,
    .views = state.layerViews
  };

  for (uint32_t i = 0; i < state.viewCount; i++) {
    state.layerViews[i] = (XrCompositionLayerProjectionView) {
      .type = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW,
      .subImage.swapchain = state.swapchains[SWAPCHAIN_COLOR].handle,
      .subImage.imageArrayIndex = i
    };
  }

  if (state.extensions.depth) {
    for (uint32_t i = 0; i < state.viewCount; i++) {
      state.layerViews[i].next = &state.depthInfo[i];
      state.depthInfo[i] = (XrCompositionLayerDepthInfoKHR) {
        .type = XR_TYPE_COMPOSITION_LAYER_DEPTH_INFO_KHR,
        .subImage.swapchain = state.swapchains[SWAPCHAIN_DEPTH].handle,
        .subImage.imageArrayIndex = i,
        .minDepth = 0.f,
        .maxDepth = 1.f
      };
    }
  }

  return true;
}

static bool createFloorSpace(XrTime time) {
  XrSpaceLocation location = { .type = XR_TYPE_SPACE_LOCATION };

  XrReferenceSpaceCreateInfo spaceInfo = {
    .type = XR_TYPE_REFERENCE_SPACE_CREATE_INFO,
    .referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL,
    .poseInReferenceSpace.orientation.w = 1.f,
    .poseInReferenceSpace.position.y = -1.7f
  };

  if (state.origins[ORIGIN_BOUNDS]) {
    XR(xrLocateSpace(state.origins[ORIGIN_BOUNDS], state.origins[ORIGIN_LOCAL], time, &location), "xrLocateSpace");
    if (location.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT) {
      spaceInfo.poseInReferenceSpace.position.y = location.pose.position.y;
    }
  }

  XrSpace space;
  XR(xrCreateReferenceSpace(state.session, &spaceInfo, &space), "xrCreateReferenceSpace");
  if (state.origins[ORIGIN_FLOOR]) xrDestroySpace(state.origins[ORIGIN_FLOOR]);
  state.origins[ORIGIN_FLOOR] = space;
  state.origin = state.origins[state.config.origin];
  return true;
}

static XrAction getPoseActionForDevice(Device device) {
  switch (device) {
    case DEVICE_HEAD:
      return XR_NULL_HANDLE; // Uses reference space
    case DEVICE_HAND_LEFT:
    case DEVICE_HAND_RIGHT:
    case DEVICE_HAND_LEFT_GRIP:
    case DEVICE_HAND_RIGHT_GRIP:
      return state.actions[ACTION_GRIP_POSE];
    case DEVICE_HAND_LEFT_POINT:
    case DEVICE_HAND_RIGHT_POINT:
      return state.actions[ACTION_POINTER_POSE];
    case DEVICE_HAND_LEFT_PINCH:
    case DEVICE_HAND_RIGHT_PINCH:
      return state.extensions.handInteraction ? state.actions[ACTION_PINCH_POSE] : XR_NULL_HANDLE;
    case DEVICE_HAND_LEFT_POKE:
    case DEVICE_HAND_RIGHT_POKE:
      return state.extensions.handInteraction ? state.actions[ACTION_POKE_POSE] : XR_NULL_HANDLE;
    case DEVICE_HAND_LEFT_PALM:
    case DEVICE_HAND_RIGHT_PALM:
      return state.extensions.palmPose ? state.actions[ACTION_PALM_POSE] : XR_NULL_HANDLE;
    case DEVICE_ELBOW_LEFT:
    case DEVICE_ELBOW_RIGHT:
    case DEVICE_SHOULDER_LEFT:
    case DEVICE_SHOULDER_RIGHT:
    case DEVICE_CHEST:
    case DEVICE_WAIST:
    case DEVICE_KNEE_LEFT:
    case DEVICE_KNEE_RIGHT:
    case DEVICE_FOOT_LEFT:
    case DEVICE_FOOT_RIGHT:
    case DEVICE_CAMERA:
    case DEVICE_KEYBOARD:
      return state.extensions.viveTrackers ? state.actions[ACTION_TRACKER_POSE] : XR_NULL_HANDLE;
    case DEVICE_STYLUS:
      return state.extensions.mxInk ? state.actions[ACTION_STYLUS_POSE] : XR_NULL_HANDLE;
    case DEVICE_EYE_GAZE:
      return state.extensions.gaze ? state.actions[ACTION_GAZE_POSE] : XR_NULL_HANDLE;
    default:
      return XR_NULL_HANDLE;
  }
}

// Hand trackers are created lazily because on some implementations xrCreateHandTrackerEXT will
// return XR_ERROR_FEATURE_UNSUPPORTED if called too early.
static XrHandTrackerEXT getHandTracker(Device device) {
  if (!state.session || !state.extensions.handTracking || (device != DEVICE_HAND_LEFT && device != DEVICE_HAND_RIGHT)) {
    return XR_NULL_HANDLE;
  }

  XrHandTrackerEXT* tracker = &state.handTrackers[device == DEVICE_HAND_RIGHT];

  if (!*tracker) {
    XrHandTrackerCreateInfoEXT info = {
      .type = XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT,
      .handJointSet = state.extensions.handTrackingElbow ?
        XR_HAND_JOINT_SET_HAND_WITH_FOREARM_ULTRALEAP :
        XR_HAND_JOINT_SET_DEFAULT_EXT,
      .hand = device == DEVICE_HAND_RIGHT ? XR_HAND_RIGHT_EXT : XR_HAND_LEFT_EXT
    };

    XrHandTrackingDataSourceInfoEXT sourceInfo = {
      .type = XR_TYPE_HAND_TRACKING_DATA_SOURCE_INFO_EXT,
      .requestedDataSourceCount = state.config.controllerSkeleton == SKELETON_NONE ? 1 : 2,
      .requestedDataSources = (XrHandTrackingDataSourceEXT[2]) {
        XR_HAND_TRACKING_DATA_SOURCE_UNOBSTRUCTED_EXT,
        XR_HAND_TRACKING_DATA_SOURCE_CONTROLLER_EXT
      }
    };

    if (state.extensions.handTrackingDataSource) {
      sourceInfo.next = info.next;
      info.next = &sourceInfo;
    }

    if (XR_FAILED(xrCreateHandTrackerEXT(state.session, &info, tracker))) {
      return XR_NULL_HANDLE;
    }
  }

  return *tracker;
}

static XrBodyTrackerBD getBodyTracker(void) {
  return state.bodyTracker;
}

static bool loadControllerModels(void) {
  uint32_t count = 0;
  XrInteractionRenderModelIdsEnumerateInfoEXT enumerateInfo = { .type = XR_TYPE_INTERACTION_RENDER_MODEL_IDS_ENUMERATE_INFO_EXT };
  XR(xrEnumerateInteractionRenderModelIdsEXT(state.session, &enumerateInfo, 0, &count, NULL), "xrEnumerateInteractionRenderModelIdsEXT");
  XrRenderModelIdEXT* keys = lovrMalloc(count * sizeof(XrRenderModelIdEXT));
  XR(xrEnumerateInteractionRenderModelIdsEXT(state.session, &enumerateInfo, count, &count, keys), "xrEnumerateInteractionRenderModelIdsEXT");

  mtx_lock(&state.modelLock);

  // Destroy models that were removed
  for (uint32_t i = 0; i < state.modelCount; i++) {
    bool destroy = true;

    for (uint32_t j = 0; j < count; j++) {
      if (state.modelKeys[i] == keys[j]) {
        destroy = false;
        break;
      }
    }

    if (destroy) {
      xrDestroyRenderModelEXT(state.models[i].handle);
      xrDestroySpace(state.models[i].space);
      lovrFree(state.models[i].nodeStates);
      lovrFree(state.models[i].nodes);
      state.models[i] = state.models[state.modelCount - 1];
      state.modelKeys[i] = state.modelKeys[state.modelCount - 1];
      state.modelCount--;
      i--;
    }
  }

  if (count == 0) {
    lovrFree(state.models);
    lovrFree(state.modelKeys);
    lovrFree(keys);
    state.models = NULL;
    state.modelKeys = NULL;
    mtx_unlock(&state.modelLock);
    return true;
  }

  state.models = lovrRealloc(state.models, count * sizeof(RenderModel));
  state.modelKeys = lovrRealloc(state.modelKeys, count * sizeof(XrRenderModelIdEXT));

  // Add new models
  for (uint32_t i = 0; i < count; i++) {
    bool found = false;

    for (uint32_t j = 0; j < state.modelCount; j++) {
      if (keys[i] == state.modelKeys[j]) {
        found = true;
        break;
      }
    }

    if (!found) {
      RenderModel* model = &state.models[state.modelCount];
      state.modelKeys[state.modelCount] = keys[i];
      state.modelCount++;

      model->properties = (XrRenderModelPropertiesEXT) { .type = XR_TYPE_RENDER_MODEL_PROPERTIES_EXT };

      const char* gltfExtensions[] = {
        "KHR_texture_transform"
      };

      XrRenderModelCreateInfoEXT createInfo = {
        .type = XR_TYPE_RENDER_MODEL_CREATE_INFO_EXT,
        .renderModelId = keys[i],
        .gltfExtensionCount = COUNTOF(gltfExtensions),
        .gltfExtensions = gltfExtensions
      };

      XRG(xrCreateRenderModelEXT(state.session, &createInfo, &model->handle), "xrCreateRenderModelEXT", fail);

      XrRenderModelPropertiesGetInfoEXT info = { .type = XR_TYPE_RENDER_MODEL_PROPERTIES_GET_INFO_EXT };
      XRG(xrGetRenderModelPropertiesEXT(model->handle, &info, &model->properties), "xrGetRenderModelPropertiesEXT", fail);

      model->nodes = lovrMalloc(model->properties.animatableNodeCount * sizeof(uint32_t));
      model->nodeStates = lovrMalloc(model->properties.animatableNodeCount * sizeof(XrRenderModelNodeStateEXT));
      memset(model->nodes, 0xff, model->properties.animatableNodeCount * sizeof(uint32_t));

      XrRenderModelSpaceCreateInfoEXT spaceInfo = {
        .type = XR_TYPE_RENDER_MODEL_SPACE_CREATE_INFO_EXT,
        .renderModel = model->handle
      };

      XRG(xrCreateRenderModelSpaceEXT(state.session, &spaceInfo, &model->space), "xrCreateRenderModelSpaceEXT", fail);
    }
  }

  mtx_unlock(&state.modelLock);
  lovrFree(keys);
  return true;
fail:
  mtx_unlock(&state.modelLock);
  return false;
}

static XrSpatialContainerStateEXT getWindowState(void) {
  XrSpatialContainerStateEXT windowState = { .type = XR_TYPE_SPATIAL_CONTAINER_STATE_EXT };
  XrSpatialContainerStateGetInfoEXT info = { .type = XR_TYPE_SPATIAL_CONTAINER_STATE_GET_INFO_EXT };
  xrGetSpatialContainerStateEXT(state.window, &info, &windowState);
  return windowState;
}

static bool pollFuture(Future* future, bool* ready) {
  HeadsetFuture* parent = (HeadsetFuture*) future;
  XrFuturePollInfoEXT info = { .type = XR_TYPE_FUTURE_POLL_INFO_EXT, .future = parent->handle };
  XrFuturePollResultEXT result = { .type = XR_TYPE_FUTURE_POLL_RESULT_EXT };
  XR(xrPollFutureEXT(state.instance, &info, &result), "xrPollFutureEXT");

  if (result.state == XR_FUTURE_STATE_READY_EXT) {
    bool chained = false;

    // The callback can chain another future by setting chained to true and reinitializing this HeadsetFuture.
    if (!parent->callback(parent->handle, parent->context, &chained)) {
      return false;
    }

    *ready = !chained;
    return true;
  } else if (result.state == XR_FUTURE_STATE_PENDING_EXT) {
    *ready = false;
    return true;
  } else {
    return lovrSetError("Invalid future");
  }
}

static bool waitFuture(Future* future) {
  for (;;) {
    bool ready = false;
    if (!pollFuture(future, &ready)) {
      return false;
    }

    if (ready) {
      return true;
    } else {
      os_sleep(.05); // :( no way to wait for futures, and also they aren't guaranteed to complete
    }
  }
}

static void dropFuture(Future* future) {
  HeadsetFuture* parent = (HeadsetFuture*) future;

  if (future->status == FUTURE_PENDING) {
    XrFutureCancelInfoEXT info = { .type = XR_TYPE_FUTURE_CANCEL_INFO_EXT, .future = parent->handle };
    xrCancelFutureEXT(state.instance, &info);
    parent->handle = XR_NULL_FUTURE_EXT;
  }

  if (parent->finalizer) {
    parent->finalizer(parent);
  }
}

static FutureCallbacks futureCallbacks = {
  .poll = pollFuture,
  .wait = waitFuture,
  .drop = dropFuture
};

static void initFuture(HeadsetFuture* future, XrFutureEXT handle, bool (*callback)(XrFutureEXT, void*, bool*), void (*finalizer)(HeadsetFuture*), void* context) {
  lovrFutureInit(&future->inner, &futureCallbacks);
  future->handle = handle;
  future->callback = callback;
  future->finalizer = finalizer;
  future->context = context;
}

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT __attribute__((visibility("default")))
#endif

EXPORT uintptr_t xr_get_instance(void) {
  return (uintptr_t) state.instance;
}

EXPORT uintptr_t xr_get_system(void) {
  return (uintptr_t) state.system;
}

EXPORT uintptr_t xr_get_session(void) {
  return (uintptr_t) state.session;
}
