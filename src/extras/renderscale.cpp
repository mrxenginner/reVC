#include "common.h"

#ifdef RENDER_SCALE

#include "main.h"
#include "RwHelper.h"
#include "postfx.h"
#include "postprocessing.h"
#include "renderscale.h"
#include "hdr.h"

#ifdef RW_D3D9
namespace rwdevice = rw::d3d;
#endif
#ifdef RW_OPENGL
namespace rwdevice = rw::gl3;
#endif

#define FSR_SHARPNESS 0.87f // 0.2 stops below the highest, which is AMD's default

int8 CRenderScale::ms_nScale = SCALE_100;
int8 CRenderScale::ms_nUpscaling = UPSCALING_FSR1;
bool CRenderScale::ms_bActive = false;
bool CRenderScale::ms_bDidFXAA = false;
bool CRenderScale::ms_bOpened = false;
RwRaster *CRenderScale::ms_pRaster = nil;

// Same order as renderScales in MenuScreensCustom.cpp. The ones below 100 are the quality modes of FSR
static const int32 aScales[CRenderScale::NUM_SCALES] = { 50, 59, 67, 77, 100, 125, 150, 200 };

static PostShader easuShader;
static PostShader rcasShader;

// Size that the graphics card couldn't do, so we don't try it in every frame
static int32 nFailedWidth, nFailedHeight;

bool
CRenderScale::GetDefault(const void *setting, float &value)
{
	if (setting == &ms_nScale)
		value = SCALE_100;
	else if (setting == &ms_nUpscaling)
		value = UPSCALING_FSR1;
	else
		return false;
	return true;
}

void
CRenderScale::Open(void)
{
	ms_bOpened = true;

#ifdef RW_D3D9
#include D3DSHADER(shaders/obj/fsrEasu_PS.inc, shaders/d3d11/fsrEasu_PS.inc)
	easuShader = rw::d3d::createPixelShader(fsrEasu_PS_cso);
#include D3DSHADER(shaders/obj/fsrRcas_PS.inc, shaders/d3d11/fsrRcas_PS.inc)
	rcasShader = rw::d3d::createPixelShader(fsrRcas_PS_cso);
#endif
#ifdef RW_OPENGL
	using namespace rw::gl3;
#include "shaders/obj/im2d_vert.inc"
#include "shaders/obj/fsrEasu_frag.inc"
#include "shaders/obj/fsrRcas_frag.inc"
	const char *vs[] = { shaderDecl, header_vert_src, im2d_vert_src, nil };
	const char *easuFS[] = { shaderDecl, header_frag_src, fsrEasu_frag_src, nil };
	const char *rcasFS[] = { shaderDecl, header_frag_src, fsrRcas_frag_src, nil };
	easuShader = Shader::create(vs, easuFS);
	rcasShader = Shader::create(vs, rcasFS);
#endif
	if (easuShader == nil || rcasShader == nil)
		debug("FSR isn't supported by the graphics driver\n");
}

void
CRenderScale::CloseRaster(void)
{
	if (ms_pRaster) {
		RwRasterDestroy(ms_pRaster);
		ms_pRaster = nil;
	}
	rwdevice::freeSceneBuffer();
}

void
CRenderScale::Close(void)
{
	Cancel(Scene.camera); // window can be resized in the middle of a frame
	CloseRaster();
	CPostProcessing::DestroyShader(easuShader);
	CPostProcessing::DestroyShader(rcasShader);
	ms_bOpened = false;
	nFailedWidth = nFailedHeight = 0;
}

bool
CRenderScale::OpenRaster(int32 width, int32 height)
{
	if (ms_pRaster && RwRasterGetWidth(ms_pRaster) == width && RwRasterGetHeight(ms_pRaster) == height)
		return true;
	if (ms_pRaster)
		RwRasterDestroy(ms_pRaster);
#ifdef RW_OPENGL
	// OpenGL ES can only copy from a multisampled buffer if the format is the same
	ms_pRaster = RwRasterCreate(width, height, 32, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888);
#else
	ms_pRaster = RwRasterCreate(width, height, 32, rwRASTERTYPECAMERATEXTURE);
#endif
	return ms_pRaster != nil;
}

void
CRenderScale::Begin(RwCamera *cam)
{
	ms_bDidFXAA = false;

	int32 scale = aScales[ms_nScale];
	int32 width = RwRasterGetWidth(RwCameraGetRaster(cam)) * scale / 100;
	int32 height = RwRasterGetHeight(RwCameraGetRaster(cam)) * scale / 100;
	if (scale == 100 || width < 1 || height < 1) {
		CloseRaster();
		nFailedWidth = nFailedHeight = 0;
		return;
	}
	if (width == nFailedWidth && height == nFailedHeight)
		return;

	// The buffer first, because it knows the limits of the graphics card
	ms_bActive = rwdevice::beginSceneBuffer(cam, width, height);
	if (ms_bActive && !OpenRaster(width, height))
		Cancel(cam);
	if (!ms_bActive) {
		debug("Can't draw with %d x %d pixels, using the size of the screen\n", width, height);
		CloseRaster();
		nFailedWidth = width;
		nFailedHeight = height;
	}
}

void
CRenderScale::Cancel(RwCamera *cam)
{
	if (ms_bActive)
		rwdevice::endSceneBuffer(cam);
	ms_bActive = false;
}

void
CRenderScale::End(RwCamera *cam)
{
	if (!ms_bActive)
		return;

	PUSH_RENDERGROUP("CRenderScale::End");

	float width = RwRasterGetWidth(ms_pRaster);
	float height = RwRasterGetHeight(ms_pRaster);
	float screenWidth = RwRasterGetWidth(RwCameraGetRaster(cam));
	float screenHeight = RwRasterGetHeight(RwCameraGetRaster(cam));
	bool upscale = width < screenWidth;

	CPostProcessing::SetRenderStates();

	bool copied = rwdevice::copySceneBuffer(ms_pRaster);
	if (copied && upscale && CPostProcessing::ms_bFXAA) {
		// Works best on the pixels that were drawn, and FSR would sharpen the jagged edges
		CPostProcessing::RenderFXAA(cam, ms_pRaster);
		ms_bDidFXAA = true;
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
		copied = rwdevice::copySceneBuffer(ms_pRaster);
	}

	Cancel(cam);

	if (copied) {
		// Only has the depth of an older frame
		RwRGBA black = { 0, 0, 0, 255 };
		RwCameraClear(cam, &black, rwCAMERACLEARZ);

		bool fsr = upscale && ms_nUpscaling == UPSCALING_FSR1;
		if (fsr && !ms_bOpened)
			Open();
		if (fsr && easuShader && rcasShader) {
			float consts[1][4] = {
				{ 1.0f / width, 1.0f / height, width, height }
			};
			RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
			CPostProcessing::DrawRaster(cam, easuShader, ms_pRaster, screenWidth, screenHeight, HALFPX, consts, 1);
			RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
			CPostProcessing::RenderSharpening(cam, rcasShader, FSR_SHARPNESS);
		} else
		{
			PostShader shader = nil;
			float consts[1][4] = { { 0.0f, 0.0f, 0.0f, 0.0f } };
#ifdef HDR_OUTPUT
			shader = CHDR::GetCopyShader();
#endif
			CPostProcessing::DrawRaster(cam, shader, ms_pRaster, screenWidth, screenHeight, HALFPX, consts, 1);
		}
	}

	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
	DefinedState();

	POP_RENDERGROUP();
}

#endif
