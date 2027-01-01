#pragma once

#ifdef FSR_UPSCALING

// FSR 3.1 and FSR 4 from AMD, which put the pixels of many frames together. Only for the D3D12 version of librw.
// They're in amd_fidelityfx_loader_dx12.dll and amd_fidelityfx_upscaler_dx12.dll next to the game,
// see vendor/fidelityfx/README.md. Without these files there's just no such option in the menu.

class CFSR
{
	static void *ms_pContext;
	static int32 ms_nVersion;
	static bool ms_bFailed;
	static bool ms_bReset;
	static bool ms_bHDR;
	static bool ms_bOpaqueCopied;
	static int32 ms_nWidth, ms_nHeight;
	static int32 ms_nScreenWidth, ms_nScreenHeight;
	static int32 ms_nWaitFrames;
	static RwRaster *ms_pOutput;
	static RwRaster *ms_pOpaque;
	static RwRaster *ms_pReactive;

	static void Load(void);
	static bool CreateContext(void);
	static bool OpenRasters(void);
public:
	enum {
		VERSION_3,
		VERSION_4,
		NUM_VERSIONS
	};

	static bool IsAvailable(int32 version);	// on this graphics card

	// Size of the world and of the screen. Can be called in every frame, false if it's not possible
	static bool Open(int32 version, int32 width, int32 height, int32 screenWidth, int32 screenHeight);
	static bool IsWaiting(void) { return ms_nWaitFrames > 0; }	// will be possible soon
	static bool CloseLater(void);	// has to be called in every frame, true when it's closed
	static void Close(void);
	static void CopyOpaque(void);	// when only lights, particles and such are missing
	static RwRaster *Render(RwCamera *cam, RwRaster *raster);	// nil if it failed

	static int32 GetNumJitterPhases(void);
	static float GetMipBias(void);
};

#endif
