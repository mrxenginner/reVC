#pragma once

#ifdef SA_CONTROLS

#include "Camera.h"

class CPed;
class CVehicle;

// Camera and aiming like in San Andreas, for CameraStyle=SA and ControlStyle=SA in reVC.ini. With VC nothing in here is used.

// The camera orbits with the right stick and the mouse, doesn't recentre on foot and only
// after a while in cars, goes over the shoulder while aiming and turns smoothly when looking behind.
// Process_FollowPed_SA is the camera on foot, in cars it changes what Process_FollowCar_SA does.
// All times are in seconds, and everything is the same at any frame rate.
class CSAControls
{
	static float ms_fYawSpeed, ms_fPitchSpeed;		// of the stick, radians per second
	static float ms_fMouseYawLeft, ms_fMousePitchLeft;	// what the camera still has to turn
	static float ms_fLookHoldTime;				// until the camera in cars may turn back
	static float ms_fRecentre;				// how strong it does that, 0.0 - 1.0
	static float ms_fReverseTime;
	static float ms_fStretch;
	static float ms_fLookBehind;				// 0.0 = forward, 1.0 = behind
	static float ms_fLookBehindAngle;
	static bool ms_bFreeAiming;
	static uint32 ms_nDriveByTime;
	static bool ms_bDriveByLeft;

	static bool GetDriveByAngle(CVehicle *vehicle, float &angle);
public:
	static int8 ms_nControlStyle;
	static bool ms_bFreeAimDriveBy;				// otherwise look left or right and shoot there, as in the original game
	static float ms_fAim;					// 0.0 = not aiming, 1.0 = over the shoulder
	static float ms_fTargetHeight;
	static float ms_fTargetZ;

	static bool IsOn(void) { return CCamera::ms_nCameraStyle == CCamera::STYLE_SA; }
	static bool IsAiming(CPed *ped);

	// Aiming on foot. Without a target the player walks as with Standard controls of the original game, which has the sideways animations.
	static bool CanFreeAim(void) { return ms_nControlStyle == CCamera::STYLE_SA && IsOn() && CCamera::m_bUseMouse3rdPerson; }
	static bool CanLockOn(void);
	static void SetFreeAiming(bool aiming) { ms_bFreeAiming = aiming; }
	static bool IsFreeAiming(void);
	static bool WeaponKeyJustDown(int32 key);

	static CVector GetCrosshairDirection(void);

	// Aiming from cars
	static bool ProcessDriveBy(CVehicle *vehicle, bool &left, bool &right);
	static bool IsDriveByAiming(void);
	static bool IsDriveByFiring(void);
	static CVector GetDriveByTarget(CVehicle *vehicle, const CVector &source, float range);

	// reVC.ini
	static void ReadStyle(const char *name, int8 &style);
	static char *GetStyleName(int8 style);

	static void Reset(void);
	static void Smooth(float &value, float target, float halfTime);
	static float SmoothFactor(float halfTime);
	static bool ProcessLook(int16 stickX, int16 stickY, bool useMouse, float fov, float &yaw, float &pitch);

	// Cars
	static void HoldLook(float time) { ms_fLookHoldTime = time; ms_fRecentre = 0.0f; }
	static float ProcessRecentre(bool looking);
	static bool ProcessReverse(bool reversing);
	static float ProcessStretch(float speed);

	// Look behind, for both
	static void ProcessLookBehind(bool lookBehind, float angle);
	static float GetLookBehindAngle(void);
	static bool IsLookingBehind(void) { return ms_fLookBehind > 0.0f; }

	// Keeps the camera out of walls
	static float GetClearDistance(const CVector &target, const CVector &front, float dist, float fov, bool checkVehicles, CEntity *ignore);
	static void SetNearClip(const CVector &source, const CVector &front, float dist, float fov, bool checkVehicles, CEntity *ignore);
};

#endif
