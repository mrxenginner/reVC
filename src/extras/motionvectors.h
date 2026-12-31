#pragma once

#ifdef MOTION_VECTORS

// How far everything in the picture has moved since the last frame, for upscalers and anti-aliasing
// that use more than one frame. librw does the work, this decides when.
// Nothing uses them yet but the debug menu. Without that nothing is made and no memory is used.

class CMotionVectors
{
	static bool ms_bActive;
	static bool ms_bUsed;
	static bool ms_bReset;
	static uint32 ms_nFrame;
	static CVector ms_vecCamPos;
	static CVector ms_vecCamDir;
	static float ms_afJitter[2];

	static bool IsNeeded(void);
	static bool IsCameraCut(RwCamera *cam);
public:
	enum {
		VIEW_OFF,
		VIEW_VECTORS,
		VIEW_DEPTH,
		VIEW_ERROR,
		NUM_VIEWS
	};

	static int8 ms_nView;
	static bool ms_bJitter;

	static void Begin(RwCamera *cam);	// before the camera is cleared, after CRenderScale
	static void End(RwCamera *cam);		// after everything that belongs to the world, before CRenderScale
	static void Cancel(RwCamera *cam);

	// Last frame has nothing to do with the one before
	static bool WasReset(void) { return ms_bReset; }
	// In pixels, right and down
	static const float *GetJitter(void) { return ms_afJitter; }
};

#endif
