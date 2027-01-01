#ifdef _WIN32
#include <windows.h>

#include "common.h"

#ifdef WINDOWS_INTEGRATION
#include "winplatform.h"
#ifdef AUDIO_DEVICE_RECOVERY
#include "audiodevice.h"
#endif

// The drivers look for these in the exe. With them laptops use the fast graphics card.
extern "C" {
	__declspec(dllexport) DWORD NvOptimusEnablement = 1;
	__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

// Old SDKs don't know these
#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif
#ifndef WM_GETDPISCALEDSIZE
#define WM_GETDPISCALEDSIZE 0x02E4
#endif

static const GUID gGuidConsoleDisplayState = { 0x6FE69556, 0x704A, 0x47A0, { 0x8F, 0x24, 0xC2, 0x8D, 0x93, 0x6F, 0xDA, 0x47 } };

typedef BOOL (WINAPI *SetProcessDpiAwarenessContext_t)(HANDLE);
typedef HRESULT (WINAPI *SetProcessDpiAwareness_t)(int);
typedef BOOL (WINAPI *SetProcessDPIAware_t)(void);
typedef BOOL (WINAPI *AdjustWindowRectExForDpi_t)(LPRECT, DWORD, BOOL, DWORD, UINT);
typedef HRESULT (WINAPI *GetDpiForMonitor_t)(HMONITOR, int, UINT*, UINT*);
typedef UINT (WINAPI *GetDpiForWindow_t)(HWND);

static AdjustWindowRectExForDpi_t pAdjustWindowRectExForDpi;
static GetDpiForMonitor_t pGetDpiForMonitor;

static HWND gWindow;
static HPOWERNOTIFY gDisplayNotification;
static bool gDisplayOff;
static bool gMovingWindow;
static bool gKeepAwake;
static WNDPROC gHookedProc;

void
CWinPlatform::Initialise(void)
{
	HMODULE user32 = GetModuleHandleA("user32.dll");
	HMODULE shcore = LoadLibraryA("shcore.dll"); // Windows 8.1

	pAdjustWindowRectExForDpi = (AdjustWindowRectExForDpi_t)GetProcAddress(user32, "AdjustWindowRectExForDpi");
	pGetDpiForMonitor = shcore ? (GetDpiForMonitor_t)GetProcAddress(shcore, "GetDpiForMonitor") : nil;

	// The manifest does that already, and then these fail without changing anything.
	// They are for an exe that was built without it, from the newest to the oldest Windows
	SetProcessDpiAwarenessContext_t setContext = (SetProcessDpiAwarenessContext_t)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
	SetProcessDpiAwareness_t setAwareness = shcore ? (SetProcessDpiAwareness_t)GetProcAddress(shcore, "SetProcessDpiAwareness") : nil;
	SetProcessDPIAware_t setAware = (SetProcessDPIAware_t)GetProcAddress(user32, "SetProcessDPIAware");
	if (setContext && (setContext((HANDLE)-4) || GetLastError() == ERROR_ACCESS_DENIED)) // per monitor v2
		return;
	if (setAwareness) {
		HRESULT hr = setAwareness(2); // per monitor
		if (SUCCEEDED(hr) || hr == E_ACCESSDENIED)
			return;
	}
	if (setAware)
		setAware();
}

void
CWinPlatform::AttachWindow(HWND window)
{
	DetachWindow(); // GLFW makes a new one for some settings
	gWindow = window;
	// Windows tells the current state right away
	gDisplayOff = false;
	gDisplayNotification = RegisterPowerSettingNotification(window, &gGuidConsoleDisplayState, DEVICE_NOTIFY_WINDOW_HANDLE);
}

void
CWinPlatform::DetachWindow(void)
{
	if (gDisplayNotification)
		UnregisterPowerSettingNotification(gDisplayNotification);
	gDisplayNotification = nil;
	gWindow = nil;
	UpdateKeepAwake(false);
}

static UINT
GetMonitorDpi(HMONITOR monitor)
{
	UINT dpiX, dpiY;
	if (pGetDpiForMonitor && SUCCEEDED(pGetDpiForMonitor(monitor, 0, &dpiX, &dpiY)))
		return dpiX;

	HDC dc = GetDC(nil);
	dpiX = GetDeviceCaps(dc, LOGPIXELSX);
	ReleaseDC(nil, dc);
	return dpiX;
}

static void
AdjustForDpi(RECT *rect, DWORD style, DWORD exStyle, UINT dpi)
{
	if (pAdjustWindowRectExForDpi)
		pAdjustWindowRectExForDpi(rect, style, FALSE, exStyle, dpi);
	else
		AdjustWindowRectEx(rect, style, FALSE, exStyle);
}

void
CWinPlatform::AdjustWindowRect(RECT *rect, DWORD style, const RECT *monitorRect)
{
	AdjustForDpi(rect, style, 0, GetMonitorDpi(MonitorFromRect(monitorRect, MONITOR_DEFAULTTOPRIMARY)));
}

float
CWinPlatform::GetDpiScale(void)
{
	return GetMonitorDpi(MonitorFromWindow(gWindow, MONITOR_DEFAULTTOPRIMARY)) / 96.0f;
}

void
CWinPlatform::SetMovingWindow(bool moving)
{
	gMovingWindow = moving;
}

bool
CWinPlatform::IsInForeground(void)
{
	DWORD process = 0;
	GetWindowThreadProcessId(GetForegroundWindow(), &process);
	return process == GetCurrentProcessId();
}

void
CWinPlatform::UpdateKeepAwake(bool playing)
{
	if (playing == gKeepAwake)
		return;
	gKeepAwake = playing;
	SetThreadExecutionState(playing ? ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED : ES_CONTINUOUS);
}

static void
AddAudioEvent(bool resumed)
{
#ifdef AUDIO_DEVICE_RECOVERY
	CAudioDevice::AddEvent(resumed ? CAudioDevice::EVENT_RESUMED : CAudioDevice::EVENT_DEFAULT_CHANGED);
#endif
}

bool
CWinPlatform::HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam, LRESULT &result)
{
	switch (message) {
	// Picture keeps its size in pixels when the window comes to a monitor with another scale, only the frame around it changes
	case WM_GETDPISCALEDSIZE:
	{
		if (!(GetWindowLong(window, GWL_STYLE) & WS_CAPTION)) // no frame, nothing to do
			break;
		RECT rect;
		SIZE *size = (SIZE*)lParam;
		GetClientRect(window, &rect);
		AdjustForDpi(&rect, GetWindowLong(window, GWL_STYLE), GetWindowLong(window, GWL_EXSTYLE), (UINT)wParam);
		size->cx = rect.right - rect.left;
		size->cy = rect.bottom - rect.top;
		result = TRUE;
		return true;
	}
	case WM_DPICHANGED:
	{
		const RECT *rect = (const RECT*)lParam;
		if (!gMovingWindow && GetWindowLong(window, GWL_STYLE) & WS_CAPTION)
			SetWindowPos(window, nil, rect->left, rect->top, rect->right - rect->left, rect->bottom - rect->top, SWP_NOZORDER | SWP_NOACTIVATE);
		result = 0;
		return true;
	}

	case WM_POWERBROADCAST:
		if (wParam == PBT_APMRESUMEAUTOMATIC || wParam == PBT_APMRESUMESUSPEND) {
			// Windows sends both if somebody has woken it up. They are handled as one
			AddAudioEvent(true);
			result = TRUE;
			return true;
		}
		if (wParam == PBT_POWERSETTINGCHANGE) {
			const POWERBROADCAST_SETTING *setting = (const POWERBROADCAST_SETTING*)lParam;
			if (setting && IsEqualGUID(setting->PowerSetting, gGuidConsoleDisplayState)) {
				bool off = setting->Data[0] == 0;
				if (gDisplayOff && !off)
					AddAudioEvent(false); // speakers of the screen are perhaps back
				gDisplayOff = off;
			}
			result = TRUE;
			return true;
		}
		break;

	case WM_APPCOMMAND:
		// Extra mouse buttons can be bound to something in the game, and would also be "back" and "forward" for Windows.
		// Volume and media keys still go to Windows
		switch (HIWORD(lParam) & 0xFFF) {
		case APPCOMMAND_BROWSER_BACKWARD:
		case APPCOMMAND_BROWSER_FORWARD:
			result = TRUE;
			return true;
		}
		break;
	}
	return false;
}

static LRESULT CALLBACK
HookProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	LRESULT result;
	// GLFW does the DPI itself
	if (message != WM_GETDPISCALEDSIZE && message != WM_DPICHANGED &&
		CWinPlatform::HandleMessage(window, message, wParam, lParam, result))
		return result;
	return CallWindowProc(gHookedProc, window, message, wParam, lParam);
}

void
CWinPlatform::HookWindow(HWND window)
{
	if ((WNDPROC)GetWindowLongPtr(window, GWLP_WNDPROC) == HookProc)
		return;
	gHookedProc = (WNDPROC)SetWindowLongPtr(window, GWLP_WNDPROC, (LONG_PTR)HookProc);
}

#endif
#endif
