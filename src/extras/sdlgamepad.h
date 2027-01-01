#pragma once

#ifdef SDL3_GAMEPAD

// Controllers through SDL3, for Windows builds that don't use SDL for their window.
// Player 1 is the first controller that was connected, or the one that was picked in the menu.

struct SdlGamepadState
{
	bool cross, circle, square, triangle;
	bool l1, r1, l3, r3;
	bool select, start;	// select is also the touchpad button of PS4 and PS5 controllers
	bool up, down, left, right;
	float l2, r2;		// 0.0 - 1.0
	float leftX, leftY;	// -1.0 - 1.0, positive is right/down
	float rightX, rightY;

	bool IsAnyButtonDown(void) const {
		return cross || circle || square || triangle || l1 || r1 || l3 || r3 || select || start
			|| up || down || left || right || l2 > 0.5f || r2 > 0.5f;
	}
};

class CSdlGamepad
{
public:
	static bool Initialise(void);
	static void Shutdown(void);
	static void Update(void);	// call once per frame, handles controllers that come and go
	static bool GetState(int32 player, SdlGamepadState &state);	// false if there is no such controller
	static void Rumble(int32 player, uint16 strength);	// has to be repeated every frame
	static const char *GetName(int32 player);	// nil if there is no such controller
	enum {
		MAKER_UNKNOWN,	// or no controller
		MAKER_XBOX,
		MAKER_PLAYSTATION,
		MAKER_NINTENDO
	};
	static int32 GetMaker(int32 player);	// whose buttons it has
	static void SetPreferred(const char *name);	// makes the controller with this name player 1, now or as soon as it's connected
	static bool PickPressed(void);	// controller with a pressed button becomes player 1. true if that changed something
};

#endif
