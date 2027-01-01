#include "common.h"

#ifdef DEBUGMENU
#include "main.h"
#include "skeleton.h"
#include "ControllerConfig.h"
#include "Frontend.h"
#include "debugmenu.h"
#include "debugmenuinput.h"
#ifdef PAD_SETTINGS
#include "padsettings.h"
#endif

#define REPEAT_DELAY 350		// milliseconds
#define REPEAT_INTERVAL 70
#define REPEAT_FAST_AFTER 1500
#define REPEAT_FAST_INTERVAL 25

#define STICK_ON 70
#define STICK_OFF 45
#define MOUSE_WAKE_DISTANCE 4.0f	// less than this is just a table that shakes

// The game puts the cursor of Windows in the middle of the window all the time, and lets it go while the menu is open.
// Other builds keep the cursor for themselves and only say how far the mouse was moved.
#if defined(GTA_PC) && !defined(RW_GL3)
#define DEBUGMENU_WINDOW_CURSOR
#endif

#define BIT(action) (1 << CDebugMenuInput::action)

enum {
	MODIFIER_CTRL = 1,
	MODIFIER_SHIFT = 2,
	MODIFIER_ALT = 4
};

int8 CDebugMenuInput::ms_nDevice;
float CDebugMenuInput::ms_fMouseX;
float CDebugMenuInput::ms_fMouseY;
bool CDebugMenuInput::ms_bMouseDown;
bool CDebugMenuInput::ms_bTyping;

// F1 is already the replay
char CDebugMenuInput::ms_toggleName[TOGGLE_NAME_LENGTH] = "Ctrl+M";
int32 CDebugMenuInput::ms_nToggleKey = 'M';
uint8 CDebugMenuInput::ms_nToggleModifiers = MODIFIER_CTRL;
int8 CDebugMenuInput::ms_nChord = CHORD_STICKS;

// A state is nothing but int16s, and 0 is always released
template<typename T> struct HeldBack
{
	enum { SIZE = sizeof(T) / sizeof(int16) };
	bool ignored[SIZE];

	void Start(const T &state) {
		const int16 *values = (const int16*)&state;
		for (int32 i = 0; i < SIZE; i++)
			ignored[i] = values[i] != 0;
	}
	void Apply(T &state) {
		int16 *values = (int16*)&state;
		for (int32 i = 0; i < SIZE; i++) {
			if (values[i] == 0)
				ignored[i] = false;
			else if (ignored[i])
				values[i] = 0;
		}
	}
};

static HeldBack<CControllerState> heldBackPad[MAX_PADS];
static HeldBack<CKeyboardState> heldBackKeys;
static CControllerState rawPad[MAX_PADS];
static CKeyboardState rawKeys;
static CMouseControllerState rawMouse;
static CMouseControllerState heldBackMouse; // true = ignored

static uint32 heldActions;
static uint32 newActions;
static bool wasToggleDown;
static bool wasChordDown;
static bool stickUp, stickDown, stickLeft, stickRight;
static float wheel;
static float mouseMoved;
#ifdef DEBUGMENU_WINDOW_CURSOR
static int32 cursorX, cursorY;
#endif

static char text[16];
static int32 textLength;

static int32 repeatAction = -1;
static uint32 repeatStart;
static uint32 repeatNext;

static bool
IsKeyDown(int32 key)
{
	return ControlsManager.GetIsKeyboardKeyDown((RsKeyCodes)key);
}

static bool
IsCtrlDown(void)
{
	return IsKeyDown(rsLCTRL) || IsKeyDown(rsRCTRL);
}

static bool
IsShiftDown(void)
{
	return IsKeyDown(rsLSHIFT) || IsKeyDown(rsRSHIFT) || IsKeyDown(rsSHIFT);
}

static void
ClearMouse(CMouseControllerState &mouse)
{
	mouse.Clear(); // leaves these two
	mouse.x = mouse.y = 0.0f;
}

bool
CDebugMenuInput::IsToggleDown(void)
{
	if (!IsKeyDown(ms_nToggleKey))
		return false;
	if (ms_nToggleModifiers & MODIFIER_CTRL && !IsCtrlDown() ||
	    ms_nToggleModifiers & MODIFIER_SHIFT && !IsShiftDown() ||
	    ms_nToggleModifiers & MODIFIER_ALT && !IsKeyDown(rsLALT) && !IsKeyDown(rsRALT))
		return false;
	// Somebody searches for something with that letter
	return !(ms_bTyping && ms_nToggleKey < 255 && !(ms_nToggleModifiers & (MODIFIER_CTRL | MODIFIER_ALT)));
}

bool
CDebugMenuInput::IsChordDown(const CControllerState &pad)
{
	switch (ms_nChord) {
	case CHORD_STICKS: return pad.LeftShock && pad.RightShock;
	case CHORD_BACK_UP: return pad.Select && pad.DPadUp;
	}
	return false;
}

static bool
UpdateStick(bool &down, int32 value, int32 other)
{
	down = value >= (down ? STICK_OFF : STICK_ON) && (down || value > Abs(other));
	return down;
}

uint32
CDebugMenuInput::GetHeldActions(const CControllerState &pad, bool &keyboard, bool &mouse, bool &controller)
{
	static const struct {
		int32 key;
		int8 action;
		bool letter;	// not while typing
	} keys[] = {
		{ rsUP, ACTION_UP, false },
		{ rsDOWN, ACTION_DOWN, false },
		{ rsLEFT, ACTION_LEFT, false },
		{ rsRIGHT, ACTION_RIGHT, false },
		{ 'W', ACTION_UP, true },
		{ 'S', ACTION_DOWN, true },
		{ 'A', ACTION_LEFT, true },
		{ 'D', ACTION_RIGHT, true },
		{ rsPGUP, ACTION_PAGE_UP, false },
		{ rsPGDN, ACTION_PAGE_DOWN, false },
		{ rsHOME, ACTION_HOME, false },
		{ rsEND, ACTION_END, false },
		{ rsENTER, ACTION_CONFIRM, false },
		{ rsPADENTER, ACTION_CONFIRM, false },
		{ ' ', ACTION_CONFIRM, true },
		{ rsESC, ACTION_BACK, false },
		{ rsBACKSP, ACTION_BACK, true },
		{ rsTAB, ACTION_SEARCH, false },
	};

	uint32 held = 0;
	bool ctrl = IsCtrlDown();
	for (int32 i = 0; i < ARRAY_SIZE(keys); i++)
		if (!(keys[i].letter && (ms_bTyping || ctrl)) && IsKeyDown(keys[i].key))
			held |= 1 << keys[i].action;
	if (ms_bTyping && IsKeyDown(rsBACKSP))
		held |= BIT(ACTION_DELETE);
	if (ctrl && IsKeyDown('F'))
		held |= BIT(ACTION_SEARCH);
	if (IsShiftDown()) {
		if (held & BIT(ACTION_LEFT))
			held = held & ~BIT(ACTION_LEFT) | BIT(ACTION_COARSE_LEFT);
		if (held & BIT(ACTION_RIGHT))
			held = held & ~BIT(ACTION_RIGHT) | BIT(ACTION_COARSE_RIGHT);
	}
	keyboard = held != 0;

	uint32 mouseHeld = 0;
	if (rawMouse.LMB)
		mouseHeld |= BIT(ACTION_CLICK);
	if (rawMouse.RMB)
		mouseHeld |= BIT(ACTION_BACK);
	mouse = mouseHeld != 0;

	uint32 padHeld = 0;
	if (UpdateStick(stickUp, -pad.LeftStickY, pad.LeftStickX) || pad.DPadUp)
		padHeld |= BIT(ACTION_UP);
	if (UpdateStick(stickDown, pad.LeftStickY, pad.LeftStickX) || pad.DPadDown)
		padHeld |= BIT(ACTION_DOWN);
	if (UpdateStick(stickLeft, -pad.LeftStickX, pad.LeftStickY) || pad.DPadLeft)
		padHeld |= BIT(ACTION_LEFT);
	if (UpdateStick(stickRight, pad.LeftStickX, pad.LeftStickY) || pad.DPadRight)
		padHeld |= BIT(ACTION_RIGHT);
	if (pad.LeftShoulder1)
		padHeld |= BIT(ACTION_COARSE_LEFT);
	if (pad.RightShoulder1)
		padHeld |= BIT(ACTION_COARSE_RIGHT);
	if (pad.Cross)
		padHeld |= BIT(ACTION_CONFIRM);
	if (pad.Circle)
		padHeld |= BIT(ACTION_BACK);
	controller = padHeld != 0;

	return held | mouseHeld | padHeld;
}

void
CDebugMenuInput::CaptureMouse(const CMouseControllerState &mouse)
{
	float oldX = ms_fMouseX;
	float oldY = ms_fMouseY;
#ifdef DEBUGMENU_WINDOW_CURSOR
	// Only if it was moved, it can still be where the game or another program has put it
	if (cursorX != FrontEndMenuManager.m_nMouseTempPosX || cursorY != FrontEndMenuManager.m_nMouseTempPosY) {
		cursorX = FrontEndMenuManager.m_nMouseTempPosX;
		cursorY = FrontEndMenuManager.m_nMouseTempPosY;
		ms_fMouseX = cursorX;
		ms_fMouseY = cursorY;
	}
#else
	// In the same direction as for other programs
	float speed = Max(RsGlobal.maximumHeight / 1080.0f, 1.0f);
	ms_fMouseX += mouse.x * speed * (MousePointerStateHelper.bInvertHorizontally ? -1 : 1);
	ms_fMouseY += mouse.y * speed * (MousePointerStateHelper.bInvertVertically ? -1 : 1);
#endif
	ms_fMouseX = Clamp(ms_fMouseX, 0.0f, RsGlobal.maximumWidth - 1.0f);
	ms_fMouseY = Clamp(ms_fMouseY, 0.0f, RsGlobal.maximumHeight - 1.0f);
	ms_bMouseDown = mouse.LMB;

	if (mouse.WHEELUP)
		wheel += 1.0f;
	if (mouse.WHEELDN)
		wheel -= 1.0f;

	mouseMoved += Abs(ms_fMouseX - oldX) + Abs(ms_fMouseY - oldY);
	if (mouse.WHEELUP || mouse.WHEELDN || mouseMoved >= MOUSE_WAKE_DISTANCE)
		ms_nDevice = DEVICE_MOUSE;
}

void
CDebugMenuInput::CaptureText(void)
{
	const CKeyboardState &keys = CPad::NewKeyState;
	if (ms_bTyping && !IsCtrlDown())
		for (int32 i = ' '; i < 127; i++)
			if (keys.VK_KEYS[i] && !rawKeys.VK_KEYS[i] && textLength < ARRAY_SIZE(text))
				text[textLength++] = i;
}

void
CDebugMenuInput::Capture(void)
{
	// The controller still has to work here if its input goes to the second pad
	const CControllerState &pad = CPad::GetPad(CPad::m_bMapPadOneToPadTwo ? 1 : 0)->PCTempJoyState;
	CMouseControllerState &mouse = CPad::NewMouseControllerState;

	bool canOpen = CDebugMenu::ms_bEnabled && !FrontEndMenuManager.m_bMenuActive;
	bool toggle = IsToggleDown();
	bool chord = IsChordDown(pad);
	if (CDebugMenu::IsOpen() && !canOpen)
		CDebugMenu::Close();
	else if (toggle && !wasToggleDown || chord && !wasChordDown) {
		if (CDebugMenu::IsOpen() || canOpen) {
			// These are needed for both
			rawKeys = CPad::NewKeyState;
			rawMouse = mouse;
			for (int32 i = 0; i < MAX_PADS; i++)
				rawPad[i] = CPad::GetPad(i)->PCTempJoyState;
			if (CDebugMenu::IsOpen())
				CDebugMenu::Close();
			else {
				CDebugMenu::Open();
				ms_nDevice = toggle ? DEVICE_KEYBOARD : DEVICE_PAD;
			}
		}
	}
	wasToggleDown = toggle;
	wasChordDown = chord;

	if (CDebugMenu::IsOpen()) {
		CaptureText();
		rawKeys = CPad::NewKeyState;
		rawMouse = mouse;
		for (int32 i = 0; i < MAX_PADS; i++)
			rawPad[i] = CPad::GetPad(i)->PCTempJoyState;

		CaptureMouse(mouse);
		bool keyboardUsed, mouseUsed, padUsed;
		uint32 held = GetHeldActions(pad, keyboardUsed, mouseUsed, padUsed);
		uint32 pressed = held & ~heldActions;
		heldActions = held;
		newActions |= pressed;
		if (pressed || textLength != 0) {
			if (padUsed)
				ms_nDevice = DEVICE_PAD;
			else if (keyboardUsed || textLength != 0)
				ms_nDevice = DEVICE_KEYBOARD;
			if (mouseUsed && pressed & (BIT(ACTION_CLICK) | BIT(ACTION_BACK)))
				ms_nDevice = DEVICE_MOUSE;
		}
		if (ms_nDevice != DEVICE_MOUSE && pressed)
			mouseMoved = 0.0f;

		for (int32 i = 0; i < MAX_PADS; i++)
			CPad::GetPad(i)->PCTempJoyState.Clear();
		memset(&CPad::NewKeyState, 0, sizeof(CPad::NewKeyState));
		ClearMouse(mouse);
	} else {
		for (int32 i = 0; i < MAX_PADS; i++)
			heldBackPad[i].Apply(CPad::GetPad(i)->PCTempJoyState);
		heldBackKeys.Apply(CPad::NewKeyState);

#define APPLY(button) \
		if (!mouse.button) \
			heldBackMouse.button = false; \
		else if (heldBackMouse.button) \
			mouse.button = false;
		APPLY(LMB)
		APPLY(RMB)
		APPLY(MMB)
		APPLY(MXB1)
		APPLY(MXB2)
#undef APPLY
	}
}

void
CDebugMenuInput::Reset(void)
{
	// What is held now belongs to the game, and does nothing in the menu before it's pressed again
	heldActions = ~0;
	newActions = 0;
	repeatAction = -1;
	wheel = 0.0f;
	mouseMoved = 0.0f;
	textLength = 0;
	stickUp = stickDown = stickLeft = stickRight = false;
	ms_bTyping = false;
	ms_bMouseDown = false;
	ms_fMouseX = RsGlobal.maximumWidth / 2;
	ms_fMouseY = RsGlobal.maximumHeight / 2;
#ifdef DEBUGMENU_WINDOW_CURSOR
	cursorX = FrontEndMenuManager.m_nMouseTempPosX;
	cursorY = FrontEndMenuManager.m_nMouseTempPosY;
#endif
}

void
CDebugMenuInput::HoldBack(void)
{
	for (int32 i = 0; i < MAX_PADS; i++)
		heldBackPad[i].Start(rawPad[i]);
	heldBackKeys.Start(rawKeys);
	heldBackMouse = rawMouse;
	ms_bTyping = false;
}

uint32
CDebugMenuInput::Update(uint32 time, uint32 &repeated)
{
	uint32 actions = newActions;
	newActions = 0;
	repeated = 0;

	for (int32 i = 0; i < NUM_REPEATED_ACTIONS; i++)
		if (actions & 1 << i) {
			repeatAction = i;
			repeatStart = time;
			repeatNext = time + REPEAT_DELAY;
		}
	if (repeatAction != -1) {
		if (!(heldActions & 1 << repeatAction))
			repeatAction = -1;
		else if ((int32)(time - repeatNext) >= 0) {
			repeated = 1 << repeatAction;
			repeatNext = time + (time - repeatStart >= REPEAT_FAST_AFTER ? REPEAT_FAST_INTERVAL : REPEAT_INTERVAL);
		}
	}
	return actions | repeated;
}

float
CDebugMenuInput::TakeWheel(void)
{
	float value = wheel;
	wheel = 0.0f;
	return value;
}

char
CDebugMenuInput::TakeChar(void)
{
	if (textLength == 0)
		return '\0';
	char c = text[0];
	textLength--;
	memmove(text, text + 1, textLength);
	return c;
}

// ---- reVC.ini

static const struct {
	const char *name;
	int32 key;
} keyNames[] = {
	{ "F1", rsF1 }, { "F2", rsF2 }, { "F3", rsF3 }, { "F4", rsF4 }, { "F5", rsF5 }, { "F6", rsF6 },
	{ "F7", rsF7 }, { "F8", rsF8 }, { "F9", rsF9 }, { "F10", rsF10 }, { "F11", rsF11 }, { "F12", rsF12 },
	{ "Insert", rsINS }, { "Delete", rsDEL }, { "Pause", rsPAUSE }, { "ScrollLock", rsSCROLL },
};

// i.e. F8, or Ctrl+Shift+M
void
CDebugMenuInput::ReadToggleKey(const char *name)
{
	static const struct {
		const char *name;
		uint8 modifier;
	} modifierNames[] = { { "Ctrl+", MODIFIER_CTRL }, { "Shift+", MODIFIER_SHIFT }, { "Alt+", MODIFIER_ALT } };

	const char *rest = name;
	uint8 modifiers = 0;
	for (int32 i = 0; i < ARRAY_SIZE(modifierNames); i++) {
		int32 length = strlen(modifierNames[i].name);
		if (strncasecmp(rest, modifierNames[i].name, length) == 0) {
			modifiers |= modifierNames[i].modifier;
			rest += length;
			i = -1; // in any order
		}
	}

	int32 key = 0;
	if (rest[0] != '\0' && rest[1] == '\0') {
		char c = rest[0];
		if (c >= 'a' && c <= 'z')
			c += 'A' - 'a';
		if (c >= 'A' && c <= 'Z' || c >= '0' && c <= '9')
			key = c;
	} else
		for (int32 i = 0; i < ARRAY_SIZE(keyNames); i++)
			if (strcasecmp(rest, keyNames[i].name) == 0)
				key = keyNames[i].key;
	if (key == 0 || strlen(name) >= TOGGLE_NAME_LENGTH)
		return;

	ms_nToggleKey = key;
	ms_nToggleModifiers = modifiers;
	strcpy(ms_toggleName, name);
}

static char chordNames[][8] = { "Off", "L3+R3", "Back+Up" };

void
CDebugMenuInput::ReadPadChord(const char *name)
{
	for (int32 i = 0; i < ARRAY_SIZE(chordNames); i++)
		if (strcasecmp(name, chordNames[i]) == 0)
			ms_nChord = i;
}

char*
CDebugMenuInput::GetPadChord(void)
{
	return chordNames[ms_nChord];
}

#endif
