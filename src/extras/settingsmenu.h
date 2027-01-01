#pragma once

#ifdef TABBED_SETTINGS_MENU

// Tabbed settings menu: tab bar, descriptions with performance cost, Apply/Revert/Reset
// and the timed confirmation after a display change.
// The pages themselves are ordinary aScreens entries, see MenuScreensCustom.cpp

#define SETTINGS_FOOTER_Y 345
#define SETTINGS_FOOTER_APPLY_X 85
#define SETTINGS_FOOTER_REVERT_X 200
#define SETTINGS_FOOTER_RESET_X 370
#define SETTINGS_FOOTER_BACK_X 545

class CSettingsMenu
{
	static bool ms_bConfirmingVideo;
public:
	enum {
		NUM_FOOTER_OPTIONS = 4, // Apply, Revert, Reset to defaults, Back
		CONFIRM_TIME_IN_MS = 15000
	};

	static bool IsTab(int32 screen);
	static bool IsFooterOption(int32 screen, int32 option);
	static bool IsStagedOption(int32 screen, int32 option); // needs Apply
	static bool IsConfirmingVideo(void) { return ms_bConfirmingVideo; }
	static bool HasPendingChanges(void);
	static wchar *GetText(const char *key); // TheText.Get, but knows strings that aren't in the GXT files yet

	static void ScreenChanged(int32 oldScreen, int32 newScreen);
	static bool DiscardPendingChanges(void);
	static void Apply(void);
	static void Revert(void);
	static bool Reset(void); // returns false if page has its own reset code in Frontend.cpp
#ifdef HDR_OUTPUT
	static void ResetPage(void); // the subpage of Display
#endif
#ifdef PAD_SETTINGS
	static void ResetPad(int8 action);
#endif

	static bool IsMouseOverOption(int32 option);
	static bool ProcessTabInput(void);
	static bool ProcessInput(bool &goDown, bool &goUp, bool &optionSelected, int8 &changeValueBy);
	static void ProcessVideoConfirm(void);

	static void DrawTabs(int32 alpha);
	static void DrawDescription(void);
	static void DrawVideoConfirm(void);
};

#endif
