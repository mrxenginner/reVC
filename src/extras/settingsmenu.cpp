#define FORCE_PC_SCALING // same as Frontend.cpp
#include "common.h"

#ifdef TABBED_SETTINGS_MENU

#include "main.h"
#include "platform.h"
#include "crossplatform.h"
#include "Frontend.h"
#include "settingsmenu.h"
#include "extrasettings.h"
#include "padsettings.h"
#include "padtester.h"
#include "displayoptions.h"
#include "Font.h"
#include "Text.h"
#include "Timer.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Vehicle.h"
#include "Renderer.h"
#include "MBlur.h"
#include "IniFile.h"
#include "RwHelper.h"
#include "postfx.h"
#include "postprocessing.h"
#include "renderscale.h"
#include "hdr.h"
#include "oal/outputmode.h"
#include "custompipes.h"

#define MENU_X_LEFT_ALIGNED(x) SCALE_AND_CENTER_X(x)
#define MENU_X(x) SCREEN_SCALE_X(x)
#define MENU_Y(y) SCREEN_SCALE_Y(y)

#define TABS_LEFT 165.0f
#define TABS_RIGHT 612.0f
#define TABS_Y 54.0f
#define TABS_HEIGHT 16.0f
#define TABS_X_SCALE 0.42f
#define TABS_Y_SCALE 0.8f

#define DESCRIPTION_X 40.0f
#define DESCRIPTION_Y 373.0f
#define DESCRIPTION_COST_Y 387.0f

#define CONFIRM_LEFT 120.0f
#define CONFIRM_RIGHT 520.0f
#define CONFIRM_TOP 160.0f
#define CONFIRM_BOTTOM 280.0f
#define CONFIRM_BUTTON_Y 242.0f
#define CONFIRM_KEEP_X 230.0f
#define CONFIRM_REVERT_X 410.0f
#define CONFIRM_BUTTON_HALF_WIDTH 70.0f

static const CRGBA TEXT_COLOR(255, 150, 225, 255);
static const CRGBA DARK_COLOR(195, 90, 165, 255);
static const CRGBA HIGHLIGHT_COLOR(25, 130, 70, 255);
static const CRGBA COST_COLOR(97, 194, 247, 255);

struct SettingsTab
{
	int32 screen;
	const char *name;
};

static const SettingsTab aTabs[] = {
	{ MENUPAGE_DISPLAY_SETTINGS, "FEH_DIS" },
	{ MENUPAGE_GRAPHICS_SETTINGS, "FEH_GRA" },
	{ MENUPAGE_CAMERA_SETTINGS, "FEH_CAM" },
	{ MENUPAGE_CONTROLLER_PC, "FEH_CON" },
	{ MENUPAGE_SOUND_SETTINGS, "FEH_AUD" },
	{ MENUPAGE_ACCESSIBILITY_SETTINGS, "FEH_ACC" },
};
#define NUM_TABS ((int32)ARRAY_SIZE(aTabs))

// Strings that aren't in the GXT files. English only until the GXT files are rebuilt with these keys.
struct SettingsText
{
	const char *key;
	const char *text;
	wchar converted[128];
};

static SettingsText aTexts[] = {
	{ "FET_SET", "SETTINGS" },
	{ "FEH_GRA", "GRAPHICS" },
	{ "FEH_CAM", "CAMERA" },
	{ "FEH_ACC", "ACCESSIBILITY" },
	{ "FET_RVT", "REVERT" },
	{ "FEV_KEP", "KEEP" },
	{ "FEM_VSC", "V-SYNC" }, // same word in every language
#ifdef MENU_BUTTON_HINTS
	{ "FEI_TAB", "Change tab" },
	{ "FEI_MRK", "Marker" },
#endif
#ifdef GTAIV_PAD_SETUP
	{ "FEC_CF5", "SETUP 5 (GTA IV)" },
	// Actions that the original setups don't have, for the picture of the controller
	{ "FEC_GWP", "Change weapon" },
	{ "FEC_GCC", "Center camera" },
	{ "FEC_GML", "Melee attack" },
	{ "FEC_GLK", "Look / switch target" },
	{ "FEC_GRS", "Radio (hold: track)" },
	{ "FEC_GCA", "Camera / hold: replay" },
#endif
#ifdef EXTRA_SETTINGS
	{ "FEM_FRC", "FPS CAP" },
	{ "FEM_AFL", "TEXTURE FILTERING" },
	{ "FEM_PRT", "PARTICLES" },
	{ "FEC_FOV", "FIELD OF VIEW" },
	{ "FEC_SHK", "CAMERA SHAKE" },
	{ "FED_FLR", "LENS FLARE" },
#ifdef PAD_SETTINGS
	{ "FPD_SET", "CONTROLLER SETUP" },
	{ "FPD_LAY", "BUTTON LAYOUT" },
	{ "FPD_STK", "STICKS" },
	{ "FPD_LOK", "LOOKING AND AIMING" },
	{ "FPD_TRG", "TRIGGERS AND VIBRATION" },
	{ "FPD_TST", "TEST STICKS AND TRIGGERS" },
	{ "FPD_TSH", "TEST" },
	{ "FPD_RST", "RESET CONTROLLER SETTINGS" },
	{ "FPD_RSH", "RESET" },
	{ "FPD_RSQ", "Set sticks, looking, triggers, vibration and button prompts back to their defaults? Everything else stays." },
	{ "FPD_LOU", "LEFT STICK FULL RANGE" },
	{ "FPD_ROU", "RIGHT STICK FULL RANGE" },
	{ "FPD_LCU", "LEFT STICK CURVE" },
	{ "FPD_RCU", "RIGHT STICK CURVE" },
	{ "FPD_CU0", "LINEAR" },
	{ "FPD_CU1", "PRECISION" },
	{ "FPD_CU2", "AGGRESSIVE" },
	{ "FPD_SHP", "DEAD ZONE SHAPE" },
	{ "FPD_SH0", "SCALED RADIAL" },
	{ "FPD_SH1", "AXIAL" },
	{ "FPD_SH2", "HYBRID" },
	{ "FPD_SWP", "SWAP STICKS" },
	{ "FPD_ASN", "SPEED WHILE AIMING" },
	{ "FPD_ASM", "AIMING SPEED FOR MOUSE TOO" },
	{ "FPD_IFL", "INVERT FLIGHT AND BOAT PITCH" },
	{ "FPD_TDZ", "TRIGGER DEAD ZONE" },
	{ "FPD_TMX", "TRIGGER FULL AT" },
	{ "FPD_TDG", "ON/OFF TRIGGERS ON FOOT" },
	{ "FPD_TPT", "ON/OFF POINT" },
	{ "FPD_VST", "VIBRATION STRENGTH" },
	{ "FPD_PRM", "BUTTON PROMPTS" },
	{ "FPD_PR0", "AUTO" },
	{ "FPD_PR1", "XBOX" },
	{ "FPD_PR2", "PLAYSTATION" },
	{ "FPD_PR3", "NINTENDO" },
#endif
#ifdef MODERN_AIMING
	{ "FPA_SET", "AIMING" },
	{ "FPA_MOD", "AIM MODE" },
	{ "FPA_MD0", "CLASSIC LOCK-ON" },
	{ "FPA_MD1", "ASSISTED FREE AIM" },
	{ "FPA_MD2", "FULL FREE AIM" },
	{ "FPA_DRV", "FREE AIM DRIVE-BY" },
	{ "FPA_SWT", "SMART TARGET SWITCHING" },
	{ "FPA_FRC", "AIM FRICTION" },
	{ "FPA_FRS", "AIM FRICTION STRENGTH" },
	{ "FPA_FRF", "FRICTION IN FULL FREE AIM" },
	{ "FPA_BLM", "DYNAMIC CROSSHAIR" },
	{ "FPA_HIT", "HITMARKERS" },
	{ "FPA_HSN", "HITMARKER SOUND" },
#endif
	{ "FEC_LDZ", "LEFT STICK DEAD ZONE" },
	{ "FEC_RDZ", "RIGHT STICK DEAD ZONE" },
	{ "FEC_LSX", "CONTROLLER LOOK SPEED, SIDEWAYS" },
	{ "FEC_LSY", "CONTROLLER LOOK SPEED, UP AND DOWN" },
	{ "FEC_ILX", "INVERT CONTROLLER X-AXIS" },
	{ "FEC_CST", "CAMERA STYLE" },
	{ "FEC_KST", "AIMING STYLE" },
	{ "FEC_SVC", "VICE CITY" },
	{ "FEC_SSA", "SAN ANDREAS" },
	{ "FEC_ICO", "BUTTON ICONS" },
	{ "FEV_30", "30" },
	{ "FEV_60", "60" },
	{ "FEV_75", "75" },
	{ "FEV_90", "90" },
	{ "FEV_120", "120" },
	{ "FEV_144", "144" },
	{ "FEV_165", "165" },
	{ "FEV_240", "240" },
	{ "FEV_UNL", "UNLIMITED" },
	{ "FEV_2X", "2X" },
	{ "FEV_4X", "4X" },
	{ "FEV_8X", "8X" },
	{ "FEV_16X", "16X" },
	{ "FEV_XBX", "XBOX" },
	{ "FEV_PSN", "PLAYSTATION" },
	{ "FEV_NSW", "SWITCH" },
#endif
#ifdef POST_PROCESSING
	{ "FED_CTR", "CONTRAST" },
	{ "FED_SHP", "SHARPNESS" },
	{ "FEM_FXA", "FXAA" },
	{ "FEC_GRN", "FILM GRAIN" },
	{ "FEC_VIG", "VIGNETTE" },
	{ "FEC_CHR", "CHROMATIC ABERRATION" },
#endif
#ifdef RENDER_SCALE
	{ "FEM_RSC", "RENDER SCALE" },
	{ "FEM_UPS", "UPSCALING" },
	{ "FEV_S50", "50%" },
	{ "FEV_S59", "59%" },
	{ "FEV_S67", "67%" },
	{ "FEV_S77", "77%" },
	{ "FEV_S10", "100%" },
	{ "FEV_S12", "125%" },
	{ "FEV_S15", "150%" },
	{ "FEV_S20", "200%" },
	{ "FEV_BIL", "BILINEAR" },
	{ "FEV_FSR", "FSR 1" },
#ifdef FSR_UPSCALING
	{ "FEV_FS3", "FSR 3.1" },
	{ "FEV_FS4", "FSR 4" },
#endif
#endif
#ifdef DISPLAY_OPTIONS
	{ "FEM_RFR", "REFRESH RATE" },
	{ "FEM_MON", "MONITOR" },
	{ "FED_BRL", "BORDERLESS" },
	{ "FEV_AUT", "AUTO" },
#ifdef HDR_OUTPUT
	{ "FEM_HDR", "HDR" },
	{ "FEM_HDS", "HDR BRIGHTNESS" },
	{ "FET_HDR", "HDR" },
	{ "FEH_PEK", "PEAK BRIGHTNESS" },
	{ "FEH_GBR", "GAME BRIGHTNESS" },
	{ "FEH_MBR", "HUD AND MENU BRIGHTNESS" },
	{ "FEV_NAV", "NOT AVAILABLE" },
	{ "FEV_N4", "400 NITS" },
	{ "FEV_N5", "500 NITS" },
	{ "FEV_N6", "600 NITS" },
	{ "FEV_N8", "800 NITS" },
	{ "FEV_N10", "1000 NITS" },
	{ "FEV_N12", "1200 NITS" },
	{ "FEV_N15", "1500 NITS" },
	{ "FEV_N20", "2000 NITS" },
	{ "FEV_N30", "3000 NITS" },
	{ "FEV_N40", "4000 NITS" },
#endif
	{ "FEV_HLF", "HALF" },
#endif
};

// Current words for things that have a dated name in the GXT files. Only used in English, the other languages keep their translation.
static SettingsText aModernTexts[] = {
	{ "FED_RES", "RESOLUTION" },
	{ "FEM_SCF", "DISPLAY MODE" },
	{ "FED_WIS", "ASPECT RATIO" },
	{ "FEM_PED", "PEDESTRIAN DENSITY" },
	{ "FEM_CAR", "TRAFFIC DENSITY" },
	{ "FED_AAS", "ANTI-ALIASING" },
	{ "FEM_ISL", "LOADED MAP AREA" },
	{ "FEM_2PR", "TWO-PASS TRANSPARENCY" },
	{ "FED_TRA", "MOTION BLUR" },
	{ "FED_VPL", "VEHICLE REFLECTIONS" },
	{ "FED_PRM", "CHARACTER RIM LIGHT" },
	{ "FED_RGL", "ROAD REFLECTIONS" },
	{ "FEC_FRC", "FREE-LOOK CAMERA" },
	{ "FEM_CSB", "CUTSCENE LETTERBOX" },
	{ "FEC_RED", "KEY BINDINGS" },
	{ "FET_AGS", "CONTROLLER SETTINGS" },
	{ "FEC_CCF", "BUTTON LAYOUT" },
	{ "FEC_TYP", "CONTROLLER TYPE" },
	{ "FEC_JOD", "SELECT CONTROLLER" },
	{ "FEC_JDE", "SELECTED CONTROLLER" },
	{ "FEC_JPR", "Press any button on the controller that you want to use, and it will be selected." },
	{ "FEC_IVV", "INVERT MOUSE Y-AXIS" },
	{ "FEC_ILU", "INVERT CONTROLLER Y-AXIS" },
	{ "FET_MST", "MOUSE STEERING" },
	{ "FEA_SFX", "EFFECTS VOLUME" },
	{ "FEA_3DH", "AUDIO DEVICE" },
#ifdef AUDIO_OUTPUT_MODES
	{ "FEA_OUT", "SOUND OUTPUT" },
	{ "FEA_EFX", "EFX REVERB" },
#endif
	{ "FEA_SPK", "SPEAKER SETUP" },
	{ "FEA_RAD", "RESTART AUDIO DEVICE" },
	{ "FET_DAM", "ENVIRONMENTAL REVERB" },
	{ "FED_HUD", "HUD" },
	{ "FED_RDR", "MINIMAP" },
	{ "FED_RDM", "MAP AND ICONS" },
	{ "FED_RDB", "ICONS ONLY" },
	{ "FED_MFX", "STANDARD" },
	{ "FED_NEO", "XBOX" },
};

enum
{
	COST_NONE,
	COST_LOW,
	COST_MEDIUM,
	COST_HIGH
};

static const char *aCostNames[] = { "NONE", "LOW", "MEDIUM", "HIGH" };

enum
{
	SETTING_LIVE,			// in use as soon as it's changed
	SETTING_APPLY,			// needs Apply
	SETTING_APPLY_VIDEO,	// needs Apply, and can only be changed during a game with DISPLAY_OPTIONS
	SETTING_NOTAG			// opens another page or is a button
};

struct SettingsDescription
{
	const char *key;
	uint8 type;
	uint8 gpu;
	uint8 cpu;
	uint8 vram;
	const char *text;
	const char *(*getText)(void);	// if it depends on the value
};

// Costs are estimates from what the code does with the setting, compared to the rest of this game.
static const SettingsDescription aDescriptions[] = {
	// Display
	{ "FED_RES", SETTING_APPLY_VIDEO, COST_HIGH, COST_NONE, COST_MEDIUM, "Size of the picture. Higher is sharper." },
#ifdef DISPLAY_OPTIONS
	{ "FEM_RFR", SETTING_APPLY_VIDEO, COST_NONE, COST_NONE, COST_NONE, "How often the monitor shows a new picture. Only for full screen." },
	{ "FEM_SCF", SETTING_APPLY_VIDEO, COST_NONE, COST_NONE, COST_NONE, "Borderless fills the monitor and makes it quicker to switch to other programs." },
#ifdef RW_D3D9
	{ "FEM_MON", SETTING_APPLY_VIDEO, COST_NONE, COST_NONE, COST_NONE, "The monitor the game is shown on. Full screen can only move to another one in the main menu." },
#else
	{ "FEM_MON", SETTING_APPLY_VIDEO, COST_NONE, COST_NONE, COST_NONE, "The monitor the game is shown on. Locked if there is no other one to pick." },
#endif
#else
	{ "FEM_SCF", SETTING_APPLY_VIDEO, COST_NONE, COST_NONE, COST_NONE, "Runs the game on the full screen or in a window." },
#endif
#ifdef RENDER_SCALE
	{ "FEM_RSC", SETTING_LIVE, COST_HIGH, COST_NONE, COST_MEDIUM, "Resolution of the world, not of the HUD. Lower is faster, above 100% is smoother." },
#ifdef FSR_UPSCALING
	{ "FEM_UPS", SETTING_LIVE, COST_MEDIUM, COST_LOW, COST_MEDIUM, "Fills the screen below 100%. FSR 3.1 and 4 look best, also at 100%, and replace MSAA and FXAA." },
#else
	{ "FEM_UPS", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Fills the screen when render scale is below 100%. FSR 1 is sharper than bilinear." },
#endif
#endif
	{ "FED_WIS", SETTING_LIVE, COST_LOW, COST_LOW, COST_NONE, "Shape of the picture. Auto follows the resolution." },
#ifdef DISPLAY_OPTIONS
	{ "FEM_VSC", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Stops tearing by waiting for the screen. Half is 30 frames on a 60 Hz screen." },
#else
	{ "FEM_VSC", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Stops tearing by waiting for the screen. Controls can feel slightly slower." },
#endif
#ifdef EXTRA_SETTINGS
	{ "FEM_FRC", SETTING_LIVE, COST_HIGH, COST_HIGH, COST_NONE, "Highest frame rate. The game was made for 30. V-Sync can still limit it." },
#else
	{ "FEM_FRM", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Holds the game at 30 frames per second, the speed it was made for." },
#endif
	{ "FED_BRI", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Makes the picture darker or brighter." },
#ifdef POST_PROCESSING
	{ "FED_CTR", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Difference between dark and bright parts of the game. The middle is the original look." },
	{ "FED_SHP", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Brings out fine detail. Helps against the blur of FXAA." },
#endif
#ifdef HDR_OUTPUT
	{ "FEM_HDR", SETTING_APPLY_VIDEO, COST_LOW, COST_NONE, COST_MEDIUM, "Makes lights, fire and the sun brighter than white. Turn on HDR in Windows first." },
	{ "FEM_HDS", SETTING_NOTAG, 0, 0, 0, "How bright the game, the HUD and lights are. Only used with HDR." },
	{ "FEH_PEK", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "The brightest your monitor can get. Auto uses what the monitor tells Windows." },
	{ "FEH_GBR", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How bright white things are in the game. Lights can be brighter than this." },
	{ "FEH_MBR", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How bright the HUD, menus and loading screens are." },
#endif
	// Graphics
	{ "FEM_LOD", SETTING_LIVE, COST_MEDIUM, COST_MEDIUM, COST_LOW, "How far away buildings and objects keep their full detail." },
	{ "FEM_PED", SETTING_LIVE, COST_LOW, COST_MEDIUM, COST_LOW, "How many people walk the streets." },
	{ "FEM_CAR", SETTING_LIVE, COST_LOW, COST_MEDIUM, COST_LOW, "How many cars are on the road." },
	{ "FED_AAS", SETTING_APPLY_VIDEO, COST_MEDIUM, COST_NONE, COST_HIGH, "Smooths jagged edges. Higher is smoother." },
#ifdef POST_PROCESSING
	{ "FEM_FXA", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Smooths all edges in the finished picture, also of plants and wires. Slightly blurry." },
#endif
	{ "FEM_ISL", SETTING_APPLY, COST_NONE, COST_LOW, COST_HIGH, "How much of the map stays loaded. Higher means less loading between islands." },
	{ "FEM_2PR", SETTING_LIVE, COST_LOW, COST_LOW, COST_NONE, "Draws see-through edges in two passes, like the PS2 version." },
	{ "FED_CLF", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Tints the picture. Normal is the PS2 look, Mobile is the phone version's." },
	{ "FED_TRA", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Adds the PS2 colour tint and light trails." },
	{ "FED_VPL", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "How car paint reflects light. Xbox is closer to the Xbox version." },
	{ "FED_PRM", SETTING_LIVE, COST_LOW, COST_NONE, COST_NONE, "Adds a soft light around the edges of people." },
	{ "FED_WLM", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Uses baked light maps on parts of the world that have them." },
	{ "FED_RGL", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Adds shine to roads." },
#ifdef EXTRA_SETTINGS
	{ "FEM_AFL", SETTING_LIVE, COST_LOW, COST_NONE, COST_NONE, "Keeps roads and walls sharp when you see them at an angle." },
	{ "FEM_PRT", SETTING_LIVE, COST_LOW, COST_LOW, COST_NONE, "How much smoke, dust and sparks there are." },
#endif
	// Camera
#ifdef EXTRA_SETTINGS
	{ "FEC_FOV", SETTING_LIVE, COST_LOW, COST_LOW, COST_NONE, "How much you see around you. Not used by scopes and cutscenes." },
	{ "FEC_SHK", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How much explosions and crashes shake the picture." },
	{ "FED_FLR", SETTING_LIVE, COST_LOW, COST_NONE, COST_NONE, "Shows light spots across the picture when you look at the sun or headlights." },
#endif
#ifdef POST_PROCESSING
	{ "FEC_GRN", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Adds moving noise, like on old film." },
	{ "FEC_VIG", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Darkens the corners of the picture." },
	{ "FEC_CHR", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Splits colours near the corners, like a cheap camera lens." },
#endif
	{ "FED_MBL", SETTING_LIVE, COST_LOW, COST_NONE, COST_LOW, "Blends in the last frame, which leaves a trail behind movement." },
	{ "FEC_FRC", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Lets you turn the camera freely. Always on with San Andreas style." },
	{ "FEC_CST", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "San Andreas: free camera that turns back late, and aims over the shoulder." },
	{ "FEM_CSB", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Shows black bars above and below cutscenes." },
	// Controls
	{ "FET_STI", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Standard aims with the mouse. Classic uses the GTA III controls." },
	{ "FEC_KST", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "San Andreas: free aim. Needs that camera style and Standard controls." },
	{ "FEC_RED", SETTING_NOTAG, 0, 0, 0, "Change which keys and buttons do what." },
	{ "FET_AGS", SETTING_NOTAG, 0, 0, 0, "Button layout, vibration and controller type." },
	{ "FEC_JOD", SETTING_NOTAG, 0, 0, 0, "Pick the controller to play with." },
	{ "FEC_MOU", SETTING_NOTAG, 0, 0, 0, "Mouse speed, inverted look and mouse steering." },
	{ "FEC_MSH", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How far the view turns when you move the mouse." },
	{ "FEC_IVV", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Swaps up and down when you look with the mouse." },
	{ "FEC_ILU", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Swaps up and down when you look with a controller." },
	{ "FEC_ILX", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Swaps left and right when you look with a controller." },
	{ "FET_MST", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Steers cars with the mouse. Only for Standard controls." },
#ifdef EXTRA_SETTINGS
#ifdef PAD_SETTINGS
	{ "FPD_SET", SETTING_NOTAG, 0, 0, 0, "Sticks, triggers, vibration, button layout, and a test screen." },
	{ "FPD_LAY", SETTING_NOTAG, 0, 0, 0, "Setup 1 to 5, and the picture of the controller." },
	{ "FPD_STK", SETTING_NOTAG, 0, 0, 0, "Dead zones, range and curves of both sticks." },
	{ "FPD_LOK", SETTING_NOTAG, 0, 0, 0, "Look and aiming speed, and inverted directions." },
	{ "FPD_TRG", SETTING_NOTAG, 0, 0, 0, "Where the triggers start and end, vibration and button prompts." },
	{ "FPD_TST", SETTING_NOTAG, 0, 0, 0, "Shows what the controller does, to find drift and worn sticks." },
	{ "FPD_RST", SETTING_NOTAG, 0, 0, 0, "Asks first. Keeps your setup, key bindings, video and audio." },
	{ "FPD_LOU", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Where the left stick counts as all the way out. Lower it if yours is worn." },
	{ "FPD_ROU", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Where the right stick counts as all the way out. Lower it if yours is worn." },
	{ "FPD_LCU", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Precision: finer near the middle. Aggressive: fast sooner." },
	{ "FPD_RCU", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Precision: finer near the middle. Aggressive: fast sooner." },
	{ "FPD_SHP", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Radial: round and smooth. Axial: every axis alone. Hybrid: easier straights." },
	{ "FPD_SWP", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Move and steer with the right stick, look with the left. Not in menus." },
	{ "FPD_ASN", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How fast the view turns while you hold the target button." },
	{ "FPD_ASM", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Uses the speed above for the mouse too." },
	{ "FPD_IFL", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Swaps up and down of the left stick in aircraft and boats." },
	{ "FPD_TDZ", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How far the triggers have to move before they do something." },
	{ "FPD_TMX", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Where the triggers count as pressed all the way." },
	{ "FPD_TDG", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Makes them switches on foot, for a clear point to fire and aim." },
	{ "FPD_TPT", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Where they switch, if the setting above is on." },
	{ "FEC_VIB", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Lets the controller shake." },
	{ "FPD_VST", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How strong it shakes. Change it to feel it." },
	{ "FPD_PRM", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "The buttons in menus and help texts. Auto uses those of your controller." },
#endif
#ifdef MODERN_AIMING
	{ "FPA_SET", SETTING_NOTAG, 0, 0, 0, "Lock-on or free aim, aim friction, the crosshair and hitmarkers." },
	{ "FPA_MOD", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Free aim needs San Andreas for both camera and aiming style." },
	{ "FPA_DRV", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Shoots at the crosshair from vehicles. Off: look left or right, then fire." },
	{ "FPA_SWT", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Flick the right stick to lock on to the next threat on that side." },
	{ "FPA_FRC", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Slows the stick a little while the crosshair is on a threat." },
	{ "FPA_FRS", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How much slower that is." },
	{ "FPA_FRF", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Otherwise friction is only for assisted free aim." },
	{ "FPA_BLM", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "It grows with shots and moving. Free aim shots still hit the middle." },
	{ "FPA_HIT", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "White: hit. Gold: head. Red with a second tick: dead." },
	{ "FPA_HSN", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "A quiet click for every hit." },
#endif
	{ "FEC_LDZ", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How far the left stick has to move before it does something." },
	{ "FEC_RDZ", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How far the right stick has to move before it does something." },
	{ "FEC_LSX", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How fast a controller turns the view left and right." },
	{ "FEC_LSY", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "How fast a controller turns the view up and down." },
	{ "FEC_ICO", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "The controller buttons that are shown in help texts." },
#endif
	// Audio
	{ "FEA_MUS", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Volume of the radio and music." },
	{ "FEA_SFX", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Volume of voices, cars, weapons and the city." },
	{ "FEA_MPB", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Makes your own MP3 station louder." },
	{ "FEA_3DH", SETTING_APPLY, COST_NONE, COST_LOW, COST_NONE, "The device that plays the game's sound." },
#ifdef AUDIO_OUTPUT_MODES
	// Each mode has its own text
	{ "FEA_OUT", SETTING_LIVE, COST_NONE, COST_LOW, COST_NONE, nil, COutputMode::GetModeDescription },
	{ "FEA_EFX", SETTING_LIVE, COST_NONE, COST_LOW, COST_NONE, nil, COutputMode::GetEffectsDescription },
#endif
#ifdef AUDIO_OAL
	{ "FEA_SPK", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Not used by this version: OpenAL follows your system's speaker setup." },
#else
	{ "FEA_SPK", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Matches the sound to headphones, two speakers or four." },
#endif
	{ "FET_DAM", SETTING_LIVE, COST_NONE, COST_LOW, COST_NONE, "Adds echo that fits the place you are in." },
	{ "FEA_RSS", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "The station that plays in this menu." },
	{ "FEA_RAD", SETTING_NOTAG, 0, 0, 0, "Press it if the sound is gone or plays on the wrong device." },
	// Accessibility
	{ "FED_SUB", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Shows speech as text." },
	{ "FED_HUD", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Shows health, money, weapon and time." },
	{ "FED_RDR", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Shows the minimap with the map, with icons only, or not at all." },
	{ "MAP_LEG", SETTING_LIVE, COST_NONE, COST_NONE, COST_NONE, "Shows what each map symbol means." },
	// Buttons
	{ "FET_APP", SETTING_NOTAG, 0, 0, 0, "Use the changes on this tab that are waiting." },
	{ "FET_RVT", SETTING_NOTAG, 0, 0, 0, "Put this tab back to how it was when you opened Settings." },
	{ "FET_DEF", SETTING_NOTAG, 0, 0, 0, "Set this tab to its defaults. Resolution and display mode stay the same." },
};

// ---- Helpers

static CMenuScreenCustom::CMenuEntry&
GetEntry(int32 screen, int32 option)
{
	return aScreens[screen].m_aEntries[option];
}

static int32
GetTabIndex(int32 screen)
{
	for (int32 i = 0; i < NUM_TABS; i++) {
		if (aTabs[i].screen == screen)
			return i;
	}
	return -1;
}

// Their settings belong to Revert and Reset of the tab. Those only look at CFO entries here.
struct SettingsSubPage
{
	int32 screen;
	int32 tab;
};

static const SettingsSubPage aSubPages[] = {
#ifdef HDR_OUTPUT
	{ MENUPAGE_HDR_SETTINGS, MENUPAGE_DISPLAY_SETTINGS },
#endif
#ifdef PAD_SETTINGS
	{ MENUPAGE_PAD_STICKS, MENUPAGE_CONTROLLER_PC },
	{ MENUPAGE_PAD_LOOK, MENUPAGE_CONTROLLER_PC },
	{ MENUPAGE_PAD_TRIGGERS, MENUPAGE_CONTROLLER_PC },
#endif
#ifdef MODERN_AIMING
	{ MENUPAGE_AIMING, MENUPAGE_CONTROLLER_PC },
#endif
	{ MENUPAGE_NONE, MENUPAGE_NONE } // so it's never empty
};
#define NUM_SUBPAGES ((int32)ARRAY_SIZE(aSubPages) - 1)

static bool
HasSubPageSettings(int32 screen)
{
	for (int32 i = 0; i < NUM_SUBPAGES; i++) {
		if (aSubPages[i].screen == screen)
			return true;
	}
	return false;
}

// Pages that are opened from a tab, so they belong to the same visit to the settings
static bool
IsSubPage(int32 screen)
{
	if (HasSubPageSettings(screen))
		return true;

	switch (screen) {
	case MENUPAGE_KEYBOARD_CONTROLS:
	case MENUPAGE_MOUSE_CONTROLS:
#ifdef PAD_SETTINGS
	case MENUPAGE_PAD_SETUP:
	case MENUPAGE_PAD_TEST:
	case MENUPAGE_PAD_RESET:
#endif
#ifdef GAMEPAD_MENU
	case MENUPAGE_CONTROLLER_SETTINGS:
#endif
#ifdef DETECT_JOYSTICK_MENU
	case MENUPAGE_DETECT_JOYSTICK:
#endif
		return true;
	}
	return false;
}

static bool
IsTabAvailable(int32 tab)
{
	return aTabs[tab].screen != MENUPAGE_SOUND_SETTINGS || FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER;
}

static bool
IsMultiSamplingEntry(const CMenuScreenCustom::CMenuEntry &entry)
{
	return entry.m_Action == MENUACTION_CFO_DYNAMIC && strcmp(entry.m_EntryName, "FED_AAS") == 0;
}

static bool
IsWindowedEntry(const CMenuScreenCustom::CMenuEntry &entry)
{
#ifdef DISPLAY_OPTIONS
	return entry.m_Action == MENUACTION_CFO_SELECT && entry.m_CFO->value == &CDisplayOptions::ms_nScreenMode;
#else
	return entry.m_Action == MENUACTION_CFO_SELECT && entry.m_CFO->value == &FrontEndMenuManager.m_nPrefsWindowed;
#endif
}

#ifdef DISPLAY_OPTIONS
static bool
IsRefreshRateEntry(const CMenuScreenCustom::CMenuEntry &entry)
{
	return entry.m_Action == MENUACTION_CFO_DYNAMIC && entry.m_CFODynamic->drawFunc == CDisplayOptions::DrawRefreshRate;
}

static bool
IsMonitorEntry(const CMenuScreenCustom::CMenuEntry &entry)
{
	return entry.m_Action == MENUACTION_CFO_DYNAMIC && entry.m_CFODynamic->drawFunc == CDisplayOptions::DrawMonitor;
}

static bool
IsVSyncEntry(const CMenuScreenCustom::CMenuEntry &entry)
{
	return entry.m_Action == MENUACTION_CFO_DYNAMIC && entry.m_CFODynamic->drawFunc == CDisplayOptions::DrawVSync;
}
#endif

#ifdef HDR_OUTPUT
static bool
IsHDREntry(const CMenuScreenCustom::CMenuEntry &entry)
{
	return entry.m_Action == MENUACTION_CFO_DYNAMIC && entry.m_CFODynamic->drawFunc == CHDR::Draw;
}
#endif

static bool
IsVideoEntry(const CMenuScreenCustom::CMenuEntry &entry)
{
#ifdef DISPLAY_OPTIONS
	if (IsRefreshRateEntry(entry) || IsMonitorEntry(entry))
		return true;
#endif
#ifdef HDR_OUTPUT
	if (IsHDREntry(entry))
		return true;
#endif
	return entry.m_Action == MENUACTION_SCREENRES || IsWindowedEntry(entry) || IsMultiSamplingEntry(entry);
}

static bool
IsPending(const CMenuScreenCustom::CMenuEntry &entry)
{
	if (entry.m_Action == MENUACTION_SCREENRES)
		return FrontEndMenuManager.m_nDisplayVideoMode != FrontEndMenuManager.m_nPrefsVideoMode;
	if (entry.m_Action == MENUACTION_AUDIOHW)
		return FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER
			&& FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != DMAudio.GetCurrent3DProviderIndex();
#ifdef MULTISAMPLING
	if (IsMultiSamplingEntry(entry))
		return FrontEndMenuManager.m_nDisplayMSAALevel != FrontEndMenuManager.m_nPrefsMSAALevel;
#endif
#ifdef DISPLAY_OPTIONS
	if (IsRefreshRateEntry(entry))
		return CDisplayOptions::IsRefreshRatePending();
	if (IsMonitorEntry(entry))
		return CDisplayOptions::IsMonitorPending();
#endif
#ifdef HDR_OUTPUT
	if (IsHDREntry(entry))
		return CHDR::IsPending();
#endif
	if (entry.m_Action == MENUACTION_CFO_SELECT && entry.m_CFOSelect->onlyApplyOnEnter)
		return entry.m_CFOSelect->displayedValue != *(int8*)entry.m_CFO->value;
	return false;
}

// ---- Video mode changes. The new mode isn't saved until it's confirmed, so that a restart brings back the old one.

struct VideoState
{
	int32 mode; // -1 = find it by size, after changing the monitor
	int32 width, height, depth;
	int32 screenMode;
	int32 monitor;
	int32 refreshRate;
	int8 msaaLevel;
	bool hdr;

	bool operator!=(const VideoState &other) const {
		return mode != other.mode || screenMode != other.screenMode || msaaLevel != other.msaaLevel || monitor != other.monitor || refreshRate != other.refreshRate || hdr != other.hdr;
	}
};

bool CSettingsMenu::ms_bConfirmingVideo = false;
static VideoState oldVideoState;
static uint32 confirmStartTime;
static bool confirmTimerStarted;
static bool keepSelected;

static VideoState
GetVideoState(void)
{
	VideoState state;
	state.mode = FrontEndMenuManager.m_nPrefsVideoMode;
	state.width = FrontEndMenuManager.m_nPrefsWidth;
	state.height = FrontEndMenuManager.m_nPrefsHeight;
	state.depth = FrontEndMenuManager.m_nPrefsDepth;
	state.monitor = FrontEndMenuManager.m_nPrefsSubsystem;
#ifdef DISPLAY_OPTIONS
	state.screenMode = CDisplayOptions::ms_nScreenMode;
	state.refreshRate = CDisplayOptions::ms_nRefreshRate;
#else
	state.screenMode = FrontEndMenuManager.m_nPrefsWindowed;
	state.refreshRate = 0;
#endif
#ifdef MULTISAMPLING
	state.msaaLevel = FrontEndMenuManager.m_nPrefsMSAALevel;
#else
	state.msaaLevel = 0;
#endif
#ifdef HDR_OUTPUT
	state.hdr = CHDR::ms_bEnabled;
#else
	state.hdr = false;
#endif
	return state;
}

static void
ChangeVideo(const VideoState &state)
{
#ifdef DISPLAY_OPTIONS
	if (state.mode >= 0)
		FrontEndMenuManager.m_nPrefsVideoMode = FrontEndMenuManager.m_nDisplayVideoMode = state.mode;
	FrontEndMenuManager.m_nPrefsWidth = state.width;
	FrontEndMenuManager.m_nPrefsHeight = state.height;
	FrontEndMenuManager.m_nPrefsDepth = state.depth;
	FrontEndMenuManager.m_nPrefsSubsystem = state.monitor;
	CDisplayOptions::SetScreenMode(state.screenMode);
	CDisplayOptions::ms_nRefreshRate = state.refreshRate;
	CDisplayOptions::DiscardPending();
#else
	FrontEndMenuManager.m_nPrefsVideoMode = FrontEndMenuManager.m_nDisplayVideoMode = state.mode;
	FrontEndMenuManager.m_nPrefsWindowed = state.screenMode;
#endif
#ifdef MULTISAMPLING
	FrontEndMenuManager.m_nPrefsMSAALevel = FrontEndMenuManager.m_nDisplayMSAALevel = state.msaaLevel;
#endif
#ifdef HDR_OUTPUT
	CHDR::ms_bEnabled = CHDR::ms_bDisplayEnabled = state.hdr;
#endif
	CSettingsMenu::DiscardPendingChanges(); // sync displayed values

	_psSelectScreenVM(state.mode);
	DMAudio.ChangeMusicMode(MUSICMODE_FRONTEND);
	DMAudio.Service();
	FrontEndMenuManager.CentreMousePointer();
	FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
}

static bool
SetVideoState(const VideoState &state)
{
#ifdef DISPLAY_OPTIONS
	VideoState previousState = GetVideoState();
	ChangeVideo(state);
	if (CDisplayOptions::ms_bChangeFailed) {
		ChangeVideo(previousState);
		FrontEndMenuManager.SetHelperText(5);
		return false;
	}
#else
	ChangeVideo(state);
#endif
	return true;
}

static bool
CanChangeVideo(void)
{
#ifdef DISPLAY_OPTIONS
	return true;
#else
	return FrontEndMenuManager.m_bGameNotLoaded;
#endif
}

// ---- Reading and writing the value of any option

#ifdef AUDIO_OUTPUT_MODES
static bool
IsSoundOutputEntry(const CMenuScreenCustom::CMenuEntry &entry)
{
	return entry.m_Action == MENUACTION_CFO_DYNAMIC && entry.m_CFODynamic->drawFunc == COutputMode::DrawMode;
}

static bool
IsReverbEntry(const CMenuScreenCustom::CMenuEntry &entry)
{
	return entry.m_Action == MENUACTION_CFO_DYNAMIC && entry.m_CFODynamic->drawFunc == COutputMode::DrawEffects;
}
#endif

static bool
GetValue(const CMenuScreenCustom::CMenuEntry &entry, float &value)
{
#ifdef AUDIO_OUTPUT_MODES
	if (IsSoundOutputEntry(entry)) {
		value = COutputMode::ms_nMode;
		return true;
	}
	if (IsReverbEntry(entry)) {
		value = COutputMode::GetEffects();
		return true;
	}
#endif
#ifdef DISPLAY_OPTIONS
	if (IsVSyncEntry(entry)) {
		value = CDisplayOptions::GetVSync();
		return true;
	}
#endif

	switch (entry.m_Action) {
	case MENUACTION_BRIGHTNESS: value = FrontEndMenuManager.m_PrefsBrightness; break;
	case MENUACTION_DRAWDIST: value = FrontEndMenuManager.m_PrefsLOD; break;
	case MENUACTION_FRAMESYNC: value = FrontEndMenuManager.m_PrefsVsyncDisp; break;
	case MENUACTION_FRAMELIMIT: value = FrontEndMenuManager.m_PrefsFrameLimiter; break;
	case MENUACTION_TRAILS: value = CMBlur::BlurOn; break;
	case MENUACTION_SUBTITLES: value = FrontEndMenuManager.m_PrefsShowSubtitles; break;
	case MENUACTION_WIDESCREEN: value = FrontEndMenuManager.m_PrefsUseWideScreen; break;
	case MENUACTION_LEGENDS: value = FrontEndMenuManager.m_PrefsShowLegends; break;
	case MENUACTION_RADARMODE: value = FrontEndMenuManager.m_PrefsRadarMode; break;
	case MENUACTION_HUD: value = FrontEndMenuManager.m_PrefsShowHud; break;
	case MENUACTION_MUSICVOLUME: value = FrontEndMenuManager.m_PrefsMusicVolume; break;
	case MENUACTION_SFXVOLUME: value = FrontEndMenuManager.m_PrefsSfxVolume; break;
	case MENUACTION_MP3VOLUMEBOOST: value = FrontEndMenuManager.m_PrefsMP3BoostVolume; break;
	case MENUACTION_AUDIOHW: value = DMAudio.GetCurrent3DProviderIndex(); break;
	case MENUACTION_SPEAKERCONF: value = FrontEndMenuManager.m_PrefsSpeakers; break;
	case MENUACTION_DYNAMICACOUSTIC: value = FrontEndMenuManager.m_PrefsDMA; break;
	case MENUACTION_RADIO: value = FrontEndMenuManager.m_PrefsRadioStation; break;
	case MENUACTION_CTRLMETHOD: value = FrontEndMenuManager.m_ControlMethod; break;
	case MENUACTION_CFO_SLIDER: value = *(float*)entry.m_CFO->value; break;
	case MENUACTION_CFO_SELECT: value = *(int8*)entry.m_CFO->value; break;
	default:
		return false;
	}
	return true;
}

static void
SetValue(CMenuScreenCustom::CMenuEntry &entry, float value)
{
	float oldValue;
	if (!GetValue(entry, oldValue) || oldValue == value)
		return;

#ifdef AUDIO_OUTPUT_MODES
	if (IsSoundOutputEntry(entry)) {
		COutputMode::SetMode(value);
		return;
	}
	if (IsReverbEntry(entry)) {
		COutputMode::SetEffects(value);
		return;
	}
#endif

#ifdef DISPLAY_OPTIONS
	if (IsVSyncEntry(entry)) {
		CDisplayOptions::SetVSync(value);
		return;
	}
#endif

	switch (entry.m_Action) {
	case MENUACTION_BRIGHTNESS:
		FrontEndMenuManager.m_PrefsBrightness = value;
		break;
	case MENUACTION_DRAWDIST:
		FrontEndMenuManager.m_PrefsLOD = value;
		CRenderer::ms_lodDistScale = value;
		break;
	case MENUACTION_FRAMESYNC:
		FrontEndMenuManager.m_PrefsVsync = FrontEndMenuManager.m_PrefsVsyncDisp = value;
		break;
	case MENUACTION_FRAMELIMIT:
		FrontEndMenuManager.m_PrefsFrameLimiter = value;
		break;
	case MENUACTION_TRAILS:
		CMBlur::BlurOn = value != 0.0f;
		break;
	case MENUACTION_SUBTITLES:
		FrontEndMenuManager.m_PrefsShowSubtitles = value;
		break;
	case MENUACTION_WIDESCREEN:
		FrontEndMenuManager.m_PrefsUseWideScreen = value;
		break;
	case MENUACTION_LEGENDS:
		FrontEndMenuManager.m_PrefsShowLegends = value;
		break;
	case MENUACTION_RADARMODE:
		FrontEndMenuManager.m_PrefsRadarMode = value;
		break;
	case MENUACTION_HUD:
		FrontEndMenuManager.m_PrefsShowHud = value != 0.0f;
		break;
	case MENUACTION_MUSICVOLUME:
		FrontEndMenuManager.m_PrefsMusicVolume = value;
		DMAudio.SetMusicMasterVolume(FrontEndMenuManager.m_PrefsMusicVolume);
		break;
	case MENUACTION_SFXVOLUME:
		FrontEndMenuManager.m_PrefsSfxVolume = value;
		DMAudio.SetEffectsMasterVolume(FrontEndMenuManager.m_PrefsSfxVolume);
		break;
	case MENUACTION_MP3VOLUMEBOOST:
		FrontEndMenuManager.m_PrefsMP3BoostVolume = value;
		DMAudio.SetMP3BoostVolume(FrontEndMenuManager.m_PrefsMP3BoostVolume);
		break;
	case MENUACTION_AUDIOHW:
		FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = DMAudio.SetCurrent3DProvider((int8)value);
		break;
	case MENUACTION_SPEAKERCONF:
		FrontEndMenuManager.m_PrefsSpeakers = value;
		DMAudio.SetSpeakerConfig(FrontEndMenuManager.m_PrefsSpeakers);
		break;
	case MENUACTION_DYNAMICACOUSTIC:
		FrontEndMenuManager.m_PrefsDMA = value;
		DMAudio.SetDynamicAcousticModelingStatus(FrontEndMenuManager.m_PrefsDMA);
		break;
	case MENUACTION_RADIO:
		FrontEndMenuManager.m_PrefsRadioStation = value;
		DMAudio.SetRadioInCar(FrontEndMenuManager.m_PrefsRadioStation);
		DMAudio.PlayFrontEndTrack(FrontEndMenuManager.m_PrefsRadioStation, TRUE);
		break;
	case MENUACTION_CTRLMETHOD:
		FrontEndMenuManager.m_ControlMethod = value;
		CCamera::m_bUseMouse3rdPerson = !FrontEndMenuManager.m_ControlMethod;
		break;
	case MENUACTION_CFO_SLIDER:
		*(float*)entry.m_CFO->value = value;
		if (entry.m_CFOSlider->changeFunc)
			entry.m_CFOSlider->changeFunc(oldValue, value);
		break;
	case MENUACTION_CFO_SELECT:
		*(int8*)entry.m_CFO->value = entry.m_CFOSelect->lastSavedValue = entry.m_CFOSelect->displayedValue = value;
		if (entry.m_CFOSelect->changeFunc)
			entry.m_CFOSelect->changeFunc(oldValue, value);
		break;
	}
}

// ---- Values from when the settings were opened, for Revert

struct ControlsState
{
	CControllerConfigManager::tControllerConfigBind bindings[MAX_CONTROLLERACTIONS][MAX_CONTROLLERTYPES];
	float mouseAccelHorzntl;
	float mouseAccelVertical;
	bool invertMouse;
	bool disableMouseSteering;
	bool useMouse3rdPerson;
	bool headBob;
	bool invertPad;
	bool invertPadX;
#ifdef GAMEPAD_MENU
	int16 padMode;
	int8 preferredSetup;
	bool useVibration;
	int8 controllerType;
#endif
};

static float aSavedValues[NUM_TABS][NUM_MENUROWS];
static VideoState savedVideoState;
static float aSavedSubPageValues[NUM_SUBPAGES + 1][NUM_MENUROWS];
static ControlsState savedControls;

static void
SaveValuesForRevert(void)
{
	for (int32 tab = 0; tab < NUM_TABS; tab++) {
		for (int32 i = 0; i < NUM_MENUROWS; i++)
			GetValue(GetEntry(aTabs[tab].screen, i), aSavedValues[tab][i]);
	}
	savedVideoState = GetVideoState();
	for (int32 i = 0; i < NUM_SUBPAGES; i++) {
		for (int32 j = 0; j < NUM_MENUROWS; j++)
			GetValue(GetEntry(aSubPages[i].screen, j), aSavedSubPageValues[i][j]);
	}

	for (int32 i = 0; i < MAX_CONTROLLERACTIONS; i++) {
		for (int32 j = 0; j < MAX_CONTROLLERTYPES; j++)
			savedControls.bindings[i][j] = ControlsManager.m_aSettings[i][j];
	}
	savedControls.mouseAccelHorzntl = TheCamera.m_fMouseAccelHorzntl;
	savedControls.mouseAccelVertical = TheCamera.m_fMouseAccelVertical;
	savedControls.invertMouse = MousePointerStateHelper.bInvertVertically;
	savedControls.disableMouseSteering = CVehicle::m_bDisableMouseSteering;
	savedControls.useMouse3rdPerson = CCamera::m_bUseMouse3rdPerson;
	savedControls.headBob = TheCamera.m_bHeadBob;
	savedControls.invertPad = CPad::bInvertLook4Pad;
	savedControls.invertPadX = CPad::bInvertLookX4Pad;
#ifdef GAMEPAD_MENU
	savedControls.padMode = CPad::GetPad(0)->Mode;
	savedControls.preferredSetup = CPad::ms_nPreferredSetup;
	savedControls.useVibration = FrontEndMenuManager.m_PrefsUseVibration;
	savedControls.controllerType = FrontEndMenuManager.m_PrefsControllerType;
#endif
}

static void
RevertControls(void)
{
	for (int32 i = 0; i < MAX_CONTROLLERACTIONS; i++) {
		for (int32 j = 0; j < MAX_CONTROLLERTYPES; j++)
			ControlsManager.m_aSettings[i][j] = savedControls.bindings[i][j];
	}
	TheCamera.m_fMouseAccelHorzntl = savedControls.mouseAccelHorzntl;
	TheCamera.m_fMouseAccelVertical = savedControls.mouseAccelVertical;
	MousePointerStateHelper.bInvertVertically = savedControls.invertMouse;
	CVehicle::m_bDisableMouseSteering = savedControls.disableMouseSteering;
	CCamera::m_bUseMouse3rdPerson = savedControls.useMouse3rdPerson;
	TheCamera.m_bHeadBob = savedControls.headBob;
	CPad::bInvertLook4Pad = savedControls.invertPad;
	CPad::bInvertLookX4Pad = savedControls.invertPadX;
#ifdef GAMEPAD_MENU
	CPad::GetPad(0)->Mode = savedControls.padMode;
	CPad::ms_nPreferredSetup = savedControls.preferredSetup;
	FrontEndMenuManager.m_PrefsUseVibration = savedControls.useVibration;
	if (FrontEndMenuManager.m_PrefsControllerType != savedControls.controllerType) {
		FrontEndMenuManager.m_PrefsControllerType = savedControls.controllerType;
		FrontEndMenuManager.LoadController(savedControls.controllerType);
	}
#endif
#ifdef LOAD_INI_SETTINGS
	SaveINIControllerSettings();
#endif
}

// ---- Defaults. Same values as a fresh install.

static bool
GetDefault(const CMenuScreenCustom::CMenuEntry &entry, float &value)
{
#ifdef EXTRA_SETTINGS
	if ((entry.m_Action == MENUACTION_CFO_SELECT || entry.m_Action == MENUACTION_CFO_SLIDER) && CExtraSettings::GetDefault(entry.m_CFO->value, value))
		return true;
#endif
#ifdef POST_PROCESSING
	if ((entry.m_Action == MENUACTION_CFO_SELECT || entry.m_Action == MENUACTION_CFO_SLIDER) && CPostProcessing::GetDefault(entry.m_CFO->value, value))
		return true;
#endif
#ifdef HDR_OUTPUT
	if ((entry.m_Action == MENUACTION_CFO_SELECT || entry.m_Action == MENUACTION_CFO_SLIDER) && CHDR::GetDefault(entry.m_CFO->value, value))
		return true;
#endif
#ifdef RENDER_SCALE
	if (entry.m_Action == MENUACTION_CFO_SELECT && CRenderScale::GetDefault(entry.m_CFO->value, value))
		return true;
#endif

#ifdef DISPLAY_OPTIONS
	if (IsVSyncEntry(entry)) {
		value = CDisplayOptions::VSYNC_ON;
		return true;
	}
#endif

	switch (entry.m_Action) {
	case MENUACTION_BRIGHTNESS: value = 256.0f; return true;
	case MENUACTION_DRAWDIST: value = 1.2f; return true;
	case MENUACTION_FRAMESYNC: value = 1.0f; return true;
	case MENUACTION_FRAMELIMIT: value = 1.0f; return true;
	case MENUACTION_TRAILS: value = 0.0f; return true;
	case MENUACTION_SUBTITLES: value = 0.0f; return true;
#ifdef ASPECT_RATIO_SCALE
	case MENUACTION_WIDESCREEN: value = AR_AUTO; return true;
#else
	case MENUACTION_WIDESCREEN: value = 0.0f; return true;
#endif
	case MENUACTION_LEGENDS: value = 1.0f; return true;
	case MENUACTION_RADARMODE: value = 0.0f; return true;
	case MENUACTION_HUD: value = 1.0f; return true;
	case MENUACTION_CFO_SELECT:
		break;
	default:
		return false;
	}

	if (IsVideoEntry(entry))
		return false;

	value = 0.0f; // all of the other ones are off/low by default
#ifdef CUTSCENE_BORDERS_SWITCH
	if (entry.m_CFO->value == &CMenuManager::m_PrefsCutsceneBorders)
		value = 1.0f;
#endif
#ifdef PS2_ALPHA_TEST
	if (entry.m_CFO->value == &gPS2alphaTest)
		value = 1.0f;
#endif
#ifdef EXTENDED_COLOURFILTER
	if (entry.m_CFO->value == &CPostFX::EffectSwitch)
		value = CPostFX::POSTFX_NORMAL;
#endif
	return true;
}

// ---- Class functions

bool
CSettingsMenu::IsTab(int32 screen)
{
	return GetTabIndex(screen) != -1;
}

bool
CSettingsMenu::IsFooterOption(int32 screen, int32 option)
{
	int32 numOptions = GetNumberOfMenuOptions(screen);
	return IsTab(screen) && option >= numOptions - NUM_FOOTER_OPTIONS && option < numOptions;
}

bool
CSettingsMenu::IsStagedOption(int32 screen, int32 option)
{
	if (!IsTab(screen))
		return false;

	CMenuScreenCustom::CMenuEntry &entry = GetEntry(screen, option);
	return IsVideoEntry(entry) || entry.m_Action == MENUACTION_AUDIOHW ||
		entry.m_Action == MENUACTION_CFO_SELECT && entry.m_CFOSelect->onlyApplyOnEnter;
}

bool
CSettingsMenu::HasPendingChanges(void)
{
	if (!IsTab(FrontEndMenuManager.m_nCurrScreen))
		return false;

	for (int32 i = 0; i < NUM_MENUROWS; i++) {
		if (IsPending(GetEntry(FrontEndMenuManager.m_nCurrScreen, i)))
			return true;
	}
	return false;
}

static wchar*
FindText(SettingsText *texts, int32 num, const char *key)
{
	for (int32 i = 0; i < num; i++) {
		if (strcmp(texts[i].key, key) == 0) {
			if (texts[i].converted[0] == '\0')
				AsciiToUnicode(texts[i].text, texts[i].converted);
			return texts[i].converted;
		}
	}
	return nil;
}

wchar*
CSettingsMenu::GetText(const char *key)
{
	wchar *text = FindText(aTexts, ARRAY_SIZE(aTexts), key);
	if (text == nil && FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_AMERICAN)
		text = FindText(aModernTexts, ARRAY_SIZE(aModernTexts), key);
	return text ? text : TheText.Get(key);
}

void
CSettingsMenu::ScreenChanged(int32 oldScreen, int32 newScreen)
{
	if (IsTab(newScreen) && !IsTab(oldScreen) && !IsSubPage(oldScreen))
		SaveValuesForRevert();
#ifdef PAD_SETTINGS
	if (newScreen == MENUPAGE_PAD_TEST)
		CPadTester::Open();
#endif
}

bool
CSettingsMenu::DiscardPendingChanges(void)
{
	if (!IsTab(FrontEndMenuManager.m_nCurrScreen))
		return false;

	bool discarded = false;
	for (int32 i = 0; i < NUM_MENUROWS; i++) {
		CMenuScreenCustom::CMenuEntry &entry = GetEntry(FrontEndMenuManager.m_nCurrScreen, i);
		if (!IsPending(entry))
			continue;

		discarded = true;
		if (entry.m_Action == MENUACTION_SCREENRES)
			FrontEndMenuManager.m_nDisplayVideoMode = FrontEndMenuManager.m_nPrefsVideoMode;
		else if (entry.m_Action == MENUACTION_AUDIOHW)
			FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = DMAudio.GetCurrent3DProviderIndex();
#ifdef MULTISAMPLING
		else if (IsMultiSamplingEntry(entry))
			FrontEndMenuManager.m_nDisplayMSAALevel = FrontEndMenuManager.m_nPrefsMSAALevel;
#endif
#ifdef DISPLAY_OPTIONS
		else if (IsRefreshRateEntry(entry) || IsMonitorEntry(entry))
			CDisplayOptions::DiscardPending();
#endif
#ifdef HDR_OUTPUT
		else if (IsHDREntry(entry))
			CHDR::DiscardPending();
#endif
		else
			entry.m_CFOSelect->displayedValue = entry.m_CFOSelect->lastSavedValue = *(int8*)entry.m_CFO->value;
	}
	return discarded;
}

static void
ChangeVideoStateAndAsk(const VideoState &state, bool &confirming)
{
	oldVideoState = GetVideoState();
	confirming = SetVideoState(state);
	confirmTimerStarted = false;
	keepSelected = false;
}

void
CSettingsMenu::Apply(void)
{
	if (!HasPendingChanges())
		return;

	VideoState videoState = GetVideoState();
	bool settingRefused = false;
#ifdef DISPLAY_OPTIONS
	// Has to be known before anything else changes. A new monitor has its own list of modes, look for the same size there.
	if (CDisplayOptions::IsRefreshRatePending() || CDisplayOptions::IsMonitorPending() || FrontEndMenuManager.m_nDisplayVideoMode != FrontEndMenuManager.m_nPrefsVideoMode)
		videoState.refreshRate = CDisplayOptions::GetWantedRefreshRate();
	if (CDisplayOptions::IsMonitorPending()) {
		RwVideoMode vm;
		RwEngineGetVideoModeInfo(&vm, FrontEndMenuManager.m_nDisplayVideoMode);
		videoState.width = vm.width;
		videoState.height = vm.height;
		videoState.depth = vm.depth;
		videoState.monitor = CDisplayOptions::GetWantedMonitor();
	}
#endif

	for (int32 i = 0; i < NUM_MENUROWS; i++) {
		CMenuScreenCustom::CMenuEntry &entry = GetEntry(FrontEndMenuManager.m_nCurrScreen, i);
		if (!IsPending(entry))
			continue;

		if (entry.m_Action == MENUACTION_SCREENRES)
			videoState.mode = FrontEndMenuManager.m_nDisplayVideoMode;
#ifdef MULTISAMPLING
		else if (IsMultiSamplingEntry(entry))
			videoState.msaaLevel = FrontEndMenuManager.m_nDisplayMSAALevel;
#endif
#ifdef DISPLAY_OPTIONS
		else if (IsRefreshRateEntry(entry) || IsMonitorEntry(entry))
			continue; // done above
#endif
#ifdef HDR_OUTPUT
		else if (IsHDREntry(entry))
			videoState.hdr = CHDR::ms_bDisplayEnabled;
#endif
		else if (IsWindowedEntry(entry))
			videoState.screenMode = entry.m_CFOSelect->displayedValue;
		else if (entry.m_Action == MENUACTION_AUDIOHW) {
			int8 provider = FrontEndMenuManager.m_nPrefsAudio3DProviderIndex;
			if (provider == -1)
				provider = DMAudio.AutoDetect3DProviders();

			FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = DMAudio.SetCurrent3DProvider(provider);
			if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != provider)
				settingRefused = true;
		} else
			SetValue(entry, entry.m_CFOSelect->displayedValue);
	}
#ifdef DISPLAY_OPTIONS
	if (videoState.monitor != FrontEndMenuManager.m_nPrefsSubsystem)
		videoState.mode = -1;
#endif
	FrontEndMenuManager.ResetHelperText();
	if (settingRefused)
		FrontEndMenuManager.SetHelperText(5);
	FrontEndMenuManager.SaveSettings();

	if (videoState != GetVideoState() && CanChangeVideo())
		ChangeVideoStateAndAsk(videoState, ms_bConfirmingVideo);
}

void
CSettingsMenu::Revert(void)
{
	int32 tab = GetTabIndex(FrontEndMenuManager.m_nCurrScreen);
	if (tab == -1)
		return;

	DiscardPendingChanges();

	VideoState videoState = GetVideoState();
	for (int32 i = 0; i < NUM_MENUROWS; i++) {
		CMenuScreenCustom::CMenuEntry &entry = GetEntry(aTabs[tab].screen, i);
		if (entry.m_Action == MENUACTION_SCREENRES) {
			videoState.mode = savedVideoState.mode;
			videoState.width = savedVideoState.width;
			videoState.height = savedVideoState.height;
			videoState.depth = savedVideoState.depth;
		} else if (IsWindowedEntry(entry))
			videoState.screenMode = savedVideoState.screenMode;
#ifdef DISPLAY_OPTIONS
		else if (IsRefreshRateEntry(entry))
			videoState.refreshRate = savedVideoState.refreshRate;
		else if (IsMonitorEntry(entry))
			videoState.monitor = savedVideoState.monitor;
#endif
#ifdef HDR_OUTPUT
		else if (IsHDREntry(entry))
			videoState.hdr = savedVideoState.hdr;
#endif
		else if (IsMultiSamplingEntry(entry))
			videoState.msaaLevel = savedVideoState.msaaLevel;
		else
			SetValue(entry, aSavedValues[tab][i]);
	}
	if (aTabs[tab].screen == MENUPAGE_CONTROLLER_PC)
		RevertControls();
	for (int32 i = 0; i < NUM_SUBPAGES; i++) {
		if (aSubPages[i].tab != aTabs[tab].screen)
			continue;
		for (int32 j = 0; j < NUM_MENUROWS; j++)
			SetValue(GetEntry(aSubPages[i].screen, j), aSavedSubPageValues[i][j]);
	}

	// The old mode is known to work, so there's no need to ask
	if (videoState != GetVideoState() && CanChangeVideo())
		SetVideoState(videoState);

	FrontEndMenuManager.SaveSettings();
	FrontEndMenuManager.SetHelperText(3);
}

static void
ResetSubPages(int32 tab, int32 except = MENUPAGE_NONE)
{
	for (int32 i = 0; i < NUM_SUBPAGES; i++) {
		if (aSubPages[i].tab != tab || aSubPages[i].screen == except)
			continue;
		for (int32 j = 0; j < NUM_MENUROWS; j++) {
			float value;
			if (GetDefault(GetEntry(aSubPages[i].screen, j), value))
				SetValue(GetEntry(aSubPages[i].screen, j), value);
		}
	}
}

#ifdef HDR_OUTPUT
void
CSettingsMenu::ResetPage(void)
{
	ResetSubPages(MENUPAGE_DISPLAY_SETTINGS);
	FrontEndMenuManager.SaveSettings();
}
#endif

#ifdef PAD_SETTINGS
// Keeps the setup, the controller itself and the key bindings
void
CSettingsMenu::ResetPad(int8 action)
{
	if (action != FEOPTION_ACTION_SELECT)
		return;

#ifdef MODERN_AIMING
	ResetSubPages(MENUPAGE_CONTROLLER_PC, MENUPAGE_AIMING);
#else
	ResetSubPages(MENUPAGE_CONTROLLER_PC);
#endif
#ifdef GAMEPAD_MENU
	FrontEndMenuManager.m_PrefsUseVibration = false;
#endif
	FrontEndMenuManager.SaveSettings();
	FrontEndMenuManager.SwitchToNewScreen(MENUPAGE_PAD_SETUP);
	FrontEndMenuManager.SetHelperText(2);
}
#endif

bool
CSettingsMenu::Reset(void)
{
	int32 screen = FrontEndMenuManager.m_nCurrScreen;
#ifdef EXTRA_SETTINGS
	if (screen == MENUPAGE_CONTROLLER_PC) {
		for (int32 i = 0; i < NUM_MENUROWS; i++) {
			float value;
			if (GetDefault(GetEntry(screen, i), value))
				SetValue(GetEntry(screen, i), value);
		}
		ResetSubPages(screen);
	}
#endif
	if (!IsTab(screen) || screen == MENUPAGE_CONTROLLER_PC || screen == MENUPAGE_SOUND_SETTINGS)
		return false;

	DiscardPendingChanges();

	VideoState videoState = GetVideoState();
	for (int32 i = 0; i < NUM_MENUROWS; i++) {
		CMenuScreenCustom::CMenuEntry &entry = GetEntry(screen, i);
		float value;
		if (GetDefault(entry, value))
			SetValue(entry, value);
		else if (IsMultiSamplingEntry(entry))
			videoState.msaaLevel = 0;
#ifdef HDR_OUTPUT
		else if (IsHDREntry(entry))
			videoState.hdr = false;
#endif
#ifdef DISPLAY_OPTIONS
		else if (IsRefreshRateEntry(entry)) {
			if (CDisplayOptions::ms_nScreenMode == CDisplayOptions::SCREEN_FULLSCREEN)
				videoState.refreshRate = 0;
			else
				CDisplayOptions::ms_nRefreshRate = CDisplayOptions::ms_nDisplayRefreshRate = videoState.refreshRate = 0; // not in use, so nothing has to change
		}
#endif
	}
	ResetSubPages(screen);
#ifdef PED_CAR_DENSITY_SLIDERS
	if (screen == MENUPAGE_GRAPHICS_SETTINGS) {
		CIniFile::PedNumberMultiplier = CIniFile::CarNumberMultiplier = 0.6f;
		CIniFile::LoadIniFile();
	}
#endif
	FrontEndMenuManager.SaveSettings();

	if (videoState != GetVideoState() && CanChangeVideo())
		ChangeVideoStateAndAsk(videoState, ms_bConfirmingVideo);
	return true;
}

// ---- Input

// Real positions of the tabs on screen, from the last time they were drawn
static float aTabLeft[NUM_TABS];
static float aTabRight[NUM_TABS];

static bool
IsMouseIn(float left, float right, float top, float bottom)
{
	return FrontEndMenuManager.CheckHover(left, right, top, bottom);
}

bool
CSettingsMenu::IsMouseOverOption(int32 option)
{
	int32 screen = FrontEndMenuManager.m_nCurrScreen;
	if (!IsFooterOption(screen, option))
		return true; // others take the whole row

	float x = GetEntry(screen, option).m_X;
	float halfWidth = option == GetNumberOfMenuOptions(screen) - 2 ? 95.0f : 52.0f; // reset has the longest text
	return FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(x - halfWidth) && FrontEndMenuManager.m_nMousePosX < MENU_X_LEFT_ALIGNED(x + halfWidth);
}

static void
SwitchToTab(int32 tab)
{
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
	FrontEndMenuManager.SwitchToNewScreen(aTabs[tab].screen);
	if (aTabs[tab].screen == MENUPAGE_SOUND_SETTINGS)
		DMAudio.PlayFrontEndTrack(FrontEndMenuManager.m_PrefsRadioStation, TRUE);
}

// Returns true if input was used to change the tab
bool
CSettingsMenu::ProcessTabInput(void)
{
	int32 tab = GetTabIndex(FrontEndMenuManager.m_nCurrScreen);
	if (tab == -1 || !FrontEndMenuManager.m_AllowNavigation)
		return false;

	CPad *pad = CPad::GetPad(0);
	int32 direction = 0;
	if (pad->GetRightShoulder1JustDown() || pad->GetPageDownJustDown() || pad->GetTabJustDown() && !pad->GetShift())
		direction = 1;
	else if (pad->GetLeftShoulder1JustDown() || pad->GetPageUpJustDown() || pad->GetTabJustDown())
		direction = -1;

	if (direction != 0) {
		FrontEndMenuManager.m_bShowMouse = false;
		int32 newTab = tab;
		do
			newTab = (newTab + direction + NUM_TABS) % NUM_TABS;
		while (!IsTabAvailable(newTab));

		SwitchToTab(newTab);
		return true;
	}

	if (FrontEndMenuManager.m_bShowMouse && pad->GetLeftMouseJustUp()) {
		for (int32 i = 0; i < NUM_TABS; i++) {
			if (IsMouseIn(aTabLeft[i], aTabRight[i], MENU_Y(TABS_Y - 3.0f), MENU_Y(TABS_Y + TABS_HEIGHT + 2.0f))) {
				if (i != tab && IsTabAvailable(i))
					SwitchToTab(i);
				return true;
			}
		}
	}
	return false;
}

// Returns true if there is nothing left to do for the usual input code
bool
CSettingsMenu::ProcessInput(bool &goDown, bool &goUp, bool &optionSelected, int8 &changeValueBy)
{
	int32 screen = FrontEndMenuManager.m_nCurrScreen;
	int32 option = FrontEndMenuManager.m_nCurrOption;

	if (optionSelected && IsStagedOption(screen, option)) {
		if (FrontEndMenuManager.m_nMenuFadeAlpha == 255) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
			Apply();
		}
		return true;
	}

	if (!IsFooterOption(screen, option))
		return false;

	// Buttons at the bottom are side by side
	int32 lastOption = GetNumberOfMenuOptions(screen) - 1;
	int32 firstButton = lastOption - NUM_FOOTER_OPTIONS + 1;
	int32 newOption = option;
	if (goDown)
		newOption = 0;
	else if (goUp)
		newOption = firstButton - 1;
	else if (changeValueBy > 0)
		newOption = option == lastOption ? firstButton : option + 1;
	else if (changeValueBy < 0)
		newOption = option == firstButton ? lastOption : option - 1;

	goDown = goUp = false;
	changeValueBy = 0;
	if (newOption != option) {
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
		FrontEndMenuManager.m_nCurrOption = newOption;
		FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
		return true;
	}
	return false;
}

void
CSettingsMenu::ProcessVideoConfirm(void)
{
	CPad *pad = CPad::GetPad(0);
	bool mouseMoved = FrontEndMenuManager.m_nMousePosX != FrontEndMenuManager.m_nMouseTempPosX || FrontEndMenuManager.m_nMousePosY != FrontEndMenuManager.m_nMouseTempPosY;

	FrontEndMenuManager.m_nMousePosX = Clamp(FrontEndMenuManager.m_nMouseTempPosX, 0, SCREEN_WIDTH);
	FrontEndMenuManager.m_nMousePosY = Clamp(FrontEndMenuManager.m_nMouseTempPosY, 0, SCREEN_HEIGHT);
	FrontEndMenuManager.m_nMouseOldPosX = FrontEndMenuManager.m_nMousePosX;
	FrontEndMenuManager.m_nMouseOldPosY = FrontEndMenuManager.m_nMousePosY;

#ifdef RW_D3D9
	// Can't be seen now, and a minimized window has no size to go back to
	if (_psIsMinimized()) {
		confirmTimerStarted = false;
		return;
	}
#endif

	// Changing the mode can take seconds, so count from the first frame after it. Also ignore the press that applied it.
	if (!confirmTimerStarted) {
		confirmTimerStarted = true;
		confirmStartTime = CTimer::GetTimeInMillisecondsPauseMode();
		return;
	}

	bool done = false;
	bool keep = false;
	bool overKeep = IsMouseIn(MENU_X_LEFT_ALIGNED(CONFIRM_KEEP_X - CONFIRM_BUTTON_HALF_WIDTH), MENU_X_LEFT_ALIGNED(CONFIRM_KEEP_X + CONFIRM_BUTTON_HALF_WIDTH), MENU_Y(CONFIRM_BUTTON_Y - 5.0f), MENU_Y(CONFIRM_BUTTON_Y + 25.0f));
	bool overRevert = IsMouseIn(MENU_X_LEFT_ALIGNED(CONFIRM_REVERT_X - CONFIRM_BUTTON_HALF_WIDTH), MENU_X_LEFT_ALIGNED(CONFIRM_REVERT_X + CONFIRM_BUTTON_HALF_WIDTH), MENU_Y(CONFIRM_BUTTON_Y - 5.0f), MENU_Y(CONFIRM_BUTTON_Y + 25.0f));

	if (mouseMoved) {
		FrontEndMenuManager.m_bShowMouse = true;
		if (overKeep || overRevert)
			keepSelected = overKeep;
	}

	if (pad->GetLeftJustDown() || pad->GetRightJustDown() || pad->GetDPadLeftJustDown() || pad->GetDPadRightJustDown()
		|| pad->GetAnaloguePadLeft() || pad->GetAnaloguePadRight()) {
		FrontEndMenuManager.m_bShowMouse = false;
		keepSelected = !keepSelected;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
	}

	if (pad->GetEscapeJustDown() ||
#ifdef TRIANGLE_BACK_BUTTON
		pad->GetTriangleJustDown()
#elif defined(CIRCLE_BACK_BUTTON)
		pad->GetCircleJustDown()
#else
		pad->GetSquareJustDown()
#endif
		) {
		done = true;
	} else if (pad->GetEnterJustDown() || pad->GetCrossJustDown()) {
		done = true;
		keep = keepSelected;
	} else if (FrontEndMenuManager.m_bShowMouse && pad->GetLeftMouseJustUp() && (overKeep || overRevert)) {
		done = true;
		keep = overKeep;
	} else if (CTimer::GetTimeInMillisecondsPauseMode() - confirmStartTime >= CONFIRM_TIME_IN_MS)
		done = true;

	if (!done)
		return;

	ms_bConfirmingVideo = false;
	DMAudio.PlayFrontEndSound(keep ? SOUND_FRONTEND_ENTER_OR_ADJUST : SOUND_FRONTEND_BACK, 0);
	if (!keep)
		SetVideoState(oldVideoState);

	FrontEndMenuManager.SaveSettings();
	if (keep)
		FrontEndMenuManager.ResetHelperText();
	else
		FrontEndMenuManager.SetHelperText(3);
}

// ---- Drawing

static void
SetFont(int16 style, float xScale, float yScale, const CRGBA &color, int32 alpha, bool shadow)
{
	CFont::SetBackgroundOff();
	CFont::SetPropOn();
	CFont::SetCentreOff();
	CFont::SetRightJustifyOff();
	CFont::SetJustifyOff();
	CFont::SetWrapx(SCREEN_WIDTH);
	CFont::SetRightJustifyWrap(0.0f);
	CFont::SetCentreSize(SCREEN_WIDTH);
	CFont::SetFontStyle(FONT_LOCALE(style));
	CFont::SetScale(MENU_X(xScale), MENU_Y(yScale));
	CFont::SetDropShadowPosition(shadow ? 2 : 0);
	CFont::SetDropColor(CRGBA(0, 0, 0, alpha));
	CFont::SetColor(CRGBA(color.r, color.g, color.b, alpha));
}

static void
PrintAscii(float x, float y, const char *text)
{
	static wchar unicodeText[256];
	AsciiToUnicode(text, unicodeText);
	CFont::PrintString(x, y, unicodeText);
}

void
CSettingsMenu::DrawTabs(int32 alpha)
{
	int32 current = GetTabIndex(FrontEndMenuManager.m_nCurrScreen);
	float width[NUM_TABS];
	float totalWidth = 0.0f;

	SetFont(FONT_HEADING, TABS_X_SCALE, TABS_Y_SCALE, TEXT_COLOR, alpha, true);
	for (int32 i = 0; i < NUM_TABS; i++) {
		width[i] = CFont::GetStringWidth(GetText(aTabs[i].name), true);
		totalWidth += width[i];
	}

	// Languages with long names get smaller letters instead of overlapping ones
	float available = MENU_X(TABS_RIGHT - TABS_LEFT);
	float minGap = MENU_X(10.0f);
	float scale = 1.0f;
	if (totalWidth + minGap * (NUM_TABS - 1) > available)
		scale = (available - minGap * (NUM_TABS - 1)) / totalWidth;

	float gap = (available - totalWidth * scale) / (NUM_TABS - 1);
	float x = MENU_X_LEFT_ALIGNED(TABS_LEFT);
	for (int32 i = 0; i < NUM_TABS; i++) {
		float right = x + width[i] * scale;
		float margin = Min(gap / 2.0f, MENU_X(8.0f));
		aTabLeft[i] = x - margin;
		aTabRight[i] = right + margin;

		if (i == current)
			CSprite2d::Draw2DPolygon(aTabLeft[i], MENU_Y(TABS_Y - 1.0f), aTabRight[i], MENU_Y(TABS_Y - 4.0f),
				aTabLeft[i] + MENU_X(2.0f), MENU_Y(TABS_Y + TABS_HEIGHT + 3.0f), aTabRight[i] - MENU_X(2.0f), MENU_Y(TABS_Y + TABS_HEIGHT + 1.0f),
				CRGBA(HIGHLIGHT_COLOR.r, HIGHLIGHT_COLOR.g, HIGHLIGHT_COLOR.b, alpha));

		SetFont(FONT_HEADING, TABS_X_SCALE * scale, TABS_Y_SCALE, IsTabAvailable(i) ? TEXT_COLOR : DARK_COLOR, alpha, true);
		CFont::PrintString(x, MENU_Y(TABS_Y), GetText(aTabs[i].name));
		x = right + gap;
	}

#ifdef MENU_BUTTON_HINTS
	if (CPad::IsAffectedByController)
		return;
#endif
	SetFont(FONT_STANDARD, SMALLESTTEXT_X_SCALE, SMALLESTTEXT_Y_SCALE, CRGBA(255, 255, 255, 255), alpha, false);
	PrintAscii(SCREEN_STRETCH_X(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN), "PAGE UP, PAGE DOWN OR L1, R1 TO CHANGE TAB");
}

#ifdef EXTRA_SETTINGS
static void
PrintNumber(const char *number, int32 alpha)
{
	SetFont(FONT_STANDARD, SMALLTEXT_X_SCALE, SMALLTEXT_Y_SCALE, CRGBA(255, 255, 255, 255), alpha, true);
	CFont::SetRightJustifyOn();
	PrintAscii(MENU_X_LEFT_ALIGNED(600.0f), MENU_Y(DESCRIPTION_COST_Y), number);
	CFont::SetRightJustifyOff();
}

// Sliders don't tell their value
static void
DrawSliderNumber(const CMenuScreenCustom::CMenuEntry &entry, int32 alpha)
{
	char number[32];
	float value;
#ifdef HDR_OUTPUT
	int32 nits;
	if ((entry.m_Action == MENUACTION_CFO_SLIDER || entry.m_Action == MENUACTION_CFO_SELECT) && CHDR::GetNits(entry.m_CFO->value, nits)) {
		sprintf(number, "Now: %d nits", nits);
		PrintNumber(number, alpha);
		return;
	}
#endif
	if (entry.m_Action != MENUACTION_CFO_SLIDER || !CExtraSettings::GetDefault(entry.m_CFO->value, value))
		return;

	value = *(float*)entry.m_CFO->value;
	if (entry.m_CFO->value == &CExtraSettings::ms_fFOV)
		sprintf(number, "Now: %d degrees", (int32)(value + 0.5f));
	else
		sprintf(number, "Now: %d percent", (int32)(value * 100.0f + 0.5f));

	PrintNumber(number, alpha);
}
#endif

void
CSettingsMenu::DrawDescription(void)
{
	int32 screen = FrontEndMenuManager.m_nCurrScreen;
	if (!IsTab(screen) && screen != MENUPAGE_MOUSE_CONTROLS && !HasSubPageSettings(screen)
#ifdef PAD_SETTINGS
		&& screen != MENUPAGE_PAD_SETUP
#endif
		)
		return;

	CMenuScreenCustom::CMenuEntry &entry = GetEntry(screen, FrontEndMenuManager.m_nCurrOption);
	const SettingsDescription *description = nil;
	for (int32 i = 0; i < (int32)ARRAY_SIZE(aDescriptions); i++) {
		if (strcmp(aDescriptions[i].key, entry.m_EntryName) == 0) {
			description = &aDescriptions[i];
			break;
		}
	}
	if (description == nil)
		return;

	int32 alpha = FrontEndMenuManager.FadeIn(255);
	SetFont(FONT_STANDARD, SMALLTEXT_X_SCALE, SMALLTEXT_Y_SCALE, CRGBA(255, 255, 255, 255), alpha, true);
	PrintAscii(MENU_X_LEFT_ALIGNED(DESCRIPTION_X), MENU_Y(DESCRIPTION_Y), description->getText ? description->getText() : description->text);
#ifdef EXTRA_SETTINGS
	DrawSliderNumber(entry, alpha);
#endif

	if (description->type == SETTING_NOTAG)
		return;

	const char *tag;
	if (description->type == SETTING_APPLY_VIDEO && !CanChangeVideo())
		tag = "Main menu only";
	else if (IsPending(entry))
		tag = "Changed: choose Apply to use it";
	else if (description->type == SETTING_LIVE)
		tag = "Works right away";
	else
		tag = "Needs Apply";

	char line[128];
	sprintf(line, "%s     GPU: %s   CPU: %s   VRAM: %s", tag, aCostNames[description->gpu], aCostNames[description->cpu], aCostNames[description->vram]);
	SetFont(FONT_STANDARD, SMALLESTTEXT_X_SCALE * 1.1f, SMALLESTTEXT_Y_SCALE * 1.1f, COST_COLOR, alpha, true);
	PrintAscii(MENU_X_LEFT_ALIGNED(DESCRIPTION_X), MENU_Y(DESCRIPTION_COST_Y), line);
}

void
CSettingsMenu::DrawVideoConfirm(void)
{
	if (!ms_bConfirmingVideo)
		return;

	uint32 passed = confirmTimerStarted ? CTimer::GetTimeInMillisecondsPauseMode() - confirmStartTime : 0;
	int32 secondsLeft = passed >= CONFIRM_TIME_IN_MS ? 0 : (CONFIRM_TIME_IN_MS - passed + 999) / 1000;

	CSprite2d::DrawRect(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), CRGBA(0, 0, 0, 150));
	CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(CONFIRM_LEFT), MENU_Y(CONFIRM_TOP), MENU_X_LEFT_ALIGNED(CONFIRM_RIGHT), MENU_Y(CONFIRM_BOTTOM)), CRGBA(50, 50, 50, 240));

	float selectedX = keepSelected ? CONFIRM_KEEP_X : CONFIRM_REVERT_X;
	CSprite2d::Draw2DPolygon(MENU_X_LEFT_ALIGNED(selectedX - CONFIRM_BUTTON_HALF_WIDTH), MENU_Y(CONFIRM_BUTTON_Y - 2.0f),
		MENU_X_LEFT_ALIGNED(selectedX + CONFIRM_BUTTON_HALF_WIDTH), MENU_Y(CONFIRM_BUTTON_Y - 5.0f),
		MENU_X_LEFT_ALIGNED(selectedX - CONFIRM_BUTTON_HALF_WIDTH + 4.0f), MENU_Y(CONFIRM_BUTTON_Y + 25.0f),
		MENU_X_LEFT_ALIGNED(selectedX + CONFIRM_BUTTON_HALF_WIDTH - 4.0f), MENU_Y(CONFIRM_BUTTON_Y + 22.0f), HIGHLIGHT_COLOR);

	char line[64];
	SetFont(FONT_STANDARD, SMALLTEXT_X_SCALE, SMALLTEXT_Y_SCALE, TEXT_COLOR, 255, true);
	CFont::SetCentreOn();
	PrintAscii(MENU_X_LEFT_ALIGNED(320.0f), MENU_Y(CONFIRM_TOP + 18.0f), "Do you want to keep these display settings?");
	sprintf(line, "The old ones come back in %d seconds.", secondsLeft);
	PrintAscii(MENU_X_LEFT_ALIGNED(320.0f), MENU_Y(CONFIRM_TOP + 42.0f), line);

	SetFont(FONT_HEADING, BIGTEXT_X_SCALE, BIGTEXT_Y_SCALE, TEXT_COLOR, 255, true);
	CFont::SetCentreOn();
	CFont::PrintString(MENU_X_LEFT_ALIGNED(CONFIRM_KEEP_X), MENU_Y(CONFIRM_BUTTON_Y), GetText("FEV_KEP"));
	CFont::PrintString(MENU_X_LEFT_ALIGNED(CONFIRM_REVERT_X), MENU_Y(CONFIRM_BUTTON_Y), GetText("FET_RVT"));
	CFont::DrawFonts();
}

#endif
