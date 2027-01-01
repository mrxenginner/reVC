#pragma once

#ifdef MODERN_AIMING

#include "WeaponType.h"

class CEntity;
class CPed;
class CPlayerPed;
class CCam;

// Aim modes, target switching, aim friction, and what the crosshair shows. The settings are in [Aiming] of reVC.ini.
//
// Classic is the lock-on of the original game. The other two modes need free aim, which is there
// with CameraStyle=SA and ControlStyle=SA and Standard controls, so without that it's always classic.
// The speed while aiming is CPadSettings::ms_fAimSens.

#define AIM_FRICTION_DEFAULT 0.35f

class CAiming
{
	static int32 ms_nSnapTarget;		// handle from the ped pool, -1 = none
	static uint32 ms_nSnapStart;
	static uint32 ms_nSnapSeen;		// last time the target could be seen
	static uint32 ms_nSwitchTime;
	static uint32 ms_nLockLostTime;		// 0 = not lost
	static float ms_fFriction;		// smoothed, 0.0 = none

	static float ms_fBloom;			// from shots, 1.0 is the most
	static float ms_fMoving;
	static uint32 ms_nBloomTime;

	static uint32 ms_nHitTime;		// 0 = none
	static uint32 ms_nHitSoundTime;
	static uint8 ms_nHitFlags;
	static CVector ms_vecHitPos;

	static bool CanTarget(CPlayerPed *player, CPed *ped);
	static CPed *FindSnapTarget(CPlayerPed *player, const CCam &cam);
	static CEntity *FindNeighbour(CPlayerPed *player, const CCam &cam, CEntity *previous, bool left, bool pedsOnly);
public:
	enum {
		MODE_CLASSIC,
		MODE_ASSISTED,	// turns to a threat near the crosshair first, then aiming is free
		MODE_FREE,
		NUM_MODES
	};
	enum {
		HIT_HEAD = 1,
		HIT_KILL = 2
	};
	enum {
		CROSSHAIR_NONE,
		CROSSHAIR_THIRD_PERSON,
		CROSSHAIR_CENTRE
	};

	static int8 ms_nMode;
	static bool ms_bBloom;
	static bool ms_bHitmarkers;
	static bool ms_bHitmarkerSound;
	static bool ms_bSmartSwitching;
	static bool ms_bFriction;
	static bool ms_bFrictionInFreeMode;
	static float ms_fFrictionStrength;

	static bool GetDefault(const void *setting, float &value);

	// 0 = nothing special, 1 = armed, 2 = is after the player
	static int32 GetThreat(CPlayerPed *player, CPed *ped);

	// The camera while free aiming on foot
	static void ProcessSnap(const CCam &cam, CPlayerPed *player, bool aiming, float &yaw, float &pitch);
	static bool IsSnapping(void) { return ms_nSnapTarget != -1; }
	static float GetFrictionScale(const CCam &cam, float stickX, float stickY);

	// Lock-on
	static bool CanSwitchTarget(void);
	static CEntity *FindNextLockOnTarget(CPlayerPed *player, CEntity *previous, bool left);
	static bool IsLockLost(bool canPoint);

	// Crosshair
	static void ShotFired(eWeaponType weapon);
	static float GetCrosshairScale(void);
	static void DrawHitmarker(int32 crosshair);

	static void Reset(void);

	// Checks if the player shot this ped, when InflictDamage is left
	class HitCheck
	{
		CPed *ped;
		float health, armour;
		bool head;
	public:
		HitCheck(CPed *ped, CEntity *damagedBy, eWeaponType weapon, bool head);
		~HitCheck(void);
	};
};

#endif
