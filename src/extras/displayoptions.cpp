#include "common.h"

#ifdef DISPLAY_OPTIONS

#include "main.h"
#include "platform.h"
#include "crossplatform.h"
#include "Frontend.h"
#include "Font.h"
#include "settingsmenu.h"
#include "displayoptions.h"

#ifndef LIBRW_DISPLAY_OPTIONS
#error librw is too old for DISPLAY_OPTIONS. Run: git submodule sync, git submodule update --init
#endif

int8 CDisplayOptions::ms_nScreenMode = SCREEN_FULLSCREEN;
int32 CDisplayOptions::ms_nRefreshRate = 0;
int8 CDisplayOptions::ms_bHalfVSync = false;
int32 CDisplayOptions::ms_nDisplayRefreshRate = 0;
int32 CDisplayOptions::ms_nDisplayMonitor = 0;
bool CDisplayOptions::ms_bChangeFailed = false;

int32 CDisplayOptions::ms_aRefreshRates[rw::Engine::MAXREFRESHRATES];
int32 CDisplayOptions::ms_nNumRefreshRates = 0;
int32 CDisplayOptions::ms_nRefreshRatesMode = -1;
int32 CDisplayOptions::ms_nRefreshRatesMonitor = -1;

static CMenuScreenCustom::CMenuEntry*
GetScreenModeEntry(void)
{
	for (int32 i = 0; i < NUM_MENUROWS; i++) {
		CMenuScreenCustom::CMenuEntry &entry = aScreens[MENUPAGE_DISPLAY_SETTINGS].m_aEntries[i];
		if (entry.m_Action == MENUACTION_CFO_SELECT && entry.m_CFO->value == &CDisplayOptions::ms_nScreenMode)
			return &entry;
	}
	return nil;
}

// m_nPrefsWindowed has just been loaded
void
CDisplayOptions::SettingsLoaded(bool borderless)
{
	FrontEndMenuManager.m_nPrefsWindowed = FrontEndMenuManager.m_nPrefsWindowed != 0;
	SetScreenMode(FrontEndMenuManager.m_nPrefsWindowed ? (borderless ? SCREEN_BORDERLESS : SCREEN_WINDOWED) : SCREEN_FULLSCREEN);
	DiscardPending();
}

void
CDisplayOptions::SetScreenMode(int8 mode)
{
	ms_nScreenMode = mode;
	FrontEndMenuManager.m_nPrefsWindowed = mode != SCREEN_FULLSCREEN; // a borderless window is still a window for the engine

	CMenuScreenCustom::CMenuEntry *entry = GetScreenModeEntry();
	if (entry)
		entry->m_CFOSelect->displayedValue = entry->m_CFOSelect->lastSavedValue = mode;
}

int8
CDisplayOptions::GetDisplayedScreenMode(void)
{
	CMenuScreenCustom::CMenuEntry *entry = GetScreenModeEntry();
	return entry ? entry->m_CFOSelect->displayedValue : ms_nScreenMode;
}

// ---- VSync

int8
CDisplayOptions::GetVSync(void)
{
	if (!FrontEndMenuManager.m_PrefsVsyncDisp)
		return VSYNC_OFF;
	// D3D9 only has it in full screen
	return ms_bHalfVSync && rw::Engine::getMaxVSynchInterval() >= 2 ? VSYNC_HALF : VSYNC_ON;
}

void
CDisplayOptions::SetVSync(int8 vsync)
{
	FrontEndMenuManager.m_PrefsVsync = FrontEndMenuManager.m_PrefsVsyncDisp = vsync != VSYNC_OFF;
	ms_bHalfVSync = vsync == VSYNC_HALF;
}

uint32
CDisplayOptions::GetFlipFlags(void)
{
	// Menu always waits
	if (!FrontEndMenuManager.m_PrefsVsync && !FrontEndMenuManager.m_bMenuActive)
		return rwRASTERFLIPDONTWAIT;
	if (FrontEndMenuManager.m_PrefsVsync && ms_bHalfVSync)
		return rw::Raster::FLIPWAITVSYNCH | rw::Raster::FLIPHALFVSYNCH;
	return rw::Raster::FLIPWAITVSYNCH;
}

// ---- Monitor and refresh rate

bool
CDisplayOptions::IsMonitorPending(void)
{
	return GetWantedMonitor() != FrontEndMenuManager.m_nPrefsSubsystem;
}

// D3D9 can't move full screen to another monitor without losing everything that's loaded
bool
CDisplayOptions::IsMonitorFixed(void)
{
	return !FrontEndMenuManager.m_bGameNotLoaded && GetDisplayedScreenMode() == SCREEN_FULLSCREEN && rw::Engine::getExclusiveSubSystem() != -1;
}

int32
CDisplayOptions::GetWantedMonitor(void)
{
	return IsMonitorFixed() ? rw::Engine::getExclusiveSubSystem() : ms_nDisplayMonitor;
}

bool
CDisplayOptions::IsRefreshRatePending(void)
{
	return ms_nDisplayRefreshRate != ms_nRefreshRate;
}

void
CDisplayOptions::DiscardPending(void)
{
	ms_nDisplayRefreshRate = ms_nRefreshRate;
	ms_nDisplayMonitor = FrontEndMenuManager.m_nPrefsSubsystem;
}

bool
CDisplayOptions::GetMonitorRect(int32 monitor, int32 &x, int32 &y, int32 &width, int32 &height)
{
	rw::MonitorRect rect;
	if (!rw::Engine::getMonitorRect(&rect, monitor) || rect.width <= 0 || rect.height <= 0)
		return false;
	x = rect.x;
	y = rect.y;
	width = rect.width;
	height = rect.height;
	return true;
}

wchar*
CDisplayOptions::GetBorderlessSizeText(void)
{
	static wchar text[64];
	int32 x, y, width, height;
	if (GetMonitorRect(ms_nDisplayMonitor, x, y, width, height))
		sprintf(gString, "%d X %d", width, height);
	else
		gString[0] = '\0';
	AsciiToUnicode(gString, text);
	return text;
}

// Rates of the resolution that's picked in the menu
void
CDisplayOptions::UpdateRefreshRates(void)
{
	if (ms_nRefreshRatesMode == FrontEndMenuManager.m_nDisplayVideoMode && ms_nRefreshRatesMonitor == FrontEndMenuManager.m_nPrefsSubsystem)
		return;

	ms_nRefreshRatesMode = FrontEndMenuManager.m_nDisplayVideoMode;
	ms_nRefreshRatesMonitor = FrontEndMenuManager.m_nPrefsSubsystem;
	ms_nNumRefreshRates = rw::Engine::getRefreshRates(ms_aRefreshRates, ms_nRefreshRatesMode);
}

int32
CDisplayOptions::GetWantedRefreshRate(void)
{
	// We only know the rates of the monitor we're on. librw ignores it if the new one doesn't have it.
	if (IsMonitorPending())
		return ms_nDisplayRefreshRate;

	UpdateRefreshRates();
	for (int32 i = 0; i < ms_nNumRefreshRates; i++) {
		if (ms_aRefreshRates[i] == ms_nDisplayRefreshRate)
			return ms_nDisplayRefreshRate;
	}
	return 0;
}

// Monitor can be gone, or have other modes than last time. videoMode becomes -1 if it has to be searched.
void
CDisplayOptions::CheckMonitorAndMode(int32 &monitor, int32 &videoMode)
{
	if (monitor < 0 || monitor >= RwEngineGetNumSubSystems()) {
		monitor = 0;
		videoMode = -1;
	}
	ms_nRefreshRatesMode = -1;
}

void
CDisplayOptions::DeviceSelected(int32 monitor)
{
	ms_nDisplayMonitor = monitor;
}

void
CDisplayOptions::SetEngineRefreshRate(void)
{
	rw::Engine::setRefreshRate(ms_nScreenMode == SCREEN_FULLSCREEN ? ms_nRefreshRate : 0);
}

// ---- Menu

bool
CDisplayOptions::CanChangeRefreshRate(void)
{
	return GetDisplayedScreenMode() == SCREEN_FULLSCREEN && !IsMonitorPending();
}

wchar*
CDisplayOptions::DrawRefreshRate(bool *disabled, bool userHovering)
{
	static wchar text[32];
	int32 rate;

	if (!CanChangeRefreshRate())
		*disabled = true;

	if (GetDisplayedScreenMode() == SCREEN_FULLSCREEN)
		rate = GetWantedRefreshRate();
	else
		rate = IsMonitorPending() ? 0 : rw::Engine::getCurrentRefreshRate(); // the desktop's

	if (rate <= 0)
		return CSettingsMenu::GetText("FEV_AUT");
	sprintf(gString, "%d HZ", rate);
	AsciiToUnicode(gString, text);
	return text;
}

void
CDisplayOptions::ChangeRefreshRate(int8 action)
{
	if (action != FEOPTION_ACTION_LEFT && action != FEOPTION_ACTION_RIGHT || !CanChangeRefreshRate())
		return;

	// 0 is auto, the others come after it
	int32 current = 0;
	int32 rate = GetWantedRefreshRate();
	for (int32 i = 0; i < ms_nNumRefreshRates; i++) {
		if (ms_aRefreshRates[i] == rate)
			current = i + 1;
	}
	current = (current + (action == FEOPTION_ACTION_RIGHT ? 1 : ms_nNumRefreshRates)) % (ms_nNumRefreshRates + 1);
	ms_nDisplayRefreshRate = current == 0 ? 0 : ms_aRefreshRates[current - 1];
}

wchar*
CDisplayOptions::DrawMonitor(bool *disabled, bool userHovering)
{
	static wchar text[64];
	int32 x, y, width, height;

	int32 monitor = GetWantedMonitor();
	if (IsMonitorFixed() || RwEngineGetNumSubSystems() < 2)
		*disabled = true;

	// Not every backend knows the name of the monitor, but all of them know its size
	if (GetMonitorRect(monitor, x, y, width, height))
		sprintf(gString, "%d - %d X %d", monitor + 1, width, height);
	else
		sprintf(gString, "%d", monitor + 1);
	AsciiToUnicode(gString, text);
	return text;
}

void
CDisplayOptions::ChangeMonitor(int8 action)
{
	int32 numMonitors = RwEngineGetNumSubSystems();
	if (action != FEOPTION_ACTION_LEFT && action != FEOPTION_ACTION_RIGHT || IsMonitorFixed() || numMonitors < 2)
		return;

	ms_nDisplayMonitor = (ms_nDisplayMonitor + (action == FEOPTION_ACTION_RIGHT ? 1 : numMonitors - 1)) % numMonitors;
}

wchar*
CDisplayOptions::DrawVSync(bool *disabled, bool userHovering)
{
	switch (GetVSync()) {
	case VSYNC_OFF: return CSettingsMenu::GetText("FEM_OFF");
	case VSYNC_HALF: return CSettingsMenu::GetText("FEV_HLF");
	default: return CSettingsMenu::GetText("FEM_ON");
	}
}

void
CDisplayOptions::ChangeVSync(int8 action)
{
	if (action == FEOPTION_ACTION_FOCUSLOSS)
		return;

	int32 numValues = rw::Engine::getMaxVSynchInterval() >= 2 ? 3 : 2;
	SetVSync((GetVSync() + (action == FEOPTION_ACTION_LEFT ? numValues - 1 : 1)) % numValues);
	FrontEndMenuManager.SaveSettings();
}

#endif
