#pragma once

#ifdef AUDIO_OUTPUT_MODES
#include <AL/alc.h>

// What the sound is mixed for (OutputMode of [Audio] in reVC.ini), and the reverb of EFX.
//
// Surround modes only work if the output device is set to that many speakers in Windows,
// OpenAL uses what the device has otherwise. That's why there is GetCurrent.

class COutputMode
{
	static ALCint ms_nCurrent;	// ALC_OUTPUT_MODE_SOFT of the device, 0 = not known
public:
	enum {
		MODE_AUTO,		// what the device is set to, HRTF if Windows says that it's headphones
		MODE_STEREO,
		MODE_HRTF,
		MODE_5POINT1,
		MODE_7POINT1,
		NUM_MODES
	};
	enum {
		EFFECTS_OFF,
		EFFECTS_REVERB,		// same room everywhere, only its loudness changes
		EFFECTS_EAX_REVERB,	// size and sound of the room change, too
		NUM_EFFECTS
	};
	enum { MAX_ATTRIBUTES = 20 };

	static int8 ms_nMode;
	static bool ms_bEaxReverb;

	static void GetAttributes(ALCdevice *device, ALCint *attributes);
	static void DeviceChanged(ALCdevice *device);	// nil if it plays to nowhere

	// There are speakers behind or beside the player, or it sounds like that
	static bool HasDirections(void);

	static void SetMode(int8 mode);
	static int8 GetEffects(void);
	static void SetEffects(int8 effects);

	// Menu
	static wchar *DrawMode(bool *disabled, bool userHovering);
	static void ChangeMode(int8 action);
	static const char *GetModeDescription(void);
	static wchar *DrawEffects(bool *disabled, bool userHovering);
	static void ChangeEffects(int8 action);
	static const char *GetEffectsDescription(void);
};

#endif
