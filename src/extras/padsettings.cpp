#include "common.h"

#include "padsettings.h"

#ifdef PAD_SETTINGS

#include "ControllerConfig.h"
#include "Font.h"
#include "Frontend.h"
#include "PlayerInfo.h"
#include "World.h"
#include "sdlgamepad.h"

#define PRECISION_EXPONENT 1.8f
#define AGGRESSIVE_EXPONENT 0.6f
#define MIN_RANGE 0.05f		// between the two ends, so nobody can get a stick or trigger that does nothing
#define HYBRID_AXIS 0.5f	// how much of the dead zone the smaller axis gets when the other one is all the way out

float CPadSettings::ms_fOuter[2] = { STICK_OUTER_MAX, STICK_OUTER_MAX };
int8 CPadSettings::ms_nShape = SHAPE_RADIAL;
int8 CPadSettings::ms_nCurve[2] = { CURVE_LINEAR, CURVE_LINEAR };
bool CPadSettings::ms_bSwapSticks = false;
bool CPadSettings::ms_bInvertPitch = false;
float CPadSettings::ms_fTriggerStart = TRIGGER_START_DEFAULT;
float CPadSettings::ms_fTriggerFull = TRIGGER_FULL_MAX;
bool CPadSettings::ms_bDigitalTriggers = false;
float CPadSettings::ms_fTriggerPoint = TRIGGER_POINT_DEFAULT;
float CPadSettings::ms_fVibration = 1.0f;
int8 CPadSettings::ms_nPrompts = PROMPTS_AUTO;
float CPadSettings::ms_fAimSens = AIM_SENS_DEFAULT;
bool CPadSettings::ms_bAimSensMouse = false;
CPadSettings::Input CPadSettings::ms_input;
CControllerState CPadSettings::ms_buttons;

// From 0.0 at the inner edge to 1.0 at the outer one
static float
Rescale(float value, float inner, float outer)
{
	return Clamp((value - inner) / Max(outer - inner, MIN_RANGE), 0.0f, 1.0f);
}

static float
ApplyCurve(float value, int8 curve)
{
	switch (curve) {
	case CPadSettings::CURVE_PRECISION: return Pow(value, PRECISION_EXPONENT);
	case CPadSettings::CURVE_AGGRESSIVE: return Pow(value, AGGRESSIVE_EXPONENT);
	default: return value;
	}
}

float
CPadSettings::GetInner(int32 stick)
{
	return stick == LEFT ? ControlsManager.m_lStickDeadzone : ControlsManager.m_rStickDeadzone;
}

void
CPadSettings::ProcessStick(int32 stick, float &x, float &y)
{
	float inner = GetInner(stick);
	float outer = ms_fOuter[stick];
	int8 curve = ms_nCurve[stick];

	if (ms_nShape == SHAPE_AXIAL) {
		float outX = ApplyCurve(Rescale(Abs(x), inner, outer), curve);
		float outY = ApplyCurve(Rescale(Abs(y), inner, outer), curve);
		x = x < 0.0f ? -outX : outX;
		y = y < 0.0f ? -outY : outY;
		return;
	}

	float amount = Sqrt(SQR(x) + SQR(y));
	if (amount <= inner || amount <= 0.0f) {
		x = y = 0.0f;
		return;
	}

	float out = Rescale(amount, inner, outer);
	float dirX = x / amount;
	float dirY = y / amount;
	if (ms_nShape == SHAPE_HYBRID) {
		// The further one axis is out, the more the other one has to move
		float deadX = inner * HYBRID_AXIS * Abs(dirY);
		float deadY = inner * HYBRID_AXIS * Abs(dirX);
		float newX = Rescale(Abs(dirX), deadX, 1.0f);
		float newY = Rescale(Abs(dirY), deadY, 1.0f);
		float length = Sqrt(SQR(newX) + SQR(newY));
		dirX = dirX < 0.0f ? -newX / length : newX / length;
		dirY = dirY < 0.0f ? -newY / length : newY / length;
	}
	out = ApplyCurve(out, curve);
	x = dirX * out;
	y = dirY * out;
}

float
CPadSettings::ProcessTrigger(float value)
{
	return Rescale(value, ms_fTriggerStart, ms_fTriggerFull);
}

bool
CPadSettings::GetDefault(const void *setting, float &value)
{
	if (setting == &ControlsManager.m_lStickDeadzone || setting == &ControlsManager.m_rStickDeadzone)
		value = STICK_INNER_DEFAULT;
	else if (setting == &ms_fOuter[LEFT] || setting == &ms_fOuter[RIGHT])
		value = STICK_OUTER_MAX;
	else if (setting == &ms_nShape || setting == &ms_nCurve[LEFT] || setting == &ms_nCurve[RIGHT] || setting == &ms_bSwapSticks ||
	         setting == &ms_bInvertPitch || setting == &ms_bDigitalTriggers || setting == &ms_nPrompts || setting == &ms_bAimSensMouse ||
	         setting == &CPad::bInvertLook4Pad || setting == &CPad::bInvertLookX4Pad)
		value = 0.0f;
	else if (setting == &ms_fTriggerStart)
		value = TRIGGER_START_DEFAULT;
	else if (setting == &ms_fTriggerFull)
		value = TRIGGER_FULL_MAX;
	else if (setting == &ms_fTriggerPoint)
		value = TRIGGER_POINT_DEFAULT;
	else if (setting == &ms_fVibration || setting == &CPad::ms_fLookSensX || setting == &CPad::ms_fLookSensY)
		value = 1.0f;
	else if (setting == &ms_fAimSens)
		value = AIM_SENS_DEFAULT;
	else
		return false;
	return true;
}

float
CPadSettings::GetAimScale(void)
{
	// The button does something else in vehicles
	return CPad::GetPad(0)->GetTarget() && !FindPlayerVehicle() ? ms_fAimSens : 1.0f;
}

float
CPadSettings::GetMouseAimScale(void)
{
	return ms_bAimSensMouse ? GetAimScale() : 1.0f;
}

#if defined(BUTTON_ICONS) && defined(GAMEPAD_MENU)
static int8 loadedPrompts = -1;

static int8
GetPromptsOfType(void)
{
	switch (FrontEndMenuManager.m_PrefsControllerType) {
	case CMenuManager::CONTROLLER_DUALSHOCK2:
	case CMenuManager::CONTROLLER_DUALSHOCK3:
	case CMenuManager::CONTROLLER_DUALSHOCK4:
		return CPadSettings::PROMPTS_PLAYSTATION;
	case CMenuManager::CONTROLLER_NINTENDO_SWITCH:
		return CPadSettings::PROMPTS_NINTENDO;
	}
	return CPadSettings::PROMPTS_XBOX;
}

int8
CPadSettings::GetPrompts(void)
{
	if (ms_nPrompts != PROMPTS_AUTO)
		return ms_nPrompts;

#ifdef SDL3_GAMEPAD
	switch (CSdlGamepad::GetMaker(0)) {
	case CSdlGamepad::MAKER_XBOX: return PROMPTS_XBOX;
	case CSdlGamepad::MAKER_PLAYSTATION: return PROMPTS_PLAYSTATION;
	case CSdlGamepad::MAKER_NINTENDO: return PROMPTS_NINTENDO;
	}
#endif
	return GetPromptsOfType();
}

void
CPadSettings::LoadPrompts(void)
{
	loadedPrompts = GetPrompts();
	switch (loadedPrompts) {
	case PROMPTS_PLAYSTATION:
		CFont::LoadButtons("MODELS/PS3BTNS.TXD");
		break;
	case PROMPTS_NINTENDO:
		CFont::LoadButtons("MODELS/NSWBTNS.TXD");
		break;
	default:
		CFont::LoadButtons("MODELS/X360BTNS.TXD");
		break;
	}
}

void
CPadSettings::UpdatePrompts(void)
{
	if (loadedPrompts != -1 && loadedPrompts != GetPrompts())
		LoadPrompts();
}

// The controller type picked them before. Somebody who changed it wants to keep them.
void
CPadSettings::PromptsNotSaved(void)
{
	int8 prompts = GetPromptsOfType();
	if (prompts != PROMPTS_XBOX)
		ms_nPrompts = prompts;
}
#endif

#endif
