#pragma once

#ifdef AUDIO_DEVICE_RECOVERY
#include <AL/alc.h>

// Notices when the sound has to move to another output device, and opens that device.
// Opening can take seconds while a screen wakes up, so it's done by another thread. cSampleManager does the move itself.

class CAudioDevice
{
public:
	enum {
		EVENT_DEFAULT_CHANGED = 1,	// perhaps, it's checked before something is done
		EVENT_RESUMED = 2,	// PC was asleep
		EVENT_RESTART = 4,	// from the menu
	};

	enum eResult {
		RESULT_NONE,	// still busy, or nothing was requested
		RESULT_OPENED,
		RESULT_UNCHANGED,	// we already have the right one
		RESULT_FAILED
	};

	struct Output {
		ALCdevice *device;
		ALCcontext *context;
	};

	static void Initialise(void);
	static void Terminate(void);

	static void AddEvent(uint32 event);	// can be called by any thread
	static uint32 TakeEvents(void);

	static bool Open(Output &output);	// right now, by this thread
	static bool OpenSilent(Output &output);	// plays to nowhere when there is no device, so that the radio and missions go on
	static void RenderSilent(ALCdevice *device, uint32 ms);

	static void RequestOpen(bool onlyIfChanged);
	static bool IsOpening(void);
	static eResult TakeResult(Output &output);
	static void CloseLater(const Output &output);	// must not be current anymore
};
#endif
