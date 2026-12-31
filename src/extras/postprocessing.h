#pragma once

#ifdef POST_PROCESSING

// Effects on the finished picture of the game, after the colour filter and before the HUD.
// With default values nothing is drawn, and the picture is the same as without them.

#define CONTRAST_SETTING_MIN 0.5f
#define CONTRAST_SETTING_MAX 1.5f

class CPostProcessing
{
	static bool ms_bOpened;

	static bool NeedFXAA(void) { return ms_bFXAA; }
	static bool NeedCombinedPass(void);
	static void Open(void);
	static void SetVertices(RwCamera *cam);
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
};

#endif
