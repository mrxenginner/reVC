#include "common.h"

#include "main.h"
#include "ModelIndices.h"
#include "Draw.h"
#include "World.h"
#include "Ped.h"
#include "PlayerInfo.h"
#include "Vehicle.h"
#include "PlayerPed.h"
#include "WeaponInfo.h"
#include "General.h"
#include "ControllerConfig.h"
#include "padsettings.h"
#include "Pad.h"
#include "Camera.h"
#include "extrasettings.h"
#include "sacontrols.h"
#include "aiming.h"

#ifdef SA_CONTROLS

// Stick
#define STICK_YAW_SPEED 3.6f		// radians per second
#define STICK_PITCH_SPEED 2.0f
#define STICK_CURVE 1.6f		// slower near the centre
#define STICK_SPEED_HALF_TIME 0.035f
#ifdef PAD_SETTINGS
#define STICK_AIM_SPEED CPadSettings::ms_fAimSens
#define STICK_DEADZONE 0.0f // it has one already
#else
#define STICK_AIM_SPEED 0.5f
#define STICK_DEADZONE ControlsManager.m_rStickDeadzone
#endif
#define MOUSE_HALF_TIME 0.012f		// not used while aiming

// On foot
#define PED_DISTANCE 2.1f		// plus the zoom, which is 0.25, 1.5 or 2.9
#define PED_MIN_DISTANCE 1.7f		// when looking up, so that the camera doesn't go into the ground
#define PED_HEIGHT 0.8f
#define PED_DUCK_HEIGHT 0.35f
#define PED_ALPHA_MAX DEGTORAD(50.0f)
#define PED_ALPHA_MIN -DEGTORAD(75.0f)
#define PED_DEFAULT_ALPHA -0.22f
#define HEIGHT_HALF_TIME 0.05f
#define DISTANCE_HALF_TIME 0.14f

// Over the shoulder
#define AIM_DISTANCE 1.9f
#define AIM_RIGHT 0.42f
#define AIM_FOV 58.0f
#define AIM_HALF_TIME 0.05f
#define LOCK_ON_HALF_TIME 0.07f

// Cars
#define LOOK_HOLD_TIME 1.5f
#define RECENTRE_HALF_TIME 0.35f
#define REVERSE_DELAY 1.2f
#define STRETCH_DISTANCE 1.8f
#define STRETCH_HALF_TIME 0.25f

#define LOOK_BEHIND_TIME 0.22f

#define DRIVE_BY_FRONT_ANGLE DEGTORAD(15.0f)	// neither side, the driver can't shoot through the windscreen
#define DRIVE_BY_BIKE_FRONT_ANGLE DEGTORAD(35.0f)
#define DRIVE_BY_TIME 1000

#define WALL_DISTANCE 0.25f
#define CLEAR_NEAR 0.15f		// the picture plane at this distance is kept out of walls

float CSAControls::ms_fYawSpeed;
float CSAControls::ms_fPitchSpeed;
float CSAControls::ms_fMouseYawLeft;
float CSAControls::ms_fMousePitchLeft;
float CSAControls::ms_fLookHoldTime;
float CSAControls::ms_fRecentre = 1.0f;
float CSAControls::ms_fReverseTime;
float CSAControls::ms_fStretch;
float CSAControls::ms_fLookBehind;
float CSAControls::ms_fLookBehindAngle;
float CSAControls::ms_fAim;
bool CSAControls::ms_bFreeAiming;
uint32 CSAControls::ms_nDriveByTime;
bool CSAControls::ms_bDriveByLeft;
int8 CSAControls::ms_nControlStyle = CCamera::STYLE_VC;
bool CSAControls::ms_bFreeAimDriveBy = true;
float CSAControls::ms_fTargetHeight = PED_HEIGHT;
float CSAControls::ms_fTargetZ;

void
CSAControls::Reset(void)
{
#ifdef MODERN_AIMING
	CAiming::Reset();
#endif
	ms_fYawSpeed = ms_fPitchSpeed = 0.0f;
	ms_fMouseYawLeft = ms_fMousePitchLeft = 0.0f;
	ms_fLookHoldTime = 0.0f;
	ms_fRecentre = 1.0f;
	ms_fReverseTime = 0.0f;
	ms_fStretch = 0.0f;
	ms_fLookBehind = 0.0f;
	ms_fAim = 0.0f;
	ms_bFreeAiming = false;
	ms_fTargetHeight = PED_HEIGHT;
}

// How much of the way is done in this frame, if half of it takes halfTime
float
CSAControls::SmoothFactor(float halfTime)
{
	return 1.0f - Pow(0.5f, CTimer::GetTimeStepInSeconds() / halfTime);
}

void
CSAControls::Smooth(float &value, float target, float halfTime)
{
	value += (target - value) * SmoothFactor(halfTime);
}

// Gets how far the camera turns in this frame. Returns whether the player is turning it.
bool
CSAControls::ProcessLook(int16 stickX, int16 stickY, bool useMouse, float fov, float &yaw, float &pitch)
{
	CPad *pad = CPad::GetPad(0);

	float x = stickX / 128.0f;
	float y = stickY / 128.0f;
	float amount = Sqrt(SQR(x) + SQR(y));
	float deadzone = CPad::IsAffectedByController ? STICK_DEADZONE : 0.0f;
	float yawSpeed = 0.0f;
	float pitchSpeed = 0.0f;
	bool useStick = amount > deadzone;
	if (useStick) {
		// starts from nothing at the edge of the dead zone
		float speed = Pow(Min((amount - deadzone) / (1.0f - deadzone), 1.0f), STICK_CURVE);
		speed *= 1.0f - (1.0f - STICK_AIM_SPEED) * ms_fAim;
#ifdef MODERN_AIMING
		speed *= CAiming::GetFrictionScale(TheCamera.Cams[TheCamera.ActiveCam], x, y);
#endif
		yawSpeed = -x / amount * speed * STICK_YAW_SPEED * CPad::GetLookSensX();
		pitchSpeed = -y / amount * speed * STICK_PITCH_SPEED * CPad::GetLookSensY();
	}

	// The speed goes to the new one smoothly, and this is the exact way that's made meanwhile
	float time = CTimer::GetTimeStepInSeconds();
	float factor = SmoothFactor(STICK_SPEED_HALF_TIME);
	float rest = factor * STICK_SPEED_HALF_TIME / 0.6931f; // ln(2)
	yaw = yawSpeed * time + (ms_fYawSpeed - yawSpeed) * rest;
	pitch = pitchSpeed * time + (ms_fPitchSpeed - pitchSpeed) * rest;
	ms_fYawSpeed += (yawSpeed - ms_fYawSpeed) * factor;
	ms_fPitchSpeed += (pitchSpeed - ms_fPitchSpeed) * factor;
	if (!useStick && Abs(ms_fYawSpeed) < 0.001f && Abs(ms_fPitchSpeed) < 0.001f)
		ms_fYawSpeed = ms_fPitchSpeed = 0.0f;

	float mouseX = useMouse ? pad->GetMouseX() : 0.0f;
	float mouseY = useMouse ? pad->GetMouseY() : 0.0f;
	if (mouseX != 0.0f || mouseY != 0.0f) {
		// same speed as in Process_FollowPedWithMouse
#ifdef PAD_SETTINGS
		if (CPadSettings::ms_bAimSensMouse) {
			mouseX *= 1.0f - (1.0f - CPadSettings::ms_fAimSens) * ms_fAim;
			mouseY *= 1.0f - (1.0f - CPadSettings::ms_fAimSens) * ms_fAim;
		}
#endif
		ms_fMouseYawLeft += -2.5f * mouseX * TheCamera.m_fMouseAccelHorzntl * fov / 80.0f;
		ms_fMousePitchLeft += 4.0f * mouseY * TheCamera.m_fMouseAccelVertical * fov / 80.0f;
	}
	factor = ms_fAim > 0.5f ? 1.0f : SmoothFactor(MOUSE_HALF_TIME);
	yaw += ms_fMouseYawLeft * factor;
	pitch += ms_fMousePitchLeft * factor;
	ms_fMouseYawLeft -= ms_fMouseYawLeft * factor;
	ms_fMousePitchLeft -= ms_fMousePitchLeft * factor;

	return useStick || mouseX != 0.0f || mouseY != 0.0f;
}

// Scopes have their own camera, and so has the lock-on of Classic controls
bool
CSAControls::IsAiming(CPed *ped)
{
	if (!CCamera::m_bUseMouse3rdPerson || !ped->IsPlayer() || !ped->IsPedInControl() || ped->m_nMoveState == PEDMOVE_SPRINT)
		return false;
	if (!CPad::GetPad(0)->GetTarget() || CPad::GetPad(0)->GetLookBehindForPed() || TheCamera.Using1stPersonWeaponMode())
		return false;
	if (((CPlayerPed*)ped)->m_nSelectedWepSlot != ped->m_currentWeapon)
		return false;
	uint32 slot = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_nWeaponSlot;
	return slot >= WEAPONSLOT_HANDGUN && slot <= WEAPONSLOT_HEAVY;
}

bool
CSAControls::CanLockOn(void)
{
#ifdef MODERN_AIMING
	if (CAiming::ms_nMode != CAiming::MODE_CLASSIC)
		return false;
#endif
	return CanFreeAim() && CPad::IsAffectedByController;
}

bool
CSAControls::IsFreeAiming(void)
{
	return ms_bFreeAiming && CanFreeAim() && TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED;
}

// Q and E change the weapon on foot, like there. They look left and right in cars, but nothing else if they aren't rebound.
bool
CSAControls::WeaponKeyJustDown(int32 key)
{
	if (ms_nControlStyle != CCamera::STYLE_SA || !CPad::GetPad(0)->GetCharJustDown(key))
		return false;
	for (int32 i = 0; i < MAX_CONTROLLERACTIONS; i++) {
		if (i != VEHICLE_LOOKLEFT && i != VEHICLE_LOOKRIGHT &&
		    (ControlsManager.m_aSettings[i][KEYBOARD].m_Key == key || ControlsManager.m_aSettings[i][OPTIONAL_EXTRA].m_Key == key))
			return false;
	}
	return true;
}

// ---- Shooting from cars

// How far to the left of the car the camera looks. Returns false if the original game has to do it.
bool
CSAControls::GetDriveByAngle(CVehicle *vehicle, float &angle)
{
	const CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
	if (!ms_bFreeAimDriveBy || ms_nControlStyle != CCamera::STYLE_SA || !CCamera::IsFreeCam() || TheCamera.m_bObbeCinematicCarCamOn ||
	    cam.Mode != CCam::MODE_CAM_ON_A_STRING && cam.Mode != CCam::MODE_BEHINDBOAT || cam.DirectionWasLooking != LOOKING_FORWARD)
		return false;
	if (vehicle->pDriver != FindPlayerPed() || vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
	    vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE || vehicle->GetModelIndex() == MI_RHINO)
		return false;
	angle = CGeneral::LimitRadianAngle(cam.Front.Heading() - vehicle->GetForward().Heading());
	return true;
}

bool
CSAControls::ProcessDriveBy(CVehicle *vehicle, bool &left, bool &right)
{
	float angle;
	if (!GetDriveByAngle(vehicle, angle))
		return false;

	// Don't swap the side all the time when looking straight back
	if (!IsDriveByFiring() || Abs(angle) < PI - DRIVE_BY_FRONT_ANGLE)
		ms_bDriveByLeft = angle > 0.0f;

	// The gun only comes out to shoot, because looking around is free there
	if (CPad::GetPad(0)->GetCarGunFired())
		ms_nDriveByTime = CTimer::GetTimeInMilliseconds();
	if (IsDriveByFiring() && Abs(angle) > (vehicle->IsBike() ? DRIVE_BY_BIKE_FRONT_ANGLE : DRIVE_BY_FRONT_ANGLE)) {
		left = ms_bDriveByLeft;
		right = !ms_bDriveByLeft;
	}
	return true;
}

bool
CSAControls::IsDriveByFiring(void)
{
	return ms_nDriveByTime != 0 && CTimer::GetTimeInMilliseconds() - ms_nDriveByTime < DRIVE_BY_TIME;
}

// Whether shots go to the crosshair
bool
CSAControls::IsDriveByAiming(void)
{
	float angle;
	CVehicle *vehicle = FindPlayerVehicle();
	if (vehicle == nil || !GetDriveByAngle(vehicle, angle))
		return false;
	CPlayerInfo *info = FindPlayerPed()->GetPlayerInfoForThisPlayerPed();
	if (info && !info->m_bDriveByAllowed)
		return false;
	if (CWeaponInfo::GetWeaponInfo(FindPlayerPed()->GetWeapon()->m_eWeaponType)->m_nWeaponSlot != WEAPONSLOT_SUBMACHINEGUN)
		return false;
	return vehicle->IsBike() || Abs(angle) > DRIVE_BY_FRONT_ANGLE;
}

CVector
CSAControls::GetCrosshairDirection(void)
{
	// Same as in CCamera::Find3rdPersonCamTargetVector
	const CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
	float angleX = DEGTORAD((CCamera::m_f3rdPersonCHairMultX - 0.5f) * 1.8f * 0.5f * cam.FOV * CDraw::GetAspectRatio());
	float angleY = DEGTORAD((0.5f - CCamera::m_f3rdPersonCHairMultY) * 1.8f * 0.5f * cam.FOV);
	float scale = 1.0f;
#ifdef EXTRA_SETTINGS
	scale = CExtraSettings::GetFOVScale();
#endif
	CVector dir = cam.Front;
	dir += cam.Up * Tan(angleY) * scale;
	dir += CrossProduct(cam.Front, cam.Up) * Tan(angleX) * scale;
	dir.Normalise();
	return dir;
}

CVector
CSAControls::GetDriveByTarget(CVehicle *vehicle, const CVector &source, float range)
{
	const CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
	CVector dir = GetCrosshairDirection();

	// Find what's under the crosshair, and shoot there from the gun
	CVector start = cam.Source + dir * Max(DotProduct(source - cam.Source, dir), 0.0f);
	CVector target = start + dir * range;
	CColPoint point;
	CEntity *entity;
	CEntity *ignored = CWorld::pIgnoreEntity;
	CWorld::pIgnoreEntity = vehicle;
	CWorld::bIncludeBikers = true;
	if (CWorld::ProcessLineOfSight(start, target, point, entity, true, true, true, true, true, false))
		target = point.point;
	CWorld::bIncludeBikers = false;
	CWorld::pIgnoreEntity = ignored;

	dir = target - source;
	dir.Normalise();
	return source + dir * range;
}

// ---- reVC.ini

// Everything unknown doesn't change it
void
CSAControls::ReadStyle(const char *name, int8 &style)
{
	if ((name[0] == 'S' || name[0] == 's') && (name[1] == 'A' || name[1] == 'a') && name[2] == '\0')
		style = CCamera::STYLE_SA;
	else if ((name[0] == 'V' || name[0] == 'v') && (name[1] == 'C' || name[1] == 'c') && name[2] == '\0')
		style = CCamera::STYLE_VC;
}

char*
CSAControls::GetStyleName(int8 style)
{
	return (char*)(style == CCamera::STYLE_SA ? "SA" : "VC");
}

// ---- Cars

// Returns how strong the camera should turn back behind the car
float
CSAControls::ProcessRecentre(bool looking)
{
	if (looking)
		HoldLook(LOOK_HOLD_TIME);
	else if (ms_fLookHoldTime > 0.0f)
		ms_fLookHoldTime = Max(ms_fLookHoldTime - CTimer::GetTimeStepInSeconds(), 0.0f);
	else
		Smooth(ms_fRecentre, 1.0f, RECENTRE_HALF_TIME);
	return ms_fRecentre;
}

// Returns whether the car went backwards for so long that the camera should look there
bool
CSAControls::ProcessReverse(bool reversing)
{
	if (reversing)
		ms_fReverseTime = Min(ms_fReverseTime + CTimer::GetTimeStepInSeconds(), REVERSE_DELAY);
	else
		ms_fReverseTime = 0.0f;
	return ms_fReverseTime >= REVERSE_DELAY;
}

// Speed is from 0.0 to 1.0. Returns how much further away the camera is.
float
CSAControls::ProcessStretch(float speed)
{
	Smooth(ms_fStretch, speed * STRETCH_DISTANCE, STRETCH_HALF_TIME);
	return ms_fStretch;
}

// ---- Look behind

// Angle is how far the camera has to turn for it
void
CSAControls::ProcessLookBehind(bool lookBehind, float angle)
{
	// Don't change the side while turning
	if (ms_fLookBehind == 0.0f)
		ms_fLookBehindAngle = CGeneral::LimitRadianAngle(angle);
	else
		ms_fLookBehindAngle += CGeneral::LimitRadianAngle(angle - ms_fLookBehindAngle);

	float change = CTimer::GetTimeStepInSeconds() / LOOK_BEHIND_TIME;
	ms_fLookBehind = Clamp(ms_fLookBehind + (lookBehind ? change : -change), 0.0f, 1.0f);
}

float
CSAControls::GetLookBehindAngle(void)
{
	return SQR(ms_fLookBehind) * (3.0f - 2.0f * ms_fLookBehind) * ms_fLookBehindAngle;
}

// ---- Collision

static float
GetViewPlaneHeight(float fov)
{
	float height = Tan(DEGTORAD(fov) / 2.0f) * 1.1f; // fTweakFOV
#ifdef EXTRA_SETTINGS
	height *= CExtraSettings::GetFOVScale();
#endif
	return height;
}

static bool
FindWall(const CVector &start, const CVector &end, bool checkVehicles, CVector &point)
{
	CColPoint colPoint;
	CEntity *entity = nil;
	if (!CWorld::ProcessLineOfSight(start, end, colPoint, entity, true, checkVehicles, false, true, false, true, true))
		return false;
	// Poles are too thin to hide something, and the camera would jump at every one
	if (entity && entity->IsObject() && IsLightObject(entity->GetModelIndex()) &&
	    !CWorld::ProcessLineOfSight(start, end, colPoint, entity, true, checkVehicles, false, false, false, true, true))
		return false;
	point = colPoint.point;
	return true;
}

// Checks the way to the camera and to the corners of what it sees. The game can only do lines.
float
CSAControls::GetClearDistance(const CVector &target, const CVector &front, float dist, float fov, bool checkVehicles, CEntity *ignore)
{
	CVector right = CrossProduct(front, CVector(0.0f, 0.0f, 1.0f));
	right.Normalise();
	CVector up = CrossProduct(right, front);
	float height = GetViewPlaneHeight(fov) * CLEAR_NEAR;
	float width = height * CDraw::CalculateAspectRatio();
	CVector source = target - front * dist;

	float clear = 1.0f;
	CWorld::pIgnoreEntity = ignore;
	for (int32 i = 0; i < 5; i++) {
		CVector end = source;
		if (i > 0)
			end += front * CLEAR_NEAR + right * (i & 1 ? width : -width) + up * (i & 2 ? height : -height);
		else
			end -= front * CLEAR_NEAR;

		CVector point;
		if (FindWall(target, end, checkVehicles, point))
			clear = Min(clear, (point - target).Magnitude() / (end - target).Magnitude());
	}
	CWorld::pIgnoreEntity = nil;
	return clear < 1.0f ? Max(clear * dist, 0.1f) : dist;
}

void
CSAControls::SetNearClip(const CVector &source, const CVector &front, float dist, float fov, bool checkVehicles, CEntity *ignore)
{
	// What's in front of the camera has to be seen...
	float nearClip = Clamp(dist - 0.5f, 0.1f, DEFAULT_NEAR);

	// ...and so do walls next to it
	float width = GetViewPlaneHeight(fov) * CDraw::CalculateAspectRatio();
	for (int32 i = 0; i < 6 && nearClip > 0.1f; i++) {
		if (!CWorld::TestSphereAgainstWorld(source + front * nearClip, width * nearClip, ignore, true, checkVehicles, false, true, false, true))
			break;
		CVector toPoint = gaTempSphereColPoints[0].point - source;
		float side = (toPoint - front * DotProduct(toPoint, front)).Magnitude() / width;
		// always get closer, a point that's in the middle of the sphere doesn't say how much
		nearClip = Max(Min(side, nearClip * 0.7f), 0.1f);
	}
	if (nearClip < RwCameraGetNearClipPlane(Scene.camera))
		RwCameraSetNearClipPlane(Scene.camera, nearClip);
}

// ---- On foot

extern int nPreviousMode;
extern int16 nFadeControlThreshhold;

void
CCam::Process_FollowPed_SA(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	if(!CamTargetEntity->IsPed())
		return;

	CPed *ped = (CPed*)CamTargetEntity;
	CPad *pad = CPad::GetPad(0);
	bool disabled = pad->IsPlayerControlsDisabledBy(PLAYERCONTROL_PLAYERINFO);
	bool fading = TheCamera.GetFading() && TheCamera.GetFadingDirection() == FADE_IN && nFadeControlThreshhold < CDraw::FadeValue ||
		CDraw::FadeValue > 200;

	if(ResetStatics){
		Rotating = false;
		m_bCollisionChecksOn = true;
		pad->ClearMouseHistory();
		CSAControls::Reset();
		CSAControls::ms_fTargetZ = CameraTarget.z;
		Distance = 1000.0f;

		// Go on from what was seen last, unless that was a camera of a script
		const CVector &front = TheCamera.GetForward();
		if(nPreviousMode == -1 || nPreviousMode == MODE_FIXED || nPreviousMode == MODE_FLYBY || front.x == 0.0f && front.y == 0.0f){
			Beta = TargetOrientation + PI;
			Alpha = PED_DEFAULT_ALPHA;
		}else{
			Beta = CGeneral::GetATanOfXY(front.x, front.y) + PI;
			Alpha = Asin(Clamp(front.z, -1.0f, 1.0f));
		}
		ResetStatics = false;
	}

	// Look around
	float yaw = 0.0f;
	float pitch = 0.0f;
	if(disabled || fading){
		// for the start of a mission
		CSAControls::Smooth(Alpha, PED_DEFAULT_ALPHA, 0.1f);
	}else{
		bool look = !CSAControls::IsLookingBehind();
		CSAControls::ProcessLook(look ? pad->NewState.RightStickX : 0, look ? pad->NewState.RightStickY : 0, look && !pad->ArePlayerControlsDisabled(), FOV, yaw, pitch);
	}
#ifdef MODERN_AIMING
	CAiming::ProcessSnap(*this, FindPlayerPed(), ped == FindPlayerPed() && !disabled && !fading && CSAControls::CanFreeAim() && !ped->m_pPointGunAt && CSAControls::IsAiming(ped), yaw, pitch);
#endif
	CEntity *lockedOn = CCamera::m_bUseMouse3rdPerson && !CSAControls::CanFreeAim() ? nil : ped->m_pPointGunAt;
	if(lockedOn && !disabled){
		CVector toTarget = lockedOn->GetPosition() - m_cvecTargetCoorsForFudgeInter;
		CSAControls::Smooth(Alpha, CGeneral::GetATanOfXY(toTarget.Magnitude2D(), toTarget.z) - 0.05f, LOCK_ON_HALF_TIME);
		Beta += CGeneral::LimitRadianAngle(CGeneral::GetATanOfXY(toTarget.x, toTarget.y) + PI - Beta)*CSAControls::SmoothFactor(LOCK_ON_HALF_TIME);
	}else{
		Alpha += pitch;
		Beta += yaw;
	}
	Alpha = Clamp(Alpha, PED_ALPHA_MIN, PED_ALPHA_MAX);
	if(TheCamera.m_bCamDirectlyBehind)
		Beta = TheCamera.m_PedOrientForBehindOrInFront + PI;
	if(TheCamera.m_bCamDirectlyInFront)
		Beta = TheCamera.m_PedOrientForBehindOrInFront;
	Beta = CGeneral::LimitRadianAngle(Beta);
	CSAControls::ProcessLookBehind(!disabled && pad->GetLookBehindForPed(), PI);

	bool aiming = !disabled && CSAControls::IsAiming(ped);
	CSAControls::SetFreeAiming(aiming && !lockedOn);
	CSAControls::Smooth(CSAControls::ms_fAim, aiming || lockedOn ? 1.0f : 0.0f, AIM_HALF_TIME);
	if(CSAControls::ms_fAim < 0.001f)
		CSAControls::ms_fAim = 0.0f;
	float aim = CSAControls::ms_fAim;
	FOV = DefaultFOV + (AIM_FOV - DefaultFOV)*aim;

	float viewBeta = Beta + CSAControls::GetLookBehindAngle();
	Front.x = Cos(Alpha) * -Cos(viewBeta);
	Front.y = Cos(Alpha) * -Sin(viewBeta);
	Front.z = Sin(Alpha);

	// Steps and kerbs shouldn't shake the camera
	CSAControls::Smooth(CSAControls::ms_fTargetZ, CameraTarget.z, HEIGHT_HALF_TIME);
	CSAControls::ms_fTargetZ = Clamp(CSAControls::ms_fTargetZ, CameraTarget.z - 0.2f, CameraTarget.z + 0.2f);
	CSAControls::Smooth(CSAControls::ms_fTargetHeight, ped->bIsDucking ? PED_DUCK_HEIGHT : PED_HEIGHT, HEIGHT_HALF_TIME);

	// The point that's looked at is above the player, and next to him while aiming. Keep that out of walls first.
	CVector point;
	CVector TargetCoors = CameraTarget;
	CWorld::pIgnoreEntity = CamTargetEntity;
	TargetCoors.z = CSAControls::ms_fTargetZ + CSAControls::ms_fTargetHeight;
	if(FindWall(CameraTarget, TargetCoors + CVector(0.0f, 0.0f, WALL_DISTANCE), false, point)){
		// low ceiling, go down at once and come back slowly
		TargetCoors.z = Max(point.z - WALL_DISTANCE, CameraTarget.z);
		CSAControls::ms_fTargetHeight = TargetCoors.z - CSAControls::ms_fTargetZ;
	}
	if(aim > 0.0f){
		CVector right = CrossProduct(Front, CVector(0.0f, 0.0f, 1.0f));
		right.Normalise();
		float side = AIM_RIGHT*aim;
		if(FindWall(TargetCoors, TargetCoors + right*(side + WALL_DISTANCE), true, point))
			side = Clamp((point - TargetCoors).Magnitude() - WALL_DISTANCE, 0.0f, side);
		TargetCoors += right*side;
	}
	CWorld::pIgnoreEntity = nil;

	float CamDist = PED_DISTANCE + TheCamera.m_fPedZoomValueSmooth;
	CamDist = PED_MIN_DISTANCE + (CamDist - PED_MIN_DISTANCE)*(Alpha > 0.0f ? Cos(Min(Alpha*3.0f, HALFPI)) : Cos(Alpha));
	CamDist += (AIM_DISTANCE - CamDist)*aim;

	// Out of a wall at once, and back slowly
	float clearDist = CSAControls::GetClearDistance(TargetCoors, Front, CamDist, FOV, true, CamTargetEntity);
	if(clearDist < Distance)
		Distance = clearDist;
	else
		CSAControls::Smooth(Distance, clearDist, DISTANCE_HALF_TIME);

	Source = TargetCoors - Front*Distance;
	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	CSAControls::SetNearClip(Source, Front, Distance, FOV, true, CamTargetEntity);

	TheCamera.m_bCamDirectlyInFront = false;
	TheCamera.m_bCamDirectlyBehind = false;

	GetVectorsReadyForRW();

	// Face what's aimed at, as in Process_FollowPedWithMouse
	if(CSAControls::IsFreeAiming() && ped->CanStrafeOrMouseControl()){
		float heading = Front.Heading();
		ped->m_fRotationCur = heading;
		ped->m_fRotationDest = heading;
		ped->SetHeading(heading);
		ped->GetMatrix().UpdateRW();
	}
}

#endif
