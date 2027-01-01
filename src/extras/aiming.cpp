#include "common.h"

#include "aiming.h"

#ifdef MODERN_AIMING

#include "main.h"
#include "Bike.h"
#include "Camera.h"
#include "DMAudio.h"
#include "General.h"
#include "Object.h"
#include "Pad.h"
#include "PlayerPed.h"
#include "Pools.h"
#include "Sprite.h"
#include "Sprite2d.h"
#include "Timer.h"
#include "WeaponInfo.h"
#include "World.h"
#include "sacontrols.h"

// Turning to a target when the aim button is pressed
#define SNAP_TIME 350			// ms, after that the player aims
#define SNAP_HALF_TIME 0.045f		// seconds
#define SNAP_ANGLE DEGTORAD(12.0f)	// around the crosshair
#define SNAP_ANGLE_CIVILIAN DEGTORAD(4.0f)
#define SNAP_DONE_ANGLE DEGTORAD(0.4f)
#define SNAP_STICK 0.35f		// more than that is the player aiming...
#define SNAP_STICK_TIME 80		// ...after this time, because it can still become a flick

#define SWITCH_DELAY 180		// ms between two targets
#define SWITCH_ANGLE DEGTORAD(1.0f)	// closer ones are neither left nor right
#define GRACE_TIME 200			// ms, for poles and corners

// Friction
#define FRICTION_INSIDE 0.35f		// metres from the middle line of head and body
#define FRICTION_OUTSIDE 0.45f		// more, where it starts
#define FRICTION_STICK_SLOW 0.6f	// full up to here...
#define FRICTION_STICK_FAST 0.9f	// ...and none when moving faster than that
#define FRICTION_LEAVING 0.4f		// of it when moving away
#define FRICTION_HALF_TIME 0.04f

// Crosshair
#define BLOOM_HALF_TIME 0.11f
#define BLOOM_SIZE 0.9f
#define MOVING_HALF_TIME 0.08f
#define MOVING_SPEED 0.11f		// running
#define STILL_SIZE 0.85f
#define DUCK_SIZE 0.72f
#define MOVING_SIZE 1.2f

#define HIT_TIME 250			// ms
#define HIT_HEAD_TIME 350
#define HIT_KILL_TIME 500
#define HIT_SOUND_DELAY 60

int8 CAiming::ms_nMode = CAiming::MODE_ASSISTED;
bool CAiming::ms_bBloom = true;
bool CAiming::ms_bHitmarkers = true;
bool CAiming::ms_bHitmarkerSound;
bool CAiming::ms_bSmartSwitching = true;
bool CAiming::ms_bFriction = true;
bool CAiming::ms_bFrictionInFreeMode;
float CAiming::ms_fFrictionStrength = AIM_FRICTION_DEFAULT;

int32 CAiming::ms_nSnapTarget = -1;
uint32 CAiming::ms_nSnapStart;
uint32 CAiming::ms_nSnapSeen;
uint32 CAiming::ms_nSwitchTime;
uint32 CAiming::ms_nLockLostTime;
float CAiming::ms_fFriction;
float CAiming::ms_fBloom;
float CAiming::ms_fMoving;
uint32 CAiming::ms_nBloomTime;
uint32 CAiming::ms_nHitTime;
uint32 CAiming::ms_nHitSoundTime;
uint8 CAiming::ms_nHitFlags;
CVector CAiming::ms_vecHitPos;

bool
CAiming::GetDefault(const void *setting, float &value)
{
	if (setting == &ms_nMode)
		value = MODE_ASSISTED;
	else if (setting == &ms_bBloom || setting == &ms_bHitmarkers || setting == &ms_bSmartSwitching || setting == &ms_bFriction ||
	         setting == &CSAControls::ms_bFreeAimDriveBy)
		value = 1.0f;
	else if (setting == &ms_bHitmarkerSound || setting == &ms_bFrictionInFreeMode)
		value = 0.0f;
	else if (setting == &ms_fFrictionStrength)
		value = AIM_FRICTION_DEFAULT;
	else
		return false;
	return true;
}

void
CAiming::Reset(void)
{
	ms_nSnapTarget = -1;
	ms_fFriction = 0.0f;
}

// ---- Targets

static CVector
GetBodyPosition(CEntity *entity)
{
	CVector position = entity->GetPosition();
	if (entity->IsPed())
		((CPed*)entity)->m_pedIK.GetComponentPosition(position, PED_MID);
	return position;
}

int32
CAiming::GetThreat(CPlayerPed *player, CPed *ped)
{
	if (ped->m_pPointGunAt == player || ped->m_nPedState == PED_ABSEIL)
		return 2;
	if ((ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) && ped->m_pedInObjective == player)
		return 2;
	return CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_eWeaponFire != WEAPON_FIRE_MELEE ? 1 : 0;
}

// Same rules as in CPlayerPed::FindWeaponLockOnTarget
bool
CAiming::CanTarget(CPlayerPed *player, CPed *ped)
{
	if (ped == player || ped->DyingOrDead() || ped->m_leader == player || ped->bNeverEverTargetThisPed)
		return false;
	if (ped->bInVehicle && (ped->m_pMyVehicle == nil || !ped->m_pMyVehicle->IsBike()))
		return false;
	return (ped->GetPosition() - player->GetPosition()).Magnitude2D() <= CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType)->m_fRange;
}

// The one that's closest to the crosshair. Civilians only if it's nearly on them already.
CPed*
CAiming::FindSnapTarget(CPlayerPed *player, const CCam &cam)
{
	CVector dir = CSAControls::GetCrosshairDirection();
	CPed *best = nil;
	float bestAngle = 0.0f;
	for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0; i--) {
		CPed *ped = CPools::GetPedPool()->GetSlot(i);
		if (ped == nil || !CanTarget(player, ped))
			continue;
		CVector toPed = GetBodyPosition(ped) - cam.Source;
		// not those between the camera and the player
		if (DotProduct(toPed, cam.Front) <= DotProduct(player->GetPosition() - cam.Source, cam.Front))
			continue;
		toPed.Normalise();
		float angle = Acos(Clamp(DotProduct(toPed, dir), -1.0f, 1.0f));
		int32 threat = GetThreat(player, ped);
		if (angle > (threat ? SNAP_ANGLE : SNAP_ANGLE_CIVILIAN))
			continue;
		if (threat == 2)
			angle -= SNAP_ANGLE;
		if (best && angle >= bestAngle || !player->OurPedCanSeeThisOne(ped, true))
			continue;
		best = ped;
		bestAngle = angle;
	}
	return best;
}

// The next one to that side of the screen. Threats come first, and civilians only if there are none on that side.
CEntity*
CAiming::FindNeighbour(CPlayerPed *player, const CCam &cam, CEntity *previous, bool left, bool pedsOnly)
{
	CVector right = CrossProduct(cam.Front, cam.Up);
	CVector toPrevious = GetBodyPosition(previous) - cam.Source;
	float previousAngle = Atan2(DotProduct(toPrevious, right), DotProduct(toPrevious, cam.Front));
	// What's on the screen, and a bit more
	float limit = Min(Atan(Tan(DEGTORAD(cam.FOV * 0.5f)) * SCREEN_WIDTH / SCREEN_HEIGHT) + DEGTORAD(15.0f), DEGTORAD(85.0f));

	CEntity *best = nil;
	bool bestIsThreat = false;
	float bestAngle = 0.0f;
	int32 numPeds = CPools::GetPedPool()->GetSize();
	int32 num = pedsOnly ? numPeds : numPeds + ARRAY_SIZE(player->m_nTargettableObjects);
	for (int32 i = 0; i < num; i++) {
		CEntity *entity;
		bool threat = true;
		if (i < numPeds) {
			CPed *ped = CPools::GetPedPool()->GetSlot(i);
			if (ped == nil || ped == previous || !CanTarget(player, ped))
				continue;
			threat = GetThreat(player, ped) != 0;
			entity = ped;
		} else {
			CObject *object = CPools::GetObjectPool()->GetAt(player->m_nTargettableObjects[i - numPeds]);
			if (object == nil || object == previous || object->bHasBeenDamaged || player->DoesTargetHaveToBeBroken(object->GetPosition(), player->GetWeapon()))
				continue;
			entity = object;
		}

		CVector toEntity = GetBodyPosition(entity) - cam.Source;
		float angle = Atan2(DotProduct(toEntity, right), DotProduct(toEntity, cam.Front));
		if (Abs(angle) > limit)
			continue;
		angle = left ? previousAngle - angle : angle - previousAngle;
		if (angle < SWITCH_ANGLE || best && (bestIsThreat && !threat || bestIsThreat == threat && angle >= bestAngle))
			continue;
		if (!player->CanIKReachThisTarget(entity->GetPosition(), player->GetWeapon(), true) ||
		    entity->IsPed() && !player->OurPedCanSeeThisOne(entity, true))
			continue;
		best = entity;
		bestIsThreat = threat;
		bestAngle = angle;
	}
	return best;
}

bool
CAiming::CanSwitchTarget(void)
{
	return CTimer::GetTimeInMilliseconds() - ms_nSwitchTime >= SWITCH_DELAY;
}

CEntity*
CAiming::FindNextLockOnTarget(CPlayerPed *player, CEntity *previous, bool left)
{
	CEntity *target = FindNeighbour(player, TheCamera.Cams[TheCamera.ActiveCam], previous, left, false);
	if (target)
		ms_nSwitchTime = CTimer::GetTimeInMilliseconds();
	return target;
}

// The gun can't point there. That may be over in a moment.
bool
CAiming::IsLockLost(bool canPoint)
{
	uint32 time = CTimer::GetTimeInMilliseconds();
	if (canPoint) {
		ms_nLockLostTime = 0;
		return false;
	}
	if (!ms_bSmartSwitching)
		return true;
	if (ms_nLockLostTime == 0)
		ms_nLockLostTime = Max(time, 1);
	if (time - ms_nLockLostTime < GRACE_TIME)
		return false;
	ms_nLockLostTime = 0;
	return true;
}

// ---- Free aim

// Changes what the stick and the mouse did, as long as it turns to a target
void
CAiming::ProcessSnap(const CCam &cam, CPlayerPed *player, bool aiming, float &yaw, float &pitch)
{
	static bool wasAiming;
	bool start = aiming && !wasAiming;
	wasAiming = aiming;

	if (!aiming || ms_nMode != MODE_ASSISTED || !CPad::IsAffectedByController) {
		ms_nSnapTarget = -1;
		return;
	}

	uint32 time = CTimer::GetTimeInMilliseconds();
	if (start) {
		CPed *target = FindSnapTarget(player, cam);
		ms_nSnapTarget = target ? CPools::GetPedPool()->GetIndex(target) : -1;
		ms_nSnapStart = ms_nSnapSeen = time;
	}
	if (ms_nSnapTarget == -1)
		return;

	// Nobody else when it dies, that would only be somebody who stands around
	CPed *target = CPools::GetPedPool()->GetAt(ms_nSnapTarget);
	if (target == nil || !CanTarget(player, target) || time - ms_nSnapStart > SNAP_TIME) {
		ms_nSnapTarget = -1;
		return;
	}

	CPad *pad = CPad::GetPad(0);
	bool left = pad->ShiftTargetLeftJustDown();
	bool right = pad->ShiftTargetRightJustDown();
	CEntity *next = nil;
	if (ms_bSmartSwitching && (left || right) && CanSwitchTarget())
		next = FindNeighbour(player, cam, target, left, true);
	if (next) {
		target = (CPed*)next;
		ms_nSnapTarget = CPools::GetPedPool()->GetIndex(target);
		ms_nSnapStart = ms_nSnapSeen = ms_nSwitchTime = time;
	}
	static uint32 stickTime;
	if (Sqrt(SQR(pad->GetRightStickX() / 128.0f) + SQR(pad->GetRightStickY() / 128.0f)) <= SNAP_STICK)
		stickTime = time;
	else if (time - stickTime >= SNAP_STICK_TIME && time - ms_nSwitchTime >= SWITCH_DELAY) {
		ms_nSnapTarget = -1;
		return;
	}

	if (player->OurPedCanSeeThisOne(target, true))
		ms_nSnapSeen = time;
	else if (time - ms_nSnapSeen > GRACE_TIME) {
		ms_nSnapTarget = -1;
		return;
	}

	CVector dir = CSAControls::GetCrosshairDirection();
	CVector toTarget = GetBodyPosition(target) - cam.Source;
	toTarget.Normalise();
	float yawLeft = CGeneral::LimitRadianAngle(CGeneral::GetATanOfXY(toTarget.x, toTarget.y) - CGeneral::GetATanOfXY(dir.x, dir.y));
	float pitchLeft = Asin(Clamp(toTarget.z, -1.0f, 1.0f)) - Asin(Clamp(dir.z, -1.0f, 1.0f));
	// The camera still goes over the shoulder at first, and that moves the crosshair
	if (CSAControls::ms_fAim > 0.95f && Abs(yawLeft) < SNAP_DONE_ANGLE && Abs(pitchLeft) < SNAP_DONE_ANGLE) {
		ms_nSnapTarget = -1;
		return;
	}
	float factor = CSAControls::SmoothFactor(SNAP_HALF_TIME);
	yaw = yawLeft * factor;
	pitch = pitchLeft * factor;
}

// How fast the stick may turn the camera. Right and down are positive.
float
CAiming::GetFrictionScale(const CCam &cam, float stickX, float stickY)
{
	float wanted = 0.0f;
	CPlayerPed *player = FindPlayerPed();
	float amount = Sqrt(SQR(stickX) + SQR(stickY));
	if (ms_bFriction && (ms_nMode == MODE_ASSISTED || ms_nMode == MODE_FREE && ms_bFrictionInFreeMode) &&
	    CSAControls::IsFreeAiming() && player && amount > 0.0f && amount < FRICTION_STICK_FAST) {
		CVector dir = CSAControls::GetCrosshairDirection();
		CVector right = CrossProduct(cam.Front, cam.Up);
		float playerDist = DotProduct(player->GetPosition() - cam.Source, dir);
		CPed *best = nil;
		float bestOutside = FRICTION_OUTSIDE;
		CVector bestOffset, bestPos;
		for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0; i--) {
			CPed *ped = CPools::GetPedPool()->GetSlot(i);
			if (ped == nil || !CanTarget(player, ped) || GetThreat(player, ped) == 0)
				continue;
			CVector body = GetBodyPosition(ped);
			CVector head = body;
			ped->m_pedIK.GetComponentPosition(head, PED_HEAD);
			float dist = DotProduct(body - cam.Source, dir);
			if (dist <= playerDist)
				continue;
			// From the crosshair to the closest point between head and body
			CVector line = head - body;
			CVector toCrosshair = cam.Source + dir * dist - body;
			float part = Clamp(DotProduct(toCrosshair, line) / Max(line.MagnitudeSqr(), 0.01f), 0.0f, 1.0f);
			CVector offset = body + line * part - (cam.Source + dir * dist);
			float outside = Max(offset.Magnitude() - FRICTION_INSIDE, 0.0f);
			if (outside >= bestOutside)
				continue;
			best = ped;
			bestOutside = outside;
			bestOffset = offset;
			bestPos = body + line * part;
		}
		if (best && CWorld::GetIsLineOfSightClear(cam.Source + dir * Max(playerDist, 0.0f), bestPos, true, true, false, true, false, false)) {
			wanted = 1.0f - bestOutside / FRICTION_OUTSIDE;
			wanted *= 1.0f - Clamp((amount - FRICTION_STICK_SLOW) / (FRICTION_STICK_FAST - FRICTION_STICK_SLOW), 0.0f, 1.0f);
			if (DotProduct(bestOffset, right) * stickX - DotProduct(bestOffset, cam.Up) * stickY < 0.0f)
				wanted *= FRICTION_LEAVING;
		}
	}
	CSAControls::Smooth(ms_fFriction, wanted, FRICTION_HALF_TIME);
	return 1.0f - ms_fFriction * Clamp(ms_fFrictionStrength, 0.0f, 1.0f);
}

// ---- Crosshair

void
CAiming::ShotFired(eWeaponType weapon)
{
	float kick;
	switch (weapon) {
	case WEAPONTYPE_COLT45: kick = 0.35f; break;
	case WEAPONTYPE_PYTHON: kick = 0.7f; break;
	case WEAPONTYPE_SHOTGUN:
	case WEAPONTYPE_SPAS12_SHOTGUN:
	case WEAPONTYPE_STUBBY_SHOTGUN: kick = 0.9f; break;
	case WEAPONTYPE_TEC9:
	case WEAPONTYPE_UZI:
	case WEAPONTYPE_SILENCED_INGRAM:
	case WEAPONTYPE_MP5: kick = 0.22f; break;
	case WEAPONTYPE_M4:
	case WEAPONTYPE_RUGER: kick = 0.28f; break;
	case WEAPONTYPE_M60: kick = 0.32f; break;
	case WEAPONTYPE_MINIGUN:
	case WEAPONTYPE_HELICANNON: kick = 0.14f; break;
	default: return;
	}
	GetCrosshairScale(); // what came before this shot has to shrink first
	ms_fBloom = Min(ms_fBloom + kick, 1.0f);
}

// Shots always go to the middle when aiming freely, so this is only what it looks like
float
CAiming::GetCrosshairScale(void)
{
	uint32 time = CTimer::GetTimeInMilliseconds();
	float seconds = Min(time - ms_nBloomTime, 1000) / 1000.0f;
	ms_nBloomTime = time;
	ms_fBloom *= Pow(0.5f, seconds / BLOOM_HALF_TIME);
	if (ms_fBloom < 0.001f)
		ms_fBloom = 0.0f;

	CPlayerPed *player = FindPlayerPed();
	float moving = 0.0f;
	float still = 1.0f;
	if (player && !player->bInVehicle) {
		moving = Min(player->m_vecMoveSpeed.Magnitude2D() / MOVING_SPEED, 1.0f);
		still = player->bIsDucking ? DUCK_SIZE : STILL_SIZE;
	}
	ms_fMoving = moving + (ms_fMoving - moving) * Pow(0.5f, seconds / MOVING_HALF_TIME);

	if (!ms_bBloom)
		return 1.0f;
	return still + (MOVING_SIZE - still) * ms_fMoving * (player && player->bInVehicle ? 0.0f : 1.0f) + BLOOM_SIZE * ms_fBloom;
}

CAiming::HitCheck::HitCheck(CPed *ped, CEntity *damagedBy, eWeaponType weapon, bool head)
{
	this->ped = nil;
	bool gun = weapon >= WEAPONTYPE_COLT45 && weapon <= WEAPONTYPE_LASERSCOPE ||
		weapon == WEAPONTYPE_M60 || weapon == WEAPONTYPE_MINIGUN || weapon == WEAPONTYPE_HELICANNON || weapon == WEAPONTYPE_UZI_DRIVEBY;
	if (!ms_bHitmarkers || !gun || damagedBy == nil || damagedBy != FindPlayerPed() && damagedBy != FindPlayerVehicle() ||
	    ped->IsPlayer() || ped->DyingOrDead())
		return;
	this->ped = ped;
	this->head = head;
	health = ped->m_fHealth;
	armour = ped->m_fArmour;
}

CAiming::HitCheck::~HitCheck(void)
{
	if (ped == nil)
		return;
	bool killed = ped->DyingOrDead() || ped->m_fHealth <= 0.0f;
	if (!killed && ped->m_fHealth >= health && ped->m_fArmour >= armour)
		return;

	uint32 time = CTimer::GetTimeInMilliseconds();
	uint8 flags = (head ? HIT_HEAD : 0) | (killed ? HIT_KILL : 0);
	// All pellets of a shotgun are one hit
	if (ms_nHitTime == time)
		flags |= ms_nHitFlags;
	ms_nHitFlags = flags;
	ms_nHitTime = Max(time, 1);
	ms_vecHitPos = GetBodyPosition(ped);
	if (head)
		ped->m_pedIK.GetComponentPosition(ms_vecHitPos, PED_HEAD);

	if (ms_bHitmarkerSound && time - ms_nHitSoundTime >= HIT_SOUND_DELAY) {
		ms_nHitSoundTime = time;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
	}
}

static void
DrawTicks(float x, float y, float inside, float outside, float width, const CRGBA &color)
{
	for (int32 i = 0; i < 4; i++) {
		float dirX = (i & 1 ? 1.0f : -1.0f) * 0.7071f;
		float dirY = (i & 2 ? 1.0f : -1.0f) * 0.7071f;
		float sideX = -dirY * width * 0.5f;
		float sideY = dirX * width * 0.5f;
		CSprite2d::Draw2DPolygon(x + dirX * inside + sideX, y + dirY * inside + sideY, x + dirX * outside + sideX, y + dirY * outside + sideY,
			x + dirX * inside - sideX, y + dirY * inside - sideY, x + dirX * outside - sideX, y + dirY * outside - sideY, color);
	}
}

void
CAiming::DrawHitmarker(int32 crosshair)
{
	if (ms_nHitTime == 0)
		return;
	uint32 duration = ms_nHitFlags & HIT_KILL ? HIT_KILL_TIME : ms_nHitFlags & HIT_HEAD ? HIT_HEAD_TIME : HIT_TIME;
	uint32 time = CTimer::GetTimeInMilliseconds() - ms_nHitTime;
	if (!ms_bHitmarkers || time >= duration) {
		ms_nHitTime = 0;
		return;
	}

	float x = SCREEN_WIDTH / 2;
	float y = SCREEN_HEIGHT / 2;
	if (crosshair == CROSSHAIR_THIRD_PERSON) {
		x = SCREEN_WIDTH * TheCamera.m_f3rdPersonCHairMultX;
		y = SCREEN_HEIGHT * TheCamera.m_f3rdPersonCHairMultY;
#ifdef ASPECT_RATIO_SCALE
		y -= SCREEN_SCALE_Y(2.0f);
#endif
	} else if (crosshair == CROSSHAIR_NONE) {
		// Locked on
		RwV3d out;
		float w, h;
		if (!CSprite::CalcScreenCoors(ms_vecHitPos, &out, &w, &h, false))
			return;
		x = out.x;
		y = out.y;
	}

	float left = 1.0f - (float)time / duration;
	int32 alpha = Min(left * 1.7f, 1.0f) * 255.0f;
	float unit = SCREEN_SCALE_Y(1.0f);
	float width = unit * (ms_nHitFlags & HIT_HEAD ? 2.4f : 1.6f);
	CRGBA color(255, 255, 255, alpha);
	if (ms_nHitFlags & HIT_HEAD)
		color = CRGBA(255, 196, 46, alpha);
	else if (ms_nHitFlags & HIT_KILL)
		color = CRGBA(235, 52, 44, alpha);
	CRGBA shadow(0, 0, 0, alpha * 2 / 3);

	DrawTicks(x, y, 4.5f * unit, 11.5f * unit, width + 1.4f * unit, shadow);
	DrawTicks(x, y, 5.0f * unit, 11.0f * unit, width, color);
	if (ms_nHitFlags & HIT_KILL) {
		// The second one moves away
		float move = (1.0f - left) * 5.0f;
		DrawTicks(x, y, (13.5f + move) * unit, (18.5f + move) * unit, width + 1.4f * unit, shadow);
		DrawTicks(x, y, (14.0f + move) * unit, (18.0f + move) * unit, width, CRGBA(235, 52, 44, alpha));
	}
}

#endif
