#pragma once

#ifdef POST_PROCESSING

// Effects on the finished picture of the game, after the colour filter and before the HUD.
// With default values nothing is drawn, and the picture is the same as without them.

#define CONTRAST_SETTING_MIN 0.5f
#define CONTRAST_SETTING_MAX 1.5f

#ifdef RW_D3D9
typedef void *PostShader;
#endif
#ifdef RW_OPENGL
typedef rw::gl3::Shader *PostShader;
#endif

class CPostProcessing
{
	static bool ms_bOpened;

	static bool NeedFXAA(void);
	static bool NeedCombinedPass(void);
	static void Open(void);
public:
	static bool ms_bFXAA;
	static float ms_fContrast;
	static float ms_fSharpness;
	static float ms_fFilmGrain;
	static float ms_fVignette;
	static float ms_fChromaticAberration;

	static bool GetDefault(const void *setting, float &value);

	static void InitOnce(void);
	static void Close(void);
	static void Render(RwCamera *cam);

	static void SetRenderStates(void);
	static void DestroyShader(PostShader &shader);
	// Draws the whole raster over a part of the screen. halfPixel is half a pixel of what's drawn to
	static void DrawRaster(RwCamera *cam, PostShader shader, RwRaster *raster, float width, float height, float halfPixel, const float (*consts)[4], int32 numConsts);
	// Draws the whole screen again with a shader
	static void RenderPass(RwCamera *cam, PostShader shader, const float (*consts)[4], int32 numConsts);
	static void RenderFXAA(RwCamera *cam, RwRaster *raster); // for the scene buffer, which raster is a copy of
	static void RenderSharpening(RwCamera *cam, PostShader shader, float strength);
};

#endif
