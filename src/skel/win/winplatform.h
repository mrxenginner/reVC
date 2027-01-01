#pragma once

#ifdef WINDOWS_INTEGRATION

// What Windows expects from a game: DPI, sleep, screens that turn off, and the graphics card of laptops that have two.
// Used by win.cpp and glfw.cpp.

class CWinPlatform
{
public:
	static void Initialise(void);	// before there is a window
	static void AttachWindow(HWND window);
	static void DetachWindow(void);

	// true if result has to be returned to Windows
	static bool HandleMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam, LRESULT &result);
	// For windows with a procedure that isn't ours
	static void HookWindow(HWND window);

	// Of the monitor with the window, 1.0 is 100%
	static float GetDpiScale(void);

	// Size of the whole window on that monitor, for a client area in real pixels
	static void AdjustWindowRect(RECT *rect, DWORD style, const RECT *monitorRect);
	// We have already the right size when we move the window to another monitor
	static void SetMovingWindow(bool moving);

	// false if somebody uses another program or the Game Bar
	static bool IsInForeground(void);

	// Screen stays on while somebody plays, because Windows doesn't count controllers as activity. call once per frame
	static void UpdateKeepAwake(bool playing);
};

#endif
