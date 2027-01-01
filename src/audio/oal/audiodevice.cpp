#include "common.h"

#if defined AUDIO_OAL && defined AUDIO_DEVICE_RECOVERY
#include <AL/al.h>
#include <AL/alext.h>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <mmdeviceapi.h>
#endif

#include "sampman.h"
#include "audiodevice.h"
#include "outputmode.h"

#define SILENT_FREQUENCY 22050
#define MAX_SILENT_FRAMES (SILENT_FREQUENCY / 4)	// as long as one buffer of a stream

static std::atomic<uint32> gEvents(0);

static std::thread gDeviceThread;
static std::mutex gDeviceMutex;	// for everything until the next empty line
static std::condition_variable gDeviceCv;
static bool gTerminate;
static bool gOpenRequested, gOnlyIfChanged, gOpening;
static CAudioDevice::eResult gResult;
static CAudioDevice::Output gOpened;
static std::vector<CAudioDevice::Output> gToClose;

void
CAudioDevice::AddEvent(uint32 event)
{
	gEvents |= event;
}

uint32
CAudioDevice::TakeEvents(void)
{
	return gEvents.exchange(0);
}

#ifdef _WIN32
// Not every SDK has these in a library
static const GUID ourCLSID_MMDeviceEnumerator = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } };
static const GUID ourIID_IMMDeviceEnumerator = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } };
static const GUID ourIID_IMMNotificationClient = { 0x7991EEC9, 0x7E89, 0x4D85, { 0x83, 0x90, 0x6C, 0x70, 0x3C, 0xEC, 0x60, 0xC0 } };

// Called by a thread of Windows that must not wait for anything
class CDeviceNotifications : public IMMNotificationClient
{
public:
	// there is only one and it's static
	STDMETHODIMP_(ULONG) AddRef(void) { return 1; }
	STDMETHODIMP_(ULONG) Release(void) { return 1; }
	STDMETHODIMP QueryInterface(REFIID iid, void **object)
	{
		if (IsEqualGUID(iid, ourIID_IMMNotificationClient) || IsEqualGUID(iid, IID_IUnknown)) {
			*object = this;
			return S_OK;
		}
		*object = nil;
		return E_NOINTERFACE;
	}
	STDMETHODIMP OnDefaultDeviceChanged(EDataFlow flow, ERole role, LPCWSTR)
	{
		if (flow == eRender && role == eMultimedia) // the one that OpenAL uses
			CAudioDevice::AddEvent(CAudioDevice::EVENT_DEFAULT_CHANGED);
		return S_OK;
	}
	STDMETHODIMP OnDeviceStateChanged(LPCWSTR, DWORD state)
	{
		if (state == DEVICE_STATE_ACTIVE)
			CAudioDevice::AddEvent(CAudioDevice::EVENT_DEFAULT_CHANGED);
		return S_OK;
	}
	STDMETHODIMP OnDeviceAdded(LPCWSTR) { return S_OK; }
	STDMETHODIMP OnDeviceRemoved(LPCWSTR) { return S_OK; }
	STDMETHODIMP OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) { return S_OK; }
};

static CDeviceNotifications gNotifications;
static IMMDeviceEnumerator *gEnumerator;	// only for the device thread
#endif

// id is empty if it isn't known, or if there is no device
static void
GetDefaultDeviceId(wchar_t *id, int32 size)
{
	id[0] = L'\0';
#ifdef _WIN32
	IMMDevice *device = nil;
	LPWSTR text = nil;
	if (gEnumerator == nil || FAILED(gEnumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device)))
		return;
	if (SUCCEEDED(device->GetId(&text))) {
		wcsncpy(id, text, size - 1);
		id[size - 1] = L'\0';
		CoTaskMemFree(text);
	}
	device->Release();
#endif
}

static void
Close(const CAudioDevice::Output &output)
{
	if (output.context)
		alcDestroyContext(output.context);
	if (output.device)
		alcCloseDevice(output.device);
}

bool
CAudioDevice::Open(Output &output)
{
#ifndef AUDIO_OUTPUT_MODES
	ALCint attributes[] = {
		ALC_FREQUENCY, MAX_FREQ,
		ALC_MONO_SOURCES, MAX_DIGITAL_MIXER_CHANNELS - MAX2DCHANNELS,
		ALC_STEREO_SOURCES, MAX2DCHANNELS,
		0,
	};
#endif

	output.context = nil;
	output.device = alcOpenDevice(nil); // whatever is the default now
#ifdef AUDIO_OUTPUT_MODES
	ALCint attributes[COutputMode::MAX_ATTRIBUTES];
	if (output.device)
		COutputMode::GetAttributes(output.device, attributes);
#endif
	if (output.device)
		output.context = alcCreateContext(output.device, attributes);
	if (output.context)
		return true;

	Close(output);
	output.device = nil;
	return false;
}

bool
CAudioDevice::OpenSilent(Output &output)
{
	output.device = nil;
	output.context = nil;
	if (!alcIsExtensionPresent(nil, "ALC_SOFT_loopback"))
		return false;

	LPALCLOOPBACKOPENDEVICESOFT openLoopback = (LPALCLOOPBACKOPENDEVICESOFT)alcGetProcAddress(nil, "alcLoopbackOpenDeviceSOFT");
	if (openLoopback == nil)
		return false;

	ALCint attributes[] = {
		ALC_FREQUENCY, SILENT_FREQUENCY,
		ALC_FORMAT_CHANNELS_SOFT, ALC_MONO_SOFT,
		ALC_FORMAT_TYPE_SOFT, ALC_SHORT_SOFT,
		ALC_MONO_SOURCES, MAX_DIGITAL_MIXER_CHANNELS - MAX2DCHANNELS,
		ALC_STEREO_SOURCES, MAX2DCHANNELS,
		0,
	};

	output.device = openLoopback(nil);
	if (output.device)
		output.context = alcCreateContext(output.device, attributes);
	if (output.context)
		return true;

	Close(output);
	output.device = nil;
	return false;
}

void
CAudioDevice::RenderSilent(ALCdevice *device, uint32 ms)
{
	static LPALCRENDERSAMPLESSOFT renderSamples = (LPALCRENDERSAMPLESSOFT)alcGetProcAddress(nil, "alcRenderSamplesSOFT");
	static int16 samples[MAX_SILENT_FRAMES];
	static uint32 remainder = 0;

	if (ms > 250) { // game was loading
		ms = 250;
		remainder = 0;
	}
	remainder += ms * SILENT_FREQUENCY;
	int32 frames = Min((int32)(remainder / 1000), MAX_SILENT_FRAMES);
	remainder %= 1000;
	if (renderSamples && frames > 0)
		renderSamples(device, samples, frames);
}

static void
DeviceThread(void)
{
	wchar_t openedId[256], defaultId[256];

#ifdef _WIN32
	bool comInitialised = SUCCEEDED(CoInitializeEx(nil, COINIT_MULTITHREADED));
	if (FAILED(CoCreateInstance(ourCLSID_MMDeviceEnumerator, nil, CLSCTX_ALL, ourIID_IMMDeviceEnumerator, (void**)&gEnumerator)))
		gEnumerator = nil;
	if (gEnumerator)
		gEnumerator->RegisterEndpointNotificationCallback(&gNotifications);
#endif
	// Game has just opened it
	GetDefaultDeviceId(openedId, ARRAY_SIZE(openedId));

	std::unique_lock<std::mutex> lock(gDeviceMutex);
	while (true) {
		gDeviceCv.wait(lock, [] { return gTerminate || gOpenRequested || !gToClose.empty(); });

		while (!gToClose.empty()) {
			CAudioDevice::Output output = gToClose.back();
			gToClose.pop_back();
			lock.unlock();
			Close(output);
			lock.lock();
		}

		if (gTerminate)
			break;

		if (gOpenRequested) {
			bool onlyIfChanged = gOnlyIfChanged;
			gOpenRequested = false;
			lock.unlock();

			CAudioDevice::Output output = { nil, nil };
			CAudioDevice::eResult result;
			GetDefaultDeviceId(defaultId, ARRAY_SIZE(defaultId));
			if (onlyIfChanged && wcscmp(openedId, defaultId) == 0)
				result = CAudioDevice::RESULT_UNCHANGED;
			else if (CAudioDevice::Open(output)) {
				result = CAudioDevice::RESULT_OPENED;
				wcscpy(openedId, defaultId);
			} else
				result = CAudioDevice::RESULT_FAILED;

			lock.lock();
			gOpened = output;
			gResult = result;
			gOpening = false;
		}
	}
	lock.unlock();

#ifdef _WIN32
	if (gEnumerator) {
		gEnumerator->UnregisterEndpointNotificationCallback(&gNotifications);
		gEnumerator->Release();
		gEnumerator = nil;
	}
	if (comInitialised)
		CoUninitialize();
#endif
}

void
CAudioDevice::Initialise(void)
{
	if (gDeviceThread.joinable())
		return;

	gTerminate = gOpenRequested = gOnlyIfChanged = gOpening = false;
	gResult = RESULT_NONE;
	gEvents = 0;
	gDeviceThread = std::thread(DeviceThread);
}

void
CAudioDevice::Terminate(void)
{
	if (!gDeviceThread.joinable())
		return;

	{
		std::lock_guard<std::mutex> lock(gDeviceMutex);
		gTerminate = true;
	}
	gDeviceCv.notify_one();
	gDeviceThread.join();

	// Nobody is going to use this one
	if (gResult == RESULT_OPENED)
		Close(gOpened);
	gResult = RESULT_NONE;
}

void
CAudioDevice::RequestOpen(bool onlyIfChanged)
{
	{
		std::lock_guard<std::mutex> lock(gDeviceMutex);
		gOnlyIfChanged = onlyIfChanged;
		gOpenRequested = gOpening = true;
	}
	gDeviceCv.notify_one();
}

bool
CAudioDevice::IsOpening(void)
{
	std::lock_guard<std::mutex> lock(gDeviceMutex);
	return gOpening || gResult != RESULT_NONE;
}

CAudioDevice::eResult
CAudioDevice::TakeResult(Output &output)
{
	std::lock_guard<std::mutex> lock(gDeviceMutex);
	eResult result = gResult;
	output = gOpened;
	gResult = RESULT_NONE;
	return result;
}

void
CAudioDevice::CloseLater(const Output &output)
{
	{
		std::lock_guard<std::mutex> lock(gDeviceMutex);
		gToClose.push_back(output);
	}
	gDeviceCv.notify_one();
}

#endif
