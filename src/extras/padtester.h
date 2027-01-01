#pragma once

#ifdef PAD_SETTINGS

// Shows what the sticks, triggers and buttons of the controller do, before and after the settings in padsettings.h.
// It's the page MENUPAGE_PAD_TEST. Buttons only do something there if they are held, so all of them can be tried.
class CPadTester
{
public:
	static void Open(void);
	static bool Process(void);	// returns false if the player wants to leave
	static void Draw(void);
	static void DrawPreview(void);	// small, next to the settings of the sticks
};

#endif
