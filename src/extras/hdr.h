#pragma once

#ifdef HDR_OUTPUT

// Only the D3D11 version. Lights, fire and everything else that's added to the picture can be brighter than white.
// The rest of the game and the HUD have the brightness that's set in the menu.

#define HDR_BRIGHTNESS_MIN 80.0f
#define HDR_BRIGHTNESS_MAX 480.0f
#define HDR_BRIGHTNESS_DEFAULT 200.0f

class CHDR
{
	static bool ms_bOpened;

	static void Open(void);
	static float GetPeakBrightness(void);
public:
	static bool ms_bEnabled;
	static bool ms_bDisplayEnabled;	// picked in the menu, but not applied yet
	static int8 ms_nPeak;	// 0 = what the monitor says
	static float ms_fGameBrightness;	// all in nits
	static float ms_fMenuBrightness;

	static bool GetDefault(const void *setting, float &value);
	static bool GetNits(const void *setting, int32 &nits);	// false if it's not one of ours

	static bool IsPending(void) { return ms_bDisplayEnabled != ms_bEnabled; }
	static void DiscardPending(void) { ms_bDisplayEnabled = ms_bEnabled; }

	static void SetEngineHDR(void);	// for psSelectDevice
	static void *GetCopyShader(void);	// nil if the usual one is good enough
	static void Close(void);
	static void Render(RwCamera *cam);	// between the picture of the game and the HUD
	static void SetHUDBrightness(void);	// before the frame is shown

	// Menu
	static wchar *Draw(bool *disabled, bool userHovering);
	static void Change(int8 action);
	static void ResetPage(int8 action);
};

#endif
