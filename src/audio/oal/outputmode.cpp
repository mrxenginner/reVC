#include "common.h"

#ifdef AUDIO_OUTPUT_MODES
#include <AL/al.h>
#include <AL/alext.h>

#include "sampman.h"
#include "DMAudio.h"
#include "Font.h"
#include "Frontend.h"
#include "outputmode.h"

// Older versions of OpenAL Soft don't have these in alext.h
#ifndef ALC_SOFT_output_mode
#define ALC_OUTPUT_MODE_SOFT 0x19AC
#define ALC_ANY_SOFT 0x19AD
#define ALC_STEREO_BASIC_SOFT 0x19AE
#define ALC_STEREO_UHJ_SOFT 0x19AF
#define ALC_STEREO_HRTF_SOFT 0x19B2
#endif

// HRTF of OpenAL Soft is made for this
#define HRTF_FREQUENCY 48000

int8 COutputMode::ms_nMode = COutputMode::MODE_AUTO;
bool COutputMode::ms_bEaxReverb;
ALCint COutputMode::ms_nCurrent;

static const ALCint aOutputModes[COutputMode::NUM_MODES] = {
	ALC_ANY_SOFT, ALC_STEREO_BASIC_SOFT, ALC_STEREO_HRTF_SOFT, ALC_5POINT1_SOFT, ALC_7POINT1_SOFT
};

void
COutputMode::GetAttributes(ALCdevice *device, ALCint *attributes)
{
	int8 mode = ms_nMode;
	*attributes++ = ALC_FREQUENCY;
	*attributes++ = mode == MODE_HRTF ? HRTF_FREQUENCY : MAX_FREQ;
	*attributes++ = ALC_MONO_SOURCES;
	*attributes++ = MAX_DIGITAL_MIXER_CHANNELS - MAX2DCHANNELS;
	*attributes++ = ALC_STEREO_SOURCES;
	*attributes++ = MAX2DCHANNELS;
	if (mode != MODE_AUTO) {
		if (alcIsExtensionPresent(device, "ALC_SOFT_output_mode")) {
			*attributes++ = ALC_OUTPUT_MODE_SOFT;
			*attributes++ = aOutputModes[mode];
		} else if (alcIsExtensionPresent(device, "ALC_SOFT_HRTF")) {
			*attributes++ = ALC_HRTF_SOFT;
			*attributes++ = mode == MODE_HRTF ? ALC_TRUE : ALC_FALSE;
		}
	}
	*attributes = 0;
}

void
COutputMode::DeviceChanged(ALCdevice *device)
{
	ms_nCurrent = 0;
	if (device == nil)
		return;
	if (alcIsExtensionPresent(device, "ALC_SOFT_output_mode"))
		alcGetIntegerv(device, ALC_OUTPUT_MODE_SOFT, 1, &ms_nCurrent);
	else if (alcIsExtensionPresent(device, "ALC_SOFT_HRTF")) {
		ALCint hrtf = ALC_FALSE;
		alcGetIntegerv(device, ALC_HRTF_SOFT, 1, &hrtf);
		if (hrtf)
			ms_nCurrent = ALC_STEREO_HRTF_SOFT;
	}
	debug("Audio: output mode %x\n", ms_nCurrent);
}

bool
COutputMode::HasDirections(void)
{
	switch (ms_nCurrent) {
	case ALC_QUAD_SOFT:
	case ALC_5POINT1_SOFT:
	case ALC_6POINT1_SOFT:
	case ALC_7POINT1_SOFT:
	case ALC_STEREO_HRTF_SOFT:
		return true;
	}
	return false;
}

void
COutputMode::SetMode(int8 mode)
{
	if (mode == ms_nMode)
		return;
	ms_nMode = mode;
	DMAudio.RestartDevice();
}

int8
COutputMode::GetEffects(void)
{
	return !FrontEndMenuManager.m_PrefsDMA ? EFFECTS_OFF : ms_bEaxReverb ? EFFECTS_EAX_REVERB : EFFECTS_REVERB;
}

void
COutputMode::SetEffects(int8 effects)
{
	FrontEndMenuManager.m_PrefsDMA = effects != EFFECTS_OFF;
	DMAudio.SetDynamicAcousticModelingStatus(FrontEndMenuManager.m_PrefsDMA);
	ms_bEaxReverb = effects == EFFECTS_EAX_REVERB;
	SampleManager.UpdateReverbType();
}

static const char*
GetCurrentName(ALCint current)
{
	switch (current) {
	case ALC_MONO_SOFT: return "MONO";
	case ALC_STEREO_SOFT:
	case ALC_STEREO_BASIC_SOFT:
	case ALC_STEREO_UHJ_SOFT: return "STEREO";
	case ALC_STEREO_HRTF_SOFT: return "HEADPHONES";
	case ALC_QUAD_SOFT: return "4 SPEAKERS";
	case ALC_5POINT1_SOFT: return "5.1";
	case ALC_6POINT1_SOFT: return "6.1";
	case ALC_7POINT1_SOFT: return "7.1";
	}
	return nil;
}

wchar*
COutputMode::DrawMode(bool *disabled, bool userHovering)
{
	static const char *names[NUM_MODES] = { "AUTO", "STEREO", "HEADPHONES 3D", "SURROUND 5.1", "SURROUND 7.1" };
	static wchar text[64];
	char buf[64];

	strcpy(buf, names[ms_nMode]);
	// It still has the old mode while it's restarting
	if (ms_nCurrent != 0 && !DMAudio.IsDeviceRestarting()) {
		const char *current = GetCurrentName(ms_nCurrent);
		if (ms_nMode == MODE_AUTO) {
			if (current)
				sprintf(buf, "AUTO: %s", current);
		} else if (ms_nMode >= MODE_HRTF && ms_nCurrent != aOutputModes[ms_nMode])
			sprintf(buf, "%s: NOT AVAILABLE", names[ms_nMode]);
	}
	AsciiToUnicode(buf, text);
	return text;
}

void
COutputMode::ChangeMode(int8 action)
{
	if (action == FEOPTION_ACTION_FOCUSLOSS)
		return;
	SetMode((ms_nMode + (action == FEOPTION_ACTION_LEFT ? NUM_MODES - 1 : 1)) % NUM_MODES);
	FrontEndMenuManager.SaveSettings();
}

const char*
COutputMode::GetModeDescription(void)
{
	static const char *texts[NUM_MODES] = {
		"Uses what the device is set to in Windows.",
		"Left and right only. For two speakers, or if you don't like headphones 3D.",
		"HRTF: you hear front, behind and above with any stereo headphones.",
		"For 5.1 speakers: front, centre and surround. Set them up in Windows first.",
		"For 7.1 speakers: 5.1 with more at the back. Set them up in Windows first.",
	};
	return texts[ms_nMode];
}

wchar*
COutputMode::DrawEffects(bool *disabled, bool userHovering)
{
	static const char *names[NUM_EFFECTS] = { "OFF", "STANDARD", "EAX" };
	static wchar text[16];
	AsciiToUnicode(names[GetEffects()], text);
	return text;
}

void
COutputMode::ChangeEffects(int8 action)
{
	if (action == FEOPTION_ACTION_FOCUSLOSS)
		return;
	SetEffects((GetEffects() + (action == FEOPTION_ACTION_LEFT ? NUM_EFFECTS - 1 : 1)) % NUM_EFFECTS);
	FrontEndMenuManager.SaveSettings();
}

const char*
COutputMode::GetEffectsDescription(void)
{
	static const char *texts[NUM_EFFECTS] = {
		"No echo anywhere.",
		"Echo near walls and under roofs. It always sounds like the same room.",
		"Echo also sounds bigger or smaller, depending on the place.",
	};
	return texts[GetEffects()];
}

#endif
