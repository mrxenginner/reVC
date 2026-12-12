#ifndef RS_FRAMEPACING_H
#define RS_FRAMEPACING_H

#include <chrono>
#include <cmath>

class RsFramePacer
{
	bool m_started;
	double m_period;
	double m_lastFrame;
	double m_lastFrameEnd;

public:
	RsFramePacer() { Reset(); }

	static int SanitizeLimit(int fps)
	{
		return fps <= 0 ? 30 : (fps > 1000 ? 1000 : fps);
	}

	static int GetTargetFPS(bool limiterEnabled, int maxFPS, bool menuActive)
	{
		// The menu used to be capped at 60 FPS, which judders on 120/144 Hz displays (each frame held for 2 or 3
		// refreshes). Run it at the same target as gameplay; the map's per-frame zoom/pan is scaled by frame time
		// in CMenuManager::AdditionalOptionInput so it keeps the 30 fps speed.
		(void)menuActive;
		if (!limiterEnabled)
			return 0;
		return SanitizeLimit(maxFPS);
	}

	// How long to wait before starting the next frame. Without vsync: the limit's period, counted from the start of the
	// previous frame. With vsync a frame is only shown on a refresh, and scheduling frames exactly at the limit lands
	// them just before a refresh (144 fps on a 143.9 Hz display, 72 fps on 144 Hz...): they miss it and wait one more,
	// often halving the frame rate. So there the limit becomes the smallest whole number of refreshes that doesn't go
	// over it, counted from the end of the previous frame (vsync released it on a refresh): wait until just past the
	// refresh before the one it should be shown on. When that's every refresh, vsync alone paces the frames.
	struct Limit
	{
		double seconds;	// 0: no wait
		bool fromFrameEnd;
	};

	static Limit GetLimit(bool limiterEnabled, int maxFPS, bool menuActive, bool vsyncActive, int refreshHz)
	{
		Limit limit = { 0.0, false };
		const int target = GetTargetFPS(limiterEnabled, maxFPS, menuActive);
		if (target <= 0)
			return limit;
		const double period = 1.0 / (double)target;
		if (!vsyncActive || refreshHz <= 0) {
			limit.seconds = period;
			return limit;
		}
		const double refresh = 1.0 / (double)refreshHz;
		const int refreshes = (int)std::ceil(period / refresh - 0.02);
		if (refreshes > 1) {
			limit.seconds = (refreshes - 1 + 0.1) * refresh;
			limit.fromFrameEnd = true;
		}
		return limit;
	}

	static double CurrentTimeSeconds()
	{
		return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}

	void Reset()
	{
		m_started = false;
		m_period = 0.0;
		m_lastFrame = 0.0;
		m_lastFrameEnd = 0.0;
	}

	// Never accumulate overdue deadlines after slow frames, loading, or focus loss
	double RemainingSeconds(double now, const Limit &limit)
	{
		if (!std::isfinite(now)) {
			Reset();
			return 0.0;
		}

		const double period = limit.seconds > 0.0 ? limit.seconds : 0.0;
		const double since = limit.fromFrameEnd ? m_lastFrameEnd : m_lastFrame;
		if (!m_started || period == 0.0 || period != m_period || now < since) {
			m_started = true;
			m_period = period;
			m_lastFrame = now;
			return 0.0;
		}

		const double remaining = period - (now - since);
		if (remaining <= 1.0e-9) {
			m_lastFrame = now;
			return 0.0;
		}
		return remaining;
	}

	// call when a frame has been shown (with vsync, the call that presents it returns on a refresh)
	void FrameShown(double now)
	{
		m_lastFrameEnd = now;
	}
};

#endif
