#ifndef RS_FRAMEWAIT_WIN32_H
#define RS_FRAMEWAIT_WIN32_H

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <cmath>

inline void
RsWaitForFrameWin32(double remainingSeconds)
{
	if (!std::isfinite(remainingSeconds) || remainingSeconds <= 0.0)
		return;
	const double remaining = 1000.0 * (remainingSeconds > 1.0 ? 1.0 : remainingSeconds);
	struct FrameWaitTimer {
		HANDLE handle;
		FrameWaitTimer() : handle(nullptr)
		{
			typedef HANDLE (WINAPI *CreateTimerFn)(LPSECURITY_ATTRIBUTES, LPCWSTR, DWORD, DWORD);
			CreateTimerFn createTimer = (CreateTimerFn)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "CreateWaitableTimerExW");
			if (createTimer)
				// CREATE_WAITABLE_TIMER_HIGH_RESOLUTION (Windows 10 1803+)
				handle = createTimer(nullptr, nullptr, 0x00000002, SYNCHRONIZE | TIMER_MODIFY_STATE);
		}
		~FrameWaitTimer()
		{
			if (handle) {
				CancelWaitableTimer(handle);
				CloseHandle(handle);
			}
		}
	};
	static FrameWaitTimer timer;
	if (timer.handle) {
		LARGE_INTEGER dueTime;
		dueTime.QuadPart = -(LONGLONG)std::ceil(remaining * 10000.0);
		if (SetWaitableTimer(timer.handle, &dueTime, 0, nullptr, nullptr, FALSE)) {
			DWORD result = MsgWaitForMultipleObjectsEx(1, &timer.handle, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
			CancelWaitableTimer(timer.handle);
			if (result != WAIT_FAILED)
				return;
		}
	}

	const DWORD waitMs = (DWORD)std::ceil(remaining);
	const bool raisedTimerResolution = timeBeginPeriod(1) == TIMERR_NOERROR;
	if (MsgWaitForMultipleObjectsEx(0, nullptr, waitMs, QS_ALLINPUT, MWMO_INPUTAVAILABLE) == WAIT_FAILED)
		Sleep(waitMs);
	if (raisedTimerResolution)
		timeEndPeriod(1);
}
#endif

#endif
