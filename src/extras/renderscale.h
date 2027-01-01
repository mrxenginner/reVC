#pragma once

#ifdef RENDER_SCALE

// Draws the world with less or more pixels than the screen has. The HUD and menus always have all of them.
// At 100% nothing is different and no memory is used.

class CRenderScale
{
	static bool ms_bActive;
	static bool ms_bDidFXAA;
	static bool ms_bOpened;
	static RwRaster *ms_pRaster;
#ifdef FSR_UPSCALING
	static bool ms_bFSR;	// 3.1 or 4 in this frame
#endif

	static void Open(void);
	static void CloseRaster(void);
	static bool OpenRaster(int32 width, int32 height);
public:
	enum {
		UPSCALING_BILINEAR,
		UPSCALING_FSR1,
#ifdef FSR_UPSCALING
		UPSCALING_FSR3,
		UPSCALING_FSR4,
#endif
		NUM_UPSCALINGS
	};
	enum {
		SCALE_50,
		SCALE_59,
		SCALE_67,
		SCALE_77,
		SCALE_100,
		SCALE_125,
		SCALE_150,
		SCALE_200,
		NUM_SCALES
	};

	static int8 ms_nScale;
	static int8 ms_nUpscaling;

	static bool GetDefault(const void *setting, float &value);

	// Not every graphics card can do all of them
	static int8 GetUsedUpscaling(int8 upscaling);

	static void Close(void);
	static void Begin(RwCamera *cam);	// before the camera is cleared
	static void End(RwCamera *cam);		// after everything that belongs to the world
	static void Cancel(RwCamera *cam);
	static void BeforeLights(void);		// when everything but coronas, particles and such was drawn
	static int32 GetNumJitterPhases(void);	// for the camera in this frame, 0 = it stays where it is
	static bool DidFXAA(void) { return ms_bDidFXAA; }
};

#endif
