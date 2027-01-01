#pragma once

#ifdef DISPLAY_OPTIONS

// Borderless window, monitor, refresh rate and half vsync. With default values everything works as it did without them.
// The part that needs the window is in the skel files.

class CDisplayOptions
{
	static int32 ms_aRefreshRates[];
	static int32 ms_nNumRefreshRates;
	static int32 ms_nRefreshRatesMode;	// mode and monitor the list above is for
	static int32 ms_nRefreshRatesMonitor;
public:
	enum {
		SCREEN_FULLSCREEN,
		SCREEN_WINDOWED,
		SCREEN_BORDERLESS,
		NUM_SCREEN_MODES
	};
	enum {
		VSYNC_OFF,
		VSYNC_ON,
		VSYNC_HALF
	};

	static int8 ms_nScreenMode;	// use SetScreenMode, m_nPrefsWindowed has to follow
	static int32 ms_nRefreshRate;	// 0 = auto. Only for full screen
	static int8 ms_bHalfVSync;

	// Picked in the menu, but not applied yet. Monitor in use is FrontEndMenuManager.m_nPrefsSubsystem
	static int32 ms_nDisplayRefreshRate;
	static int32 ms_nDisplayMonitor;

	static void SettingsLoaded(bool borderless);
	static void SetScreenMode(int8 mode);
	static bool IsBorderless(void) { return ms_nScreenMode == SCREEN_BORDERLESS; }
	static int8 GetDisplayedScreenMode(void);	// the one picked in the menu
	static bool ms_bChangeFailed;	// last _psSelectScreenVM during a game didn't work, and everything stayed the same

	static int8 GetVSync(void);
	static void SetVSync(int8 vsync);
	static uint32 GetFlipFlags(void);

	static bool IsMonitorPending(void);
	static bool IsMonitorFixed(void);
	static int32 GetWantedMonitor(void);	// what has been picked, or the only one that works
	static bool IsRefreshRatePending(void);
	static void DiscardPending(void);
	static int32 GetWantedRefreshRate(void);	// what has been picked, or 0 if the picked resolution can't do it
	static bool GetMonitorRect(int32 monitor, int32 &x, int32 &y, int32 &width, int32 &height);
	static wchar *GetBorderlessSizeText(void);

	// For psSelectDevice
	static void CheckMonitorAndMode(int32 &monitor, int32 &videoMode);
	static void DeviceSelected(int32 monitor);
	static void SetEngineRefreshRate(void);

	// Menu
	static wchar *DrawRefreshRate(bool *disabled, bool userHovering);
	static void ChangeRefreshRate(int8 action);
	static wchar *DrawMonitor(bool *disabled, bool userHovering);
	static void ChangeMonitor(int8 action);
	static wchar *DrawVSync(bool *disabled, bool userHovering);
	static void ChangeVSync(int8 action);
private:
	static void UpdateRefreshRates(void);
	static bool CanChangeRefreshRate(void);
};

#endif
