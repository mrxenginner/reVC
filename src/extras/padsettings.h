#pragma once

#ifdef PAD_SETTINGS

#include "Pad.h"

// Dead zones, range and curves of the sticks, triggers, vibration and button prompts.
// Every build gives its raw axes to CPad::ApplySticks and CPad::ApplyTriggers, and those use the functions in here.
// So nothing behind them in the game needs a dead zone of its own. The settings are in [Controller] of reVC.ini.

#define STICK_INNER_MIN 0.0f
#define STICK_INNER_MAX 0.5f
#define STICK_INNER_DEFAULT 0.2f
#define STICK_OUTER_MIN 0.5f
#define STICK_OUTER_MAX 1.0f
#define TRIGGER_START_MIN 0.0f
#define TRIGGER_START_MAX 0.5f
#define TRIGGER_START_DEFAULT 0.12f	// 30 of 255 as before
#define TRIGGER_FULL_MIN 0.5f
#define TRIGGER_FULL_MAX 1.0f
#define TRIGGER_POINT_MIN 0.05f
#define TRIGGER_POINT_MAX 0.95f
#define TRIGGER_POINT_DEFAULT 0.5f
#define AIM_SENS_MIN 0.1f
#define AIM_SENS_MAX 1.5f
#define AIM_SENS_DEFAULT 0.65f

class CPadSettings
{
public:
	enum {
		LEFT,
		RIGHT
	};
	enum {
		SHAPE_RADIAL,	// one circle. Starts from nothing at its edge, so slow circles stay round.
		SHAPE_AXIAL,	// every axis on its own
		SHAPE_HYBRID,	// circle, and straight directions are easier to hold
		NUM_SHAPES
	};
	enum {
		CURVE_LINEAR,
		CURVE_PRECISION,
		CURVE_AGGRESSIVE,
		NUM_CURVES
	};
	enum {
		PROMPTS_AUTO,
		PROMPTS_XBOX,
		PROMPTS_PLAYSTATION,
		PROMPTS_NINTENDO,
		NUM_PROMPTS
	};

	// What the controller said last, and what the game got. For the test screen.
	struct Input {
		float rawX[2], rawY[2];		// positive is right/down
		float outX[2], outY[2];
		float rawTrigger[2], outTrigger[2];
	};

	// The inner dead zones are ControlsManager.m_lStickDeadzone and m_rStickDeadzone
	static float ms_fOuter[2];
	static int8 ms_nShape;
	static int8 ms_nCurve[2];
	static bool ms_bSwapSticks;
	static bool ms_bInvertPitch;	// of helicopters, planes and boats
	static float ms_fTriggerStart;
	static float ms_fTriggerFull;
	static bool ms_bDigitalTriggers;
	static float ms_fTriggerPoint;
	static float ms_fVibration;
	static int8 ms_nPrompts;
	static float ms_fAimSens;	// while the target button is held
	static bool ms_bAimSensMouse;

	static Input ms_input;
	static CControllerState ms_buttons;	// pad 0, before the setups or the menu change it

	static float GetInner(int32 stick);
	static void ProcessStick(int32 stick, float &x, float &y);
	static float ProcessTrigger(float value);
	static bool GetDefault(const void *setting, float &value);

	static float GetAimScale(void);		// 1.0 if the player isn't aiming
	static float GetMouseAimScale(void);

#if defined(BUTTON_ICONS) && defined(GAMEPAD_MENU)
	static int8 GetPrompts(void);		// never auto
	static void LoadPrompts(void);
	static void UpdatePrompts(void);	// for a controller that was just connected
	static void PromptsNotSaved(void);	// older reVC.ini
#endif
};

#endif
