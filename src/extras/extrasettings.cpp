#include "common.h"

#ifdef EXTRA_SETTINGS

#include "main.h"
#include "platform.h"
#include "skeleton.h"
#include "extrasettings.h"
#include "padsettings.h"
#include "aiming.h"
#include "Camera.h"
#include "ControllerConfig.h"
#include "CutsceneMgr.h"
#include "Font.h"
#include "Frontend.h"
#include "General.h"
#include "Pad.h"
#include "ParticleType.h"
#include "Replay.h"
#include "Timer.h"
#include "TxdStore.h"
#ifdef ANISOTROPIC_FILTERING
#include "rpanisot.h"
#endif

// The widest picture after adding speed effect of cars to the setting. Edges get too stretched beyond this.
#define FOV_MAX_TOTAL 120.0f

int8 CExtraSettings::ms_nFrameRateCap = 0;
int8 CExtraSettings::ms_nTextureFiltering = FILTERING_16X;
int8 CExtraSettings::ms_nParticles = PARTICLES_HIGH;
int8 CExtraSettings::ms_nButtonIcons = 0;
bool CExtraSettings::ms_bLensFlare = true;
float CExtraSettings::ms_fFOV = DefaultFOV;
float CExtraSettings::ms_fCameraShake = 1.0f;
float CExtraSettings::ms_fFOVScale = 1.0f;

// Same order as frameRateCaps in MenuScreensCustom.cpp
static const int32 aFrameRates[] = { 30, 60, 75, 90, 120, 144, 165, 240 }; // followed by unlimited

void
CExtraSettings::SettingsLoaded(void)
{
	// The limiter was a setting of its own before. If it was off, there was no cap.
	if (!FrontEndMenuManager.m_PrefsFrameLimiter)
		ms_nFrameRateCap = FRAMERATE_UNLIMITED;
	SetFrameRateCap();
}

bool
CExtraSettings::GetDefault(const void *setting, float &value)
{
#ifdef PAD_SETTINGS
	if (CPadSettings::GetDefault(setting, value))
		return true;
#endif
#ifdef MODERN_AIMING
	if (CAiming::GetDefault(setting, value))
		return true;
#endif
	if (setting == &ms_nFrameRateCap || setting == &ms_nButtonIcons)
		value = 0.0f;
	else if (setting == &ms_nTextureFiltering)
		value = FILTERING_16X;
	else if (setting == &ms_nParticles)
		value = PARTICLES_HIGH;
	else if (setting == &ms_bLensFlare || setting == &ms_fCameraShake || setting == &CPad::ms_fLookSensX || setting == &CPad::ms_fLookSensY)
		value = 1.0f;
	else if (setting == &ms_fFOV)
		value = DefaultFOV;
	else if (setting == &ControlsManager.m_lStickDeadzone || setting == &ControlsManager.m_rStickDeadzone)
		value = DEADZONE_SETTING_DEFAULT;
	else
		return false;
	return true;
}

void
CExtraSettings::SetFrameRateCap(void)
{
	FrontEndMenuManager.m_PrefsFrameLimiter = ms_nFrameRateCap != FRAMERATE_UNLIMITED;
	if (FrontEndMenuManager.m_PrefsFrameLimiter)
		RsGlobal.maxFPS = aFrameRates[ms_nFrameRateCap];
}

#ifdef ANISOTROPIC_FILTERING
int32
CExtraSettings::GetMaxAnisotropy(void)
{
	int32 supported = RpAnisotGetMaxSupportedMaxAnisotropy();
	// Highest setting means whatever is supported, as before
	return ms_nTextureFiltering == FILTERING_16X ? supported : Min(1 << ms_nTextureFiltering, supported);
}

static RwTexture*
UpdateTextureCB(RwTexture *texture, void *data)
{
	RpAnisotTextureSetMaxAnisotropy(texture, *(int32*)data);
#ifdef RW_GL3
	// librw only looks at anisotropy if it thinks that the filter mode has changed.
	// 0 is what a new raster has.
	if (texture->raster && texture->raster->platform == rw::PLATFORM_GL3)
		PLUGINOFFSET(rw::gl3::Gl3Raster, texture->raster, rw::gl3::nativeRasterOffset)->filterMode = 0;
#endif
	return texture;
}

void
CExtraSettings::UpdateLoadedTextures(void)
{
	if (RpAnisotGetMaxSupportedMaxAnisotropy() <= 1)
		return;

	int32 maxAnisotropy = GetMaxAnisotropy();
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
	for (int32 i = 0; i < TXDSTORESIZE; i++) {
		TxdDef *def = CTxdStore::GetSlot(i);
		if (def && def->texDict)
			RwTexDictionaryForAllTextures(def->texDict, UpdateTextureCB, &maxAnisotropy);
	}
}
#endif

#if defined(BUTTON_ICONS) && !defined(GAMEPAD_MENU)
void
CExtraSettings::LoadButtonIcons(void)
{
	// Same order as buttonIcons in MenuScreensCustom.cpp
	switch (ms_nButtonIcons) {
	case 1:
		CFont::LoadButtons("MODELS/PS3BTNS.TXD");
		break;
	case 2:
		CFont::LoadButtons("MODELS/NSWBTNS.TXD");
		break;
	default:
		CFont::LoadButtons("MODELS/X360BTNS.TXD");
		break;
	}
}
#endif

// Only the cameras you play with. Scopes, scripted cameras and cutscenes were made for one FOV.
static bool
IsFOVSettingUsed(void)
{
	if (CCutsceneMgr::IsRunning())
		return false;

	switch (TheCamera.Cams[TheCamera.ActiveCam].Mode) {
	case CCam::MODE_BEHINDCAR:
	case CCam::MODE_FOLLOWPED:
	case CCam::MODE_SYPHON:
	case CCam::MODE_SYPHON_CRIM_IN_FRONT:
	case CCam::MODE_SPECIAL_FIXED_FOR_SYPHON:
	case CCam::MODE_WHEELCAM:
	case CCam::MODE_1STPERSON:
	case CCam::MODE_CAM_ON_A_STRING:
	case CCam::MODE_BEHINDBOAT:
	case CCam::MODE_FIGHT_CAM:
		return true;
	}
	return false;
}

float
CExtraSettings::ProcessFOV(float fov)
{
	static float scale = 1.0f;
	static float scaleAtTransitionStart = 1.0f;
	static uint32 lastTransitionStart = 0;

	float wantedScale = 1.0f;
	if (ms_fFOV != DefaultFOV && IsFOVSettingUsed())
		wantedScale = Tan(DEGTORAD(ms_fFOV) / 2.0f) / Tan(DEGTORAD(DefaultFOV) / 2.0f);

	// Follow camera transitions, otherwise the picture would jump when they start
	if (TheCamera.m_uiTransitionState != 0 && TheCamera.m_uiTransitionDuration != 0) {
		if (TheCamera.m_uiTimeTransitionStart != lastTransitionStart) {
			lastTransitionStart = TheCamera.m_uiTimeTransitionStart;
			scaleAtTransitionStart = scale;
		}
		float passed = (float)(CTimer::GetTimeInMilliseconds() - lastTransitionStart) / TheCamera.m_uiTransitionDuration;
		float inter = 0.5f - 0.5f * Cos(Clamp(passed, 0.0f, 1.0f) * PI);
		scale = scaleAtTransitionStart + inter * (wantedScale - scaleAtTransitionStart);
	} else
		scale = wantedScale;

	ms_fFOVScale = 1.0f;
	if (scale == 1.0f || fov <= 0.0f || fov >= FOV_MAX_TOTAL)
		return fov;

	float oldTan = Tan(DEGTORAD(fov) / 2.0f);
	float newTan = Min(oldTan * scale, Tan(DEGTORAD(FOV_MAX_TOTAL) / 2.0f));
	ms_fFOVScale = newTan / oldTan;
	return RADTODEG(2.0f * Atan(newTan));
}

// Leaves out some of the particles that are only for looks and come in large numbers.
// Rain, fire, explosions, blood, gun flashes and the like always stay.
bool
CExtraSettings::SkipParticle(int32 type)
{
	// Replays already have less particles, if they were recorded with this setting
	if (ms_nParticles == PARTICLES_HIGH || CReplay::IsPlayingBack())
		return false;

	switch (type) {
	case PARTICLE_SPARK:
	case PARTICLE_SPARK_SMALL:
	case PARTICLE_WHEEL_DIRT:
	case PARTICLE_SAND:
	case PARTICLE_WHEEL_WATER:
	case PARTICLE_DEBRIS:
	case PARTICLE_DEBRIS2:
	case PARTICLE_GUNSMOKE:
	case PARTICLE_GUNSMOKE2:
	case PARTICLE_CIGARETTE_SMOKE:
	case PARTICLE_SMOKE:
	case PARTICLE_DRY_ICE:
	case PARTICLE_STEAM:
	case PARTICLE_STEAM2:
	case PARTICLE_STEAM_NY:
	case PARTICLE_GROUND_STEAM:
	case PARTICLE_ENGINE_STEAM:
	case PARTICLE_CAR_SPLASH:
	case PARTICLE_BOAT_SPLASH:
	case PARTICLE_BOAT_THRUSTJET:
	case PARTICLE_PEDFOOT_DUST:
	case PARTICLE_CAR_DUST:
	case PARTICLE_HELI_DUST:
	case PARTICLE_ENGINE_SMOKE:
	case PARTICLE_ENGINE_SMOKE2:
	case PARTICLE_CARFLAME_SMOKE:
	case PARTICLE_FIREBALL_SMOKE:
	case PARTICLE_TREE_LEAVES:
	case PARTICLE_CARCOLLISION_DUST:
	case PARTICLE_CAR_DEBRIS:
	case PARTICLE_EXHAUST_FUMES:
	case PARTICLE_RUBBER_SMOKE:
	case PARTICLE_BURNINGRUBBER_SMOKE:
	case PARTICLE_BULLETHIT_SMOKE:
	case PARTICLE_ROCKET_SMOKE:
		// keep one of three on low, two of three on medium
		return CGeneral::GetRandomNumber() % 3 > ms_nParticles;
	}
	return false;
}

#endif
