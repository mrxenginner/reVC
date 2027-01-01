#include "common.h"
#if defined DETECT_JOYSTICK_MENU && defined XINPUT
#include <windows.h>
#include <xinput.h>
#if !defined(PSAPI_VERSION) || (PSAPI_VERSION > 1)
#pragma comment( lib, "Xinput9_1_0.lib" )
#else
#pragma comment( lib, "Xinput.lib" )
#endif
#endif
#include "platform.h"
#include "crossplatform.h"
#include "sdlgamepad.h"
#include "Renderer.h"
#include "Timer.h"
#include "Frontend.h"
#include "Font.h"
#include "Camera.h"
#include "main.h"
#include "MBlur.h"
#include "postfx.h"
#include "postprocessing.h"
#include "renderscale.h"
#include "custompipes.h"
#include "RwHelper.h"
#include "Text.h"
#include "Streaming.h"
#include "FileLoader.h"
#include "Collision.h"
#include "ModelInfo.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "DMAudio.h"
#include "IniFile.h"
#include "CarCtrl.h"
#include "Population.h"
#include "settingsmenu.h"
#include "extrasettings.h"
#include "padsettings.h"
#include "oal/outputmode.h"
#include "aiming.h"
#include "sacontrols.h"
#include "displayoptions.h"
#include "hdr.h"

// Menu screens array is at the bottom of the file.

#ifdef PC_MENU

#ifdef CUSTOM_FRONTEND_OPTIONS

#ifdef DISPLAY_OPTIONS // these are saved in re3.cpp
	#define VIDEOMODE_SELECTOR \
		MENUACTION_CFO_DYNAMIC, "FEM_RFR", { new CCFODynamic(nil, nil, nil, CDisplayOptions::DrawRefreshRate, CDisplayOptions::ChangeRefreshRate) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SELECT, "FEM_SCF", { new CCFOSelect(&CDisplayOptions::ms_nScreenMode, nil, nil, screenModes, ARRAY_SIZE(screenModes), true, ScreenModeAfterChange, false) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_DYNAMIC, "FEM_MON", { new CCFODynamic(nil, nil, nil, CDisplayOptions::DrawMonitor, CDisplayOptions::ChangeMonitor) }, 0, 0, MENUALIGN_LEFT,
	#define VSYNC_SELECTOR MENUACTION_CFO_DYNAMIC, "FEM_VSC", { new CCFODynamic(nil, nil, nil, CDisplayOptions::DrawVSync, CDisplayOptions::ChangeVSync) }, 0, 0, MENUALIGN_LEFT,
#elif defined(IMPROVED_VIDEOMODE) && !defined(GTA_HANDHELD)
	#define VIDEOMODE_SELECTOR MENUACTION_CFO_SELECT, "FEM_SCF", { new CCFOSelect((int8*)&FrontEndMenuManager.m_nPrefsWindowed, "VideoMode", "Windowed", screenModes, 2, true, ScreenModeAfterChange, true) }, 0, 0, MENUALIGN_LEFT,
#else
	#define VIDEOMODE_SELECTOR
#endif

#ifdef MULTISAMPLING
	#define MULTISAMPLING_SELECTOR MENUACTION_CFO_DYNAMIC, "FED_AAS", { new CCFODynamic((int8*)&FrontEndMenuManager.m_nPrefsMSAALevel, "Graphics", "MultiSampling", MultiSamplingDraw, MultiSamplingButtonPress) }, 0, 0, MENUALIGN_LEFT,
#else
	#define MULTISAMPLING_SELECTOR
#endif

#ifdef CUTSCENE_BORDERS_SWITCH
	#define CUTSCENE_BORDERS_TOGGLE MENUACTION_CFO_SELECT, "FEM_CSB", { new CCFOSelect((int8 *)&FrontEndMenuManager.m_PrefsCutsceneBorders, "Display", "CutsceneBorders", off_on, 2, false) }, 0, 0, MENUALIGN_LEFT,
#else
	#define CUTSCENE_BORDERS_TOGGLE
#endif

#ifdef FREE_CAM
	#define FREE_CAM_TOGGLE MENUACTION_CFO_SELECT, "FEC_FRC", { new CCFOSelect((int8*)&TheCamera.bFreeCam, "Display", "FreeCam", off_on, 2, false) }, 0, 0, MENUALIGN_LEFT,
#else
	#define FREE_CAM_TOGGLE
#endif

#ifdef SA_CONTROLS
	// These are saved as text, see CSAControls
	#define CAMERA_STYLE_SELECTOR MENUACTION_CFO_SELECT, "FEC_CST", { new CCFOSelect(&CCamera::ms_nCameraStyle, nil, nil, styleNames, ARRAY_SIZE(styleNames), false) }, 0, 0, MENUALIGN_LEFT,
	#define CONTROL_STYLE_SELECTOR MENUACTION_CFO_SELECT, "FEC_KST", { new CCFOSelect(&CSAControls::ms_nControlStyle, nil, nil, styleNames, ARRAY_SIZE(styleNames), false) }, 0, 0, MENUALIGN_LEFT,
#else
	#define CAMERA_STYLE_SELECTOR
	#define CONTROL_STYLE_SELECTOR
#endif

#ifdef PS2_ALPHA_TEST
	#define DUALPASS_SELECTOR MENUACTION_CFO_SELECT, "FEM_2PR", { new CCFOSelect((int8*)&gPS2alphaTest, "Graphics", "PS2AlphaTest", off_on, 2, false) }, 0, 0, MENUALIGN_LEFT,
#else
	#define DUALPASS_SELECTOR 
#endif

#ifdef PED_CAR_DENSITY_SLIDERS
	// 0.2f - 3.4f makes it possible to have 1.0f somewhere inbetween
	#define DENSITY_SLIDERS \
		MENUACTION_CFO_SLIDER, "FEM_PED", { new CCFOSlider(&CIniFile::PedNumberMultiplier, "Display", "PedDensity", 0.2f, 3.4f, PedDensityChange) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SLIDER, "FEM_CAR", { new CCFOSlider(&CIniFile::CarNumberMultiplier, "Display", "CarDensity", 0.2f, 3.4f, CarDensityChange) }, 0, 0, MENUALIGN_LEFT, 
#else
	#define DENSITY_SLIDERS 
#endif

#ifdef NO_ISLAND_LOADING
	#define ISLAND_LOADING_SELECTOR MENUACTION_CFO_SELECT, "FEM_ISL", { new CCFOSelect((int8*)&FrontEndMenuManager.m_PrefsIslandLoading, "Graphics", "IslandLoading", islandLoadingOpts, ARRAY_SIZE(islandLoadingOpts), true, IslandLoadingAfterChange) }, 0, 0, MENUALIGN_LEFT,
#else
	#define ISLAND_LOADING_SELECTOR 
#endif

#ifdef EXTENDED_COLOURFILTER
	#define COLOURFILTER_SELECTOR \
		MENUACTION_CFO_SELECT, "FED_CLF", { new CCFOSelect((int8*)&CPostFX::EffectSwitch, "Graphics", "ColourFilter", filterNames, ARRAY_SIZE(filterNames), false) }, 0, 0, MENUALIGN_LEFT,
	#define MOTIONBLUR_TOGGLE \
		MENUACTION_CFO_SELECT, "FED_MBL", { new CCFOSelect((int8*)&CPostFX::MotionBlurOn, "Graphics", "MotionBlur", off_on, 2, false) }, 0, 0, MENUALIGN_LEFT,
	#define POSTFX_SELECTORS \
		COLOURFILTER_SELECTOR \
		MOTIONBLUR_TOGGLE
#else
	#define POSTFX_SELECTORS
#endif	

#ifdef INVERT_LOOK_FOR_PAD
	#define INVERT_PAD_SELECTOR MENUACTION_CFO_SELECT, "FEC_ILU", { new CCFOSelect((int8*)&CPad::bInvertLook4Pad, "Controller", "InvertPad", off_on, 2, false) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SELECT, "FEC_ILX", { new CCFOSelect((int8*)&CPad::bInvertLookX4Pad, "Controller", "InvertPadX", off_on, 2, false) }, 0, 0, MENUALIGN_LEFT,
#else
	#define INVERT_PAD_SELECTOR
#endif

#ifdef GAMEPAD_MENU
	#define SELECT_CONTROLLER_TYPE  MENUACTION_CFO_SELECT, "FEC_TYP", { new CCFOSelect((int8*)&FrontEndMenuManager.m_PrefsControllerType, "Controller", "Type", controllerTypes, ARRAY_SIZE(controllerTypes), false, ControllerTypeAfterChange) }, 0, 0, MENUALIGN_LEFT,
#else
	#define SELECT_CONTROLLER_TYPE
#endif

#ifdef EXTRA_SETTINGS
	#define FRAMERATECAP_SELECTOR MENUACTION_CFO_SELECT, "FEM_FRC", { new CCFOSelect(&CExtraSettings::ms_nFrameRateCap, "Graphics", "FrameRateCap", frameRateCaps, ARRAY_SIZE(frameRateCaps), false, FrameRateCapAfterChange) }, 0, 0, MENUALIGN_LEFT,
	#define PARTICLES_SELECTOR MENUACTION_CFO_SELECT, "FEM_PRT", { new CCFOSelect(&CExtraSettings::ms_nParticles, "Graphics", "Particles", particleAmounts, ARRAY_SIZE(particleAmounts), false) }, 0, 0, MENUALIGN_LEFT,
	#define CAMERA_EXTRAS \
		MENUACTION_CFO_SLIDER, "FEC_FOV", { new CCFOSlider(&CExtraSettings::ms_fFOV, "Camera", "FieldOfView", FOV_SETTING_MIN, FOV_SETTING_MAX) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SLIDER, "FEC_SHK", { new CCFOSlider(&CExtraSettings::ms_fCameraShake, "Camera", "CameraShake", 0.0f, 1.0f) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SELECT, "FED_FLR", { new CCFOSelect((int8*)&CExtraSettings::ms_bLensFlare, "Camera", "LensFlare", off_on, 2, false) }, 0, 0, MENUALIGN_LEFT,
	#define DEADZONE_SLIDERS \
		MENUACTION_CFO_SLIDER, "FEC_LDZ", { new CCFOSlider(&ControlsManager.m_lStickDeadzone, "Controller", "LeftStickDeadzone", DEADZONE_SETTING_MIN, DEADZONE_SETTING_MAX) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SLIDER, "FEC_RDZ", { new CCFOSlider(&ControlsManager.m_rStickDeadzone, "Controller", "RightStickDeadzone", DEADZONE_SETTING_MIN, DEADZONE_SETTING_MAX) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SLIDER, "FEC_LSX", { new CCFOSlider(&CPad::ms_fLookSensX, "Controller", "LookSensitivityX", SENS_SETTING_MIN, SENS_SETTING_MAX) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SLIDER, "FEC_LSY", { new CCFOSlider(&CPad::ms_fLookSensY, "Controller", "LookSensitivityY", SENS_SETTING_MIN, SENS_SETTING_MAX) }, 0, 0, MENUALIGN_LEFT,
#else
	#define FRAMERATECAP_SELECTOR
	#define PARTICLES_SELECTOR
	#define CAMERA_EXTRAS
	#define DEADZONE_SLIDERS
#endif

#ifdef PAD_SETTINGS
	// On pages of their own
	#undef DEADZONE_SLIDERS
	#define DEADZONE_SLIDERS
	#define PAD_SELECT(name, value, save, texts) MENUACTION_CFO_SELECT, name, { new CCFOSelect((int8*)value, "Controller", save, texts, ARRAY_SIZE(texts), false) }, 0, 0, MENUALIGN_LEFT,
	#define PAD_SLIDER(name, value, save, min, max) MENUACTION_CFO_SLIDER, name, { new CCFOSlider(value, "Controller", save, min, max) }, 0, 0, MENUALIGN_LEFT,
	#define AIM_SENS_SELECTORS \
		MENUACTION_CFO_SLIDER, "FPD_ASN", { new CCFOSlider(&CPadSettings::ms_fAimSens, "Aiming", "ADSSensitivityScale", AIM_SENS_MIN, AIM_SENS_MAX) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SELECT, "FPD_ASM", { new CCFOSelect((int8*)&CPadSettings::ms_bAimSensMouse, "Aiming", "ADSSensitivityMouse", off_on, 2, false) }, 0, 0, MENUALIGN_LEFT,
#endif

#ifdef MODERN_AIMING
	#define AIM_SELECT(name, value, save, texts) MENUACTION_CFO_SELECT, name, { new CCFOSelect((int8*)value, "Aiming", save, texts, ARRAY_SIZE(texts), false) }, 0, 0, MENUALIGN_LEFT,
#endif

#if defined(EXTRA_SETTINGS) && defined(ANISOTROPIC_FILTERING)
	#define TEXTUREFILTERING_SELECTOR MENUACTION_CFO_SELECT, "FEM_AFL", { new CCFOSelect(&CExtraSettings::ms_nTextureFiltering, "Graphics", "TextureFiltering", textureFilterings, ARRAY_SIZE(textureFilterings), false, TextureFilteringAfterChange) }, 0, 0, MENUALIGN_LEFT,
#else
	#define TEXTUREFILTERING_SELECTOR
#endif

#ifdef POST_PROCESSING
	#define FXAA_TOGGLE MENUACTION_CFO_SELECT, "FEM_FXA", { new CCFOSelect((int8*)&CPostProcessing::ms_bFXAA, "Graphics", "FXAA", off_on, 2, false) }, 0, 0, MENUALIGN_LEFT,
	#define PICTURE_SLIDERS \
		MENUACTION_CFO_SLIDER, "FED_CTR", { new CCFOSlider(&CPostProcessing::ms_fContrast, "Graphics", "Contrast", CONTRAST_SETTING_MIN, CONTRAST_SETTING_MAX) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SLIDER, "FED_SHP", { new CCFOSlider(&CPostProcessing::ms_fSharpness, "Graphics", "Sharpness", 0.0f, 1.0f) }, 0, 0, MENUALIGN_LEFT,
	#define LENS_SLIDERS \
		MENUACTION_CFO_SLIDER, "FEC_GRN", { new CCFOSlider(&CPostProcessing::ms_fFilmGrain, "Camera", "FilmGrain", 0.0f, 1.0f) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SLIDER, "FEC_VIG", { new CCFOSlider(&CPostProcessing::ms_fVignette, "Camera", "Vignette", 0.0f, 1.0f) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SLIDER, "FEC_CHR", { new CCFOSlider(&CPostProcessing::ms_fChromaticAberration, "Camera", "ChromaticAberration", 0.0f, 1.0f) }, 0, 0, MENUALIGN_LEFT,
#else
	#define FXAA_TOGGLE
	#define PICTURE_SLIDERS
	#define LENS_SLIDERS
#endif

#ifdef RENDER_SCALE
	#define RENDERSCALE_SELECTORS \
		MENUACTION_CFO_SELECT, "FEM_RSC", { new CCFOSelect(&CRenderScale::ms_nScale, "Graphics", "RenderScale", renderScales, ARRAY_SIZE(renderScales), false) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CFO_SELECT, "FEM_UPS", { new CCFOSelect(&CRenderScale::ms_nUpscaling, "Graphics", "Upscaling", upscalings, ARRAY_SIZE(upscalings), false, nil, false, CRenderScale::GetUsedUpscaling) }, 0, 0, MENUALIGN_LEFT,
#else
	#define RENDERSCALE_SELECTORS
#endif

#ifdef HDR_OUTPUT // on or off is saved in re3.cpp
	#define HDR_SELECTORS \
		MENUACTION_CFO_DYNAMIC, "FEM_HDR", { new CCFODynamic(nil, nil, nil, CHDR::Draw, CHDR::Change) }, 0, 0, MENUALIGN_LEFT, \
		MENUACTION_CHANGEMENU, "FEM_HDS", { nil, SAVESLOT_NONE, MENUPAGE_HDR_SETTINGS }, 0, 0, MENUALIGN_LEFT,
#else
	#define HDR_SELECTORS
#endif

// GAMEPAD_MENU has controller type, which also picks the icons
#if defined(EXTRA_SETTINGS) && defined(BUTTON_ICONS) && !defined(GAMEPAD_MENU)
	#define BUTTONICONS_SELECTOR MENUACTION_CFO_SELECT, "FEC_ICO", { new CCFOSelect(&CExtraSettings::ms_nButtonIcons, "Controller", "ButtonIcons", buttonIcons, ARRAY_SIZE(buttonIcons), false, ButtonIconsAfterChange) }, 0, 0, MENUALIGN_LEFT,
#else
	#define BUTTONICONS_SELECTOR
#endif

const char *filterNames[] = { "FEM_NON", "FEM_SIM", "FEM_NRM", "FEM_MOB" };
const char *off_on[] = { "FEM_OFF", "FEM_ON" };
#ifdef PAD_SETTINGS
// same order as in CPadSettings
#ifdef MODERN_AIMING
const char *aimModes[] = { "FPA_MD0", "FPA_MD1", "FPA_MD2" };
#endif
const char *stickShapes[] = { "FPD_SH0", "FPD_SH1", "FPD_SH2" };
const char *stickCurves[] = { "FPD_CU0", "FPD_CU1", "FPD_CU2" };
#ifdef GAMEPAD_MENU
const char *buttonPrompts[] = { "FPD_PR0", "FPD_PR1", "FPD_PR2", "FPD_PR3" };

extern uint32 TimeToStopPadShaking;
void VibrationAfterChange(float before, float after) {
	if (FrontEndMenuManager.m_PrefsUseVibration) {
		CPad::GetPad(0)->StartShake(350, 150);
		TimeToStopPadShaking = CTimer::GetTimeInMillisecondsPauseMode() + 500;
	}
}
#endif
#endif
#ifdef SA_CONTROLS
const char *styleNames[] = { "FEC_SVC", "FEC_SSA" }; // same order as in CCamera
#endif
#ifdef HDR_OUTPUT
const char *hdrPeaks[] = { "FEV_AUT", "FEV_N4", "FEV_N5", "FEV_N6", "FEV_N8", "FEV_N10", "FEV_N12", "FEV_N15", "FEV_N20", "FEV_N30", "FEV_N40" }; // same order as in CHDR
#endif

void RestoreDefGraphics(int8 action) {
	if (action != FEOPTION_ACTION_SELECT)
		return;

	#ifdef PS2_ALPHA_TEST
		gPS2alphaTest = false;
	#endif
	#ifdef MULTISAMPLING
		FrontEndMenuManager.m_nPrefsMSAALevel = FrontEndMenuManager.m_nDisplayMSAALevel = 0;
	#endif
	#ifdef NO_ISLAND_LOADING
	    	if (!FrontEndMenuManager.m_bGameNotLoaded) {
	    		FrontEndMenuManager.m_PrefsIslandLoading = FrontEndMenuManager.ISLAND_LOADING_LOW;
				CStreaming::RemoveUnusedBigBuildings(CGame::currLevel);
				CStreaming::RemoveUnusedBuildings(CGame::currLevel);
				CStreaming::RequestIslands(CGame::currLevel);
		        CStreaming::LoadAllRequestedModels(true);
	    	} else
	    		FrontEndMenuManager.m_PrefsIslandLoading = FrontEndMenuManager.ISLAND_LOADING_LOW;
	#endif
	#ifdef GRAPHICS_MENU_OPTIONS // otherwise Frontend will handle those
		FrontEndMenuManager.m_PrefsFrameLimiter = true;
		FrontEndMenuManager.m_PrefsVsyncDisp = true;
		#ifdef LEGACY_MENU_OPTIONS
			FrontEndMenuManager.m_PrefsVsync = true;
		#endif
		FrontEndMenuManager.m_PrefsUseWideScreen = false;
		FrontEndMenuManager.m_nDisplayVideoMode = FrontEndMenuManager.m_nPrefsVideoMode;
		CMBlur::BlurOn = false;
		FrontEndMenuManager.SaveSettings();
	#endif
}

void RestoreDefDisplay(int8 action) {
	if (action != FEOPTION_ACTION_SELECT)
		return;

	#ifdef CUTSCENE_BORDERS_SWITCH
		FrontEndMenuManager.m_PrefsCutsceneBorders = true;
	#endif
	#ifdef FREE_CAM
		TheCamera.bFreeCam = false;
	#endif
	#ifdef SA_CONTROLS
		CCamera::ms_nCameraStyle = CCamera::STYLE_VC;
	#endif
	#ifdef PED_CAR_DENSITY_SLIDERS
		CIniFile::LoadIniFile();
	#endif
	#ifdef GRAPHICS_MENU_OPTIONS // otherwise Frontend will handle those
		FrontEndMenuManager.m_PrefsBrightness = 256;
		FrontEndMenuManager.m_PrefsLOD = 1.2f;
		CRenderer::ms_lodDistScale = 1.2f;
		FrontEndMenuManager.m_PrefsShowSubtitles = false;
		FrontEndMenuManager.m_PrefsShowLegends = true;
		FrontEndMenuManager.m_PrefsRadarMode = 0;
		FrontEndMenuManager.m_PrefsShowHud = true;
		FrontEndMenuManager.SaveSettings();
	#endif
}

#ifdef NO_ISLAND_LOADING
const char *islandLoadingOpts[] = { "FEM_LOW", "FEM_MED", "FEM_HIG" };
void IslandLoadingAfterChange(int8 before, int8 after) {
	if (!FrontEndMenuManager.m_bGameNotLoaded) {
		if (after > FrontEndMenuManager.ISLAND_LOADING_LOW) {
		    FrontEndMenuManager.m_PrefsIslandLoading = before; // calls below needs previous mode :shrug:
		    
		    if (after == FrontEndMenuManager.ISLAND_LOADING_HIGH) {
			    CStreaming::RemoveIslandsNotUsed(LEVEL_BEACH);
			    CStreaming::RemoveIslandsNotUsed(LEVEL_MAINLAND);
			}
		    if (before == FrontEndMenuManager.ISLAND_LOADING_LOW) {
			    FrontEndMenuManager.m_PrefsIslandLoading = after;
			    CStreaming::RequestBigBuildings(CGame::currLevel);
			    
		    } else if (before == FrontEndMenuManager.ISLAND_LOADING_HIGH) {
			    FrontEndMenuManager.m_PrefsIslandLoading = after;
			    CStreaming::RequestIslands(CGame::currLevel);
		    } else
		    	    FrontEndMenuManager.m_PrefsIslandLoading = after;
		    	    
		} else { // low
		    CStreaming::RemoveUnusedBigBuildings(CGame::currLevel);
		    CStreaming::RemoveUnusedBuildings(CGame::currLevel);
		    CStreaming::RequestIslands(CGame::currLevel);
		}

		CStreaming::LoadAllRequestedModels(true);
	}

	FrontEndMenuManager.SetHelperText(0);
}
#endif

#ifdef PED_CAR_DENSITY_SLIDERS
void PedDensityChange(float before, float after) {
	CPopulation::MaxNumberOfPedsInUse = DEFAULT_MAX_NUMBER_OF_PEDS * after;
	CPopulation::MaxNumberOfPedsInUseInterior = DEFAULT_MAX_NUMBER_OF_PEDS_INTERIOR * after;
}

void CarDensityChange(float before, float after) {
	CCarCtrl::MaxNumberOfCarsInUse = DEFAULT_MAX_NUMBER_OF_CARS * after;
}
#endif

#ifndef MULTISAMPLING
void GraphicsGoBack() {
}
#else
void GraphicsGoBack() {
	FrontEndMenuManager.m_nDisplayMSAALevel = FrontEndMenuManager.m_nPrefsMSAALevel;
}

// Device uses a lower level if it can't do the one from the settings
void UpdateMultiSamplingLevel(void) {
	RwUInt32 level = RwD3D8EngineGetMultiSamplingLevels();
	int8 pref = 0;
	while (level > 1) {
		pref++;
		level >>= 1;
	}
	if (pref < FrontEndMenuManager.m_nPrefsMSAALevel)
		FrontEndMenuManager.m_nPrefsMSAALevel = FrontEndMenuManager.m_nDisplayMSAALevel = pref;
}

void MultiSamplingButtonPress(int8 action) {
	if (action == FEOPTION_ACTION_SELECT) {
		if (FrontEndMenuManager.m_nDisplayMSAALevel != FrontEndMenuManager.m_nPrefsMSAALevel) {
			FrontEndMenuManager.m_nPrefsMSAALevel = FrontEndMenuManager.m_nDisplayMSAALevel;
			_psSelectScreenVM(FrontEndMenuManager.m_nPrefsVideoMode);
			DMAudio.ChangeMusicMode(MUSICMODE_FRONTEND);
			DMAudio.Service();
			FrontEndMenuManager.SetHelperText(0);
			FrontEndMenuManager.SaveSettings();
		}
	} else if (action == FEOPTION_ACTION_LEFT || action == FEOPTION_ACTION_RIGHT) {
#ifndef DISPLAY_OPTIONS // otherwise it can be changed during a game
		if (FrontEndMenuManager.m_bGameNotLoaded)
#endif
		{
			int i = 0;
			int maxAA = RwD3D8EngineGetMaxMultiSamplingLevels();
			while (maxAA != 1) {
				i++;
				maxAA >>= 1;
			}

			// Some graphics cards can't do all of the levels below the highest one
			do {
				FrontEndMenuManager.m_nDisplayMSAALevel += (action == FEOPTION_ACTION_RIGHT ? 1 : -1);
				if (FrontEndMenuManager.m_nDisplayMSAALevel < 0)
					FrontEndMenuManager.m_nDisplayMSAALevel = i;
				else if (FrontEndMenuManager.m_nDisplayMSAALevel > i)
					FrontEndMenuManager.m_nDisplayMSAALevel = 0;
			} while (FrontEndMenuManager.m_nDisplayMSAALevel != 0 &&
				RwD3D8EngineFindMultiSamplingLevels(1 << FrontEndMenuManager.m_nDisplayMSAALevel) != 1 << FrontEndMenuManager.m_nDisplayMSAALevel);
		}
	} else if (action == FEOPTION_ACTION_FOCUSLOSS) {
#ifndef TABBED_SETTINGS_MENU // otherwise it's kept until user picks Apply or leaves the tab
		if (FrontEndMenuManager.m_nDisplayMSAALevel != FrontEndMenuManager.m_nPrefsMSAALevel) {
			FrontEndMenuManager.m_nDisplayMSAALevel = FrontEndMenuManager.m_nPrefsMSAALevel;
			FrontEndMenuManager.SetHelperText(3);
		}
#endif
	}
}

wchar* MultiSamplingDraw(bool *disabled, bool userHovering) {
	static wchar unicodeTemp[64];
#ifndef TABBED_SETTINGS_MENU // otherwise it's kept until user picks Apply or leaves the tab
	if (userHovering) {
		if (FrontEndMenuManager.m_nDisplayMSAALevel == FrontEndMenuManager.m_nPrefsMSAALevel) {
			if (FrontEndMenuManager.m_nHelperTextMsgId == 1) // Press enter to apply
				FrontEndMenuManager.ResetHelperText();
		} else {
			FrontEndMenuManager.SetHelperText(1);
		}
	} else {
		if (FrontEndMenuManager.m_nDisplayMSAALevel != FrontEndMenuManager.m_nPrefsMSAALevel) {
			FrontEndMenuManager.m_nDisplayMSAALevel = FrontEndMenuManager.m_nPrefsMSAALevel;
		}
	}
#endif

#ifndef DISPLAY_OPTIONS
	if (!FrontEndMenuManager.m_bGameNotLoaded)
		*disabled = true;
#endif

	switch (FrontEndMenuManager.m_nDisplayMSAALevel) {
		case 0:
			return TheText.Get("FEM_OFF");
		default:
			sprintf(gString, "%iX", 1 << (FrontEndMenuManager.m_nDisplayMSAALevel));
			AsciiToUnicode(gString, unicodeTemp);
			return unicodeTemp;
	}
}
#endif

#ifdef IMPROVED_VIDEOMODE
#ifdef DISPLAY_OPTIONS
const char* screenModes[] = { "FED_FLS", "FED_WND", "FED_BRL" }; // same order as in CDisplayOptions
#else
const char* screenModes[] = { "FED_FLS", "FED_WND" };
#endif
void ScreenModeAfterChange(int8 before, int8 after)
{
	_psSelectScreenVM(FrontEndMenuManager.m_nPrefsVideoMode); // apply same resolution
	DMAudio.ChangeMusicMode(MUSICMODE_FRONTEND);
	DMAudio.Service();
	FrontEndMenuManager.SetHelperText(0);
}

#endif

#ifdef DETECT_JOYSTICK_MENU
wchar selectedJoystickUnicode[128];
int cachedButtonNum = -1;

wchar* DetectJoystickDraw(bool* disabled, bool userHovering) {

#if defined SDL3_GAMEPAD
	if (userHovering && CSdlGamepad::PickPressed())
		cachedButtonNum = 0; // SDL maps every controller to the same buttons, so there is nothing to bind

	const char *joyname = CSdlGamepad::GetName(0);
	if (joyname) {
		strncpy(gSelectedJoystickName, joyname, sizeof(gSelectedJoystickName) - 1);
		gSelectedJoystickName[sizeof(gSelectedJoystickName) - 1] = '\0';
	}
	if (joyname == nil)
#elif defined RW_GL3 && !defined LIBRW_SDL2 && !defined LIBRW_SDL3
	int numButtons;
	int found = -1;
	const char *joyname;
	if (userHovering) {
		for (int i = 0; i <= GLFW_JOYSTICK_LAST; i++) {
			if ((joyname = glfwGetJoystickName(i))) {
				const uint8* buttons = glfwGetJoystickButtons(i, &numButtons);
				for (int j = 0; j < numButtons; j++) {
					if (buttons[j]) {
						found = i;
						break;
					}
				}
				if (found != -1)
					break;
			}
		}

		if (found != -1 && PSGLOBAL(joy1id) != found) {
			if (PSGLOBAL(joy1id) != -1 && PSGLOBAL(joy1id) != found)
				PSGLOBAL(joy2id) = PSGLOBAL(joy1id);
			else
				PSGLOBAL(joy2id) = -1;

			strcpy(gSelectedJoystickName, joyname);
			PSGLOBAL(joy1id) = found;
			cachedButtonNum = numButtons;
		}
	}
	if (PSGLOBAL(joy1id) == -1)
#elif defined XINPUT
	int found = -1;
	XINPUT_STATE xstate;
	memset(&xstate, 0, sizeof(XINPUT_STATE));
	if (userHovering) {
		for (int i = 0; i <= 3; i++) {
			if (XInputGetState(i, &xstate) == ERROR_SUCCESS) {
				if (xstate.Gamepad.bLeftTrigger || xstate.Gamepad.bRightTrigger) {
					found = i;
					break;
				}
				for (int j = XINPUT_GAMEPAD_DPAD_UP; j != XINPUT_GAMEPAD_Y << 1; j = (j << 1)) {
					if (xstate.Gamepad.wButtons & j) {
						found = i;
						break;
					}
				}
				if (found != -1)
					break;
			}
		}
		if (found != -1 && CPad::XInputJoy1 != found) {
			// We should never leave pads -1, so we can process them when they're connected and kinda support hotplug.
			CPad::XInputJoy2 = (CPad::XInputJoy1 == -1 ? (found + 1) % 4 : CPad::XInputJoy1);
			CPad::XInputJoy1 = found;
			cachedButtonNum = 0; // fake too, because xinput bypass CControllerConfig
		}
	}
	sprintf(gSelectedJoystickName, "%d", CPad::XInputJoy1); // fake, on xinput we only store gamepad ids(thanks MS) so this is a temp variable to be used below
	if (CPad::XInputJoy1 == -1)
#endif
		AsciiToUnicode("Not found", selectedJoystickUnicode);
	else
		AsciiToUnicode(gSelectedJoystickName, selectedJoystickUnicode);

	return selectedJoystickUnicode;
}

void DetectJoystickGoBack() {
	if (cachedButtonNum != -1) {
#ifdef LOAD_INI_SETTINGS
		ControlsManager.InitDefaultControlConfigJoyPad(cachedButtonNum);
		SaveINIControllerSettings();
#else
		// Otherwise no way to save gSelectedJoystickName or ms_padButtonsInited anyway :shrug: Why do you even use this config.??
#endif
		cachedButtonNum = -1;
	}
}
#endif

#ifdef GAMEPAD_MENU
const char* controllerTypes[] = { "FEC_DS2", "FEC_DS3", "FEC_DS4", "FEC_360", "FEC_ONE", "FEC_NSW" };
void ControllerTypeAfterChange(int8 before, int8 after)
{
	FrontEndMenuManager.LoadController(after);
}
#endif

#ifdef RENDER_SCALE
const char *renderScales[] = { "FEV_S50", "FEV_S59", "FEV_S67", "FEV_S77", "FEV_S10", "FEV_S12", "FEV_S15", "FEV_S20" };
const char *upscalings[] = {
	"FEV_BIL", "FEV_FSR",
#ifdef FSR_UPSCALING
	"FEV_FS3", "FEV_FS4",
#endif
};
#endif

#ifdef EXTRA_SETTINGS
const char *frameRateCaps[] = { "FEV_30", "FEV_60", "FEV_75", "FEV_90", "FEV_120", "FEV_144", "FEV_165", "FEV_240", "FEV_UNL" };
const char *particleAmounts[] = { "FEM_LOW", "FEM_MED", "FEM_HIG" };

void FrameRateCapAfterChange(int8 before, int8 after) {
	CExtraSettings::SetFrameRateCap();
}

#ifdef ANISOTROPIC_FILTERING
const char *textureFilterings[] = { "FEM_OFF", "FEV_2X", "FEV_4X", "FEV_8X", "FEV_16X" };

void TextureFilteringAfterChange(int8 before, int8 after) {
	CExtraSettings::UpdateLoadedTextures();
}
#endif

#if defined(BUTTON_ICONS) && !defined(GAMEPAD_MENU)
const char *buttonIcons[] = { "FEV_XBX", "FEV_PSN", "FEV_NSW" };

void ButtonIconsAfterChange(int8 before, int8 after) {
	CExtraSettings::LoadButtonIcons();
}
#endif
#endif

#ifdef AUDIO_OUTPUT_MODES
	// There is only one provider, others were just different kinds of reverb
	#define PROVIDER_SELECTOR
	// These are saved in re3.cpp
	#define SPEAKER_SELECTOR MENUACTION_CFO_DYNAMIC, "FEA_OUT", { new CCFODynamic(nil, nil, nil, COutputMode::DrawMode, COutputMode::ChangeMode) }, 0, 0, MENUALIGN_LEFT,
	#define REVERB_SELECTOR MENUACTION_CFO_DYNAMIC, "FEA_EFX", { new CCFODynamic(nil, nil, nil, COutputMode::DrawEffects, COutputMode::ChangeEffects) }, 0, 0, MENUALIGN_LEFT,
#else
	#define PROVIDER_SELECTOR MENUACTION_AUDIOHW, "FEA_3DH", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_LEFT,
	#define SPEAKER_SELECTOR MENUACTION_SPEAKERCONF, "FEA_SPK", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_LEFT,
	#define REVERB_SELECTOR MENUACTION_DYNAMICACOUSTIC, "FET_DAM", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_LEFT,
#endif

#ifdef AUDIO_DEVICE_RECOVERY
wchar* RestartAudioDraw(bool *disabled, bool userHovering) {
	static wchar text[32];
	const char *state = DMAudio.IsDeviceRestarting() ? "RESTARTING..." : DMAudio.IsDeviceMissing() ? "NO DEVICE" : "WORKING";
	AsciiToUnicode(state, text);
	return text;
}

void RestartAudioButtonPress(int8 action) {
	if (action == FEOPTION_ACTION_SELECT)
		DMAudio.RestartDevice();
}

	#define RESTART_AUDIO_BUTTON MENUACTION_CFO_DYNAMIC, "FEA_RAD", { new CCFODynamic(nil, nil, nil, RestartAudioDraw, RestartAudioButtonPress) }, 0, 0, MENUALIGN_LEFT,
#else
	#define RESTART_AUDIO_BUTTON
#endif

#ifdef TABBED_SETTINGS_MENU
wchar* SettingsApplyDraw(bool *disabled, bool userHovering) {
	if (!CSettingsMenu::HasPendingChanges())
		*disabled = true;
	return nil;
}

void SettingsApplyButtonPress(int8 action) {
	if (action == FEOPTION_ACTION_SELECT)
		CSettingsMenu::Apply();
}

void SettingsRevertButtonPress(int8 action) {
	if (action == FEOPTION_ACTION_SELECT)
		CSettingsMenu::Revert();
}

	// Must have CSettingsMenu::NUM_FOOTER_OPTIONS options and be at the end of the page
	#define SETTINGS_FOOTER(page) \
		MENUACTION_CFO_DYNAMIC,	"FET_APP", { new CCFODynamic(nil, nil, nil, SettingsApplyDraw, SettingsApplyButtonPress) }, SETTINGS_FOOTER_APPLY_X, SETTINGS_FOOTER_Y, MENUALIGN_CENTER, \
		MENUACTION_CFO_DYNAMIC,	"FET_RVT", { new CCFODynamic(nil, nil, nil, nil, SettingsRevertButtonPress) }, SETTINGS_FOOTER_REVERT_X, SETTINGS_FOOTER_Y, MENUALIGN_CENTER, \
		MENUACTION_RESTOREDEF,	"FET_DEF", { nil, SAVESLOT_NONE, page }, SETTINGS_FOOTER_RESET_X, SETTINGS_FOOTER_Y, MENUALIGN_CENTER, \
		MENUACTION_GOBACK,		"FEDS_TB", { nil, SAVESLOT_NONE, MENUPAGE_NONE }, SETTINGS_FOOTER_BACK_X, SETTINGS_FOOTER_Y, MENUALIGN_CENTER,

	// Rows start below the tab bar, and 11 of them fit above the buttons
	#define SETTINGS_LAYOUT new CCustomScreenLayout({40, 86, 23, true, true})
#ifdef AUDIO_DEVICE_RECOVERY
	// 8 rows above the radio stations
	#define SOUND_LAYOUT new CCustomScreenLayout({40, 82, 21, true, true})
#else
	#define SOUND_LAYOUT SETTINGS_LAYOUT
#endif
#ifdef EXTRA_SETTINGS
	// 14 rows
	#define GRAPHICS_LAYOUT new CCustomScreenLayout({40, 82, 18, true, true})
#else
	#define GRAPHICS_LAYOUT SETTINGS_LAYOUT
#endif
#ifdef SA_CONTROLS
	// 12 rows
	#define CONTROLS_LAYOUT new CCustomScreenLayout({40, 84, 21, true, true})
#else
	#define CONTROLS_LAYOUT SETTINGS_LAYOUT
#endif
#ifdef HDR_OUTPUT
	#define DISPLAY_LAYOUT GRAPHICS_LAYOUT
#elif defined RENDER_SCALE
	// 12 rows
	#define DISPLAY_LAYOUT new CCustomScreenLayout({40, 84, 21, true, true})
#else
	#define DISPLAY_LAYOUT SETTINGS_LAYOUT
#endif
#endif

CMenuScreenCustom aScreens[] = {
	// MENUPAGE_STATS = 0
	{ "FEH_STA", MENUPAGE_NONE, nil, nil,
		MENUACTION_GOBACK, "FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 190, 320, MENUALIGN_RIGHT,
	},

	// MENUPAGE_NEW_GAME = 1
	{ "FEP_STG", MENUPAGE_NONE, nil, nil,
		MENUACTION_CHANGEMENU, "FES_NGA", {nil, SAVESLOT_NONE, MENUPAGE_NEW_GAME_RELOAD}, 320, 155, MENUALIGN_CENTER,
		MENUACTION_CHANGEMENU, "FES_LOA",  {nil, SAVESLOT_NONE, MENUPAGE_CHOOSE_LOAD_SLOT}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_CHANGEMENU, "FES_DEL", {nil, SAVESLOT_NONE, MENUPAGE_CHOOSE_DELETE_SLOT}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_GOBACK, "FEDS_TB", {nil, SAVESLOT_NONE, 0}, 0, 0, MENUALIGN_CENTER,
	},

	// MENUPAGE_BRIEFS = 2
	{ "FEH_BRI", MENUPAGE_NONE, nil, nil,
		MENUACTION_GOBACK, "FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 190, 320, MENUALIGN_RIGHT,
	},

	// MENUPAGE_SOUND_SETTINGS = 3
#ifdef TABBED_SETTINGS_MENU
	{ "FET_SET", MENUPAGE_OPTIONS, SOUND_LAYOUT, nil,
		MENUACTION_MUSICVOLUME,		"FEA_MUS", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_SFXVOLUME,		"FEA_SFX", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_MP3VOLUMEBOOST,	"FEA_MPB", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_LEFT,
#ifdef EXTERNAL_3D_SOUND
		PROVIDER_SELECTOR
		SPEAKER_SELECTOR
#endif
		REVERB_SELECTOR
		RESTART_AUDIO_BUTTON
		MENUACTION_RADIO,			"FEA_RSS", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		SETTINGS_FOOTER(MENUPAGE_SOUND_SETTINGS)
	},
#else
	{ "FEH_AUD", MENUPAGE_OPTIONS, nil, nil,
		MENUACTION_MUSICVOLUME,		"FEA_MUS", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 40, 76, MENUALIGN_LEFT,
		MENUACTION_SFXVOLUME,		"FEA_SFX", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_MP3VOLUMEBOOST,	"FEA_MPB", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_LEFT,
#ifdef EXTERNAL_3D_SOUND
		PROVIDER_SELECTOR
		SPEAKER_SELECTOR
#endif
		REVERB_SELECTOR
		RESTART_AUDIO_BUTTON
		MENUACTION_RADIO,			"FEA_RSS", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_LEFT,
#ifdef EXTERNAL_3D_SOUND
		MENUACTION_RESTOREDEF,		"FET_DEF", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 320, 367, MENUALIGN_CENTER,
#else
		MENUACTION_RESTOREDEF,		"FET_DEF", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 320, 327, MENUALIGN_CENTER,
#endif
		MENUACTION_GOBACK,			"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, MENUALIGN_CENTER,
	},

#endif

	// MENUPAGE_DISPLAY_SETTINGS = 4
#ifdef TABBED_SETTINGS_MENU
	{ "FET_SET", MENUPAGE_OPTIONS, DISPLAY_LAYOUT, nil,
		MENUACTION_SCREENRES,	"FED_RES", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		VIDEOMODE_SELECTOR
		RENDERSCALE_SELECTORS
		MENUACTION_WIDESCREEN,	"FED_WIS", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
#ifdef DISPLAY_OPTIONS
		VSYNC_SELECTOR
#elif defined LEGACY_MENU_OPTIONS
		MENUACTION_FRAMESYNC,	"FEM_VSC", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
#endif
#ifdef EXTRA_SETTINGS
		FRAMERATECAP_SELECTOR // has an unlimited option, so the limiter doesn't need its own switch
#else
		MENUACTION_FRAMELIMIT,	"FEM_FRM", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
#endif
		MENUACTION_BRIGHTNESS,	"FED_BRI", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		PICTURE_SLIDERS
		HDR_SELECTORS
		SETTINGS_FOOTER(MENUPAGE_DISPLAY_SETTINGS)
	},
#elif !defined GRAPHICS_MENU_OPTIONS
	{ "FEH_DIS", MENUPAGE_OPTIONS, new CCustomScreenLayout({40, 78, 25, true}), nil,
		MENUACTION_BRIGHTNESS,	"FED_BRI", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_DRAWDIST,	"FEM_LOD", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		DENSITY_SLIDERS
#ifdef LEGACY_MENU_OPTIONS
		MENUACTION_FRAMESYNC,	"FEM_VSC", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
#endif
		MENUACTION_FRAMELIMIT,	"FEM_FRM", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
#if defined LEGACY_MENU_OPTIONS && !defined EXTENDED_COLOURFILTER
		MENUACTION_TRAILS,		"FED_TRA", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
#endif
		MENUACTION_SUBTITLES,	"FED_SUB", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_WIDESCREEN,	"FED_WIS", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_LEGENDS,		"MAP_LEG", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_RADARMODE,	"FED_RDR", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_HUD,			"FED_HUD", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_SCREENRES,	"FED_RES", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_LEFT,
		VIDEOMODE_SELECTOR
		MULTISAMPLING_SELECTOR
		ISLAND_LOADING_SELECTOR
		DUALPASS_SELECTOR
		CUTSCENE_BORDERS_TOGGLE
		FREE_CAM_TOGGLE
		POSTFX_SELECTORS
		// re3.cpp inserts here pipeline selectors if neo/neo.txd exists and EXTENDED_PIPELINES defined
		MENUACTION_RESTOREDEF,	"FET_DEF", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 320, 0, MENUALIGN_CENTER,
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 320, 0, MENUALIGN_CENTER,
	},
#else
	{ "FEH_DIS", MENUPAGE_OPTIONS, new CCustomScreenLayout({40, 78, 25, true}), nil,
		MENUACTION_BRIGHTNESS,	"FED_BRI", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_DRAWDIST,	"FEM_LOD", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		DENSITY_SLIDERS
		CUTSCENE_BORDERS_TOGGLE
		FREE_CAM_TOGGLE
		MENUACTION_LEGENDS,		"MAP_LEG", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_RADARMODE,	"FED_RDR", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_HUD,			"FED_HUD", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_SUBTITLES,	"FED_SUB", { nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CFO_DYNAMIC,	"FET_DEF", { new CCFODynamic(nil, nil, nil, nil, RestoreDefDisplay) }, 320, 0, MENUALIGN_CENTER,
		MENUACTION_GOBACK,		"FEDS_TB", { nil, SAVESLOT_NONE, MENUPAGE_NONE}, 320, 0, MENUALIGN_CENTER,
	},
#endif

	// MENUPAGE_LANGUAGE_SETTINGS = 5
	{ "FEH_LAN", MENUPAGE_OPTIONS, nil, nil,
		MENUACTION_LANG_ENG,	"FEL_ENG", {nil, SAVESLOT_NONE, MENUPAGE_LANGUAGE_SETTINGS}, 320, 132, MENUALIGN_CENTER,
		MENUACTION_LANG_FRE,	"FEL_FRE", {nil, SAVESLOT_NONE, MENUPAGE_LANGUAGE_SETTINGS}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_LANG_GER,	"FEL_GER", {nil, SAVESLOT_NONE, MENUPAGE_LANGUAGE_SETTINGS}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_LANG_ITA,	"FEL_ITA", {nil, SAVESLOT_NONE, MENUPAGE_LANGUAGE_SETTINGS}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_LANG_SPA,    "FEL_SPA", {nil, SAVESLOT_NONE, MENUPAGE_LANGUAGE_SETTINGS}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, MENUALIGN_CENTER,
	},

	// MENUPAGE_MAP = 6
	{ "FEH_MAP", MENUPAGE_NONE, nil, nil,
		 MENUACTION_GOBACK,	"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 70, 380, MENUALIGN_CENTER,
	},

	// MENUPAGE_NEW_GAME_RELOAD = 7
	{ "FES_NGA", MENUPAGE_NEW_GAME, nil, nil,
		MENUACTION_LABEL,		"FESZ_QR",	{nil, SAVESLOT_NONE,	0}, 0, 0, 0,
		MENUACTION_NO,			"FEM_NO",	{nil, SAVESLOT_NONE,	MENUPAGE_NEW_GAME}, 320, 200, MENUALIGN_CENTER,
		MENUACTION_NEWGAME,		"FEM_YES",	{nil, SAVESLOT_NONE,	MENUPAGE_NEW_GAME_RELOAD}, 320, 225, MENUALIGN_CENTER,
	},

	// MENUPAGE_CHOOSE_LOAD_SLOT = 8
	{ "FET_LG", MENUPAGE_NEW_GAME, nil, nil,
		MENUACTION_CHECKSAVE,	"FEM_SL1", {nil, SAVESLOT_1,		0}, 40, 90, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL2", {nil, SAVESLOT_2,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL3", {nil, SAVESLOT_3,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL4", {nil, SAVESLOT_4,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL5", {nil, SAVESLOT_5,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL6", {nil, SAVESLOT_6,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL7", {nil, SAVESLOT_7,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL8", {nil, SAVESLOT_8,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE,	0}, 320, 345, MENUALIGN_CENTER,
	},

	// MENUPAGE_CHOOSE_DELETE_SLOT = 9
	{ "FES_DEL", MENUPAGE_NEW_GAME, nil, nil,
		MENUACTION_CHECKSAVE,	"FEM_SL1",	{nil, SAVESLOT_1,		0}, 40, 90, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL2",	{nil, SAVESLOT_2,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL3",	{nil, SAVESLOT_3,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL4",	{nil, SAVESLOT_4,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL5",	{nil, SAVESLOT_5,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL6",	{nil, SAVESLOT_6,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL7",	{nil, SAVESLOT_7,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHECKSAVE,	"FEM_SL8",	{nil, SAVESLOT_8,		0}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_GOBACK,		"FEDS_TB",	{nil, SAVESLOT_NONE,	0}, 320, 345, MENUALIGN_CENTER,
	},

	// MENUPAGE_LOAD_SLOT_CONFIRM = 10
	{ "FET_LG", MENUPAGE_CHOOSE_LOAD_SLOT, nil, nil,
		 MENUACTION_LABEL,		"FESZ_QL",	{nil, SAVESLOT_NONE,	0}, 0, 0, 0,
		 MENUACTION_NO,			"FEM_NO",	{nil, SAVESLOT_NONE,	MENUPAGE_CHOOSE_LOAD_SLOT}, 320, 200, MENUALIGN_CENTER,
		 MENUACTION_YES,		"FEM_YES",	{nil, SAVESLOT_NONE,	MENUPAGE_LOADING_IN_PROGRESS}, 320, 225, MENUALIGN_CENTER,
	},

	// MENUPAGE_DELETE_SLOT_CONFIRM = 11
	{ "FES_DEL", MENUPAGE_CHOOSE_DELETE_SLOT, nil, nil,
		 MENUACTION_LABEL,		"FESZ_QD",	{nil, SAVESLOT_NONE,  MENUPAGE_NONE}, 0, 0, 0,
		 MENUACTION_NO,			"FEM_NO",	{nil, SAVESLOT_NONE,  MENUPAGE_CHOOSE_DELETE_SLOT}, 320, 200, MENUALIGN_CENTER,
		 MENUACTION_YES,		"FEM_YES",	{nil, SAVESLOT_NONE,	MENUPAGE_DELETING_IN_PROGRESS}, 320, 225, MENUALIGN_CENTER,
	},

	// MENUPAGE_LOADING_IN_PROGRESS = 12
	{ "FET_LG", MENUPAGE_CHOOSE_LOAD_SLOT, nil, nil,
	},

	// MENUPAGE_DELETING_IN_PROGRESS = 13
	{ "FES_DEL", MENUPAGE_CHOOSE_DELETE_SLOT, nil, nil,
	},

	// MENUPAGE_DELETE_SUCCESSFUL = 14
	{ "FES_DEL", MENUPAGE_NEW_GAME, nil, nil,
		 MENUACTION_LABEL,		"FES_DSC",	{nil, SAVESLOT_NONE,	0}, 0, 0, 0,
		 MENUACTION_CHANGEMENU,	"FEM_OK",	{nil, SAVESLOT_NONE,	MENUPAGE_NEW_GAME}, 320, 225, MENUALIGN_CENTER,
	},

	// MENUPAGE_CHOOSE_SAVE_SLOT = 15
	{ "FET_SG", MENUPAGE_DISABLED, nil, nil,
		MENUACTION_SAVEGAME,			"FEM_SL1", {nil, SAVESLOT_1,		MENUPAGE_SAVE_OVERWRITE_CONFIRM}, 40, 90, MENUALIGN_LEFT,
		MENUACTION_SAVEGAME,			"FEM_SL2", {nil, SAVESLOT_2,		MENUPAGE_SAVE_OVERWRITE_CONFIRM}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_SAVEGAME,			"FEM_SL3", {nil, SAVESLOT_3,		MENUPAGE_SAVE_OVERWRITE_CONFIRM}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_SAVEGAME,			"FEM_SL4", {nil, SAVESLOT_4,		MENUPAGE_SAVE_OVERWRITE_CONFIRM}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_SAVEGAME,			"FEM_SL5", {nil, SAVESLOT_5,		MENUPAGE_SAVE_OVERWRITE_CONFIRM}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_SAVEGAME,			"FEM_SL6", {nil, SAVESLOT_6,		MENUPAGE_SAVE_OVERWRITE_CONFIRM}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_SAVEGAME,			"FEM_SL7", {nil, SAVESLOT_7,		MENUPAGE_SAVE_OVERWRITE_CONFIRM}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_SAVEGAME,			"FEM_SL8", {nil, SAVESLOT_8,		MENUPAGE_SAVE_OVERWRITE_CONFIRM}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_RESUME_FROM_SAVEZONE,"FESZ_CA", {nil, SAVESLOT_NONE,	0}, 320, 345, MENUALIGN_CENTER,
	},

	// MENUPAGE_SAVE_OVERWRITE_CONFIRM = 16
	{ "FET_SG", MENUPAGE_CHOOSE_SAVE_SLOT, nil, nil,
		MENUACTION_LABEL,		"FESZ_QZ", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, 0,
		MENUACTION_NO,			"FEM_NO", {nil, SAVESLOT_NONE, MENUPAGE_CHOOSE_SAVE_SLOT}, 320, 200, MENUALIGN_CENTER,
		MENUACTION_YES,			"FEM_YES",  {nil, SAVESLOT_NONE, MENUPAGE_SAVING_IN_PROGRESS}, 320, 225, MENUALIGN_CENTER,
	},

	// MENUPAGE_SAVING_IN_PROGRESS = 17
	{ "FET_SG", MENUPAGE_CHOOSE_SAVE_SLOT, nil, nil,
	},

	// MENUPAGE_SAVE_SUCCESSFUL = 18
	{ "FET_SG", MENUPAGE_CHOOSE_SAVE_SLOT, nil, nil,
		MENUACTION_LABEL,					"FES_SSC",	{nil, SAVESLOT_LABEL,	MENUPAGE_NONE}, 0, 0, 0,
		MENUACTION_RESUME_FROM_SAVEZONE,	"FEM_OK",	{nil, SAVESLOT_NONE,	MENUPAGE_CHOOSE_SAVE_SLOT}, 320, 225, MENUALIGN_CENTER,
	},

	// MENUPAGE_SAVE_CUSTOM_WARNING = 19
	{ "FET_SG", MENUPAGE_NONE, nil, nil,
		MENUACTION_LABEL,		"",			{nil, SAVESLOT_NONE, 0}, 0, 0, 0,
		MENUACTION_CHANGEMENU,	"FEM_OK",	{nil, SAVESLOT_NONE, MENUPAGE_CHOOSE_SAVE_SLOT}, 320, 225, MENUALIGN_CENTER,
	},

	// MENUPAGE_SAVE_CHEAT_WARNING = 20
	{ "FET_SG", MENUPAGE_NEW_GAME, nil, nil,
		MENUACTION_LABEL,		"FES_CHE",	{nil, SAVESLOT_NONE,	MENUPAGE_NONE}, 0, 0, 0,
		MENUACTION_CHANGEMENU,	"FEM_OK",	{nil, SAVESLOT_NONE,	MENUPAGE_CHOOSE_SAVE_SLOT}, 320, 225, MENUALIGN_CENTER,
	},

	// MENUPAGE_SKIN_SELECT = 21
	{ "FET_PS", MENUPAGE_OPTIONS, nil, nil,
		 MENUACTION_GOBACK,		"FEDS_TB",	{nil, SAVESLOT_NONE, MENUPAGE_OPTIONS}, 0, 0, 0,
	},

	// MENUPAGE_SAVE_UNUSED = 22
	{ "FET_SG", MENUPAGE_NEW_GAME, nil, nil,
		 MENUACTION_LABEL,		"FED_LWR",	{nil, SAVESLOT_NONE,	0}, 0, 0, 0,
		 MENUACTION_CHANGEMENU,	"FEC_OKK",	{nil, SAVESLOT_NONE,	MENUPAGE_CHOOSE_SAVE_SLOT}, 0, 0, 0,
	},

	// MENUPAGE_SAVE_FAILED = 23
	{ "FET_SG", MENUPAGE_CHOOSE_SAVE_SLOT, nil, nil,
		 MENUACTION_LABEL,		"FEC_SVU",	{nil, SAVESLOT_NONE,	0}, 0, 0, 0,
		 MENUACTION_CHANGEMENU,	"FEC_OKK",	{nil, SAVESLOT_NONE,	MENUPAGE_CHOOSE_SAVE_SLOT}, 0, 0, 0,
	},

	// MENUPAGE_SAVE_FAILED_2 = 24
	{ "FET_LG", MENUPAGE_CHOOSE_SAVE_SLOT, nil, nil,
		 MENUACTION_LABEL,		"FEC_SVU",	{nil, SAVESLOT_NONE,	0}, 0, 0, 0,
	},

	// MENUPAGE_LOAD_FAILED = 25
	{ "FET_LG", MENUPAGE_NEW_GAME, nil, nil,
		 MENUACTION_LABEL,		"FEC_LUN",	{nil, SAVESLOT_NONE,  0}, 0, 0, 0,
		 MENUACTION_GOBACK,		"FEDS_TB",	{nil, SAVESLOT_NONE,  MENUPAGE_NEW_GAME}, 0, 0, 0,
	},

	// MENUPAGE_CONTROLLER_PC = 26
#ifdef TABBED_SETTINGS_MENU
	{ "FET_SET", MENUPAGE_OPTIONS, CONTROLS_LAYOUT, nil,
#ifdef PC_PLAYER_CONTROLS
		MENUACTION_CTRLMETHOD,	"FET_STI", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC}, 0, 0, MENUALIGN_LEFT,
#endif
		CONTROL_STYLE_SELECTOR
#ifdef MODERN_AIMING
		MENUACTION_CHANGEMENU,	"FPA_SET", {nil, SAVESLOT_NONE, MENUPAGE_AIMING}, 0, 0, MENUALIGN_LEFT,
#endif
		MENUACTION_KEYBOARDCTRLS,"FEC_RED", {nil, SAVESLOT_NONE, MENUPAGE_KEYBOARD_CONTROLS}, 0, 0, MENUALIGN_LEFT,
#ifdef PAD_SETTINGS
		MENUACTION_CHANGEMENU,	"FPD_SET", {nil, SAVESLOT_NONE, MENUPAGE_PAD_SETUP}, 0, 0, MENUALIGN_LEFT,
#elif defined(GAMEPAD_MENU)
		MENUACTION_CHANGEMENU,	"FET_AGS", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_SETTINGS}, 0, 0, MENUALIGN_LEFT,
#endif
#ifdef DETECT_JOYSTICK_MENU
		MENUACTION_CHANGEMENU,	"FEC_JOD", {nil, SAVESLOT_NONE, MENUPAGE_DETECT_JOYSTICK}, 0, 0, MENUALIGN_LEFT,
#endif
		MENUACTION_CHANGEMENU,	"FEC_MOU", {nil, SAVESLOT_NONE, MENUPAGE_MOUSE_CONTROLS}, 0, 0, MENUALIGN_LEFT,
		DEADZONE_SLIDERS
#ifndef PAD_SETTINGS
		BUTTONICONS_SELECTOR
#endif
		SETTINGS_FOOTER(MENUPAGE_CONTROLLER_PC)
	},
#else
	{ "FET_CTL", MENUPAGE_OPTIONS, new CCustomScreenLayout({0, 0, MENU_DEFAULT_LINE_HEIGHT, false, false, 150}), nil,
#ifdef PC_PLAYER_CONTROLS
		MENUACTION_CTRLMETHOD,	"FET_STI", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC}, 320, 150, MENUALIGN_CENTER,
		MENUACTION_KEYBOARDCTRLS,"FEC_RED", {nil, SAVESLOT_NONE, MENUPAGE_KEYBOARD_CONTROLS}, 0, 0, MENUALIGN_CENTER,
#else
		MENUACTION_KEYBOARDCTRLS,"FEC_RED", {nil, SAVESLOT_NONE, MENUPAGE_KEYBOARD_CONTROLS}, 320, 150, MENUALIGN_CENTER,
#endif
#ifdef GAMEPAD_MENU
		MENUACTION_CHANGEMENU,	"FET_AGS", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_SETTINGS}, 0, 0, MENUALIGN_CENTER,
#endif
#ifdef DETECT_JOYSTICK_MENU
		MENUACTION_CHANGEMENU,	"FEC_JOD", {nil, SAVESLOT_NONE, MENUPAGE_DETECT_JOYSTICK}, 0, 0, MENUALIGN_CENTER,
#endif
		MENUACTION_CHANGEMENU,	"FEC_MOU", {nil, SAVESLOT_NONE, MENUPAGE_MOUSE_CONTROLS}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_RESTOREDEF,	"FET_DEF", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC}, 320, 0, MENUALIGN_CENTER,
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, 0}, 320, 0, MENUALIGN_CENTER,
   },
#endif

	// MENUPAGE_OPTIONS = 27
	{ "FET_OPT", MENUPAGE_NONE, nil, nil,
#ifdef TABBED_SETTINGS_MENU
		 MENUACTION_CHANGEMENU,		"FET_SET", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 320, 160, MENUALIGN_CENTER,
#else
#ifdef GTA_HANDHELD
		 MENUACTION_CHANGEMENU,		"FEO_CON", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_SETTINGS}, 320, 132, MENUALIGN_CENTER,
#else
		 MENUACTION_CHANGEMENU,		"FEO_CON", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC}, 320, 132, MENUALIGN_CENTER,
#endif
		 MENUACTION_LOADRADIO,		"FEO_AUD", {nil, SAVESLOT_NONE, MENUPAGE_SOUND_SETTINGS}, 0, 0, MENUALIGN_CENTER,
		 MENUACTION_CHANGEMENU,		"FEO_DIS", {nil, SAVESLOT_NONE, MENUPAGE_DISPLAY_SETTINGS}, 0, 0, MENUALIGN_CENTER,
#ifdef GRAPHICS_MENU_OPTIONS
		 MENUACTION_CHANGEMENU,		"FET_GFX", {nil, SAVESLOT_NONE, MENUPAGE_GRAPHICS_SETTINGS}, 0, 0, MENUALIGN_CENTER,
#endif
#endif
		 MENUACTION_CHANGEMENU,		"FEO_LAN", {nil, SAVESLOT_NONE, MENUPAGE_LANGUAGE_SETTINGS}, 0, 0, MENUALIGN_CENTER,
		 MENUACTION_PLAYERSETUP,	"FET_PS", {nil, SAVESLOT_NONE, MENUPAGE_SKIN_SELECT}, 0, 0, MENUALIGN_CENTER,
		 MENUACTION_GOBACK,			"FEDS_TB", {nil, SAVESLOT_NONE, 0}, 0, 0, MENUALIGN_CENTER,
   },

	// MENUPAGE_EXIT = 28
	{ "FET_QG", MENUPAGE_NONE, nil, nil,
		MENUACTION_LABEL,		"FEQ_SRE",	{nil, SAVESLOT_NONE, 0}, 0, 0, 0,
		MENUACTION_DONTCANCEL,	"FEM_NO",	{nil, SAVESLOT_NONE, MENUPAGE_NONE}, 320, 200, MENUALIGN_CENTER,
		MENUACTION_CANCELGAME,	"FEM_YES",	{nil, SAVESLOT_NONE, MENUPAGE_NONE}, 320, 225, MENUALIGN_CENTER,
   },

	// MENUPAGE_START_MENU = 29
	{ "FEM_MM", MENUPAGE_DISABLED, nil, nil,
		  MENUACTION_CHANGEMENU,	"FEP_STG",	{nil, SAVESLOT_NONE,	MENUPAGE_NEW_GAME}, 320, 170, MENUALIGN_CENTER,
		  MENUACTION_CHANGEMENU,	"FEP_OPT",	{nil, SAVESLOT_NONE,	MENUPAGE_OPTIONS}, 0, 0, MENUALIGN_CENTER,
		  MENUACTION_CHANGEMENU,	"FEP_QUI",	{nil, SAVESLOT_NONE,	MENUPAGE_EXIT}, 0, 0, MENUALIGN_CENTER,
   },

	// MENUPAGE_KEYBOARD_CONTROLS = 30
	{ "FET_STI", MENUPAGE_CONTROLLER_PC, nil, nil,
   },

	// MENUPAGE_MOUSE_CONTROLS = 31
	{ "FEC_MOU", MENUPAGE_CONTROLLER_PC, nil, nil,
		MENUACTION_MOUSESENS,	"FEC_MSH",	{nil, SAVESLOT_NONE, MENUPAGE_MOUSE_CONTROLS}, 40, 170, MENUALIGN_LEFT,
		MENUACTION_INVVERT,		"FEC_IVV",	{nil, SAVESLOT_NONE, MENUPAGE_MOUSE_CONTROLS}, 0, 0, MENUALIGN_LEFT,
#if !defined(GAMEPAD_MENU) && !defined(PAD_SETTINGS)
	   INVERT_PAD_SELECTOR
#endif
		MENUACTION_MOUSESTEER,	"FET_MST",	{nil, SAVESLOT_NONE, MENUPAGE_MOUSE_CONTROLS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_GOBACK,		"FEDS_TB",	{nil, SAVESLOT_NONE, 0}, 320, 0, MENUALIGN_CENTER,
		//MENUACTION_GOBACK,		"FEDS_TB",	{nil, SAVESLOT_NONE, 0}, 320, 260, MENUALIGN_CENTER, // original y
   },

	// MENUPAGE_PAUSE_MENU = 32
	{ "FET_PAU", MENUPAGE_DISABLED, nil, nil,
		MENUACTION_RESUME,		"FEP_RES",	{nil, SAVESLOT_NONE, 0}, 320, 120, MENUALIGN_CENTER,
		MENUACTION_CHANGEMENU,	"FEH_SGA",	{nil, SAVESLOT_NONE, MENUPAGE_NEW_GAME}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_CHANGEMENU,	"FEH_MAP",	{nil, SAVESLOT_NONE, MENUPAGE_MAP}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_CHANGEMENU,	"FEP_STA",	{nil, SAVESLOT_NONE, MENUPAGE_STATS}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_CHANGEMENU,	"FEH_BRI",	{nil, SAVESLOT_NONE, MENUPAGE_BRIEFS}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_CHANGEMENU,	"FET_OPT",	{nil, SAVESLOT_NONE, MENUPAGE_OPTIONS}, 0, 0, MENUALIGN_CENTER,
		MENUACTION_CHANGEMENU,	"FEP_QUI",	{nil, SAVESLOT_NONE, MENUPAGE_EXIT}, 0, 0, MENUALIGN_CENTER,
   },

	// MENUPAGE_NONE = 33
	{ "", 0, nil, nil, },

#ifdef GAMEPAD_MENU
#ifdef GTA_HANDHELD
	{ "FET_AGS", MENUPAGE_OPTIONS, new CCustomScreenLayout({40, 78, 25, true, true}), nil,
#else
#ifdef PAD_SETTINGS
	{ "FPD_LAY", MENUPAGE_PAD_SETUP, new CCustomScreenLayout({40, 78, 25, true, true}), nil,
#else
	{ "FET_AGS", MENUPAGE_CONTROLLER_PC, new CCustomScreenLayout({40, 78, 25, true, true}), nil,
#endif
#endif
		MENUACTION_CTRLCONFIG,		"FEC_CCF", { nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_SETTINGS }, 40, 76, MENUALIGN_LEFT,
		MENUACTION_CTRLDISPLAY,		"FEC_CDP", { nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_SETTINGS }, 0, 0, MENUALIGN_LEFT,
#ifndef PAD_SETTINGS
		INVERT_PAD_SELECTOR
		MENUACTION_CTRLVIBRATION,	"FEC_VIB", { nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_SETTINGS }, 0, 0, MENUALIGN_LEFT,
#endif
		SELECT_CONTROLLER_TYPE
		MENUACTION_GOBACK,		"FEDS_TB", { nil, SAVESLOT_NONE, MENUPAGE_NONE }, 0, 0, MENUALIGN_LEFT,
	},
#endif
#ifdef LEGACY_MENU_OPTIONS
	// MENUPAGE_DEBUG_MENU = 18
	{ "FED_DBG", MENUPAGE_NONE, nil, nil,
		MENUACTION_RELOADIDE,	"FED_RID", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, 0,
		MENUACTION_SETDBGFLAG,	"FED_DFL", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, 0,
		MENUACTION_SWITCHBIGWHITEDEBUGLIGHT,	"FED_DLS", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, 0,
		MENUACTION_COLLISIONPOLYS,	"FED_SCP", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, 0,
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, 0,
   },

	// MENUPAGE_CONTROLLER_PC_OLD1 = 36
	{ "FET_CTL", MENUPAGE_CONTROLLER_PC, nil, nil,
		MENUACTION_GETKEY,	"FEC_PLB", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD1}, 0, 0, 0,
		MENUACTION_GETKEY,	"FEC_CWL", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD1}, 0, 0, 0,
		MENUACTION_GETKEY,	"FEC_CWR", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD1}, 0, 0, 0,
		MENUACTION_GETKEY,	"FEC_LKT", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD1}, 0, 0, 0,
		MENUACTION_GETKEY,	"FEC_PJP", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD1}, 0, 0, 0,
		MENUACTION_GETKEY,	"FEC_PSP", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD1}, 0, 0, 0,
		MENUACTION_GETKEY,	"FEC_TLF", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD1}, 0, 0, 0,
		MENUACTION_GETKEY,	"FEC_TRG", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD1}, 0, 0, 0,
		MENUACTION_GETKEY,	"FEC_CCM", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD1}, 0, 0, 0,
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, 0,
   },

	// MENUPAGE_CONTROLLER_PC_OLD2 = 37
	{ "FET_CTL", MENUPAGE_CONTROLLER_PC, nil, nil,

	},

	// MENUPAGE_CONTROLLER_PC_OLD3 = 38
	{ "FET_CTL", MENUPAGE_CONTROLLER_PC, nil, nil,
		 MENUACTION_GETKEY,	"FEC_LUP", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD3}, 0, 0, 0,
		 MENUACTION_GETKEY,	"FEC_LDN", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD3}, 0, 0, 0,
		 MENUACTION_GETKEY,	"FEC_SMS", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD3}, 0, 0, 0,
		 MENUACTION_SHOWHEADBOB,	"FEC_GSL", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_PC_OLD3}, 0, 0, 0,
		 MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, 0,
   },

	// MENUPAGE_CONTROLLER_PC_OLD4 = 39
	{ "FET_CTL", MENUPAGE_CONTROLLER_PC, nil, nil,

	},

	// MENUPAGE_CONTROLLER_DEBUG = 40
	{ "FEC_DBG", MENUPAGE_CONTROLLER_PC, nil, nil,
		 MENUACTION_GETKEY,	"FEC_TGD",	{nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_DEBUG}, 0, 0, 0,
		 MENUACTION_GETKEY,	"FEC_TDO",	{nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_DEBUG}, 0, 0, 0,
		 MENUACTION_GETKEY,	"FEC_TSS",	{nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_DEBUG}, 0, 0, 0,
		 MENUACTION_GETKEY,	"FEC_SMS",	{nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_DEBUG}, 0, 0, 0,
		 MENUACTION_GOBACK,	"FEDS_TB",	{nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, 0,
   },
#endif

#ifdef TABBED_SETTINGS_MENU
	// MENUPAGE_GRAPHICS_SETTINGS
	{ "FET_SET", MENUPAGE_OPTIONS, GRAPHICS_LAYOUT, nil,
		MENUACTION_DRAWDIST,	"FEM_LOD", { nil, SAVESLOT_NONE, MENUPAGE_GRAPHICS_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		DENSITY_SLIDERS
		MULTISAMPLING_SELECTOR
		FXAA_TOGGLE
		TEXTUREFILTERING_SELECTOR
		PARTICLES_SELECTOR
		ISLAND_LOADING_SELECTOR
		DUALPASS_SELECTOR
#ifdef EXTENDED_COLOURFILTER
		COLOURFILTER_SELECTOR
#elif defined LEGACY_MENU_OPTIONS
		MENUACTION_TRAILS,		"FED_TRA", { nil, SAVESLOT_NONE, MENUPAGE_GRAPHICS_SETTINGS }, 0, 0, MENUALIGN_LEFT,
#endif
		// re3.cpp inserts here pipeline selectors if neo/neo.txd exists and EXTENDED_PIPELINES defined
		SETTINGS_FOOTER(MENUPAGE_GRAPHICS_SETTINGS)
	},

	// MENUPAGE_CAMERA_SETTINGS
	{ "FET_SET", MENUPAGE_OPTIONS, SETTINGS_LAYOUT, nil,
		CAMERA_STYLE_SELECTOR
		FREE_CAM_TOGGLE
#ifdef EXTENDED_COLOURFILTER
		MOTIONBLUR_TOGGLE
#endif
		CAMERA_EXTRAS
		LENS_SLIDERS
		CUTSCENE_BORDERS_TOGGLE
		SETTINGS_FOOTER(MENUPAGE_CAMERA_SETTINGS)
	},

	// MENUPAGE_ACCESSIBILITY_SETTINGS
	{ "FET_SET", MENUPAGE_OPTIONS, SETTINGS_LAYOUT, nil,
		MENUACTION_SUBTITLES,	"FED_SUB", { nil, SAVESLOT_NONE, MENUPAGE_ACCESSIBILITY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_HUD,			"FED_HUD", { nil, SAVESLOT_NONE, MENUPAGE_ACCESSIBILITY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_RADARMODE,	"FED_RDR", { nil, SAVESLOT_NONE, MENUPAGE_ACCESSIBILITY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_LEGENDS,		"MAP_LEG", { nil, SAVESLOT_NONE, MENUPAGE_ACCESSIBILITY_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		SETTINGS_FOOTER(MENUPAGE_ACCESSIBILITY_SETTINGS)
	},
#ifdef HDR_OUTPUT

	// MENUPAGE_HDR_SETTINGS
	{ "FET_HDR", MENUPAGE_DISPLAY_SETTINGS, new CCustomScreenLayout({40, 100, 25, true, true}), nil,
		MENUACTION_CFO_SELECT, "FEH_PEK", { new CCFOSelect(&CHDR::ms_nPeak, "Display", "HDRPeakBrightness", hdrPeaks, ARRAY_SIZE(hdrPeaks), false) }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CFO_SLIDER, "FEH_GBR", { new CCFOSlider(&CHDR::ms_fGameBrightness, "Display", "HDRGameBrightness", HDR_BRIGHTNESS_MIN, HDR_BRIGHTNESS_MAX) }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CFO_SLIDER, "FEH_MBR", { new CCFOSlider(&CHDR::ms_fMenuBrightness, "Display", "HDRMenuBrightness", HDR_BRIGHTNESS_MIN, HDR_BRIGHTNESS_MAX) }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CFO_DYNAMIC,	"FET_DEF", { new CCFODynamic(nil, nil, nil, nil, CHDR::ResetPage) }, 320, 300, MENUALIGN_CENTER,
		MENUACTION_GOBACK,		"FEDS_TB", { nil, SAVESLOT_NONE, MENUPAGE_NONE }, 320, 0, MENUALIGN_CENTER,
	},
#endif
#ifdef PAD_SETTINGS

	// MENUPAGE_PAD_SETUP
	{ "FPD_SET", MENUPAGE_CONTROLLER_PC, new CCustomScreenLayout({40, 100, 25, true, true}), nil,
#ifdef GAMEPAD_MENU
		MENUACTION_CHANGEMENU,	"FPD_LAY", {nil, SAVESLOT_NONE, MENUPAGE_CONTROLLER_SETTINGS}, 0, 0, MENUALIGN_LEFT,
#endif
		MENUACTION_CHANGEMENU,	"FPD_STK", {nil, SAVESLOT_NONE, MENUPAGE_PAD_STICKS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHANGEMENU,	"FPD_LOK", {nil, SAVESLOT_NONE, MENUPAGE_PAD_LOOK}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHANGEMENU,	"FPD_TRG", {nil, SAVESLOT_NONE, MENUPAGE_PAD_TRIGGERS}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHANGEMENU,	"FPD_TST", {nil, SAVESLOT_NONE, MENUPAGE_PAD_TEST}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CHANGEMENU,	"FPD_RST", {nil, SAVESLOT_NONE, MENUPAGE_PAD_RESET}, 0, 0, MENUALIGN_LEFT,
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, MENUALIGN_LEFT,
	},

	// MENUPAGE_PAD_STICKS
	{ "FPD_STK", MENUPAGE_PAD_SETUP, new CCustomScreenLayout({40, 82, 22, true, true}), nil,
		PAD_SLIDER("FEC_LDZ", &ControlsManager.m_lStickDeadzone, "LeftStickDeadzone", STICK_INNER_MIN, STICK_INNER_MAX)
		PAD_SLIDER("FPD_LOU", &CPadSettings::ms_fOuter[CPadSettings::LEFT], "LeftStickOuterDeadzone", STICK_OUTER_MIN, STICK_OUTER_MAX)
		PAD_SELECT("FPD_LCU", &CPadSettings::ms_nCurve[CPadSettings::LEFT], "LeftStickCurve", stickCurves)
		PAD_SLIDER("FEC_RDZ", &ControlsManager.m_rStickDeadzone, "RightStickDeadzone", STICK_INNER_MIN, STICK_INNER_MAX)
		PAD_SLIDER("FPD_ROU", &CPadSettings::ms_fOuter[CPadSettings::RIGHT], "RightStickOuterDeadzone", STICK_OUTER_MIN, STICK_OUTER_MAX)
		PAD_SELECT("FPD_RCU", &CPadSettings::ms_nCurve[CPadSettings::RIGHT], "RightStickCurve", stickCurves)
		PAD_SELECT("FPD_SHP", &CPadSettings::ms_nShape, "DeadzoneShape", stickShapes)
		PAD_SELECT("FPD_SWP", &CPadSettings::ms_bSwapSticks, "SwapSticks", off_on)
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, MENUALIGN_LEFT,
	},

	// MENUPAGE_PAD_LOOK
	{ "FPD_LOK", MENUPAGE_PAD_SETUP, new CCustomScreenLayout({40, 100, 25, true, true}), nil,
		PAD_SLIDER("FEC_LSX", &CPad::ms_fLookSensX, "LookSensitivityX", SENS_SETTING_MIN, SENS_SETTING_MAX)
		PAD_SLIDER("FEC_LSY", &CPad::ms_fLookSensY, "LookSensitivityY", SENS_SETTING_MIN, SENS_SETTING_MAX)
		AIM_SENS_SELECTORS
		INVERT_PAD_SELECTOR
		PAD_SELECT("FPD_IFL", &CPadSettings::ms_bInvertPitch, "InvertFlightPitch", off_on)
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, MENUALIGN_LEFT,
	},

	// MENUPAGE_PAD_TRIGGERS
	{ "FPD_TRG", MENUPAGE_PAD_SETUP, new CCustomScreenLayout({40, 100, 25, true, true}), nil,
		PAD_SLIDER("FPD_TDZ", &CPadSettings::ms_fTriggerStart, "TriggerDeadzone", TRIGGER_START_MIN, TRIGGER_START_MAX)
		PAD_SLIDER("FPD_TMX", &CPadSettings::ms_fTriggerFull, "TriggerMax", TRIGGER_FULL_MIN, TRIGGER_FULL_MAX)
		PAD_SELECT("FPD_TDG", &CPadSettings::ms_bDigitalTriggers, "DigitalTriggersOnFoot", off_on)
		PAD_SLIDER("FPD_TPT", &CPadSettings::ms_fTriggerPoint, "DigitalTriggerPoint", TRIGGER_POINT_MIN, TRIGGER_POINT_MAX)
#ifdef GAMEPAD_MENU
		MENUACTION_CTRLVIBRATION,	"FEC_VIB", { nil, SAVESLOT_NONE, MENUPAGE_PAD_TRIGGERS }, 0, 0, MENUALIGN_LEFT,
		MENUACTION_CFO_SLIDER, "FPD_VST", { new CCFOSlider(&CPadSettings::ms_fVibration, "Controller", "VibrationIntensity", 0.0f, 1.0f, VibrationAfterChange) }, 0, 0, MENUALIGN_LEFT,
#ifdef BUTTON_ICONS
		PAD_SELECT("FPD_PRM", &CPadSettings::ms_nPrompts, "ButtonPrompts", buttonPrompts)
#endif
#endif
		BUTTONICONS_SELECTOR
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, MENUALIGN_LEFT,
	},

	// MENUPAGE_PAD_TEST, see CPadTester
	{ "FPD_TSH", MENUPAGE_PAD_SETUP, nil, nil, },

	// MENUPAGE_PAD_RESET
	{ "FPD_RSH", MENUPAGE_PAD_SETUP, nil, nil,
		MENUACTION_LABEL,		"FPD_RSQ", {nil, SAVESLOT_NONE, 0}, 0, 0, 0,
		MENUACTION_CFO_DYNAMIC,	"FEM_YES", { new CCFODynamic(nil, nil, nil, nil, CSettingsMenu::ResetPad) }, 320, 220, MENUALIGN_CENTER,
		MENUACTION_GOBACK,		"FEM_NO", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 320, 245, MENUALIGN_CENTER,
	},
#endif
#ifdef MODERN_AIMING

	// MENUPAGE_AIMING
	{ "FPA_SET", MENUPAGE_CONTROLLER_PC, new CCustomScreenLayout({40, 82, 22, true, true}), nil,
		AIM_SELECT("FPA_MOD", &CAiming::ms_nMode, "AimMode", aimModes)
		AIM_SELECT("FPA_DRV", &CSAControls::ms_bFreeAimDriveBy, "FreeAimDriveBy", off_on)
		AIM_SELECT("FPA_SWT", &CAiming::ms_bSmartSwitching, "SmartTargetSwitching", off_on)
		AIM_SELECT("FPA_FRC", &CAiming::ms_bFriction, "AimFriction", off_on)
		MENUACTION_CFO_SLIDER, "FPA_FRS", { new CCFOSlider(&CAiming::ms_fFrictionStrength, "Aiming", "AimFrictionStrength", 0.0f, 1.0f) }, 0, 0, MENUALIGN_LEFT,
		AIM_SELECT("FPA_FRF", &CAiming::ms_bFrictionInFreeMode, "AimFrictionFullFreeAim", off_on)
		AIM_SENS_SELECTORS
		AIM_SELECT("FPA_BLM", &CAiming::ms_bBloom, "DynamicCrosshairBloom", off_on)
		AIM_SELECT("FPA_HIT", &CAiming::ms_bHitmarkers, "Hitmarkers", off_on)
		AIM_SELECT("FPA_HSN", &CAiming::ms_bHitmarkerSound, "HitmarkerSound", off_on)
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 0, 0, MENUALIGN_LEFT,
	},
#endif
#elif defined GRAPHICS_MENU_OPTIONS
	// MENUPAGE_GRAPHICS_SETTINGS
	{ "FET_GFX", MENUPAGE_OPTIONS, new CCustomScreenLayout({40, 78, 25, true, true}), GraphicsGoBack,

#ifndef GTA_HANDHELD
		MENUACTION_SCREENRES,	"FED_RES", { nil, SAVESLOT_NONE, MENUPAGE_GRAPHICS_SETTINGS }, 0, 0, MENUALIGN_LEFT,
#endif
		MENUACTION_WIDESCREEN,	"FED_WIS", { nil, SAVESLOT_NONE, MENUPAGE_GRAPHICS_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		VIDEOMODE_SELECTOR
#ifdef LEGACY_MENU_OPTIONS
		MENUACTION_FRAMESYNC,	"FEM_VSC", {nil, SAVESLOT_NONE, MENUPAGE_GRAPHICS_SETTINGS}, 0, 0, MENUALIGN_LEFT,
#endif
		MENUACTION_FRAMELIMIT,	"FEM_FRM", { nil, SAVESLOT_NONE, MENUPAGE_GRAPHICS_SETTINGS }, 0, 0, MENUALIGN_LEFT,
		MULTISAMPLING_SELECTOR
		ISLAND_LOADING_SELECTOR
		DUALPASS_SELECTOR
#ifdef EXTENDED_COLOURFILTER
		POSTFX_SELECTORS
#elif defined LEGACY_MENU_OPTIONS
		MENUACTION_TRAILS,		"FED_TRA", { nil, SAVESLOT_NONE, MENUPAGE_GRAPHICS_SETTINGS }, 0, 0, MENUALIGN_LEFT,
#endif
		// re3.cpp inserts here pipeline selectors if neo/neo.txd exists and EXTENDED_PIPELINES defined
		MENUACTION_CFO_DYNAMIC,	"FET_DEF", { new CCFODynamic(nil, nil, nil, nil, RestoreDefGraphics) }, 320, 0, MENUALIGN_CENTER,
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 320, 0, MENUALIGN_CENTER,
	},
#endif

#ifdef DETECT_JOYSTICK_MENU
	// MENUPAGE_DETECT_JOYSTICK
	{ "FEC_JOD", MENUPAGE_CONTROLLER_PC, new CCustomScreenLayout({0, 0, 0, false, false, 30}), DetectJoystickGoBack,
		MENUACTION_LABEL,	"FEC_JPR", { nil, SAVESLOT_NONE, MENUPAGE_NONE }, 0, 0, 0,
		MENUACTION_CFO_DYNAMIC,	"FEC_JDE", { new CCFODynamic(nil, nil, nil, DetectJoystickDraw, nil) }, 80, 200, MENUALIGN_LEFT,
		MENUACTION_GOBACK,		"FEDS_TB", {nil, SAVESLOT_NONE, MENUPAGE_NONE}, 320, 225, MENUALIGN_CENTER,
	},
#endif

		
#ifdef MISSION_REPLAY
	// MENUPAGE_MISSION_RETRY = 57 on mobile

	{ "M_FAIL", MENUPAGE_DISABLED, nil, nil,
		MENUACTION_LABEL,			"FESZ_RM",  { nil, SAVESLOT_NONE, MENUPAGE_NONE }, 0, 0, 0,
		MENUACTION_CHANGEMENU,		"FEM_YES",  { nil, SAVESLOT_NONE, MENUPAGE_LOADING_IN_PROGRESS }, 320, 200, MENUALIGN_CENTER,
		MENUACTION_REJECT_RETRY,	"FEM_NO",   { nil, SAVESLOT_NONE, MENUPAGE_NONE }, 320, 225, MENUALIGN_CENTER,
	},
#endif

	// MENUPAGE_OUTRO = 34
	{ "", 0, nil, nil, },
};

#endif
#endif
