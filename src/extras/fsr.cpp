#define WITHD3D
#include "common.h"

#ifdef FSR_UPSCALING

#include <d3d12.h>
#include "dx12/ffx_api_dx12.h"
#include "ffx_upscale.h"

#include "main.h"
#include "Timer.h"
#include "Renderer.h"
#include "motionvectors.h"
#include "fsr.h"

//#define FSR_CHECKS // the library looks for mistakes in what it gets

#define MAX_LIBRARY_VERSIONS 16

// Between the last use of a context and removing it, and between that and the next context.
// More than what the graphics card and its driver can still be working on
#define WAIT_FRAMES 4

// What counts as a light or particle, and how much less the frames before are used there. From AMD's example
#define REACTIVE_SCALE 1.0f
#define REACTIVE_THRESHOLD 0.2f
#define REACTIVE_VALUE 0.9f

void *CFSR::ms_pContext = nil;
int32 CFSR::ms_nVersion = 0;
bool CFSR::ms_bFailed = false;
bool CFSR::ms_bReset = false;
bool CFSR::ms_bHDR = false;
bool CFSR::ms_bOpaqueCopied = false;
int32 CFSR::ms_nWidth = 0;
int32 CFSR::ms_nHeight = 0;
int32 CFSR::ms_nScreenWidth = 0;
int32 CFSR::ms_nScreenHeight = 0;
int32 CFSR::ms_nWaitFrames = 0;
RwRaster *CFSR::ms_pOutput = nil;
RwRaster *CFSR::ms_pOpaque = nil;
RwRaster *CFSR::ms_pReactive = nil;

static bool bLoaded;
static PfnFfxCreateContext pfnCreateContext;
static PfnFfxDestroyContext pfnDestroyContext;
static PfnFfxQuery pfnQuery;
static PfnFfxDispatch pfnDispatch;

static uint64 aVersionIds[CFSR::NUM_VERSIONS]; // 0 if the graphics card can't do it

static void
Message(uint32_t type, const wchar_t *message)
{
	debug("FSR: %ls\n", message);
}

void
CFSR::Load(void)
{
	bLoaded = true;

	HMODULE dll = LoadLibraryA("amd_fidelityfx_loader_dx12.dll");
	if (dll == nil) {
		debug("FSR: amd_fidelityfx_loader_dx12.dll couldn't be loaded\n");
		return;
	}
	pfnCreateContext = (PfnFfxCreateContext)GetProcAddress(dll, "ffxCreateContext");
	pfnDestroyContext = (PfnFfxDestroyContext)GetProcAddress(dll, "ffxDestroyContext");
	pfnQuery = (PfnFfxQuery)GetProcAddress(dll, "ffxQuery");
	pfnDispatch = (PfnFfxDispatch)GetProcAddress(dll, "ffxDispatch");
	if (pfnCreateContext == nil || pfnDestroyContext == nil || pfnQuery == nil || pfnDispatch == nil)
		return;

	// Only the ones that work with the graphics card. The driver can have newer ones than the files
	uint64_t num = MAX_LIBRARY_VERSIONS;
	uint64_t ids[MAX_LIBRARY_VERSIONS];
	const char *names[MAX_LIBRARY_VERSIONS];
	ffxQueryDescGetVersions query = {};
	query.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
	query.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
	query.device = rw::d3d::getD3D12Device();
	query.outputCount = &num;
	query.versionIds = ids;
	query.versionNames = names;
	if (pfnQuery(nil, &query.header) != FFX_API_RETURN_OK)
		return;

	int32 newest[NUM_VERSIONS] = { -1, -1 };
	for (uint32 i = 0; i < num && i < MAX_LIBRARY_VERSIONS; i++) {
		int major = 0, minor = 0, patch = 0;
		const char *name = names[i];
		if (name == nil)
			continue;
		debug("FSR: found version %s\n", name);
		while (*name != '\0' && (*name < '0' || *name > '9'))
			name++;
		if (sscanf(name, "%d.%d.%d", &major, &minor, &patch) < 2)
			continue;
		int32 version = major == 3 ? VERSION_3 : major == 4 ? VERSION_4 : -1;
		if (version != -1 && minor * 1000 + patch > newest[version]) {
			newest[version] = minor * 1000 + patch;
			aVersionIds[version] = ids[i];
		}
	}
}

bool
CFSR::IsAvailable(int32 version)
{
	if (!bLoaded)
		Load();
	return aVersionIds[version] != 0;
}

bool
CFSR::CreateContext(void)
{
	ffxOverrideVersion version = {};
	version.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
	version.versionId = aVersionIds[ms_nVersion];

	ffxCreateBackendDX12Desc backend = {};
	backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12;
	backend.header.pNext = &version.header;
	backend.device = (ID3D12Device*)rw::d3d::getD3D12Device();

	ffxCreateContextDescUpscaleVersion api = {};
	api.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE_VERSION;
	api.header.pNext = &backend.header;
	api.version = FFX_UPSCALER_VERSION;

	ffxCreateContextDescUpscale desc = {};
	desc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
	desc.header.pNext = &api.header;
	desc.flags = FFX_UPSCALE_ENABLE_AUTO_EXPOSURE | FFX_UPSCALE_ENABLE_NON_LINEAR_COLORSPACE;
	if (ms_bHDR)
		desc.flags |= FFX_UPSCALE_ENABLE_HIGH_DYNAMIC_RANGE;
#ifdef FSR_CHECKS
	desc.flags |= FFX_UPSCALE_ENABLE_DEBUG_CHECKING;
#endif
	desc.maxRenderSize.width = ms_nWidth;
	desc.maxRenderSize.height = ms_nHeight;
	desc.maxUpscaleSize.width = ms_nScreenWidth;
	desc.maxUpscaleSize.height = ms_nScreenHeight;
	desc.fpMessage = Message;

	ffxReturnCode_t result = pfnCreateContext(&ms_pContext, &desc.header, nil);
	if (result != FFX_API_RETURN_OK) {
		debug("FSR: context couldn't be created, error %u\n", result);
		rw::d3d::waitForD3D12(); // tells if the graphics card is the reason
		ms_pContext = nil;
		return false;
	}
	return true;
}

static RwRaster*
CreateRaster(int32 width, int32 height)
{
	return RwRasterCreate(width, height, 32, rwRASTERTYPECAMERATEXTURE);
}

static void
DestroyRaster(RwRaster *&raster)
{
	if (raster)
		RwRasterDestroy(raster);
	raster = nil;
}

bool
CFSR::OpenRasters(void)
{
	ms_pOutput = CreateRaster(ms_nScreenWidth, ms_nScreenHeight);
	if (ms_pOutput == nil || !rw::d3d::makeShaderWritable(ms_pOutput))
		return false;
	if (ms_nVersion != VERSION_3)
		return true; // FSR 4 finds lights and particles by itself
	ms_pOpaque = CreateRaster(ms_nWidth, ms_nHeight);
	ms_pReactive = CreateRaster(ms_nWidth, ms_nHeight);
	return ms_pOpaque && ms_pReactive && rw::d3d::makeShaderWritable(ms_pReactive, true);
}

bool
CFSR::Open(int32 version, int32 width, int32 height, int32 screenWidth, int32 screenHeight)
{
	if (!IsAvailable(version))
		return false;
	ms_bOpaqueCopied = false;

	bool hdr = !!rw::d3d::isHDRActive(); // can change while playing
	if (version == ms_nVersion && hdr == ms_bHDR && width == ms_nWidth && height == ms_nHeight &&
		screenWidth == ms_nScreenWidth && screenHeight == ms_nScreenHeight) {
		if (IsWaiting()) {
			// Changed back before it was closed
			ms_nWaitFrames = 0;
			ms_bReset = true;
		}
		return !ms_bFailed;
	}

	if (!CloseLater())
		return false;
	Close();
	ms_nVersion = version;
	ms_bHDR = hdr;
	ms_nWidth = width;
	ms_nHeight = height;
	ms_nScreenWidth = screenWidth;
	ms_nScreenHeight = screenHeight;
	ms_bReset = true;
	if (!OpenRasters() || !CreateContext()) {
		Close();
		// Don't try the same in every frame
		ms_nVersion = version;
		ms_nWidth = width;
		ms_nHeight = height;
		ms_nScreenWidth = screenWidth;
		ms_nScreenHeight = screenHeight;
		ms_bFailed = true;
		return false;
	}
	return true;
}

bool
CFSR::CloseLater(void)
{
	if (ms_pContext) {
		if (++ms_nWaitFrames > WAIT_FRAMES) {
			Close();
			ms_nWaitFrames = WAIT_FRAMES;
		}
		return false;
	}
	if (ms_nWaitFrames > 0)
		ms_nWaitFrames--;
	return ms_nWaitFrames == 0;
}

void
CFSR::Close(void)
{
	if (ms_pContext) {
		rw::d3d::waitForD3D12();
		ffxReturnCode_t result = pfnDestroyContext(&ms_pContext, nil);
		if (result != FFX_API_RETURN_OK)
			debug("FSR: context couldn't be destroyed, error %u\n", result);
		ms_pContext = nil;
	}
	ms_nWaitFrames = 0;
	DestroyRaster(ms_pOutput);
	DestroyRaster(ms_pOpaque);
	DestroyRaster(ms_pReactive);
	ms_nWidth = ms_nHeight = 0;
	ms_nScreenWidth = ms_nScreenHeight = 0;
	ms_bFailed = false;
	ms_bOpaqueCopied = false;
}

void
CFSR::CopyOpaque(void)
{
	// The inside of a car is drawn after this, but has motion vectors and is no light
	if (ms_pOpaque && !CRenderer::IsFirstPersonVehicleVisible())
		ms_bOpaqueCopied = !!rw::d3d::copySceneBuffer(ms_pOpaque);
}

static FfxApiResource
UseTexture(void *texture, bool write)
{
	return ffxApiGetResourceDX12((ID3D12Resource*)rw::d3d::useD3D12Texture(texture, write),
		write ? FFX_API_RESOURCE_STATE_UNORDERED_ACCESS : FFX_API_RESOURCE_STATE_COMPUTE_READ);
}

static FfxApiResource
UseRaster(RwRaster *raster, bool write)
{
	return UseTexture(GETD3DRASTEREXT(raster)->texture, write);
}

RwRaster*
CFSR::Render(RwCamera *cam, RwRaster *raster)
{
	void *motion = rw::d3d::getMotionTexture();
	void *depth = rw::d3d::getMotionDepthTexture();
	if (ms_pContext == nil || motion == nil || depth == nil) {
		ms_bReset = true;
		return nil;
	}

	void *commandList = rw::d3d::beginD3D12Commands();
	FfxApiResource color = UseRaster(raster, false);
	ffxReturnCode_t result = FFX_API_RETURN_OK;

	bool reactive = ms_pReactive && ms_bOpaqueCopied;
	if (reactive) {
		ffxDispatchDescUpscaleGenerateReactiveMask mask = {};
		mask.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE_GENERATEREACTIVEMASK;
		mask.commandList = commandList;
		mask.colorOpaqueOnly = UseRaster(ms_pOpaque, false);
		mask.colorPreUpscale = color;
		mask.outReactive = UseRaster(ms_pReactive, true);
		mask.renderSize.width = ms_nWidth;
		mask.renderSize.height = ms_nHeight;
		mask.scale = REACTIVE_SCALE;
		mask.cutoffThreshold = REACTIVE_THRESHOLD;
		mask.binaryValue = REACTIVE_VALUE;
		mask.flags = FFX_UPSCALE_AUTOREACTIVEFLAGS_APPLY_THRESHOLD | FFX_UPSCALE_AUTOREACTIVEFLAGS_USE_COMPONENTS_MAX;
		if (ms_bHDR)
			mask.flags |= FFX_UPSCALE_AUTOREACTIVEFLAGS_APPLY_TONEMAP;
		result = pfnDispatch(&ms_pContext, &mask.header);
		if (result != FFX_API_RETURN_OK)
			reactive = false;
	}

	const float *jitter = CMotionVectors::GetJitter();
	ffxDispatchDescUpscale desc = {};
	desc.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
	desc.commandList = commandList;
	desc.color = color;
	desc.depth = UseTexture(depth, false);
	desc.motionVectors = UseTexture(motion, false);
	if (reactive)
		desc.reactive = UseRaster(ms_pReactive, false);
	desc.output = UseRaster(ms_pOutput, true);
	desc.jitterOffset.x = jitter[0];
	desc.jitterOffset.y = jitter[1];
	desc.motionVectorScale.x = 1.0f;
	desc.motionVectorScale.y = 1.0f;
	desc.renderSize.width = ms_nWidth;
	desc.renderSize.height = ms_nHeight;
	desc.upscaleSize.width = ms_nScreenWidth;
	desc.upscaleSize.height = ms_nScreenHeight;
	desc.frameTimeDelta = Clamp(CTimer::GetTimeStepNonClippedInMilliseconds(), 1.0f, 100.0f);
	desc.preExposure = 1.0f;
	desc.reset = ms_bReset || CMotionVectors::WasReset();
	desc.cameraNear = RwCameraGetNearClipPlane(cam);
	desc.cameraFar = RwCameraGetFarClipPlane(cam);
	desc.cameraFovAngleVertical = 2.0f * Atan(RwCameraGetViewWindow(cam)->y);
	desc.viewSpaceToMetersFactor = 1.0f;
	desc.flags = ms_bHDR ? 0 : FFX_UPSCALE_FLAG_NON_LINEAR_COLOR_SRGB;
	if (desc.output.resource)
		result = pfnDispatch(&ms_pContext, &desc.header);
	else
		result = FFX_API_RETURN_ERROR;
	rw::d3d::endD3D12Commands();

	ms_bReset = false;
	if (result != FFX_API_RETURN_OK) {
		debug("FSR: upscaling failed, error %u\n", result);
		rw::d3d::waitForD3D12();
		ms_bFailed = true;
		return nil;
	}
	return ms_pOutput;
}

int32
CFSR::GetNumJitterPhases(void)
{
	// AMD's formula: every pixel of the screen gets 8 samples
	float ratio = (float)ms_nScreenWidth / ms_nWidth;
	return Ceil(8.0f * ratio * ratio);
}

float
CFSR::GetMipBias(void)
{
	return log2f((float)ms_nWidth / ms_nScreenWidth) - 1.0f;
}

#endif
