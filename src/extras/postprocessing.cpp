#define WITHD3D
#include "common.h"

#ifdef POST_PROCESSING

#include "main.h"
#include "RwHelper.h"
#include "Timer.h"
#include "postfx.h"
#include "postprocessing.h"
#include "renderscale.h"

// What the highest value of the settings means
#define MAX_SHARPNESS 0.2f // more would divide by zero
#define MAX_FILM_GRAIN 0.15f
#define MAX_VIGNETTE 0.7f
#define MAX_CHROMATIC_ABERRATION 0.012f

#define FILM_GRAIN_TIME 42 // ms, about as fast as film. Doesn't depend on the frame rate

bool CPostProcessing::ms_bOpened = false;
bool CPostProcessing::ms_bFXAA = false;
float CPostProcessing::ms_fContrast = 1.0f;
float CPostProcessing::ms_fSharpness = 0.0f;
float CPostProcessing::ms_fFilmGrain = 0.0f;
float CPostProcessing::ms_fVignette = 0.0f;
float CPostProcessing::ms_fChromaticAberration = 0.0f;

static RwIm2DVertex Vertex[4];
static RwImVertexIndex Index[6] = { 0, 1, 2, 0, 2, 3 };

// In the order of the registers in D3D9
enum {
	CONST_TEXELSIZE,
	CONST_PICTURE,
	CONST_AMOUNTS,
	CONST_EXTRAS,
	NUM_CONSTS
};

#ifdef RW_D3D9
#define FIRST_REGISTER 10
#endif
#ifdef RW_OPENGL
static int32 aUniforms[NUM_CONSTS];
#endif

static PostShader fxaaShader;
static PostShader combinedShader;

bool
CPostProcessing::GetDefault(const void *setting, float &value)
{
	if (setting == &ms_fContrast)
		value = 1.0f;
	else if (setting == &ms_bFXAA || setting == &ms_fSharpness || setting == &ms_fFilmGrain
		|| setting == &ms_fVignette || setting == &ms_fChromaticAberration)
		value = 0.0f;
	else
		return false;
	return true;
}

bool
CPostProcessing::NeedFXAA(void)
{
#ifdef RENDER_SCALE
	if (CRenderScale::DidFXAA())
		return false;
#endif
	return ms_bFXAA;
}

bool
CPostProcessing::NeedCombinedPass(void)
{
	return ms_fContrast != 1.0f || ms_fSharpness > 0.0f || ms_fFilmGrain > 0.0f || ms_fVignette > 0.0f || ms_fChromaticAberration > 0.0f;
}

void
CPostProcessing::InitOnce(void)
{
#ifdef RW_OPENGL
	aUniforms[CONST_TEXELSIZE] = rw::gl3::registerUniform("u_texelSize");
	aUniforms[CONST_PICTURE] = rw::gl3::registerUniform("u_picture");
	aUniforms[CONST_AMOUNTS] = rw::gl3::registerUniform("u_amounts");
	aUniforms[CONST_EXTRAS] = rw::gl3::registerUniform("u_extras");
#endif
}

void
CPostProcessing::Open(void)
{
	ms_bOpened = true;

#ifdef RW_D3D9
#include D3DSHADER(shaders/obj/fxaa_PS.inc, shaders/d3d11/fxaa_PS.inc)
	fxaaShader = rw::d3d::createPixelShader(fxaa_PS_cso);
#include D3DSHADER(shaders/obj/postProcess_PS.inc, shaders/d3d11/postProcess_PS.inc)
	combinedShader = rw::d3d::createPixelShader(postProcess_PS_cso);
#endif
#ifdef RW_OPENGL
	using namespace rw::gl3;
#include "shaders/obj/im2d_vert.inc"
#include "shaders/obj/fxaa_frag.inc"
#include "shaders/obj/postProcess_frag.inc"
	const char *vs[] = { shaderDecl, header_vert_src, im2d_vert_src, nil };
	const char *fxaaFS[] = { shaderDecl, header_frag_src, fxaa_frag_src, nil };
	const char *combinedFS[] = { shaderDecl, header_frag_src, postProcess_frag_src, nil };
	fxaaShader = Shader::create(vs, fxaaFS);
	combinedShader = Shader::create(vs, combinedFS);
#endif
	if (fxaaShader == nil || combinedShader == nil)
		debug("Post-processing isn't supported by the graphics driver\n");
}

void
CPostProcessing::DestroyShader(PostShader &shader)
{
	if (shader == nil)
		return;
#ifdef RW_D3D9
	rw::d3d::destroyPixelShader(shader);
#endif
#ifdef RW_OPENGL
	shader->destroy();
#endif
	shader = nil;
}

void
CPostProcessing::Close(void)
{
	DestroyShader(fxaaShader);
	DestroyShader(combinedShader);
	ms_bOpened = false;
}

void
CPostProcessing::DrawRaster(RwCamera *cam, PostShader shader, RwRaster *raster, float width, float height, float halfPixel, const float (*consts)[4], int32 numConsts)
{
	float recipZ = 1.0f / RwCameraGetNearClipPlane(cam);

	for (int32 i = 0; i < 4; i++) {
		float u = i >= 2 ? 1.0f : 0.0f;
		float v = i == 1 || i == 2 ? 1.0f : 0.0f;
		RwIm2DVertexSetScreenX(&Vertex[i], u * width - halfPixel);
		RwIm2DVertexSetScreenY(&Vertex[i], v * height - halfPixel);
		RwIm2DVertexSetScreenZ(&Vertex[i], RwIm2DGetNearScreenZ());
		RwIm2DVertexSetCameraZ(&Vertex[i], RwCameraGetNearClipPlane(cam));
		RwIm2DVertexSetRecipCameraZ(&Vertex[i], recipZ);
		RwIm2DVertexSetU(&Vertex[i], u, recipZ);
		RwIm2DVertexSetV(&Vertex[i], v, recipZ);
		RwIm2DVertexSetIntRGBA(&Vertex[i], 255, 255, 255, 255);
	}

	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
	if (shader) {
#ifdef RW_D3D9
		rw::d3d::d3ddevice->SetPixelShaderConstantF(FIRST_REGISTER, consts[0], numConsts);
		rw::d3d::im2dOverridePS = shader;
#endif
#ifdef RW_OPENGL
		rw::gl3::im2dOverrideShader = shader;
		shader->use();
		for (int32 i = 0; i < numConsts; i++)
			glUniform4fv(shader->uniformLocations[aUniforms[i]], 1, consts[i]);
#endif
	}
	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, Vertex, 4, Index, 6);
#ifdef RW_D3D9
	rw::d3d::im2dOverridePS = nil;
#endif
#ifdef RW_OPENGL
	rw::gl3::im2dOverrideShader = nil;
#endif
}

void
CPostProcessing::RenderPass(RwCamera *cam, PostShader shader, const float (*consts)[4], int32 numConsts)
{
	if (shader == nil)
		return;

	// Covers the whole texture, which is bigger than the screen
	CPostFX::GetBackBuffer(cam);
	DrawRaster(cam, shader, CPostFX::pBackBuffer, RwRasterGetWidth(CPostFX::pBackBuffer), RwRasterGetHeight(CPostFX::pBackBuffer), HALFPX, consts, numConsts);
}

void
CPostProcessing::SetRenderStates(void)
{
	DefinedState();
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
}

void
CPostProcessing::RenderFXAA(RwCamera *cam, RwRaster *raster)
{
	if (!ms_bOpened)
		Open();
	if (fxaaShader == nil)
		return;

	float width = RwRasterGetWidth(raster);
	float height = RwRasterGetHeight(raster);
	float screenWidth = RwRasterGetWidth(RwCameraGetRaster(cam));
	float consts[1][4] = {
		{ 1.0f / width, 1.0f / height, (width - 0.5f) / width, (height - 0.5f) / height }
	};
	DrawRaster(cam, fxaaShader, raster, screenWidth, RwRasterGetHeight(RwCameraGetRaster(cam)), HALFPX * screenWidth / width, consts, 1);
}

void
CPostProcessing::RenderSharpening(RwCamera *cam, PostShader shader, float strength)
{
	if (CPostFX::pBackBuffer == nil)
		CPostFX::Open(cam);

	float textureWidth = RwRasterGetWidth(CPostFX::pBackBuffer);
	float textureHeight = RwRasterGetHeight(CPostFX::pBackBuffer);
	float consts[2][4] = {
		{ 1.0f / textureWidth, 1.0f / textureHeight,
		  (RwRasterGetWidth(RwCameraGetRaster(cam)) - 0.5f) / textureWidth, (RwRasterGetHeight(RwCameraGetRaster(cam)) - 0.5f) / textureHeight },
		{ strength, 0.0f, 0.0f, 0.0f }
	};
	RenderPass(cam, shader, consts, 2);
}

void
CPostProcessing::Render(RwCamera *cam)
{
	if (!NeedFXAA() && !NeedCombinedPass())
		return;

	PUSH_RENDERGROUP("CPostProcessing::Render");

	if (CPostFX::pBackBuffer == nil)
		CPostFX::Open(cam);
	if (!ms_bOpened)
		Open();

	float width = RwRasterGetWidth(RwCameraGetRaster(cam));
	float height = RwRasterGetHeight(RwCameraGetRaster(cam));
	float textureWidth = RwRasterGetWidth(CPostFX::pBackBuffer);
	float textureHeight = RwRasterGetHeight(CPostFX::pBackBuffer);
	float grainSize = Max(height / 1080.0f, 1.0f); // would be too small to see in high resolutions
	uint32 grainFrame = CTimer::GetTimeInMilliseconds() / FILM_GRAIN_TIME % 1024;

	float consts[NUM_CONSTS][4] = {
		{ 1.0f / textureWidth, 1.0f / textureHeight, (width - 0.5f) / textureWidth, (height - 0.5f) / textureHeight },
		{ textureWidth / width, textureHeight / height, textureWidth / grainSize, textureHeight / grainSize },
		{ ms_fSharpness * MAX_SHARPNESS, ms_fContrast, ms_fVignette * MAX_VIGNETTE, ms_fFilmGrain * MAX_FILM_GRAIN },
		{ ms_fChromaticAberration * MAX_CHROMATIC_ABERRATION * width / textureWidth,
		  ms_fChromaticAberration * MAX_CHROMATIC_ABERRATION * height / textureHeight,
		  fmodf(grainFrame * 0.7549f, 1.0f), fmodf(grainFrame * 0.5698f, 1.0f) },
	};

	SetRenderStates();

	if (NeedFXAA())
		RenderPass(cam, fxaaShader, consts, CONST_TEXELSIZE + 1);
	if (NeedCombinedPass())
		RenderPass(cam, combinedShader, consts, NUM_CONSTS);

	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
	DefinedState();

	POP_RENDERGROUP();
}

#endif
