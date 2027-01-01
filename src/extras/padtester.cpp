#define FORCE_PC_SCALING // same as Frontend.cpp
#include "common.h"

#include "padsettings.h"
#include "padtester.h"

#ifdef PAD_SETTINGS

#include "ControllerConfig.h"
#include "DMAudio.h"
#include "Font.h"
#include "Frontend.h"
#include "Sprite2d.h"
#include "Timer.h"

#define MENU_X_LEFT_ALIGNED(x) SCALE_AND_CENTER_X(x)
#define MENU_X(x) SCREEN_SCALE_X(x)
#define MENU_Y(y) SCREEN_SCALE_Y(y)

#define HOLD_TIME 1000		// ms, for leaving and for the trace
#define ECHO_TIME 500		// ms, how long a button stays lit after it was released
#define CIRCLE_PARTS 40
#define TRACE_PARTS 72		// 5 degrees each

static const CRGBA PLATE_COLOR(20, 20, 20, 170);
static const CRGBA GRID_COLOR(150, 150, 150, 70);
static const CRGBA INNER_COLOR(255, 150, 225, 150);
static const CRGBA OUTER_COLOR(97, 194, 247, 220);
static const CRGBA RAW_COLOR(255, 190, 60, 255);
static const CRGBA OUT_COLOR(90, 230, 120, 255);
static const CRGBA TRACE_COLOR(255, 190, 60, 130);
static const CRGBA WHITE_COLOR(255, 255, 255, 255);
static const CRGBA DIM_COLOR(150, 150, 150, 255);
static const CRGBA NAME_COLOR(255, 150, 225, 255);

struct TestButton
{
	int16 CControllerState::*button;
	const char *xbox, *playStation, *nintendo;
};

static const TestButton aButtons[] = {
	{ &CControllerState::Cross, "A", "CROSS", "B" },
	{ &CControllerState::Circle, "B", "CIRCLE", "A" },
	{ &CControllerState::Square, "X", "SQUARE", "Y" },
	{ &CControllerState::Triangle, "Y", "TRIANGLE", "X" },
	{ &CControllerState::LeftShoulder1, "LB", "L1", "L" },
	{ &CControllerState::RightShoulder1, "RB", "R1", "R" },
	{ &CControllerState::LeftShoulder2, "LT", "L2", "ZL" },
	{ &CControllerState::RightShoulder2, "RT", "R2", "ZR" },
	{ &CControllerState::DPadUp, "UP", "UP", "UP" },
	{ &CControllerState::DPadDown, "DOWN", "DOWN", "DOWN" },
	{ &CControllerState::DPadLeft, "LEFT", "LEFT", "LEFT" },
	{ &CControllerState::DPadRight, "RIGHT", "RIGHT", "RIGHT" },
	{ &CControllerState::LeftShock, "LS", "L3", "LS" },
	{ &CControllerState::RightShock, "RS", "R3", "RS" },
	{ &CControllerState::Select, "VIEW", "SELECT", "MINUS" },
	{ &CControllerState::Start, "MENU", "START", "PLUS" },
};
#define NUM_BUTTONS ((int32)ARRAY_SIZE(aButtons))

// True once, after it was held for HOLD_TIME
struct HoldTimer
{
	bool released, done;
	uint32 start;
	float progress;

	void Reset(void) { released = done = false; progress = 0.0f; }
	bool Update(bool down) {
		uint32 time = CTimer::GetTimeInMillisecondsPauseMode();
		if (!down) {
			released = true;
			done = false;
			start = time;
			progress = 0.0f;
			return false;
		}
		// It was pressed for something else before this page came
		if (!released || done)
			return false;
		progress = Min((time - start) / (float)HOLD_TIME, 1.0f);
		done = progress >= 1.0f;
		return done;
	}
};

static HoldTimer exitHold;
static HoldTimer traceHold;
static bool wasDown[ARRAY_SIZE(aButtons)];
static uint32 lastDown[ARRAY_SIZE(aButtons)];
static int32 lastPressed = -1;
static bool showTrace;
static float aTrace[2][TRACE_PARTS];

static int8
GetPrompts(void)
{
#if defined(BUTTON_ICONS) && defined(GAMEPAD_MENU)
	return CPadSettings::GetPrompts();
#else
	return CPadSettings::PROMPTS_XBOX;
#endif
}

static const char*
GetButtonName(int32 button)
{
	switch (GetPrompts()) {
	case CPadSettings::PROMPTS_PLAYSTATION: return aButtons[button].playStation;
	case CPadSettings::PROMPTS_NINTENDO: return aButtons[button].nintendo;
	}
	return aButtons[button].xbox;
}

void
CPadTester::Open(void)
{
	exitHold.Reset();
	traceHold.Reset();
	lastPressed = -1;
	memset(lastDown, 0, sizeof(lastDown));
	memset(aTrace, 0, sizeof(aTrace));
	const CControllerState &state = CPadSettings::ms_buttons;
	for (int32 i = 0; i < NUM_BUTTONS; i++)
		wasDown[i] = state.*aButtons[i].button != 0;
}

bool
CPadTester::Process(void)
{
	CPad *pad = CPad::GetPad(0);
	const CControllerState &state = CPadSettings::ms_buttons;
	uint32 time = CTimer::GetTimeInMillisecondsPauseMode();

	for (int32 i = 0; i < NUM_BUTTONS; i++) {
		bool down = state.*aButtons[i].button != 0;
		if (down && !wasDown[i])
			lastPressed = i;
		if (down && (!wasDown[i] || lastDown[i]))
			lastDown[i] = time;
		wasDown[i] = down;
	}

	if (traceHold.Update(state.Triangle != 0) || pad->GetCharJustDown('T')) {
		showTrace = !showTrace;
		memset(aTrace, 0, sizeof(aTrace));
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
	}
	if (showTrace) {
		const CPadSettings::Input &input = CPadSettings::ms_input;
		for (int32 i = 0; i < 2; i++) {
			float amount = Sqrt(SQR(input.rawX[i]) + SQR(input.rawY[i]));
			if (amount < 0.3f)
				continue;
			float angle = Atan2(input.rawY[i], input.rawX[i]);
			int32 part = (int32)((angle / TWOPI + 1.0f) * TRACE_PARTS + 0.5f) % TRACE_PARTS;
			aTrace[i][part] = Max(aTrace[i][part], amount);
		}
	}

	return !exitHold.Update(state.Circle || state.Start) && !pad->GetEscapeJustDown();
}

// ---- Drawing

static CRGBA
Fade(const CRGBA &color, int32 alpha)
{
	return CRGBA(color.r, color.g, color.b, color.a * alpha / 255);
}

static void
DrawLine(float x1, float y1, float x2, float y2, float width, const CRGBA &color)
{
	float x = x2 - x1;
	float y = y2 - y1;
	float length = Sqrt(SQR(x) + SQR(y));
	if (length < 0.01f)
		return;
	x *= width * 0.5f / length;
	y *= width * 0.5f / length;
	CSprite2d::Draw2DPolygon(x1 - y, y1 + x, x2 - y, y2 + x, x1 + y, y1 - x, x2 + y, y2 - x, color);
}

static void
DrawRing(float x, float y, float inside, float outside, const CRGBA &color)
{
	float lastSin = 0.0f;
	float lastCos = 1.0f;
	for (int32 i = 1; i <= CIRCLE_PARTS; i++) {
		float s = Sin(TWOPI * i / CIRCLE_PARTS);
		float c = Cos(TWOPI * i / CIRCLE_PARTS);
		CSprite2d::Draw2DPolygon(x + lastCos * outside, y + lastSin * outside, x + c * outside, y + s * outside,
			x + lastCos * inside, y + lastSin * inside, x + c * inside, y + s * inside, color);
		lastSin = s;
		lastCos = c;
	}
}

// What a zone looks like with the chosen shape
static void
DrawZone(float x, float y, float size, float width, const CRGBA &color)
{
	if (CPadSettings::ms_nShape != CPadSettings::SHAPE_AXIAL) {
		DrawRing(x, y, Max(size - width, 0.0f), size, color);
		return;
	}
	DrawLine(x - size, y - size, x + size, y - size, width, color);
	DrawLine(x - size, y + size, x + size, y + size, width, color);
	DrawLine(x - size, y - size, x - size, y + size, width, color);
	DrawLine(x + size, y - size, x + size, y + size, width, color);
}

static void
DrawStick(int32 stick, float x, float y, float radius, int32 alpha)
{
	const CPadSettings::Input &input = CPadSettings::ms_input;
	float width = Max(radius / 45.0f, 1.0f);

	DrawRing(x, y, 0.0f, radius * 1.08f, Fade(PLATE_COLOR, alpha));
	DrawLine(x - radius, y, x + radius, y, width, Fade(GRID_COLOR, alpha));
	DrawLine(x, y - radius, x, y + radius, width, Fade(GRID_COLOR, alpha));
	DrawRing(x, y, radius - width, radius, Fade(GRID_COLOR, alpha));
	DrawZone(x, y, CPadSettings::GetInner(stick) * radius, width * 1.5f, Fade(INNER_COLOR, alpha));
	DrawZone(x, y, CPadSettings::ms_fOuter[stick] * radius, width * 1.5f, Fade(OUTER_COLOR, alpha));

	// The dot of the game is bigger and behind, so both can be seen in the same place
	float dot = Max(radius * 0.05f, 2.0f);
	DrawLine(x, y, x + input.outX[stick] * radius, y + input.outY[stick] * radius, width, Fade(OUT_COLOR, alpha / 2));
	DrawRing(x + input.outX[stick] * radius, y + input.outY[stick] * radius, 0.0f, dot * 1.6f, Fade(OUT_COLOR, alpha));
	DrawRing(x + input.rawX[stick] * radius, y + input.rawY[stick] * radius, 0.0f, dot, Fade(RAW_COLOR, alpha));
}

static void
DrawTrace(int32 stick, float x, float y, float radius, int32 alpha)
{
	for (int32 i = 0; i < TRACE_PARTS; i++) {
		float amount = aTrace[stick][i];
		float next = aTrace[stick][(i + 1) % TRACE_PARTS];
		if (amount == 0.0f)
			continue;
		if (next == 0.0f)
			next = amount;
		float from = TWOPI * i / TRACE_PARTS;
		float to = TWOPI * (i + 1) / TRACE_PARTS;
		DrawLine(x + Cos(from) * amount * radius, y + Sin(from) * amount * radius,
			x + Cos(to) * next * radius, y + Sin(to) * next * radius, Max(radius / 25.0f, 2.0f), Fade(TRACE_COLOR, alpha));
	}
}

static void
Print(float x, float y, float scale, const char *text, const CRGBA &color, int32 alpha, bool centre)
{
	static wchar unicodeText[128];
	CFont::SetBackgroundOff();
	CFont::SetPropOn();
	CFont::SetRightJustifyOff();
	CFont::SetJustifyOff();
	if (centre)
		CFont::SetCentreOn();
	else
		CFont::SetCentreOff();
	CFont::SetCentreSize(SCREEN_WIDTH);
	CFont::SetWrapx(SCREEN_WIDTH);
	CFont::SetRightJustifyWrap(0.0f);
	CFont::SetFontStyle(FONT_LOCALE(FONT_STANDARD));
	CFont::SetScale(MENU_X(SMALLTEXT_X_SCALE * scale), MENU_Y(SMALLTEXT_Y_SCALE * scale));
	CFont::SetDropShadowPosition(1);
	CFont::SetDropColor(CRGBA(0, 0, 0, alpha));
	CFont::SetColor(Fade(color, alpha));
	AsciiToUnicode(text, unicodeText);
	CFont::PrintString(MENU_X_LEFT_ALIGNED(x), MENU_Y(y), unicodeText);
}

static void
DrawStickNumbers(int32 stick, float x, float y, int32 alpha)
{
	const CPadSettings::Input &input = CPadSettings::ms_input;
	char text[64];

	// Up is positive here, as on any other tester
	sprintf(text, "RAW  X %+.2f  Y %+.2f  MAG %.2f", input.rawX[stick], -input.rawY[stick], Sqrt(SQR(input.rawX[stick]) + SQR(input.rawY[stick])));
	Print(x, y, 1.0f, text, RAW_COLOR, alpha, true);
	sprintf(text, "OUT  X %+.2f  Y %+.2f  MAG %.2f", input.outX[stick], -input.outY[stick], Sqrt(SQR(input.outX[stick]) + SQR(input.outY[stick])));
	Print(x, y + 13.0f, 1.0f, text, OUT_COLOR, alpha, true);

	if (!showTrace)
		return;
	float lowest = 2.0f;
	float highest = 0.0f;
	int32 reached = 0;
	for (int32 i = 0; i < TRACE_PARTS; i++) {
		if (aTrace[stick][i] == 0.0f)
			continue;
		reached++;
		lowest = Min(lowest, aTrace[stick][i]);
		highest = Max(highest, aTrace[stick][i]);
	}
	if (reached < TRACE_PARTS * 9 / 10)
		sprintf(text, "TRACE  Turn it: %d percent done", reached * 100 / TRACE_PARTS);
	else
		sprintf(text, "TRACE  Reaches %d to %d percent", (int32)(lowest * 100.0f + 0.5f), (int32)(highest * 100.0f + 0.5f));
	Print(x, y + 26.0f, 0.9f, text, WHITE_COLOR, alpha, true);
}

static void
DrawTrigger(int32 trigger, float x, float top, float bottom, int32 alpha)
{
	const CPadSettings::Input &input = CPadSettings::ms_input;
	char text[16];
	float middle = MENU_X_LEFT_ALIGNED(x);
	float half = MENU_X(8.0f);
	float gap = MENU_X(1.5f);
	float height = MENU_Y(bottom - top);
	float base = MENU_Y(bottom);

	CSprite2d::DrawRect(CRect(middle - half - gap, MENU_Y(top) - gap, middle + half + gap, base + gap), Fade(PLATE_COLOR, alpha));
	CSprite2d::DrawRect(CRect(middle - half, base - height * input.rawTrigger[trigger], middle - gap * 0.5f, base), Fade(RAW_COLOR, alpha));
	CSprite2d::DrawRect(CRect(middle + gap * 0.5f, base - height * input.outTrigger[trigger], middle + half, base), Fade(OUT_COLOR, alpha));

	#define MARK(at, color) DrawLine(middle - half - gap * 2.0f, base - height * (at), middle + half + gap * 2.0f, base - height * (at), gap, Fade(color, alpha))
	MARK(CPadSettings::ms_fTriggerStart, INNER_COLOR);
	MARK(CPadSettings::ms_fTriggerFull, OUTER_COLOR);
	if (CPadSettings::ms_bDigitalTriggers)
		MARK(CPadSettings::ms_fTriggerPoint, WHITE_COLOR);
	#undef MARK

	Print(x, top - 16.0f, 1.0f, GetButtonName(trigger == CPadSettings::LEFT ? 6 : 7), NAME_COLOR, alpha, true);
	sprintf(text, "%.2f", input.rawTrigger[trigger]);
	Print(x, bottom + 4.0f, 0.9f, text, RAW_COLOR, alpha, true);
	sprintf(text, "%.2f", input.outTrigger[trigger]);
	Print(x, bottom + 15.0f, 0.9f, text, OUT_COLOR, alpha, true);
}

static void
DrawButtons(float top, int32 alpha)
{
	const int32 perRow = NUM_BUTTONS / 2;
	uint32 time = CTimer::GetTimeInMillisecondsPauseMode();

	for (int32 i = 0; i < NUM_BUTTONS; i++) {
		float x = 320.0f + (i % perRow - (perRow - 1) * 0.5f) * 70.0f;
		float y = top + i / perRow * 17.0f;
		float light = wasDown[i] ? 1.0f : 0.0f;
		if (!wasDown[i] && lastDown[i] && time - lastDown[i] < ECHO_TIME)
			light = 1.0f - (time - lastDown[i]) / (float)ECHO_TIME;

		CRect rect(MENU_X_LEFT_ALIGNED(x - 33.0f), MENU_Y(y), MENU_X_LEFT_ALIGNED(x + 33.0f), MENU_Y(y + 14.0f));
		CSprite2d::DrawRect(rect, Fade(PLATE_COLOR, alpha));
		if (light > 0.0f)
			CSprite2d::DrawRect(rect, CRGBA(25, 130, 70, (uint8)(alpha * light)));
		Print(x, y + 1.0f, 0.9f, GetButtonName(i), light > 0.0f ? WHITE_COLOR : DIM_COLOR, alpha, true);
	}
}

static void
DrawHold(float x, float y, const char *text, const HoldTimer &hold, int32 alpha)
{
	CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(x - 120.0f), MENU_Y(y + 14.0f), MENU_X_LEFT_ALIGNED(x + 120.0f), MENU_Y(y + 17.0f)), Fade(PLATE_COLOR, alpha));
	if (hold.progress > 0.0f)
		CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(x - 120.0f), MENU_Y(y + 14.0f), MENU_X_LEFT_ALIGNED(x - 120.0f + 240.0f * hold.progress), MENU_Y(y + 17.0f)), Fade(OUT_COLOR, alpha));
	Print(x, y, 0.95f, text, WHITE_COLOR, alpha, true);
}

void
CPadTester::Draw(void)
{
	char text[96];
	int32 alpha = FrontEndMenuManager.FadeIn(255);
	float radius = MENU_Y(76.0f);

	for (int32 i = 0; i < 2; i++) {
		float x = i == CPadSettings::LEFT ? 155.0f : 485.0f;
		Print(x, 76.0f, 1.0f, i == CPadSettings::LEFT ? "LEFT STICK" : "RIGHT STICK", NAME_COLOR, alpha, true);
		DrawStick(i, MENU_X_LEFT_ALIGNED(x), MENU_Y(178.0f), radius, alpha);
		if (showTrace)
			DrawTrace(i, MENU_X_LEFT_ALIGNED(x), MENU_Y(178.0f), radius, alpha);
		DrawStickNumbers(i, x, 268.0f, alpha);
		DrawTrigger(i, i == CPadSettings::LEFT ? 292.0f : 348.0f, 112.0f, 222.0f, alpha);
	}

	Print(320.0f, 76.0f, 0.9f, CPadSettings::ms_bSwapSticks ? "STICKS SWAPPED IN GAME" : "", DIM_COLOR, alpha, true);
	DrawButtons(314.0f, alpha);
	sprintf(text, "LAST PRESSED: %s", lastPressed == -1 ? "NOTHING YET" : GetButtonName(lastPressed));
	Print(320.0f, 352.0f, 1.0f, text, WHITE_COLOR, alpha, true);

	sprintf(text, "HOLD %s OR %s TO LEAVE (ESC)", GetButtonName(1), GetButtonName(15));
	DrawHold(175.0f, 374.0f, text, exitHold, alpha);
	sprintf(text, "HOLD %s: TRACE %s (T)", GetButtonName(3), showTrace ? "OFF" : "ON");
	DrawHold(465.0f, 374.0f, text, traceHold, alpha);
	Print(320.0f, 400.0f, 0.9f, "Yellow: what the controller says.  Green: what the game gets.  Pink: dead zone.  Blue: full.", DIM_COLOR, alpha, true);
}

void
CPadTester::DrawPreview(void)
{
	int32 alpha = FrontEndMenuManager.FadeIn(255);
	float radius = MENU_Y(30.0f);
	DrawStick(CPadSettings::LEFT, MENU_X_LEFT_ALIGNED(480.0f), MENU_Y(326.0f), radius, alpha);
	DrawStick(CPadSettings::RIGHT, MENU_X_LEFT_ALIGNED(560.0f), MENU_Y(326.0f), radius, alpha);
}

#endif
