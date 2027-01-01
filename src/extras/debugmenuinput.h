#pragma once

#ifdef DEBUGMENU

#include "Pad.h"

// Input of the debug menu. Keyboard, mouse and controller all become the same actions here.
//
// CPad::UpdatePads gives everything to Capture before the game can see it. While the menu is open the game gets nothing at all,
// and what is still held when it closes stays hidden from the game until it's released.
// So nothing else in the game has to know about the menu.

class CDebugMenuInput
{
public:
	enum eAction {
		ACTION_UP,
		ACTION_DOWN,
		ACTION_LEFT,
		ACTION_RIGHT,
		ACTION_COARSE_LEFT,	// ten steps, or one page
		ACTION_COARSE_RIGHT,
		ACTION_PAGE_UP,
		ACTION_PAGE_DOWN,
		ACTION_DELETE,		// last letter of the search
		ACTION_CLICK,
		NUM_REPEATED_ACTIONS,	// those above are repeated while they are held

		ACTION_HOME = NUM_REPEATED_ACTIONS,
		ACTION_END,
		ACTION_CONFIRM,
		ACTION_BACK,
		ACTION_SEARCH,
		NUM_ACTIONS
	};
	enum eDevice {
		DEVICE_KEYBOARD,
		DEVICE_MOUSE,
		DEVICE_PAD
	};
	enum eChord {
		CHORD_OFF,
		CHORD_STICKS,	// L3+R3
		CHORD_BACK_UP
	};

	static int8 ms_nDevice;		// what was used last
	static float ms_fMouseX, ms_fMouseY;	// pixels
	static bool ms_bMouseDown;
	static bool ms_bTyping;		// letters are for the search, not for moving around

	static void Capture(void);	// call once per CPad::UpdatePads
	static void Reset(void);	// when the menu opens
	static void HoldBack(void);	// when it closes

	// Actions as bits. repeated has those that weren't just pressed
	static uint32 Update(uint32 time, uint32 &repeated);
	static float TakeWheel(void);	// positive is up
	static char TakeChar(void);	// 0 if there are no more

	// reVC.ini, unknown names don't change anything
	static void ReadToggleKey(const char *name);
	static void ReadPadChord(const char *name);
	static char *GetToggleKey(void) { return ms_toggleName; }
	static char *GetPadChord(void);

	enum { TOGGLE_NAME_LENGTH = 24 };
private:
	static char ms_toggleName[TOGGLE_NAME_LENGTH];
	static int32 ms_nToggleKey;
	static uint8 ms_nToggleModifiers;
	static int8 ms_nChord;

	static uint32 GetHeldActions(const CControllerState &pad, bool &keyboard, bool &mouse, bool &controller);
	static void CaptureMouse(const CMouseControllerState &mouse);
	static void CaptureText(void);
	static bool IsToggleDown(void);
	static bool IsChordDown(const CControllerState &pad);
};

#endif
