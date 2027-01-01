#include "common.h"

#ifdef SDL3_GAMEPAD

// We have our own main
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "FileMgr.h"
#include "sdlgamepad.h"
#ifdef WINDOWS_INTEGRATION
#include <windows.h>
#include "winplatform.h"
#endif

#define MAX_GAMEPADS 4
#define RUMBLE_TIME 250 // ms, stops by itself if the game does

static SDL_Gamepad *aGamepads[MAX_GAMEPADS]; // in order of players, without gaps
static int32 numGamepads;
static bool initialised;
#ifdef WINDOWS_INTEGRATION
static bool inForeground = true;
#endif
static char preferredName[128];

static void
MakeFirst(int32 num)
{
	SDL_Gamepad *gamepad = aGamepads[num];
	for (; num > 0; num--)
		aGamepads[num] = aGamepads[num - 1];
	aGamepads[0] = gamepad;
}

static bool
IsPreferred(int32 num)
{
	const char *name = SDL_GetGamepadName(aGamepads[num]);
	return name && preferredName[0] != '\0' && strncmp(name, preferredName, sizeof(preferredName) - 1) == 0;
}

static void
Connect(SDL_JoystickID id)
{
	if (numGamepads == MAX_GAMEPADS)
		return;

	// SDL also sends an event for the ones that were there from the start
	for (int32 i = 0; i < numGamepads; i++) {
		if (SDL_GetGamepadID(aGamepads[i]) == id)
			return;
	}

	SDL_Gamepad *gamepad = SDL_OpenGamepad(id);
	if (gamepad == nil) {
		debug("Couldn't open controller: %s\n", SDL_GetError());
		return;
	}
	aGamepads[numGamepads++] = gamepad;
	if (IsPreferred(numGamepads - 1) && !IsPreferred(0))
		MakeFirst(numGamepads - 1);
}

static void
ConnectAll(void)
{
	int num;
	SDL_JoystickID *ids = SDL_GetGamepads(&num);
	if (ids == nil)
		return;
	for (int i = 0; i < num; i++)
		Connect(ids[i]);
	SDL_free(ids);
}

static void
Disconnect(SDL_JoystickID id)
{
	for (int32 i = 0; i < numGamepads; i++) {
		if (SDL_GetGamepadID(aGamepads[i]) != id)
			continue;

		SDL_CloseGamepad(aGamepads[i]);
		numGamepads--;
		for (; i < numGamepads; i++)
			aGamepads[i] = aGamepads[i + 1];
		aGamepads[numGamepads] = nil;
		ConnectAll(); // there may be one that had no place until now
		return;
	}
}

static void
LoadMappings(void)
{
	const char *envPath = getenv("SDL_GAMECONTROLLERCONFIG_FILE");
	char bundledPath[FILEMGR_PATH_SIZE];
	const char *path = envPath ? envPath :
		CFileMgr::ResolveBundledGameFile("gamecontrollerdb.txt", bundledPath, sizeof(bundledPath)) ?
		bundledPath : "gamecontrollerdb.txt";
	if (SDL_AddGamepadMappingsFromFile(path) < 0)
		debug("Couldn't load %s. Some controllers may not be recognized.\n", path);
}

bool
CSdlGamepad::Initialise(void)
{
	if (initialised)
		return true;

	SDL_SetMainReady();
	// SDL doesn't know our window, so it would think that we are always in the background
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
		debug("Couldn't initialise controllers: %s\n", SDL_GetError());
		return false;
	}
	initialised = true;
	LoadMappings();
	ConnectAll();
	return true;
}

void
CSdlGamepad::Shutdown(void)
{
	if (!initialised)
		return;

	for (int32 i = 0; i < numGamepads; i++) {
		SDL_CloseGamepad(aGamepads[i]);
		aGamepads[i] = nil;
	}
	numGamepads = 0;
	SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
	initialised = false;
}

void
CSdlGamepad::Update(void)
{
	if (!initialised)
		return;

#ifdef WINDOWS_INTEGRATION
	inForeground = CWinPlatform::IsInForeground();
#endif

	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_EVENT_GAMEPAD_ADDED)
			Connect(event.gdevice.which);
		else if (event.type == SDL_EVENT_GAMEPAD_REMOVED)
			Disconnect(event.gdevice.which);
	}
}

static float
GetAxis(SDL_Gamepad *gamepad, SDL_GamepadAxis axis)
{
	return Max(SDL_GetGamepadAxis(gamepad, axis) / 32767.0f, -1.0f);
}

bool
CSdlGamepad::GetState(int32 player, SdlGamepadState &state)
{
	if (player < 0 || player >= numGamepads)
		return false;

#ifdef WINDOWS_INTEGRATION
	// Somebody uses it for the Game Bar or another program
	if (!inForeground) {
		memset(&state, 0, sizeof(state));
		return true;
	}
#endif

	SDL_Gamepad *gamepad = aGamepads[player];
	#define BUTTON(b) SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_##b)
	state.cross = BUTTON(SOUTH);
	state.circle = BUTTON(EAST);
	state.square = BUTTON(WEST);
	state.triangle = BUTTON(NORTH);
	state.l1 = BUTTON(LEFT_SHOULDER);
	state.r1 = BUTTON(RIGHT_SHOULDER);
	state.l3 = BUTTON(LEFT_STICK);
	state.r3 = BUTTON(RIGHT_STICK);
	state.select = BUTTON(BACK);
	state.start = BUTTON(START);
	state.up = BUTTON(DPAD_UP);
	state.down = BUTTON(DPAD_DOWN);
	state.left = BUTTON(DPAD_LEFT);
	state.right = BUTTON(DPAD_RIGHT);

	SDL_GamepadType type = SDL_GetGamepadType(gamepad);
	if (type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5)
		state.select |= BUTTON(TOUCHPAD);
	#undef BUTTON

	state.l2 = GetAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
	state.r2 = GetAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
	state.leftX = GetAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX);
	state.leftY = GetAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
	state.rightX = GetAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX);
	state.rightY = GetAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY);
	return true;
}

void
CSdlGamepad::Rumble(int32 player, uint16 strength)
{
	if (player >= 0 && player < numGamepads)
		SDL_RumbleGamepad(aGamepads[player], strength, strength, strength ? RUMBLE_TIME : 0);
}

const char*
CSdlGamepad::GetName(int32 player)
{
	if (player < 0 || player >= numGamepads)
		return nil;

	const char *name = SDL_GetGamepadName(aGamepads[player]);
	return name ? name : "Controller";
}

int32
CSdlGamepad::GetMaker(int32 player)
{
	if (player < 0 || player >= numGamepads)
		return MAKER_UNKNOWN;

	switch (SDL_GetGamepadType(aGamepads[player])) {
	case SDL_GAMEPAD_TYPE_XBOX360:
	case SDL_GAMEPAD_TYPE_XBOXONE:
		return MAKER_XBOX;
	case SDL_GAMEPAD_TYPE_PS3:
	case SDL_GAMEPAD_TYPE_PS4:
	case SDL_GAMEPAD_TYPE_PS5:
		return MAKER_PLAYSTATION;
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
		return MAKER_NINTENDO;
	default:
		return MAKER_UNKNOWN;
	}
}

void
CSdlGamepad::SetPreferred(const char *name)
{
	strncpy(preferredName, name, sizeof(preferredName) - 1);
	if (numGamepads == 0 || IsPreferred(0))
		return;

	for (int32 i = 1; i < numGamepads; i++) {
		if (IsPreferred(i)) {
			MakeFirst(i);
			return;
		}
	}
}

bool
CSdlGamepad::PickPressed(void)
{
	SdlGamepadState state;
	for (int32 i = 0; i < numGamepads; i++) {
		if (!GetState(i, state) || !state.IsAnyButtonDown())
			continue;
		if (i == 0)
			return false;
		MakeFirst(i);
		strncpy(preferredName, GetName(0), sizeof(preferredName) - 1);
		return true;
	}
	return false;
}

#endif
