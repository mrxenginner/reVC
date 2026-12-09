#ifndef RS_FRAMEPACING_H
#define RS_FRAMEPACING_H

#include <chrono>
#include <cmath>

class RsFramePacer
{
	bool m_started;
	int m_targetFPS;
	double m_lastFrame;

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

	static double CurrentTimeSeconds()
	{
		return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}

	void Reset()
	{
		m_started = false;
		m_targetFPS = 0;
		m_lastFrame = 0.0;
	}

	// Never accumulate overdue deadlines after slow frames, loading, or focus loss
	double RemainingSeconds(double now, int targetFPS)
	{
		if (!std::isfinite(now)) {
			Reset();
			return 0.0;
		}

		targetFPS = targetFPS > 0 ? SanitizeLimit(targetFPS) : 0;
		if (!m_started || targetFPS == 0 || targetFPS != m_targetFPS || now < m_lastFrame) {
			m_started = true;
			m_targetFPS = targetFPS;
			m_lastFrame = now;
			return 0.0;
		}

		const double remaining = 1.0 / (double)targetFPS - (now - m_lastFrame);
		if (remaining <= 1.0e-9) {
			m_lastFrame = now;
			return 0.0;
		}
		return remaining;
	}
};

#endif
