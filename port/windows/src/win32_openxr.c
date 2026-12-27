/*
 * Shared OpenXR backend for Quest Touch, Index Knuckles and Vive wands.
 * Adapted from OpenH1/goath1 port/linux/host/host_vr.c and host_vr_vulkan.h,
 * baed77571d53abe32b27434b4ba869f11db00fe9, AGPL-3.0-or-later.
 * OpenH1 attribution and the repository's upstream licences remain in force.
 * Uses the Khronos desktop loader, the active Windows OpenXR runtime,
 * and Forerunner's existing Vulkan device.
 */
#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "vr_openxr_vulkan.h"
#include "vr_openxr.h"
#include "port_config.h"
#define XR_NO_PROTOTYPES
#define XR_USE_GRAPHICS_API_VULKAN
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

extern void platform_log(const char *format, ...);

#define XR_FUNCTIONS(X) \
	X(xrDestroyInstance) X(xrGetSystem) X(xrGetVulkanGraphicsRequirements2KHR) \
	X(xrCreateVulkanInstanceKHR) X(xrGetVulkanGraphicsDevice2KHR) X(xrCreateVulkanDeviceKHR) \
	X(xrCreateSession) X(xrDestroySession) X(xrBeginSession) X(xrEndSession) X(xrPollEvent) \
	X(xrCreateReferenceSpace) X(xrDestroySpace) X(xrLocateSpace) X(xrLocateViews) \
	X(xrEnumerateViewConfigurationViews) X(xrEnumerateEnvironmentBlendModes) \
	X(xrEnumerateSwapchainFormats) X(xrCreateSwapchain) X(xrDestroySwapchain) \
	X(xrEnumerateSwapchainImages) X(xrAcquireSwapchainImage) X(xrWaitSwapchainImage) \
	X(xrReleaseSwapchainImage) X(xrWaitFrame) X(xrBeginFrame) X(xrEndFrame) \
	X(xrStringToPath) X(xrPathToString) X(xrGetCurrentInteractionProfile) X(xrCreateActionSet) X(xrDestroyActionSet) X(xrCreateAction) \
	X(xrSuggestInteractionProfileBindings) X(xrAttachSessionActionSets) X(xrCreateActionSpace) \
	X(xrSyncActions) X(xrGetActionStateBoolean) X(xrGetActionStateFloat) \
	X(xrGetActionStateVector2f) X(xrGetActionStatePose) X(xrApplyHapticFeedback) X(xrStopHapticFeedback)
#define DECLARE_XR(name) static PFN_##name name;
XR_FUNCTIONS(DECLARE_XR)
#undef DECLARE_XR
static PFN_xrGetInstanceProcAddr get_xr_proc;
static PFN_xrCreateInstance xrCreateInstance;
static PFN_xrEnumerateInstanceExtensionProperties xrEnumerateInstanceExtensionProperties;
static PFN_xrCreateHandTrackerEXT xrCreateHandTrackerEXT;
static PFN_xrDestroyHandTrackerEXT xrDestroyHandTrackerEXT;
static PFN_xrLocateHandJointsEXT xrLocateHandJointsEXT;

enum xr_action
{
	_action_primary, _action_secondary, _action_stick_click, _action_menu,
	_action_pad_touch,
	_action_stick, _action_trigger, _action_squeeze, _action_aim, _action_grip,
	_action_haptic, NUMBER_OF_ACTIONS
};

static struct
{
	HMODULE loader;
	int attempted, prepared, running, unavailable, frame_begun, views_valid, rotation_only;
	XrInstance instance;
	XrSystemId system;
	XrSession session;
	XrSessionState state;
	XrSpace space, view_space, aim[2], grip[2];
	XrReferenceSpaceType tracking_space;
	int hand_tracking, cylinder;
	XrHandTrackerEXT hand_tracker[2];
	float finger_curl[2][5];
	unsigned int finger_valid[2];
	XrActionSet action_set;
	XrAction actions[NUMBER_OF_ACTIONS];
	XrPath hands[2];
	XrGraphicsRequirementsVulkan2KHR requirements;
	XrSwapchain swapchain[2];
	XrSwapchainImageVulkanKHR *images[2];
	uint32_t count[2], width[2], height[2], acquired[2];
	int owned[2], waited[2], released[2];
	VkFormat format;
	XrFrameState frame;
	XrView views[2];
	XrTime space_change_time;
	unsigned int reference_serial;
	int space_change_pending;
	struct vr_openxr_frame input;
	ULONGLONG input_ticks;
	struct {
		ULONGLONG ticks;
		float u, v;
		int hand, armed, click, moved;
		unsigned int reference_serial;
	} pointer;
	int vive_wand[2], pad_armed[2];
	unsigned int pad_button[2];
	unsigned int submitted_layers;
	int cinematic_presented;
} vr;

/* Paul Hontz, GoatH1 e4f67ed694 (CC0-1.0, see CONTRIBUTORS.md).
   Drain haptics before ending or destroying the session.
 * Input callers only use the binding published under this lock. */
static SRWLOCK haptics_lock = SRWLOCK_INIT;
static struct
{
	XrSession session;
	XrAction action;
	XrPath hands[2];
	int active[2];
	unsigned long long pulse_until[2];
	float pulse_strength[2];
	float strength;
} haptics;

static void haptics_set_session(int enabled)
{
	int hand;
	double strength = 0.;

	AcquireSRWLockExclusive(&haptics_lock);
	if (enabled) strength = config_real("vr.haptics");
	if (enabled && strength != 0.)
	{
		haptics.strength = strength >= 0 && strength <= 1 ? (float)strength : 1.0f;
		haptics.session = vr.session;
		haptics.action = vr.actions[_action_haptic];
		memcpy(haptics.hands, vr.hands, sizeof(haptics.hands));
	}
	else if (haptics.session)
	{
		for (hand = 0; hand < 2; hand++)
		{
			if (haptics.active[hand])
			{
				XrHapticActionInfo info = { XR_TYPE_HAPTIC_ACTION_INFO };
				info.action = haptics.action;
				info.subactionPath = haptics.hands[hand];
				xrStopHapticFeedback(haptics.session, &info);
			}
		}
		memset(&haptics, 0, sizeof(haptics));
	}
	ReleaseSRWLockExclusive(&haptics_lock);
}

static void openxr_session_unavailable(void)
{
	haptics_set_session(0);
	vr.unavailable = 1;
}

static int check(XrResult result, const char *operation)
{
	if (XR_FAILED(result))
	{
		platform_log("OpenXR: %s failed (%d)", operation, (int)result);
		return 0;
	}
	return 1;
}

int vr_openxr_requested(void)
{
	return config_boolean("vr.enabled");
}

void vr_openxr_vulkan_shutdown(void)
{
	int eye;

	haptics_set_session(0);
	/* The renderer has finished with runtime images before this call. On
	   session/device loss destroy the session rather than reusing stale handles. */
	if (vr.session && vr.frame_begun && !vr.owned[0] && !vr.owned[1])
		vr_openxr_frame_end(_vr_layer_none, 0.0f);
	for (eye = 0; eye < 2; eye++)
	{
		if (vr.hand_tracker[eye]) xrDestroyHandTrackerEXT(vr.hand_tracker[eye]);
		if (vr.aim[eye]) xrDestroySpace(vr.aim[eye]);
		if (vr.grip[eye]) xrDestroySpace(vr.grip[eye]);
		if (vr.swapchain[eye]) xrDestroySwapchain(vr.swapchain[eye]);
		free(vr.images[eye]);
	}
	if (vr.space) xrDestroySpace(vr.space);
	if (vr.view_space) xrDestroySpace(vr.view_space);
	if (vr.session) xrDestroySession(vr.session);
	if (vr.action_set) xrDestroyActionSet(vr.action_set);
	if (vr.instance && xrDestroyInstance) xrDestroyInstance(vr.instance);
	if (vr.loader) FreeLibrary(vr.loader);
	memset(&vr, 0, sizeof(vr));
#define CLEAR_XR(name) name = NULL;
	XR_FUNCTIONS(CLEAR_XR)
#undef CLEAR_XR
	get_xr_proc = NULL;
	xrCreateInstance = NULL;
	xrEnumerateInstanceExtensionProperties = NULL;
	xrCreateHandTrackerEXT = NULL;
	xrDestroyHandTrackerEXT = NULL;
	xrLocateHandJointsEXT = NULL;
}

static int prepare(void)
{
	XrInstanceCreateInfo create = { XR_TYPE_INSTANCE_CREATE_INFO };
	XrSystemGetInfo system = { XR_TYPE_SYSTEM_GET_INFO };
	XrExtensionProperties *extensions = NULL;
	const char *enabled[3] = { XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME };
	uint32_t count = 0, index;
	int found = 0;

	if (vr.attempted) return vr.prepared;
	vr.attempted = 1;
	/* The bundled Khronos loader selects the active SteamVR or Meta PC
	   runtime. Exclude the working directory from DLL search. */
	vr.loader = LoadLibraryExW(L"openxr_loader.dll", NULL, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
	if (!vr.loader)
	{
		platform_log("OpenXR: loader unavailable; using the configured desktop renderer");
		goto failed;
	}
	get_xr_proc = (PFN_xrGetInstanceProcAddr)GetProcAddress(vr.loader, "xrGetInstanceProcAddr");
	if (!get_xr_proc) goto failed;
	if (XR_FAILED(get_xr_proc(XR_NULL_HANDLE, "xrCreateInstance", (PFN_xrVoidFunction *)&xrCreateInstance)) ||
		XR_FAILED(get_xr_proc(XR_NULL_HANDLE, "xrEnumerateInstanceExtensionProperties",
			(PFN_xrVoidFunction *)&xrEnumerateInstanceExtensionProperties))) goto failed;
	if (!check(xrEnumerateInstanceExtensionProperties(NULL, 0, &count, NULL), "enumerate extensions") ||
		!count || count > 4096) goto failed;
	extensions = calloc(count, sizeof(*extensions));
	if (!extensions) goto failed;
	for (index = 0; index < count; index++) extensions[index].type = XR_TYPE_EXTENSION_PROPERTIES;
	if (!check(xrEnumerateInstanceExtensionProperties(NULL, count, &count, extensions), "read extensions")) goto failed;
	for (index = 0; index < count; index++)
	{
		if (!strcmp(extensions[index].extensionName, enabled[0])) found = 1;
		if (!strcmp(extensions[index].extensionName, XR_EXT_HAND_TRACKING_EXTENSION_NAME)) vr.hand_tracking = 1;
		if (!strcmp(extensions[index].extensionName, XR_KHR_COMPOSITION_LAYER_CYLINDER_EXTENSION_NAME)) vr.cylinder = 1;
	}
	free(extensions);
	extensions = NULL;
	if (!found)
	{
		platform_log("OpenXR: active runtime lacks XR_KHR_vulkan_enable2; flat-screen fallback");
		goto failed;
	}
	strcpy(create.applicationInfo.applicationName, "Forerunner");
	strcpy(create.applicationInfo.engineName, "Forerunner OpenCE");
	create.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
	create.enabledExtensionCount = 1;
	if (vr.hand_tracking) enabled[create.enabledExtensionCount++] = XR_EXT_HAND_TRACKING_EXTENSION_NAME;
	if (vr.cylinder) enabled[create.enabledExtensionCount++] = XR_KHR_COMPOSITION_LAYER_CYLINDER_EXTENSION_NAME;
	else if (config_boolean("vr.curved_menu"))
		platform_log("OpenXR: curved menus unavailable on this runtime, using flat panels");
	create.enabledExtensionNames = enabled;
	if (!check(xrCreateInstance(&create, &vr.instance), "create instance")) goto failed;
#define LOAD_XR(name) if (XR_FAILED(get_xr_proc(vr.instance, #name, (PFN_xrVoidFunction *)&name)) || !name) goto failed;
	XR_FUNCTIONS(LOAD_XR)
#undef LOAD_XR
	system.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
	if (!check(xrGetSystem(vr.instance, &system, &vr.system), "select headset")) goto failed;
	if (vr.hand_tracking)
	{
		PFN_xrGetSystemProperties properties = NULL;
		XrSystemHandTrackingPropertiesEXT tracking = { XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT };
		XrSystemProperties result = { XR_TYPE_SYSTEM_PROPERTIES, &tracking };
		vr.hand_tracking =
			XR_SUCCEEDED(get_xr_proc(vr.instance, "xrGetSystemProperties", (PFN_xrVoidFunction *)&properties)) &&
			properties && XR_SUCCEEDED(properties(vr.instance, vr.system, &result)) && tracking.supportsHandTracking &&
			XR_SUCCEEDED(get_xr_proc(vr.instance, "xrCreateHandTrackerEXT", (PFN_xrVoidFunction *)&xrCreateHandTrackerEXT)) &&
			XR_SUCCEEDED(get_xr_proc(vr.instance, "xrDestroyHandTrackerEXT", (PFN_xrVoidFunction *)&xrDestroyHandTrackerEXT)) &&
			XR_SUCCEEDED(get_xr_proc(vr.instance, "xrLocateHandJointsEXT", (PFN_xrVoidFunction *)&xrLocateHandJointsEXT)) &&
			xrCreateHandTrackerEXT && xrDestroyHandTrackerEXT && xrLocateHandJointsEXT;
	}
	vr.requirements.type = XR_TYPE_GRAPHICS_REQUIREMENTS_VULKAN2_KHR;
	if (!check(xrGetVulkanGraphicsRequirements2KHR(vr.instance, vr.system, &vr.requirements),
		"Vulkan graphics requirements")) goto failed;
	vr.prepared = 1;
	platform_log("OpenXR: shared Vulkan device negotiation prepared");
	return 1;
failed:
	free(extensions);
	vr_openxr_vulkan_shutdown();
	vr.attempted = 1;
	return 0;
}

int vr_openxr_renderer_requested(void)
{
	return vr_openxr_requested() && prepare();
}

int vr_openxr_vulkan_prepared(void) { return vr.prepared; }

VkResult vr_openxr_vulkan_create_instance(PFN_vkGetInstanceProcAddr get_proc,
	const VkInstanceCreateInfo *create, const VkAllocationCallbacks *allocator, VkInstance *instance)
{
	XrVulkanInstanceCreateInfoKHR xr = { XR_TYPE_VULKAN_INSTANCE_CREATE_INFO_KHR };
	VkResult result = VK_ERROR_INITIALIZATION_FAILED;
	uint32_t version = create->pApplicationInfo ? create->pApplicationInfo->apiVersion : VK_API_VERSION_1_0;
	XrVersion requested = XR_MAKE_VERSION(VK_VERSION_MAJOR(version), VK_VERSION_MINOR(version), VK_VERSION_PATCH(version));

	*instance = VK_NULL_HANDLE;
	if (!vr_openxr_requested() || !prepare())
	{
		PFN_vkCreateInstance create_instance = (PFN_vkCreateInstance)get_proc(VK_NULL_HANDLE, "vkCreateInstance");
		return create_instance ? create_instance(create, allocator, instance) : result;
	}
	if (requested < vr.requirements.minApiVersionSupported)
	{
		platform_log("OpenXR: backend Vulkan version is below the runtime minimum");
		return VK_ERROR_INCOMPATIBLE_DRIVER;
	}
	xr.systemId = vr.system;
	xr.pfnGetInstanceProcAddr = get_proc;
	xr.vulkanCreateInfo = create;
	xr.vulkanAllocator = allocator;
	if (!check(xrCreateVulkanInstanceKHR(vr.instance, &xr, instance, &result), "create Vulkan instance"))
		return VK_ERROR_INITIALIZATION_FAILED;
	return result;
}

VkPhysicalDevice vr_openxr_vulkan_physical_device(VkInstance instance)
{
	XrVulkanGraphicsDeviceGetInfoKHR get = { XR_TYPE_VULKAN_GRAPHICS_DEVICE_GET_INFO_KHR };
	VkPhysicalDevice physical = VK_NULL_HANDLE;

	if (!vr.prepared) return physical;
	get.systemId = vr.system;
	get.vulkanInstance = instance;
	if (!check(xrGetVulkanGraphicsDevice2KHR(vr.instance, &get, &physical), "headset Vulkan GPU"))
		return VK_NULL_HANDLE;
	return physical;
}

VkResult vr_openxr_vulkan_create_device(PFN_vkGetInstanceProcAddr get_proc, VkPhysicalDevice physical,
	const VkDeviceCreateInfo *create, const VkAllocationCallbacks *allocator, VkDevice *device)
{
	XrVulkanDeviceCreateInfoKHR xr = { XR_TYPE_VULKAN_DEVICE_CREATE_INFO_KHR };
	VkResult result = VK_ERROR_INITIALIZATION_FAILED;

	*device = VK_NULL_HANDLE;
	if (!vr.prepared)
	{
		return VK_ERROR_INITIALIZATION_FAILED;
	}
	xr.systemId = vr.system;
	xr.pfnGetInstanceProcAddr = get_proc;
	xr.vulkanPhysicalDevice = physical;
	xr.vulkanCreateInfo = create;
	xr.vulkanAllocator = allocator;
	if (!check(xrCreateVulkanDeviceKHR(vr.instance, &xr, device, &result), "create Vulkan device"))
		return VK_ERROR_INITIALIZATION_FAILED;
	return result;
}

struct binding { int action; const char *path; };

/* OpenH1's Touch mapping, shared actions with Knuckles. The left Touch X/Y
   and left Index A/B are primary/secondary; the game can map them to X/Y.
   Index system buttons are runtime-owned, so no system/menu binding is invented. */
#define HAND_BINDINGS(side) \
	{ _action_stick_click, "/user/hand/" side "/input/thumbstick/click" }, \
	{ _action_stick, "/user/hand/" side "/input/thumbstick" }, \
	{ _action_trigger, "/user/hand/" side "/input/trigger/value" }, \
	{ _action_squeeze, "/user/hand/" side "/input/squeeze/value" }, \
	{ _action_aim, "/user/hand/" side "/input/aim/pose" }, \
	{ _action_grip, "/user/hand/" side "/input/grip/pose" }, \
	{ _action_haptic, "/user/hand/" side "/output/haptic" }
#define RIGHT_BUTTONS \
	{ _action_primary, "/user/hand/right/input/a/click" }, \
	{ _action_secondary, "/user/hand/right/input/b/click" }
static const struct binding touch_bindings[] = {
	HAND_BINDINGS("left"), HAND_BINDINGS("right"), RIGHT_BUTTONS,
	{ _action_primary, "/user/hand/left/input/x/click" },
	{ _action_secondary, "/user/hand/left/input/y/click" },
	{ _action_menu, "/user/hand/left/input/menu/click" }
};
static const struct binding index_bindings[] = {
	HAND_BINDINGS("left"), HAND_BINDINGS("right"), RIGHT_BUTTONS,
	{ _action_primary, "/user/hand/left/input/a/click" },
	{ _action_secondary, "/user/hand/left/input/b/click" }
};

/* Standard Vive pose, trigger, menu and haptic paths from Khronos hello_xr.
   The wand's binary squeeze feeds the existing OpenXR float grip action. */
static const char vive_profile[] = "/interaction_profiles/htc/vive_controller";
#define WAND_BINDINGS(side) \
	{ _action_stick_click, "/user/hand/" side "/input/trackpad/click" }, \
	{ _action_pad_touch, "/user/hand/" side "/input/trackpad/touch" }, \
	{ _action_stick, "/user/hand/" side "/input/trackpad" }, \
	{ _action_trigger, "/user/hand/" side "/input/trigger/value" }, \
	{ _action_squeeze, "/user/hand/" side "/input/squeeze/click" }, \
	{ _action_menu, "/user/hand/" side "/input/menu/click" }, \
	{ _action_aim, "/user/hand/" side "/input/aim/pose" }, \
	{ _action_grip, "/user/hand/" side "/input/grip/pose" }, \
	{ _action_haptic, "/user/hand/" side "/output/haptic" }
static const struct binding vive_bindings[] = { WAND_BINDINGS("left"), WAND_BINDINGS("right") };
#undef WAND_BINDINGS

static void bindings_suggest(const char *profile, const struct binding *bindings, uint32_t count)
{
	XrActionSuggestedBinding suggested[24];
	XrInteractionProfileSuggestedBinding suggestion = { XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING };
	uint32_t index;

	if (count > 24 || XR_FAILED(xrStringToPath(vr.instance, profile, &suggestion.interactionProfile))) return;
	for (index = 0; index < count; index++)
	{
		suggested[index].action = vr.actions[bindings[index].action];
		if (XR_FAILED(xrStringToPath(vr.instance, bindings[index].path, &suggested[index].binding))) return;
	}
	suggestion.countSuggestedBindings = count;
	suggestion.suggestedBindings = suggested;
	/* A runtime may support just one of these profiles. Failure leaves its
	   other profile intact; never strip mandatory bindings by trial and error. */
	check(xrSuggestInteractionProfileBindings(vr.instance, &suggestion), profile);
}

static int actions_create(void)
{
	static const char *names[NUMBER_OF_ACTIONS] = {
		"primary", "secondary", "stick_click", "menu", "pad_touch", "stick", "trigger", "squeeze", "aim", "grip", "haptic"
	};
	XrActionSetCreateInfo set = { XR_TYPE_ACTION_SET_CREATE_INFO };
	XrSessionActionSetsAttachInfo attach = { XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO };
	int action, hand;

	strcpy(set.actionSetName, "gameplay");
	strcpy(set.localizedActionSetName, "Gameplay");
	if (!check(xrCreateActionSet(vr.instance, &set, &vr.action_set), "create action set")) return 0;
	if (XR_FAILED(xrStringToPath(vr.instance, "/user/hand/left", &vr.hands[0])) ||
		XR_FAILED(xrStringToPath(vr.instance, "/user/hand/right", &vr.hands[1]))) return 0;
	for (action = 0; action < NUMBER_OF_ACTIONS; action++)
	{
		XrActionCreateInfo create = { XR_TYPE_ACTION_CREATE_INFO };
		create.actionType = action <= _action_pad_touch ? XR_ACTION_TYPE_BOOLEAN_INPUT :
			action == _action_stick ? XR_ACTION_TYPE_VECTOR2F_INPUT :
			action <= _action_squeeze ? XR_ACTION_TYPE_FLOAT_INPUT :
			action == _action_haptic ? XR_ACTION_TYPE_VIBRATION_OUTPUT : XR_ACTION_TYPE_POSE_INPUT;
		create.countSubactionPaths = 2;
		create.subactionPaths = vr.hands;
		strcpy(create.actionName, names[action]);
		strcpy(create.localizedActionName, names[action]);
		if (!check(xrCreateAction(vr.action_set, &create, &vr.actions[action]), "create action")) return 0;
	}
	bindings_suggest("/interaction_profiles/oculus/touch_controller", touch_bindings,
		(uint32_t)(sizeof(touch_bindings) / sizeof(touch_bindings[0])));
	bindings_suggest("/interaction_profiles/valve/index_controller", index_bindings,
		(uint32_t)(sizeof(index_bindings) / sizeof(index_bindings[0])));
	bindings_suggest(vive_profile, vive_bindings, (uint32_t)(sizeof(vive_bindings) / sizeof(vive_bindings[0])));
	for (hand = 0; hand < 2; hand++)
	{
		XrActionSpaceCreateInfo space = { XR_TYPE_ACTION_SPACE_CREATE_INFO };
		space.poseInActionSpace.orientation.w = 1.0f;
		space.subactionPath = vr.hands[hand];
		space.action = vr.actions[_action_aim];
		if (!check(xrCreateActionSpace(vr.session, &space, &vr.aim[hand]), "create aim space")) return 0;
		space.action = vr.actions[_action_grip];
		if (!check(xrCreateActionSpace(vr.session, &space, &vr.grip[hand]), "create grip space")) return 0;
	}
	attach.countActionSets = 1;
	attach.actionSets = &vr.action_set;
	return check(xrAttachSessionActionSets(vr.session, &attach), "attach actions");
}

static int swapchains_create(void)
{
	XrViewConfigurationView views[2] = {{ XR_TYPE_VIEW_CONFIGURATION_VIEW }, { XR_TYPE_VIEW_CONFIGURATION_VIEW }};
	int64_t formats[128];
	XrEnvironmentBlendMode modes[16];
	uint32_t count, index;
	int eye, opaque = 0;
	double scale = config_real("vr.resolution_scale");

	/* GOAT H1 host_vr.c and vr.c (8176e6a, AGPL-3.0-or-later):
	   scale the runtime recommendation, cap to its limit, and align to two pixels. */
	if (!(scale >= 0.25 && scale <= 2.0))
		scale = 1.0;
	if (!check(xrEnumerateEnvironmentBlendModes(vr.instance, vr.system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
		16, &count, modes), "blend modes")) return 0;
	for (index = 0; index < count; index++) if (modes[index] == XR_ENVIRONMENT_BLEND_MODE_OPAQUE) opaque = 1;
	if (!opaque) return 0;
	if (!check(xrEnumerateViewConfigurationViews(vr.instance, vr.system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
		2, &count, views), "stereo views") || count != 2) return 0;
	if (!check(xrEnumerateSwapchainFormats(vr.session, 128, &count, formats), "swapchain formats")) return 0;
	/* sRGB runtime attachments accept linear renderer output. No CPU readback
	   or second device. The eventual renderer import must preserve this format. */
	for (index = 0; index < count; index++)
		if (formats[index] == VK_FORMAT_R8G8B8A8_SRGB || formats[index] == VK_FORMAT_B8G8R8A8_SRGB)
		{
			vr.format = (VkFormat)formats[index];
			break;
		}
	if (vr.format == VK_FORMAT_UNDEFINED) return 0;
	for (eye = 0; eye < 2; eye++)
	{
		XrSwapchainCreateInfo create = { XR_TYPE_SWAPCHAIN_CREATE_INFO };
		/* The existing renderer can sample an eye for postprocessing and the
		   desktop mirror. It never reads these images back to the CPU. */
		create.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
		create.format = vr.format;
		create.sampleCount = 1;
		create.width = (uint32_t)(views[eye].recommendedImageRectWidth * scale + 0.5);
		create.height = (uint32_t)(views[eye].recommendedImageRectHeight * scale + 0.5);
		if (create.width > views[eye].maxImageRectWidth) create.width = views[eye].maxImageRectWidth;
		if (create.height > views[eye].maxImageRectHeight) create.height = views[eye].maxImageRectHeight;
		create.width &= ~1u;
		create.height &= ~1u;
		create.faceCount = create.arraySize = create.mipCount = 1;
		if (!create.width || !create.height) return 0;
		if (!check(xrCreateSwapchain(vr.session, &create, &vr.swapchain[eye]), "create eye swapchain")) return 0;
		vr.width[eye] = create.width;
		vr.height[eye] = create.height;
		platform_log("OpenXR: %s eye %ux%u (runtime recommends %ux%u)", eye ? "right" : "left",
			vr.width[eye], vr.height[eye], views[eye].recommendedImageRectWidth, views[eye].recommendedImageRectHeight);
		if (!check(xrEnumerateSwapchainImages(vr.swapchain[eye], 0, &vr.count[eye], NULL), "eye image count") ||
			!vr.count[eye] || vr.count[eye] > 64) return 0;
		vr.images[eye] = calloc(vr.count[eye], sizeof(*vr.images[eye]));
		if (!vr.images[eye]) return 0;
		for (index = 0; index < vr.count[eye]; index++) vr.images[eye][index].type = XR_TYPE_SWAPCHAIN_IMAGE_VULKAN_KHR;
		if (!check(xrEnumerateSwapchainImages(vr.swapchain[eye], vr.count[eye], &vr.count[eye],
			(XrSwapchainImageBaseHeader *)vr.images[eye]), "eye images")) return 0;
	}
	return 1;
}

void vr_openxr_vulkan_bind(VkInstance instance, VkPhysicalDevice physical, VkDevice device,
	uint32_t queue_family, uint32_t queue_index)
{
	XrGraphicsBindingVulkan2KHR binding = { XR_TYPE_GRAPHICS_BINDING_VULKAN2_KHR };
	XrSessionCreateInfo create = { XR_TYPE_SESSION_CREATE_INFO };
	XrReferenceSpaceCreateInfo space = { XR_TYPE_REFERENCE_SPACE_CREATE_INFO };

	if (!vr.prepared) return;
	binding.instance = instance;
	binding.physicalDevice = physical;
	binding.device = device;
	binding.queueFamilyIndex = queue_family;
	binding.queueIndex = queue_index;
	create.next = &binding;
	create.systemId = vr.system;
	if (!check(xrCreateSession(vr.instance, &create, &vr.session), "create shared Vulkan session")) goto failed;
	/* One tracking space for views, controllers, joints and submission.
	 * LOCAL has no floor guarantee. Keep recentered height on that path. */
	space.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_STAGE;
	space.poseInReferenceSpace.orientation.w = 1.0f;
	if (XR_FAILED(xrCreateReferenceSpace(vr.session, &space, &vr.space)))
	{
		space.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
		if (!check(xrCreateReferenceSpace(vr.session, &space, &vr.space), "create local space")) goto failed;
	}
	vr.tracking_space = space.referenceSpaceType;
	platform_log("OpenXR: tracking reference %s", vr.tracking_space == XR_REFERENCE_SPACE_TYPE_STAGE ?
		"STAGE (calibrated floor)" : "LOCAL (recentered height, stage unavailable)");
	space.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
	if (!check(xrCreateReferenceSpace(vr.session, &space, &vr.view_space), "create view space") ||
		!actions_create() || !swapchains_create()) goto failed;
	if (vr.hand_tracking)
	{
		int hand;
		for (hand = 0; hand < 2; hand++)
		{
			XrHandTrackerCreateInfoEXT tracker = { XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT };
			tracker.hand = hand ? XR_HAND_RIGHT_EXT : XR_HAND_LEFT_EXT;
			tracker.handJointSet = XR_HAND_JOINT_SET_DEFAULT_EXT;
			if (XR_FAILED(xrCreateHandTrackerEXT(vr.session, &tracker, &vr.hand_tracker[hand])))
				vr.hand_tracker[hand] = XR_NULL_HANDLE;
		}
	}
	platform_log("OpenXR: Vulkan session and gameplay actions created");
	return;
failed:
	/* Vulkan is still owned by bgfx, so leave its device alive. */
	openxr_session_unavailable();
}

static void pose_copy(const XrPosef *in, struct vr_openxr_pose *out)
{
	out->position[0] = in->position.x; out->position[1] = in->position.y; out->position[2] = in->position.z;
	out->orientation[0] = in->orientation.x; out->orientation[1] = in->orientation.y;
	out->orientation[2] = in->orientation.z; out->orientation[3] = in->orientation.w;
	out->valid = 1;
}

static void locate_hand(XrSpace space, XrAction action, XrPath hand, struct vr_openxr_pose *out)
{
	XrActionStateGetInfo get = { XR_TYPE_ACTION_STATE_GET_INFO };
	XrActionStatePose state = { XR_TYPE_ACTION_STATE_POSE };
	XrSpaceLocation location = { XR_TYPE_SPACE_LOCATION };
	XrSpaceLocationFlags valid = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;

	get.action = action;
	get.subactionPath = hand;
	if (XR_SUCCEEDED(xrGetActionStatePose(vr.session, &get, &state)) && state.isActive &&
		XR_SUCCEEDED(xrLocateSpace(space, vr.space, vr.frame.predictedDisplayTime, &location)) &&
		(location.locationFlags & valid) == valid) pose_copy(&location.pose, out);
}

/* The top/bottom click stands in for a face button and the middle for a
   stick click. Own that action until release, even if the thumb slides. */
static void wand_pad_input(struct vr_openxr_hand *hand, int touch, int click_active, int *armed, unsigned int *button)
{
	float x = hand->stick[0], y = hand->stick[1];
	int clicked = (hand->buttons & _vr_button_stick) != 0;
	int valid = x >= -1.f && x <= 1.f && y >= -1.f && y <= 1.f;

	hand->buttons &= ~_vr_button_stick;
	if (!click_active || !clicked)
	{
		*armed = click_active;
		*button = 0;
	}
	else if (*armed)
	{
		*armed = 0;
		if (touch && valid)
		{
			float lateral = x < 0.f ? -x : x;
			if (y > 0.55f && y > lateral) *button = _vr_button_primary;
			else if (y < -0.55f && -y > lateral) *button = _vr_button_secondary;
			else if (lateral <= 0.55f && y >= -0.55f && y <= 0.55f) *button = _vr_button_stick;
		}
	}
	hand->buttons |= *button;
	if (!touch || !valid || clicked) hand->stick[0] = hand->stick[1] = 0.f;
}

/* Convert each reported finger's bend to the avatar's existing curl input.
 * Joint poses remain local to rendering. Controller actions still own input. */
static unsigned int track_finger_curls(int hand, float curls[5])
{
	static const XrHandJointEXT joints[5][3] = {
		{ XR_HAND_JOINT_INDEX_PROXIMAL_EXT, XR_HAND_JOINT_INDEX_INTERMEDIATE_EXT, XR_HAND_JOINT_INDEX_DISTAL_EXT },
		{ XR_HAND_JOINT_MIDDLE_PROXIMAL_EXT, XR_HAND_JOINT_MIDDLE_INTERMEDIATE_EXT, XR_HAND_JOINT_MIDDLE_DISTAL_EXT },
		{ XR_HAND_JOINT_RING_PROXIMAL_EXT, XR_HAND_JOINT_RING_INTERMEDIATE_EXT, XR_HAND_JOINT_RING_DISTAL_EXT },
		{ XR_HAND_JOINT_LITTLE_PROXIMAL_EXT, XR_HAND_JOINT_LITTLE_INTERMEDIATE_EXT, XR_HAND_JOINT_LITTLE_DISTAL_EXT },
		{ XR_HAND_JOINT_THUMB_METACARPAL_EXT, XR_HAND_JOINT_THUMB_PROXIMAL_EXT, XR_HAND_JOINT_THUMB_DISTAL_EXT }
	};
	XrHandJointsLocateInfoEXT locate = { XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT };
	XrHandJointLocationsEXT result = { XR_TYPE_HAND_JOINT_LOCATIONS_EXT };
	XrHandJointLocationEXT locations[XR_HAND_JOINT_COUNT_EXT];
	unsigned int valid = 0;
	int index;

	if (!vr.hand_tracker[hand])
		return 0;
	locate.baseSpace = vr.space;
	locate.time = vr.frame.predictedDisplayTime;
	result.jointCount = XR_HAND_JOINT_COUNT_EXT;
	result.jointLocations = locations;
	if (xrLocateHandJointsEXT(vr.hand_tracker[hand], &locate, &result) != XR_SUCCESS || !result.isActive)
		return 0;
	for (index = 0; index < 5; index++)
	{
		const XrHandJointLocationEXT *a = &locations[joints[index][0]];
		const XrHandJointLocationEXT *b = &locations[joints[index][1]];
		const XrHandJointLocationEXT *c = &locations[joints[index][2]];
		XrVector3f start, end;
		float denom, dot;

		if (!(a->locationFlags & b->locationFlags & c->locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT))
			continue;
		start.x = b->pose.position.x - a->pose.position.x;
		start.y = b->pose.position.y - a->pose.position.y;
		start.z = b->pose.position.z - a->pose.position.z;
		end.x = c->pose.position.x - b->pose.position.x;
		end.y = c->pose.position.y - b->pose.position.y;
		end.z = c->pose.position.z - b->pose.position.z;
		denom = sqrtf((start.x * start.x + start.y * start.y + start.z * start.z) *
			(end.x * end.x + end.y * end.y + end.z * end.z));
		if (!(denom > 0.000001f) || !isfinite(denom))
			continue;
		dot = (start.x * end.x + start.y * end.y + start.z * end.z) / denom;
		if (!isfinite(dot))
			continue;
		curls[index] = dot <= 0.f ? 1.f : dot >= 1.f ? 0.f : acosf(dot) * 0.63661977f;
		valid |= 1u << index;
	}
	return valid;
}

unsigned int vr_openxr_finger_curls(int hand, float curls[5])
{
	if (hand < 0 || hand > 1 || !curls || vr.state != XR_SESSION_STATE_FOCUSED)
		return 0;
	memcpy(curls, vr.finger_curl[hand], sizeof(vr.finger_curl[hand]));
	return vr.finger_valid[hand];
}

static void input_read(struct vr_openxr_frame *frame, int locate_poses)
{
	XrActiveActionSet active = { vr.action_set, XR_NULL_PATH };
	XrActionsSyncInfo sync = { XR_TYPE_ACTIONS_SYNC_INFO };
	int hand, action;

	if (locate_poses)
		vr.finger_valid[0] = vr.finger_valid[1] = 0;
	if (!frame->focused)
	{
		vr.pad_armed[0] = vr.pad_armed[1] = 0;
		vr.pad_button[0] = vr.pad_button[1] = 0;
		return;
	}
	sync.countActiveActionSets = 1;
	sync.activeActionSets = &active;
	/* XR_SESSION_NOT_FOCUSED is a positive result, not XR_FAILED. */
	if (xrSyncActions(vr.session, &sync) != XR_SUCCESS)
	{
		frame->focused = 0;
		vr.pad_armed[0] = vr.pad_armed[1] = 0;
		vr.pad_button[0] = vr.pad_button[1] = 0;
		return;
	}
	for (hand = 0; hand < 2; hand++)
	{
		XrActionStateGetInfo get = { XR_TYPE_ACTION_STATE_GET_INFO };
		XrActionStateVector2f stick = { XR_TYPE_ACTION_STATE_VECTOR2F };
		int click_active = 0;
		get.subactionPath = vr.hands[hand];
		for (action = _action_primary; action <= _action_menu; action++)
		{
			XrActionStateBoolean state = { XR_TYPE_ACTION_STATE_BOOLEAN };
			get.action = vr.actions[action];
			if (XR_SUCCEEDED(xrGetActionStateBoolean(vr.session, &get, &state)) && state.isActive)
			{
				if (action == _action_stick_click) click_active = 1;
				if (state.currentState) frame->hand[hand].buttons |= 1u << action;
			}
		}
		get.action = vr.actions[_action_stick];
		if (XR_SUCCEEDED(xrGetActionStateVector2f(vr.session, &get, &stick)) && stick.isActive)
		{
			frame->hand[hand].stick[0] = stick.currentState.x;
			frame->hand[hand].stick[1] = stick.currentState.y;
		}
		if (vr.vive_wand[hand])
		{
			XrActionStateBoolean touch = { XR_TYPE_ACTION_STATE_BOOLEAN };
			get.action = vr.actions[_action_pad_touch];
			wand_pad_input(&frame->hand[hand],
				XR_SUCCEEDED(xrGetActionStateBoolean(vr.session, &get, &touch)) &&
					touch.isActive && touch.currentState && stick.isActive,
				click_active, &vr.pad_armed[hand], &vr.pad_button[hand]);
		}
		for (action = _action_trigger; action <= _action_squeeze; action++)
		{
			XrActionStateFloat state = { XR_TYPE_ACTION_STATE_FLOAT };
			get.action = vr.actions[action];
			if (XR_SUCCEEDED(xrGetActionStateFloat(vr.session, &get, &state)) && state.isActive)
			{
				if (action == _action_trigger) frame->hand[hand].trigger = state.currentState;
				else frame->hand[hand].squeeze = state.currentState;
			}
		}
		if (locate_poses)
		{
			locate_hand(vr.aim[hand], vr.actions[_action_aim], vr.hands[hand], &frame->hand[hand].aim);
			locate_hand(vr.grip[hand], vr.actions[_action_grip], vr.hands[hand], &frame->hand[hand].grip);
			if (frame->hand[hand].grip.valid)
				vr.finger_valid[hand] = track_finger_curls(hand, vr.finger_curl[hand]);
		}
	}
}

int vr_openxr_tracking_read(struct vr_openxr_frame *frame)
{
	if (!frame) return 0;
	memset(frame, 0, sizeof(*frame));
	if (!vr_openxr_running()) return 0;
	if (!vr.input_ticks || GetTickCount64() - vr.input_ticks > 250) return 1;
	*frame = vr.input;
	frame->focused = vr.state == XR_SESSION_STATE_FOCUSED;
	return 1;
}

int vr_openxr_input_read(struct vr_openxr_frame *frame)
{
	int hand;

	/* Render stalls and tracking gaps must not leave fire/movement held. */
	if (!vr_openxr_tracking_read(frame)) return 0;
	for (hand = 0; hand < 2; hand++)
	{
		frame->hand[hand].buttons = 0;
		frame->hand[hand].stick[0] = frame->hand[hand].stick[1] = 0.0f;
		frame->hand[hand].trigger = frame->hand[hand].squeeze = 0.0f;
	}
	/* Reuse this frame's located poses; only digital/analog actions need a
	   fresh read before native input. Avoid a second set of pose queries. */
	input_read(frame, 0);
	if (!frame->focused) memset(frame->hand, 0, sizeof(frame->hand));
	return 1;
}

/* Remove common motion only in the game snapshot. The compositor still
 * receives the runtime's original poses. Keep rolled IPD and hand offsets. */
static void openxr_rotation_only(struct vr_openxr_frame *frame, int *previous, unsigned int *serial, int enabled)
{
	if (*previous != enabled)
	{
		*previous = enabled;
		++*serial;
	}
	frame->reference_serial = *serial;
	if (!enabled || !frame->eye[0].valid || !frame->eye[1].valid) return;
	frame->floor_space = 0;
	for (int axis = 0; axis < 3; ++axis)
	{
		float center = .5f * (frame->eye[0].position[axis] + frame->eye[1].position[axis]);
		float half = .5f * (frame->eye[1].position[axis] - frame->eye[0].position[axis]);
		frame->eye[0].position[axis] = -half;
		frame->eye[1].position[axis] = half;
		for (int hand = 0; hand < 2; ++hand)
		{
			if (frame->hand[hand].grip.valid) frame->hand[hand].grip.position[axis] -= center;
			if (frame->hand[hand].aim.valid) frame->hand[hand].aim.position[axis] -= center;
		}
	}
}

int vr_openxr_frame_begin(struct vr_openxr_frame *frame)
{
	XrEventDataBuffer event = { XR_TYPE_EVENT_DATA_BUFFER };
	XrFrameWaitInfo wait = { XR_TYPE_FRAME_WAIT_INFO };
	XrFrameBeginInfo begin = { XR_TYPE_FRAME_BEGIN_INFO };
	XrViewLocateInfo locate = { XR_TYPE_VIEW_LOCATE_INFO };
	XrViewState state = { XR_TYPE_VIEW_STATE };
	uint32_t count;
	int eye;

	memset(frame, 0, sizeof(*frame));
	memset(&vr.input, 0, sizeof(vr.input));
	vr.input_ticks = 0;
	if (!vr.session || vr.unavailable || vr.frame_begun) return 0;
	while (xrPollEvent(vr.instance, &event) == XR_SUCCESS)
	{
		if (event.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) openxr_session_unavailable();
		/* GOAT H1 host_vr.c (8176e6a, AGPL-3.0-or-later) reports the
		   resolved interaction profile on reconnect or controller changes. */
		if (event.type == XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED &&
			((const XrEventDataInteractionProfileChanged *)&event)->session == vr.session)
		{
			int hand;
			for (hand = 0; hand < 2; hand++)
			{
				XrInteractionProfileState profile = { XR_TYPE_INTERACTION_PROFILE_STATE };
				char path[XR_MAX_PATH_LENGTH] = "";
				uint32_t length;
				if (xrGetCurrentInteractionProfile(vr.session, vr.hands[hand], &profile) == XR_SUCCESS &&
					profile.interactionProfile != XR_NULL_PATH)
					xrPathToString(vr.instance, profile.interactionProfile, sizeof(path), &length, path);
				vr.vive_wand[hand] = !strcmp(path, vive_profile);
				vr.pad_armed[hand] = 0;
				vr.pad_button[hand] = 0;
				platform_log("OpenXR: %s hand profile: %s", hand ? "right" : "left", path[0] ? path : "none");
			}
		}
		if (event.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING)
		{
			const XrEventDataReferenceSpaceChangePending *changed = (const XrEventDataReferenceSpaceChangePending *)&event;
			if (changed->session == vr.session && changed->referenceSpaceType == vr.tracking_space)
			{
				vr.space_change_time = changed->changeTime;
				vr.space_change_pending = 1;
			}
		}
		if (event.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
		{
			const XrEventDataSessionStateChanged *changed = (const XrEventDataSessionStateChanged *)&event;
			if (changed->session == vr.session)
			{
				vr.state = changed->state;
				if (vr.state == XR_SESSION_STATE_READY && !vr.running)
				{
					XrSessionBeginInfo session = { XR_TYPE_SESSION_BEGIN_INFO };
					session.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
					vr.running = check(xrBeginSession(vr.session, &session), "begin session");
					if (vr.running)
				{
					vr.reference_serial++;
					platform_log("OpenXR: session running");
				}
				}
				haptics_set_session(vr.state == XR_SESSION_STATE_FOCUSED && vr.running && !vr.unavailable);
				if (vr.state == XR_SESSION_STATE_STOPPING && vr.running)
				{
					check(xrEndSession(vr.session), "end session");
					vr.running = 0;
				}
				if (vr.state == XR_SESSION_STATE_EXITING || vr.state == XR_SESSION_STATE_LOSS_PENDING)
					openxr_session_unavailable();
			}
		}
		event.type = XR_TYPE_EVENT_DATA_BUFFER;
		event.next = NULL;
	}
	if (!vr.running || vr.unavailable) return 0;
	vr.frame.type = XR_TYPE_FRAME_STATE;
	if (!check(xrWaitFrame(vr.session, &wait, &vr.frame), "wait frame") ||
		!check(xrBeginFrame(vr.session, &begin), "begin frame"))
	{
		openxr_session_unavailable();
		return 0;
	}
	vr.frame_begun = 1;
	if (vr.space_change_pending && vr.frame.predictedDisplayTime >= vr.space_change_time)
	{
		vr.reference_serial++;
		vr.space_change_pending = 0;
	}
	frame->floor_space = vr.tracking_space == XR_REFERENCE_SPACE_TYPE_STAGE;
	frame->sample_time = vr.frame.predictedDisplayTime;
	vr.views_valid = 0;
	vr.released[0] = vr.released[1] = 0;
	frame->focused = vr.state == XR_SESSION_STATE_FOCUSED;
	if (frame->focused)
	{
		static unsigned long feedback_revision;
		unsigned long revision = config_changes();
		if (feedback_revision != revision)
		{
			haptics_set_session(1);
			feedback_revision = revision;
		}
	}
	frame->display_period = (float)((double)vr.frame.predictedDisplayPeriod / 1e9);
	locate.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
	locate.displayTime = vr.frame.predictedDisplayTime;
	locate.space = vr.space;
	for (eye = 0; eye < 2; eye++) vr.views[eye].type = XR_TYPE_VIEW;
	if (XR_SUCCEEDED(xrLocateViews(vr.session, &locate, &state, 2, &count, vr.views)) && count == 2 &&
		(state.viewStateFlags & (XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_ORIENTATION_VALID_BIT)) ==
		(XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_ORIENTATION_VALID_BIT))
	{
		vr.views_valid = 1;
		for (eye = 0; eye < 2; eye++)
		{
			pose_copy(&vr.views[eye].pose, &frame->eye[eye]);
			frame->fov[eye][0] = vr.views[eye].fov.angleLeft;
			frame->fov[eye][1] = vr.views[eye].fov.angleRight;
			frame->fov[eye][2] = vr.views[eye].fov.angleUp;
			frame->fov[eye][3] = vr.views[eye].fov.angleDown;
		}
	}
	frame->should_render = vr.frame.shouldRender && vr.views_valid;
	input_read(frame, 1);
	openxr_rotation_only(frame, &vr.rotation_only, &vr.reference_serial, !strcmp(config_string("vr.aim"), "gamepad_3dof"));
	vr.input = *frame;
	vr.input_ticks = GetTickCount64();
	return 1;
}

int vr_openxr_running(void) { return vr.running && !vr.unavailable; }

int vr_openxr_vulkan_image_state(VkImage image)
{
	int eye;
	uint32_t index;

	for (eye = 0; eye < 2; eye++)
		for (index = 0; vr.images[eye] && index < vr.count[eye]; index++)
			if (vr.images[eye][index].image == image)
				return vr.owned[eye] && vr.waited[eye] && vr.acquired[eye] == index ? 1 : -1;
	return 0;
}

int vr_openxr_eye_acquire(int eye, struct vr_openxr_image *image)
{
	VkImage native;

	if (!image) return 0;
	memset(image, 0, sizeof(*image));
	native = vr_openxr_vulkan_acquire(eye);
	if (!native) return 0;
	_Static_assert(sizeof(native) == sizeof(image->handle), "Windows64 Vulkan image handle size");
	memcpy(&image->handle, &native, sizeof(native));
	image->width = vr.width[eye];
	image->height = vr.height[eye];
	image->bgra = vr.format == VK_FORMAT_B8G8R8A8_SRGB;
	return 1;
}

void vr_openxr_eye_release(int eye) { vr_openxr_vulkan_release(eye); }

VkImage vr_openxr_vulkan_acquire(int eye)
{
	XrSwapchainImageAcquireInfo acquire = { XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO };
	XrSwapchainImageWaitInfo wait = { XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO };
	XrResult result;

	if (eye < 0 || eye > 1 || !vr.frame_begun || !vr.frame.shouldRender || !vr.views_valid ||
		vr.unavailable || vr.owned[eye] || vr.released[eye]) return VK_NULL_HANDLE;
	if (!check(xrAcquireSwapchainImage(vr.swapchain[eye], &acquire, &vr.acquired[eye]), "acquire eye")) goto failed;
	vr.owned[eye] = 1;
	wait.timeout = XR_INFINITE_DURATION;
	result = xrWaitSwapchainImage(vr.swapchain[eye], &wait);
	if (!check(result, "wait eye") || result != XR_SUCCESS) goto failed;
	vr.waited[eye] = 1;
	if (vr.acquired[eye] >= vr.count[eye]) goto failed;
	return vr.images[eye][vr.acquired[eye]].image;
failed:
	openxr_session_unavailable();
	return VK_NULL_HANDLE;
}

void vr_openxr_vulkan_release(int eye)
{
	XrSwapchainImageReleaseInfo release = { XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO };

	if (eye < 0 || eye > 1 || !vr.owned[eye] || !vr.waited[eye]) return;
	if (!check(xrReleaseSwapchainImage(vr.swapchain[eye], &release), "release eye"))
	{
		openxr_session_unavailable();
		return;
	}
	vr.owned[eye] = vr.waited[eye] = 0;
	vr.released[eye] = 1;
}

/* Keep all four edges inside both eyes, including at the closest menu
 * distance. Preserve aspect and leave breathing room for eye separation. */
static float openxr_panel_width(float requested, float distance, float aspect,
	const XrView views[2], int curved)
{
	float horizontal = 0.f, vertical = 0.f, width, vertical_limit;
	float dx = views[1].pose.position.x - views[0].pose.position.x;
	float dy = views[1].pose.position.y - views[0].pose.position.y;
	float dz = views[1].pose.position.z - views[0].pose.position.z;
	float squared = dx*dx + dy*dy + dz*dz;
	float separation = squared > 0.f && squared < .01f ? sqrtf(squared) : 0.f;
	int eye;
	/* Reduce the angles before projecting. This saves two tangents per
	   menu frame and keeps the same limiting edges on asymmetric views. */
	for (eye = 0; eye < 2; ++eye)
	{
		const XrFovf *f = &views[eye].fov;
		float h = fminf(-f->angleLeft, f->angleRight);
		float v = fminf(f->angleUp, -f->angleDown);
		if (!(h > 0.f && v > 0.f)) continue;
		if (!horizontal || h < horizontal) horizontal = h;
		if (!vertical || v < vertical) vertical = v;
	}
	if (!horizontal || !(distance > 0.f && aspect > 0.f)) return requested;
	vertical_limit = 1.6f * distance * aspect * tanf(vertical);
	width = fminf(requested, vertical_limit);
	/* Each eye is half an IPD from the VIEW origin. On a cylinder
	   the edge depth is distance*cos(half angle), increasing disparity. */
	float limit = 1.6f * distance * tanf(horizontal);
	float slope = .5f * width / distance;
	float margin = curved ? separation * sqrtf(1.f + slope*slope) : separation;
	if (limit > margin) width = fminf(width, limit - margin);
	/* A cylinder's top corners are closer than its centre. Their
	 * projected height grows by angle/sin(angle) relative to a quad
	 * of equal angular width. Preserve aspect and pointer alignment. */
	if (curved && width > 0.f)
	{
		float angle = atanf(.5f * width / distance);
		width = fminf(width, vertical_limit * sinf(angle) / angle);
	}
	return width;
}

/* Keep the same angular width as the fitted quad. The cylinder pose is
   its axis at the viewer, not the centre of the visible surface. */
static void openxr_curve_menu(const XrCompositionLayerQuad *panel, XrCompositionLayerCylinderKHR *curve)
{
	curve->space = panel->space;
	curve->eyeVisibility = panel->eyeVisibility;
	curve->subImage = panel->subImage;
	curve->pose.orientation.w = 1.f;
	curve->radius = -panel->pose.position.z;
	curve->centralAngle = 2.f * atanf(.5f * panel->size.width / curve->radius);
	curve->aspectRatio = panel->size.width / panel->size.height;
}

/* Intersect the controller's -Z ray with the submitted VIEW-space panel.
   For a cylinder the image height follows arc length, not chord length. */
static int openxr_menu_hit(float x, float y, float z, float dx, float dy, float dz,
	float width, float height, float distance, float angle, float *u, float *v)
{
	float t;
	if (!(dz < -0.00001f && distance > 0 && width > 0 && height > 0)) return 0;
	if (angle > 0)
	{
		float a = dx * dx + dz * dz, b = x * dx + z * dz;
		float c = x * x + z * z - distance * distance;
		if (!(c < 0)) return 0;
		t = (sqrtf(b * b - a * c) - b) / a;
		*u = .5f + atan2f(x + dx * t, -(z + dz * t)) / angle;
		height *= distance * angle / width;
	}
	else
	{
		t = (-distance - z) / dz;
		*u = .5f + (x + dx * t) / width;
	}
	*v = .5f - (y + dy * t) / height;
	return t > 0 && *u >= 0 && *u < 1 && *v >= 0 && *v < 1;
}

static int openxr_menu_press(float trigger, int *armed)
{
	if (trigger <= .25f) *armed = 1;
	if (!*armed || !(trigger >= .75f)) return 0;
	*armed = 0;
	return 1;
}

/* Compare against the last delivered hover, not the previous sample.
 * Slow intentional motion accumulates, but idle tracking noise cannot
 * continuously take focus back from stick or button navigation. */
static int openxr_menu_motion(float du, float dv, float aspect)
{
	return fabsf(du) * aspect >= 1.f / 240.f || fabsf(dv) >= 1.f / 240.f;
}

static void openxr_menu_sample(const XrCompositionLayerQuad *panel, float angle)
{
	int hand = vr_openxr_pointer_hand(&vr.input);
	XrSpaceLocation loc = { XR_TYPE_SPACE_LOCATION };
	XrSpaceLocationFlags valid = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
	XrQuaternionf q;
	float u, v;
	if (!vr.input.focused || !vr.input.hand[hand].aim.valid ||
		XR_FAILED(xrLocateSpace(vr.aim[hand], vr.view_space, vr.frame.predictedDisplayTime, &loc)) ||
		(loc.locationFlags & valid) != valid) goto miss;
	q = loc.pose.orientation;
	if (!openxr_menu_hit(loc.pose.position.x, loc.pose.position.y, loc.pose.position.z,
		-2*(q.x*q.z + q.w*q.y), 2*(q.w*q.x - q.y*q.z), 2*(q.x*q.x + q.y*q.y) - 1,
		panel->size.width, panel->size.height, -panel->pose.position.z, angle, &u, &v)) goto miss;
	if (!vr.pointer.ticks || vr.input_ticks - vr.pointer.ticks > 250 || hand != vr.pointer.hand ||
		vr.pointer.reference_serial != vr.reference_serial)
	{
		memset(&vr.pointer, 0, sizeof(vr.pointer));
		vr.pointer.reference_serial = vr.reference_serial;
		vr.pointer.moved = 1;
		vr.pointer.u = u;
		vr.pointer.v = v;
	}
	vr.pointer.ticks = vr.input_ticks;
	vr.pointer.hand = hand;
	if (!vr.pointer.click)
	{
		vr.pointer.click = openxr_menu_press(vr.input.hand[hand].trigger, &vr.pointer.armed);
		if (vr.pointer.click || openxr_menu_motion(u - vr.pointer.u, v - vr.pointer.v,
			panel->size.width / panel->size.height))
		{
			vr.pointer.u = u;
			vr.pointer.v = v;
			vr.pointer.moved = 1;
		}
	}
	return;
miss:
	memset(&vr.pointer, 0, sizeof(vr.pointer));
}

int vr_openxr_menu_pointer(float *u, float *v, int *click, int *moved)
{
	if (!vr.pointer.ticks || !vr_openxr_running() || vr.state != XR_SESSION_STATE_FOCUSED ||
		GetTickCount64() - vr.pointer.ticks > 250) return 0;
	*u = vr.pointer.u;
	*v = vr.pointer.v;
	*click = vr.pointer.click;
	*moved = vr.pointer.moved;
	vr.pointer.moved = vr.pointer.click = 0;
	return 1;
}

void vr_openxr_frame_end(enum vr_openxr_layer mode, float menu_aspect)
{
	XrFrameEndInfo end = { XR_TYPE_FRAME_END_INFO };
	XrCompositionLayerProjection projection = { XR_TYPE_COMPOSITION_LAYER_PROJECTION };
	XrCompositionLayerQuad menu = { XR_TYPE_COMPOSITION_LAYER_QUAD };
	XrCompositionLayerCylinderKHR curve = { XR_TYPE_COMPOSITION_LAYER_CYLINDER_KHR };
	XrCompositionLayerProjectionView views[2] = {{ XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW },
		{ XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW }};
	const XrCompositionLayerBaseHeader *layer = (const XrCompositionLayerBaseHeader *)&projection;
	int eye;

	if (!vr.frame_begun) return;
	end.displayTime = vr.frame.predictedDisplayTime;
	end.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
	if (mode == _vr_layer_stereo && !vr.unavailable && vr.frame.shouldRender && vr.views_valid &&
		vr.released[0] && vr.released[1] && !vr.owned[0] && !vr.owned[1])
	{
		for (eye = 0; eye < 2; eye++)
		{
			views[eye].pose = vr.views[eye].pose;
			views[eye].fov = vr.views[eye].fov;
			views[eye].subImage.swapchain = vr.swapchain[eye];
			views[eye].subImage.imageRect.extent.width = (int32_t)vr.width[eye];
			views[eye].subImage.imageRect.extent.height = (int32_t)vr.height[eye];
		}
		projection.space = vr.space;
		projection.viewCount = 2;
		projection.views = views;
		end.layerCount = 1;
		end.layers = &layer;
	}
	else if ((mode == _vr_layer_menu || mode == _vr_layer_cinematic) && !vr.unavailable && vr.frame.shouldRender &&
		vr.view_space && menu_aspect > 0.0f && vr.released[0] && !vr.owned[0] && !vr.owned[1])
	{
		/* OpenH1's head-locked quad approach, using the existing left image
		   when native menus or cinematics own the frame. */
		menu.space = vr.view_space;
		menu.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
		menu.subImage.swapchain = vr.swapchain[0];
		menu.subImage.imageRect.extent.width = (int32_t)vr.width[0];
		menu.subImage.imageRect.extent.height = (int32_t)vr.height[0];
		menu.pose.orientation.w = 1.0f;
		float distance = (float)config_real("vr.menu_distance");
		menu.pose.position.z = distance >= 1.f && distance <= 3.f ? -distance : -1.5f;
		float width = (float)config_real("vr.menu_width");
		menu.size.width = width >= 1.f && width <= 2.f ? width : 1.5f;
		int curved = mode == _vr_layer_menu && vr.cylinder && config_boolean("vr.curved_menu");
		/* Fit cinematic subtitles inside both eyes too. */
		if (vr.views_valid)
			menu.size.width = openxr_panel_width(menu.size.width, -menu.pose.position.z, menu_aspect, vr.views, curved);
		menu.size.height = menu.size.width / menu_aspect;
		layer = (const XrCompositionLayerBaseHeader *)&menu;
		if (curved)
		{
			openxr_curve_menu(&menu, &curve);
			layer = (const XrCompositionLayerBaseHeader *)&curve;
		}
		end.layerCount = 1;
		end.layers = &layer;
	}
	if (mode == _vr_layer_menu && end.layerCount && config_boolean("vr.menu_pointer"))
		openxr_menu_sample(&menu, curve.centralAngle);
	else
		memset(&vr.pointer, 0, sizeof(vr.pointer));
	if (!check(xrEndFrame(vr.session, &end), "end frame")) openxr_session_unavailable();
	else if (end.layerCount)
	{
		if (!(vr.submitted_layers & (1u << mode)))
		{
			vr.submitted_layers |= 1u << mode;
			platform_log("OpenXR: first %s layer submitted", mode == _vr_layer_stereo ? "stereo" :
				mode == _vr_layer_cinematic ? "cinematic" : "menu");
		}
		if (mode == _vr_layer_cinematic)
			vr.cinematic_presented = 1;
		else if (mode == _vr_layer_stereo && vr.cinematic_presented)
		{
			vr.cinematic_presented = 0;
			platform_log("OpenXR: stereo resumed after cinematic");
		}
	}
	vr.frame_begun = 0;
}

static void submit_haptic(int hand, float amplitude, float seconds, int motor)
{
	XrHapticActionInfo info = { XR_TYPE_HAPTIC_ACTION_INFO };
	XrHapticVibration vibration = { XR_TYPE_HAPTIC_VIBRATION };

	if (hand < 0 || hand > 1) return;

	AcquireSRWLockExclusive(&haptics_lock);
	if (haptics.session && (!motor || GetTickCount64() >= haptics.pulse_until[hand]))
	{
		info.action = haptics.action;
		info.subactionPath = haptics.hands[hand];
		if (amplitude > 0.0f && seconds > 0.0f && haptics.strength > 0.0f)
		{
			vibration.amplitude = haptics.strength * (amplitude > 1.0f ? 1.0f : amplitude);
			vibration.duration = (XrDuration)((seconds > 1.0f ? 1.0f : seconds) * 1e9);
			vibration.frequency = XR_FREQUENCY_UNSPECIFIED;
			/* OpenXR replaces the current pulse on this hand. Keep stronger
			 * recoil or damage when a grip cue fits entirely inside it. */
			{
				unsigned long long until = GetTickCount64() + (unsigned long long)(vibration.duration / 1000000);
				if ((motor || until > haptics.pulse_until[hand] ||
					vibration.amplitude > haptics.pulse_strength[hand]) &&
					xrApplyHapticFeedback(haptics.session, &info,
						(const XrHapticBaseHeader *)&vibration) == XR_SUCCESS)
				{
					haptics.active[hand] = 1;
					if (!motor)
					{
						haptics.pulse_until[hand] = until;
						haptics.pulse_strength[hand] = vibration.amplitude;
					}
				}
			}
		}
		else if (haptics.active[hand])
		{
			xrStopHapticFeedback(haptics.session, &info);
			haptics.active[hand] = 0;
			haptics.pulse_until[hand] = 0;
		}
	}
	ReleaseSRWLockExclusive(&haptics_lock);
}

void vr_openxr_haptic(int hand, float amplitude, float seconds)
{
	submit_haptic(hand, amplitude, seconds, 0);
}

/* An idle gamepad motor refresh must not cancel a tracked action cue. */
void vr_openxr_motor(int hand, float amplitude, float seconds)
{
	submit_haptic(hand, amplitude, seconds, 1);
}
