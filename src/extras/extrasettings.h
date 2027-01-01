#pragma once

#ifdef EXTRA_SETTINGS

// Settings of the tabbed menu that the game didn't have before. With default values everything works as it did without them.
// They are saved in reVC.ini by the CFO code, see MenuScreensCustom.cpp

#define FOV_SETTING_MIN 70.0f // same as DefaultFOV
#define FOV_SETTING_MAX 102.0f // slider moves in steps of 2
#define DEADZONE_SETTING_MIN 0.1f
#define DEADZONE_SETTING_MAX 0.5f
#define DEADZONE_SETTING_DEFAULT 0.3f
#define SENS_SETTING_MIN 0.25f
#define SENS_SETTING_MAX 2.25f // 1.0 is in between

class CExtraSettings
{
	static float ms_fFOVScale;	// how much wider the picture currently is, 1.0 = not changed
public:
	enum {
		FILTERING_OFF,
		FILTERING_2X,
		FILTERING_4X,
		FILTERING_8X,
		FILTERING_16X,
	};
	enum {
		FRAMERATE_30,
		FRAMERATE_UNLIMITED = 8, // after the others, because the ini file has the index
	};
	enum {
		PARTICLES_LOW,
		PARTICLES_MEDIUM,
		PARTICLES_HIGH,
	};

	static int8 ms_nFrameRateCap;
	static int8 ms_nTextureFiltering;
	static int8 ms_nParticles;
	static int8 ms_nButtonIcons;
	static bool ms_bLensFlare;
	static float ms_fFOV;
	static float ms_fCameraShake;

	static void SettingsLoaded(void);
	static bool GetDefault(const void *setting, float &value);

	static void SetFrameRateCap(void);
#ifdef ANISOTROPIC_FILTERING
	static int32 GetMaxAnisotropy(void);
	static void UpdateLoadedTextures(void);
#endif
#if defined(BUTTON_ICONS) && !defined(GAMEPAD_MENU)
	static void LoadButtonIcons(void);
#endif

	static float ProcessFOV(float fov);	// call once per frame with FOV of the game camera
	static float GetFOVScale(void) { return ms_fFOVScale; }
	static bool SkipParticle(int32 type);
};

#endif
