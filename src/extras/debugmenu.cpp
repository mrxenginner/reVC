#include "common.h"
#include "debugmenu.h"

#ifdef DEBUGMENU
#include "RwHelper.h"
#include "main.h"
#include "skeleton.h"
#include "platform.h"
#include "Timer.h"
#include "Frontend.h"
#include "debugmenuinput.h"
#include "re3_inttypes.h"
#ifdef PAD_SETTINGS
#include "padsettings.h"
#endif
#ifdef WINDOWS_INTEGRATION
#include <windows.h>
#include "winplatform.h"
#endif

#ifdef _WIN32
#define strdup _strdup
#endif

// Sizes at scale 1.0. Everything on the screen comes from these
#define CHAR_WIDTH 9
#define CHAR_HEIGHT 16
#define ROW_SPACE 6
#define PADDING 8
#define CURSOR_SIZE 16
#define REFERENCE_HEIGHT 720.0f		// scale is 1.0 there

// In letters
#define MIN_COLUMNS 46
#define SLIDER_COLUMNS 10
#define MAX_VALUE_LENGTH 32

#define MIN_ROWS 8			// the scale gets smaller if there isn't even room for that many
#define SEARCH_ROWS 12			// longer lists always show the search
#define PICKER_OPTIONS 4		// with more than that there is a list to pick from
#define COARSE_STEPS 10
#define WHEEL_ROWS 3
#define SCROLL_TIME 45.0f		// milliseconds
#define FLASH_TIME 180
#define MAX_SLIDER_STEPS 100000.0

/*
 * ****************
 * Entries
 * ****************
 */

struct Menu;

// Where the player is in a list
struct ListView
{
	int32 selection;	// also counts rows that the search has hidden
	float scroll, target;	// in rows
};

enum EntryType
{
	MENUSUB,
	MENUVAR,
	MENUCMD
};

struct MenuEntry
{
	int32 type;
	char *name;
	MenuEntry *next;

	MenuEntry(const char *name, int32 type) : type(type), name(strdup(name)), next(nil) {}
	virtual ~MenuEntry(void) { free(name); }
};

struct Menu
{
	Menu *parent;
	char *name;
	MenuEntry *entries;
	ListView view;

	Menu(Menu *parent, const char *name) : parent(parent), name(strdup(name)), entries(nil) { memset(&view, 0, sizeof(view)); }
	~Menu(void) { RemoveAll(); free(name); }
	void RemoveAll(void);
	MenuEntry *FindEntry(const char *entryname);
	void Insert(MenuEntry *entry, bool sorted);
};

struct MenuEntry_Sub : MenuEntry
{
	Menu *submenu;

	MenuEntry_Sub(const char *name, Menu *menu) : MenuEntry(name, MENUSUB), submenu(menu) {}
	~MenuEntry_Sub(void) { delete submenu; }
};

struct MenuEntry_Cmd : MenuEntry
{
	TriggerFunc triggerFunc;

	MenuEntry_Cmd(const char *name, TriggerFunc triggerFunc) : MenuEntry(name, MENUCMD), triggerFunc(triggerFunc) {}
};

struct MenuEntry_Var : MenuEntry
{
	TriggerFunc triggerFunc;
	const char **strings;	// names of all values
	bool wrapAround;

	MenuEntry_Var(const char *name, TriggerFunc triggerFunc, const char **strings)
	: MenuEntry(name, MENUVAR), triggerFunc(triggerFunc), strings(strings), wrapAround(false) {}

	virtual void Step(int32 steps, bool wrap) = 0;
	virtual void GetValue(char *str) = 0;
	virtual int32 GetValueLength(void) = 0;
	virtual void SetAddress(void *address) = 0;
	// For sliders, 0.0 - 1.0
	virtual bool HasSlider(void) = 0;
	virtual float GetFraction(void) = 0;
	virtual void SetFraction(float fraction) = 0;
	// For those with names
	virtual int32 GetNumOptions(void) = 0;
	virtual int32 GetOption(void) = 0;	// -1 = something that has no name
	virtual void SetOption(int32 option) = 0;
};

static void PrintValue(char *str, int64 value) { sprintf(str, "%" PRId64, value); }
static void PrintValue(char *str, uint64 value) { sprintf(str, "%" PRIu64, value); }
static void PrintValue(char *str, int32 value) { PrintValue(str, (int64)value); }
static void PrintValue(char *str, uint32 value) { PrintValue(str, (uint64)value); }
static void PrintValue(char *str, int16 value) { PrintValue(str, (int64)value); }
static void PrintValue(char *str, uint16 value) { PrintValue(str, (uint64)value); }
static void PrintValue(char *str, int8 value) { PrintValue(str, (int64)value); }
static void PrintValue(char *str, uint8 value) { PrintValue(str, (uint64)value); }
static void
PrintValue(char *str, double value)
{
	if(value > -1.0e9 && value < 1.0e9)
		sprintf(str, "%.3f", value);
	else
		sprintf(str, "%.3g", value);
}
static void PrintValue(char *str, float value) { PrintValue(str, (double)value); }

// Returns false if that would be outside. Differences are unsigned, they don't always fit into the type
template<typename T> static bool
StepValue(T &value, T lower, T upper, T step, int32 steps)
{
	uint64 room = steps > 0 ? (uint64)upper - (uint64)value : (uint64)value - (uint64)lower;
	uint64 distance = (uint64)step * (uint64)Abs(steps);
	if(distance > room)
		return false;
	value = steps > 0 ? (T)((uint64)value + distance) : (T)((uint64)value - distance);
	return true;
}

template<typename T> static bool
StepFloat(T &value, T lower, T upper, T step, int32 steps)
{
	double result = (double)value + (double)step * steps;
	double tolerance = step * 0.001;
	if(result > upper + tolerance || result < lower - tolerance)
		return false;
	if(result < tolerance && result > -tolerance)
		result = 0.0; // and not something like -0.000
	value = Clamp((T)result, lower, upper);
	return true;
}
static bool StepValue(float &value, float lower, float upper, float step, int32 steps) { return StepFloat(value, lower, upper, step, steps); }
static bool StepValue(double &value, double lower, double upper, double step, int32 steps) { return StepFloat(value, lower, upper, step, steps); }

template<typename T>
struct MenuEntry_Value : MenuEntry_Var
{
	T *variable;
	T step, lowerBound, upperBound;

	MenuEntry_Value(const char *name, T *ptr, TriggerFunc triggerFunc, T step, T lowerBound, T upperBound, const char **strings)
	: MenuEntry_Var(name, triggerFunc, strings), variable(ptr), step(step), lowerBound(lowerBound), upperBound(upperBound) {}

	void Set(T value) {
		if(value == *variable)
			return;
		*variable = value;
		if(triggerFunc)
			triggerFunc();
	}
	void Step(int32 steps, bool wrap) {
		T value = *variable;
		if(value < lowerBound || value > upperBound)
			value = Clamp(value, lowerBound, upperBound);
		else if(!StepValue(value, lowerBound, upperBound, step, steps)){
			T end = steps > 0 ? upperBound : lowerBound;
			// Large steps stop at the end first
			if(wrap && (value == end || steps == 1 || steps == -1))
				end = steps > 0 ? lowerBound : upperBound;
			value = end;
		}
		Set(value);
	}
	void GetValue(char *str) {
		if(strings){
			int32 option = GetOption();
			const char *name = option < 0 ? "ERROR" : strings[option];
			strncpy(str, name, MAX_VALUE_LENGTH-1);
			str[MAX_VALUE_LENGTH-1] = '\0';
		}else
			PrintValue(str, *variable);
	}
	int32 GetValueLength(void) {
		int32 longest = 0;
		if(strings){
			for(int32 i = 0; i < GetNumOptions(); i++)
				longest = Max(longest, (int32)strlen(strings[i]));
			return Min(longest, MAX_VALUE_LENGTH-1);
		}
		char str[MAX_VALUE_LENGTH];
		PrintValue(str, lowerBound);
		longest = strlen(str);
		PrintValue(str, upperBound);
		return Max(longest, (int32)strlen(str));
	}
	void SetAddress(void *address) { variable = (T*)address; }

	double GetRange(void) { return (double)upperBound - (double)lowerBound; }
	bool HasSlider(void) { return !strings && step > 0 && GetRange() > 0.0 && GetRange()/(double)step <= MAX_SLIDER_STEPS; }
	float GetFraction(void) { return Clamp(((double)*variable - (double)lowerBound)/GetRange(), 0.0, 1.0); }
	void SetFraction(float fraction) {
		double steps = floor(Clamp(fraction, 0.0f, 1.0f)*GetRange()/(double)step + 0.5);
		double value = (double)lowerBound + steps*(double)step;
		Set(value >= (double)upperBound ? upperBound : (T)value);
	}

	int32 GetNumOptions(void) { return strings ? (int32)GetRange() + 1 : 0; }
	int32 GetOption(void) { return *variable < lowerBound || *variable > upperBound ? -1 : (int32)((double)*variable - (double)lowerBound); }
	void SetOption(int32 option) { Set((T)((double)lowerBound + option)); }
};

void
Menu::RemoveAll(void)
{
	MenuEntry *e, *next;
	for(e = entries; e; e = next){
		next = e->next;
		delete e;
	}
	entries = nil;
}

MenuEntry*
Menu::FindEntry(const char *entryname)
{
	for(MenuEntry *e = entries; e; e = e->next)
		if(strcmp(entryname, e->name) == 0)
			return e;
	return nil;
}

void
Menu::Insert(MenuEntry *entry, bool sorted)
{
	MenuEntry **mp;
	for(mp = &entries; *mp; mp = &(*mp)->next)
		if(sorted && strcmp(entry->name, (*mp)->name) < 0)
			break;
	entry->next = *mp;
	*mp = entry;
}

static Menu toplevel(nil, "Debug Menu");

// Creates submenus that don't exist yet. nil if one of them is already something else
static Menu*
FindMenu(const char *path)
{
	Menu *menu = &toplevel;
	char *tmppath = strdup(path);
	char *next = tmppath;

	while(*next){
		char *name = next;
		while(*next){
			if(*next == '|'){
				*next++ = '\0';
				break;
			}
			next++;
		}
		MenuEntry *e = menu->FindEntry(name);
		if(e == nil){
			Menu *submenu = new Menu(menu, name);
			// Don't sort submenus outside the toplevel menu
			menu->Insert(new MenuEntry_Sub(name, submenu), menu == &toplevel);
			menu = submenu;
		}else if(e->type == MENUSUB)
			menu = ((MenuEntry_Sub*)e)->submenu;
		else{
			menu = nil;
			break;
		}
	}
	free(tmppath);
	return menu;
}

static MenuEntry*
AddEntry(const char *path, MenuEntry *entry)
{
	Menu *menu = FindMenu(path);
	if(menu == nil){
		delete entry;
		return nil;
	}
	menu->Insert(entry, false);
	return entry;
}

#define INTTYPES \
	X(Int8, int8) \
	X(Int16, int16) \
	X(Int32, int32) \
	X(Int64, int64) \
	X(UInt8, uint8) \
	X(UInt16, uint16) \
	X(UInt32, uint32) \
	X(UInt64, uint64)
#define FLOATTYPES \
	X(Float32, float) \
	X(Float64, double)

#define X(NAME, TYPE) \
MenuEntry* \
DebugMenuAdd##NAME(const char *path, const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound, const char **strings) \
{ \
	return AddEntry(path, new MenuEntry_Value<TYPE>(name, ptr, triggerFunc, step, lowerBound, upperBound, strings)); \
}
INTTYPES
#undef X

#define X(NAME, TYPE) \
MenuEntry* \
DebugMenuAdd##NAME(const char *path, const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound) \
{ \
	return AddEntry(path, new MenuEntry_Value<TYPE>(name, ptr, triggerFunc, step, lowerBound, upperBound, nil)); \
}
FLOATTYPES
#undef X

MenuEntry*
DebugMenuAddCmd(const char *path, const char *name, TriggerFunc triggerFunc)
{
	return AddEntry(path, new MenuEntry_Cmd(name, triggerFunc));
}

void
DebugMenuEntrySetWrap(MenuEntry *e, bool wrap)
{
	if(e && e->type == MENUVAR)
		((MenuEntry_Var*)e)->wrapAround = wrap;
}

void
DebugMenuEntrySetStrings(MenuEntry *e, const char **strings)
{
	if(e && e->type == MENUVAR)
		((MenuEntry_Var*)e)->strings = strings;
}

// has to be of the same type
void
DebugMenuEntrySetAddress(MenuEntry *e, void *addr)
{
	if(e && e->type == MENUVAR)
		((MenuEntry_Var*)e)->SetAddress(addr);
}

/*
 * ****************
 * Drawing
 * ****************
 */

// Everything is in one texture: letters, the cursor, and a white spot for plain rectangles.
// It's made for the current scale, every pixel of the font becomes a square of whole pixels. Then the filter of
// the graphics card only has to make it a little smaller, and letters are sharp with scales like 1.25, too.

#define ATLAS_WIDTH 256
#define ATLAS_HEIGHT 128
#define ATLAS_COLUMNS 25
#define ATLAS_CURSOR_Y 74
#define ATLAS_WHITE_X 30
#define ATLAS_WHITE_Y 76
#define MAX_ATLAS_SCALE 4	// pixels of the font are so large after that, nobody sees a difference

static uint8 fontPx[][16] = {
#include "debugfont.inc"
};

static uint8 cursorPx[] = {
#include "cursor.inc"
};

static RwRaster *atlas;
static int32 atlasScale;

#define MAX_QUADS 256
static RwIm2DVertex vertices[MAX_QUADS*4];
static RwImVertexIndex indices[MAX_QUADS*6];
static int32 numQuads;
static float clipTop, clipBottom;
static float nearScreenZ, nearCameraZ, recipCameraZ;

static void
DestroyAtlas(void)
{
	if(atlas)
		RwRasterDestroy(atlas);
	atlas = nil;
	atlasScale = 0;
}

static void
CreateAtlas(int32 scale)
{
	if(atlas && atlasScale == scale)
		return;
	DestroyAtlas();

	RwInt32 w, h, d, flags;
	RwImage *img = RwImageCreate(ATLAS_WIDTH*scale, ATLAS_HEIGHT*scale, 32);
	if(img == nil)
		return;
	RwImageAllocatePixels(img);
	for(int32 y = 0; y < ATLAS_HEIGHT*scale; y++){
		uint8 *px = RwImageGetPixels(img) + y*RwImageGetStride(img);
		for(int32 x = 0; x < ATLAS_WIDTH*scale; x++, px += 4){
			int32 ax = x/scale;
			int32 ay = y/scale;
			// White everywhere, so there are no dark edges around the letters
			px[0] = px[1] = px[2] = 255;
			px[3] = 0;

			int32 column = (ax - 1)/(CHAR_WIDTH + 1);
			int32 cx = (ax - 1)%(CHAR_WIDTH + 1);
			int32 c = (ay - 1)/(CHAR_HEIGHT + 2)*ATLAS_COLUMNS + column;
			int32 cy = (ay - 1)%(CHAR_HEIGHT + 2);
			if(ax >= 1 && ay >= 1 && cx < 8 && cy < CHAR_HEIGHT && column < ATLAS_COLUMNS && c < ARRAY_SIZE(fontPx)){
				if(fontPx[c][cy] & 0x80 >> cx)
					px[3] = 255;
			}else if(ax >= 1 && ax < 1 + CURSOR_SIZE && ay >= ATLAS_CURSOR_Y && ay < ATLAS_CURSOR_Y + CURSOR_SIZE)
				memcpy(px, &cursorPx[((ay - ATLAS_CURSOR_Y)*CURSOR_SIZE + ax - 1)*4], 4);
			else if(ax >= ATLAS_WHITE_X && ax < ATLAS_WHITE_X + 8 && ay >= ATLAS_WHITE_Y && ay < ATLAS_WHITE_Y + 8)
				px[3] = 255;
		}
	}
	RwImageFindRasterFormat(img, rwRASTERTYPETEXTURE, &w, &h, &d, &flags);
	atlas = RwRasterCreate(w, h, d, flags);
	if(atlas)
		atlas = RwRasterSetFromImage(atlas, img);
	RwImageDestroy(img);
	atlasScale = scale;
}

static void
Flush(void)
{
	if(numQuads == 0)
		return;
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, atlas);
	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, vertices, numQuads*4, indices, numQuads*6);
	numQuads = 0;
}

static void
DrawQuad(float x, float y, float w, float h, float u, float v, float uw, float vh, const RwRGBA &color)
{
	// Rows at both ends of a list that is scrolling are cut off
	float top = Max(y, clipTop);
	float bottom = Min(y + h, clipBottom);
	if(w <= 0.0f || top >= bottom)
		return;
	float v0 = v + vh*(top - y)/h;
	float v1 = v + vh*(bottom - y)/h;

	if(numQuads >= MAX_QUADS)
		Flush();
	RwIm2DVertex *vert = &vertices[numQuads*4];
	RwImVertexIndex *ix = &indices[numQuads*6];
	for(int32 i = 0; i < 4; i++, vert++){
		bool right = i & 1;
		bool low = i & 2;
		RwIm2DVertexSetScreenX(vert, (right ? x + w : x) - HALFPX);
		RwIm2DVertexSetScreenY(vert, (low ? bottom : top) - HALFPX);
		RwIm2DVertexSetScreenZ(vert, nearScreenZ);
		RwIm2DVertexSetCameraZ(vert, nearCameraZ);
		RwIm2DVertexSetRecipCameraZ(vert, recipCameraZ);
		RwIm2DVertexSetIntRGBA(vert, color.red, color.green, color.blue, color.alpha);
		RwIm2DVertexSetU(vert, (right ? u + uw : u)/ATLAS_WIDTH, recipCameraZ);
		RwIm2DVertexSetV(vert, (low ? v1 : v0)/ATLAS_HEIGHT, recipCameraZ);
	}
	static const int32 corners[] = { 0, 1, 2, 2, 1, 3 };
	for(int32 i = 0; i < 6; i++)
		ix[i] = numQuads*4 + corners[i];
	numQuads++;
}

static void
DrawRect(const RwRect &r, const RwRGBA &color)
{
	DrawQuad(r.x, r.y, r.w, r.h, ATLAS_WHITE_X + 2, ATLAS_WHITE_Y + 2, 4.0f, 4.0f, color);
}

/*
 * ****************
 * Layout
 * ****************
 */

struct Row
{
	const char *name;
	MenuEntry *entry;	// nil in the list of values
	int32 index;
};

static struct
{
	float scale;
	int32 charW, charH, rowH, pad;
	RwRect panel, title, search, list, hints, scrollbar;
	bool hasSearch, hasScrollbar;
	int32 visibleRows;
	int32 valueW;		// of the widest one
} layout;

static Row *rows;
static int32 numRows;		// that the search has found
static int32 maxRows;
static int32 numAllRows;
static int32 nameLength, valueLength;	// of the longest ones
static bool hasSliders;

static Menu *currentMenu = &toplevel;
static MenuEntry_Var *picker;	// list of its values is open
static ListView pickerView;
static char searchText[24];

static enum {
	DRAG_NONE,
	DRAG_SLIDER,
	DRAG_SCROLLBAR
} dragging;
static MenuEntry_Var *dragEntry;
static float dragOffset;

static MenuEntry *flashEntry;
static uint32 flashTime;
static uint32 lastTime;

static ListView&
GetView(void)
{
	return picker ? pickerView : currentMenu->view;
}

static bool
IsInRect(const RwRect &r)
{
	return CDebugMenuInput::ms_fMouseX >= r.x && CDebugMenuInput::ms_fMouseX < r.x + r.w &&
		CDebugMenuInput::ms_fMouseY >= r.y && CDebugMenuInput::ms_fMouseY < r.y + r.h;
}

static RwRect
MakeRect(int32 x, int32 y, int32 w, int32 h)
{
	RwRect r;
	r.x = x;
	r.y = y;
	r.w = w;
	r.h = h;
	return r;
}

static bool
IsFound(const char *name)
{
	int32 length = strlen(searchText);
	if(length == 0)
		return true;
	for(; *name; name++)
		if(strncasecmp(name, searchText, length) == 0)
			return true;
	return false;
}

static void
AddRow(const char *name, MenuEntry *entry)
{
	nameLength = Max(nameLength, (int32)strlen(name));
	int32 index = numAllRows++;
	if(!IsFound(name))
		return;
	if(numRows >= maxRows){
		maxRows = Max(maxRows*2, 64);
		rows = (Row*)realloc(rows, maxRows*sizeof(Row));
	}
	rows[numRows].name = name;
	rows[numRows].entry = entry;
	rows[numRows].index = index;
	numRows++;
}

static void
BuildRows(void)
{
	numRows = numAllRows = 0;
	nameLength = valueLength = 0;
	hasSliders = false;
	if(picker){
		for(int32 i = 0; i < picker->GetNumOptions(); i++)
			AddRow(picker->strings[i], nil);
	}else{
		for(MenuEntry *e = currentMenu->entries; e; e = e->next){
			AddRow(e->name, e);
			if(e->type == MENUVAR){
				valueLength = Max(valueLength, ((MenuEntry_Var*)e)->GetValueLength());
				if(((MenuEntry_Var*)e)->HasSlider())
					hasSliders = true;
			}
		}
	}
}

// Position of the selection in rows. It's the first one if the search has hidden it
static int32
GetSelectedRow(void)
{
	ListView &view = GetView();
	for(int32 i = 0; i < numRows; i++)
		if(rows[i].index == view.selection)
			return i;
	if(numRows == 0)
		return -1;
	view.selection = rows[0].index;
	return 0;
}

static float
GetMaxScroll(void)
{
	return Max(numRows - layout.visibleRows, 0);
}

static int32
Scaled(float size)
{
	return Max((int32)(size*layout.scale + 0.5f), 1);
}

static float
GetDpiScale(void)
{
#ifdef WINDOWS_INTEGRATION
	return CWinPlatform::GetDpiScale();
#else
	return 1.0f;
#endif
}

static void
UpdateLayout(void)
{
	int32 screenW = RsGlobal.maximumWidth;
	int32 screenH = RsGlobal.maximumHeight;
	int32 margin = screenH/25;

	// The setting of Windows only matters in small windows, otherwise the resolution already asks for more
	float scale = Max(screenH/REFERENCE_HEIGHT, GetDpiScale())*CDebugMenu::ms_fScale;
	float maxW = (screenW - 2*margin)/float(MIN_COLUMNS*CHAR_WIDTH + 3*PADDING);
	float maxH = (screenH - 2*margin)/float((MIN_ROWS + 3)*(CHAR_HEIGHT + ROW_SPACE) + 2*PADDING);
	float limit = Min(maxW, maxH);
	scale = (int32)(scale*4.0f + 0.5f)/4.0f;
	if(scale > limit)
		scale = (int32)(limit*4.0f)/4.0f;
	layout.scale = Max(scale, 0.5f);

	layout.charW = Scaled(CHAR_WIDTH);
	layout.charH = Scaled(CHAR_HEIGHT);
	layout.rowH = Scaled(CHAR_HEIGHT + ROW_SPACE);
	layout.pad = Scaled(PADDING);

	// Same size while somebody is searching
	layout.hasSearch = CDebugMenuInput::ms_bTyping || searchText[0] != '\0' || numAllRows > SEARCH_ROWS;
	int32 otherH = (layout.hasSearch ? 3 : 2)*layout.rowH + 2*layout.pad;
	int32 possibleRows = Max((screenH - 2*margin - otherH)/layout.rowH, 1);
	layout.visibleRows = Clamp(numAllRows, 1, possibleRows);
	layout.hasScrollbar = numRows > layout.visibleRows;

	// Arrows are on both sides of the value
	int32 columns = nameLength + 3;
	if(valueLength)
		columns += valueLength + 4;
	if(hasSliders)
		columns += SLIDER_COLUMNS + 1;
	int32 panelW = Max(columns, MIN_COLUMNS)*layout.charW + 3*layout.pad;
	panelW = Min(panelW, screenW - 2*margin);
	layout.valueW = valueLength*layout.charW;

	int32 innerW = panelW - 2*layout.pad;
	int32 x = margin + layout.pad;
	int32 y = margin + layout.pad;
	layout.panel = MakeRect(margin, margin, panelW, otherH + layout.visibleRows*layout.rowH);
	layout.title = MakeRect(x, y, innerW, layout.rowH);
	y += layout.rowH;
	layout.search = MakeRect(x, y, innerW, layout.hasSearch ? layout.rowH : 0);
	y += layout.search.h;
	layout.list = MakeRect(margin, y, panelW - layout.pad, layout.visibleRows*layout.rowH);
	layout.scrollbar = MakeRect(margin + panelW - layout.pad, y, layout.pad, layout.list.h);
	y += layout.list.h;
	layout.hints = MakeRect(x, y, innerW, layout.rowH);
}

static RwRect
GetRowRect(int32 row)
{
	RwRect r = layout.list;
	float y = (row - GetView().scroll)*layout.rowH;
	r.y += (int32)floorf(y + 0.5f);
	r.h = layout.rowH;
	return r;
}

// Parts of a row that can be clicked
struct ValueRects
{
	RwRect slider, less, value, more;
};

static void
GetValueRects(const RwRect &row, ValueRects &rects)
{
	int32 arrowW = 2*layout.charW;
	int32 x = row.x + row.w - layout.pad;
	x -= arrowW;
	rects.more = MakeRect(x, row.y, arrowW, row.h);
	x -= layout.valueW;
	rects.value = MakeRect(x, row.y, layout.valueW, row.h);
	x -= arrowW;
	rects.less = MakeRect(x, row.y, arrowW, row.h);
	int32 w = SLIDER_COLUMNS*layout.charW;
	rects.slider = MakeRect(x - w, row.y, w, row.h);
}

static RwRect
GetScrollThumb(void)
{
	RwRect r = layout.scrollbar;
	r.h = Max(r.h*layout.visibleRows/Max(numRows, 1), Min(layout.rowH, r.h));
	float maxScroll = GetMaxScroll();
	if(maxScroll > 0.0f)
		r.y += (int32)((layout.scrollbar.h - r.h)*GetView().scroll/maxScroll);
	return r;
}

/*
 * ****************
 * Input
 * ****************
 */

static void
ClearSearch(void)
{
	searchText[0] = '\0';
	CDebugMenuInput::ms_bTyping = false;
}

static void
ShowSelection(void)
{
	ListView &view = GetView();
	int32 row = GetSelectedRow();
	// There's always another row to see after the selected one
	float around = layout.visibleRows >= 3 ? 1.0f : 0.0f;
	view.target = Clamp(view.target, row + around - (layout.visibleRows - 1), row - around);
	view.target = Clamp(view.target, 0.0f, GetMaxScroll());
}

// After something else is in the list
static void
ListChanged(bool jump)
{
	BuildRows();
	UpdateLayout();
	ShowSelection();
	if(jump)
		GetView().scroll = GetView().target;
	dragging = DRAG_NONE;
}

static void
OpenPicker(MenuEntry_Var *entry)
{
	ClearSearch();
	picker = entry;
	pickerView.selection = Max(entry->GetOption(), 0);
	pickerView.scroll = pickerView.target = 0.0f;
	ListChanged(false);
	pickerView.target = Clamp(pickerView.selection - layout.visibleRows/2, 0, GetMaxScroll());
	pickerView.scroll = pickerView.target;
}

static void
LeaveList(void)
{
	if(CDebugMenuInput::ms_bTyping || searchText[0] != '\0')
		ClearSearch();
	else if(picker)
		picker = nil;
	else if(currentMenu->parent)
		currentMenu = currentMenu->parent;
	else{
		CDebugMenu::Close();
		return;
	}
	ListChanged(true);
}

static void
Activate(int32 row)
{
	if(row < 0 || row >= numRows)
		return;
	GetView().selection = rows[row].index;

	if(picker){
		MenuEntry_Var *entry = picker;
		int32 option = rows[row].index;
		ClearSearch();
		picker = nil;
		ListChanged(true);
		entry->SetOption(option);
		return;
	}

	MenuEntry *entry = rows[row].entry;
	switch(entry->type){
	case MENUSUB:
		ClearSearch();
		currentMenu = ((MenuEntry_Sub*)entry)->submenu;
		ListChanged(true);
		break;
	case MENUCMD:
		CDebugMenuInput::ms_bTyping = false;
		flashEntry = entry;
		flashTime = lastTime;
		if(((MenuEntry_Cmd*)entry)->triggerFunc)
			((MenuEntry_Cmd*)entry)->triggerFunc();
		break;
	case MENUVAR:
		if(((MenuEntry_Var*)entry)->GetNumOptions() > PICKER_OPTIONS)
			OpenPicker((MenuEntry_Var*)entry);
		else if(((MenuEntry_Var*)entry)->strings)
			((MenuEntry_Var*)entry)->Step(1, true);
		break;
	}
}

static void
MoveSelection(int32 rowsToMove, bool wrap)
{
	if(numRows == 0)
		return;
	int32 row = GetSelectedRow() + rowsToMove;
	if(wrap && row < 0)
		row = numRows - 1;
	else if(wrap && row >= numRows)
		row = 0;
	row = Clamp(row, 0, numRows - 1);
	GetView().selection = rows[row].index;
	ShowSelection();
}

static void
DragSlider(float x)
{
	RwRect row = layout.list; // only its width is needed
	ValueRects rects;
	GetValueRects(row, rects);
	dragEntry->SetFraction((x - rects.slider.x)/rects.slider.w);
}

// Returns false if the list isn't the same anymore
static bool
ProcessClick(bool repeated)
{
	float x = CDebugMenuInput::ms_fMouseX;
	float y = CDebugMenuInput::ms_fMouseY;

	if(!repeated && layout.hasScrollbar && IsInRect(layout.scrollbar)){
		RwRect thumb = GetScrollThumb();
		dragging = DRAG_SCROLLBAR;
		dragOffset = IsInRect(thumb) ? y - thumb.y : thumb.h/2;
		return true;
	}
	if(!repeated && layout.hasSearch && IsInRect(layout.search)){
		CDebugMenuInput::ms_bTyping = true;
		return true;
	}
	if(!IsInRect(layout.list))
		return true;
	int32 row = (int32)floorf((y - layout.list.y)/layout.rowH + GetView().scroll);
	if(row < 0 || row >= numRows)
		return true;

	if(!picker && rows[row].entry->type == MENUVAR){
		MenuEntry_Var *entry = (MenuEntry_Var*)rows[row].entry;
		ValueRects rects;
		GetValueRects(GetRowRect(row), rects);
		int32 steps = IsInRect(rects.less) ? -1 : IsInRect(rects.more) ? 1 : 0;
		if(steps){
			entry->Step(steps, entry->wrapAround);
			return true;
		}
		if(!repeated && entry->HasSlider() && IsInRect(rects.slider)){
			dragging = DRAG_SLIDER;
			dragEntry = entry;
			DragSlider(x);
			return true;
		}
	}
	if(!repeated){
		Activate(row);
		return false;
	}
	return true;
}

static void
ProcessMouse(void)
{
	ListView &view = GetView();
	if(!CDebugMenuInput::ms_bMouseDown || CDebugMenuInput::ms_nDevice != CDebugMenuInput::DEVICE_MOUSE)
		dragging = DRAG_NONE;

	float wheel = CDebugMenuInput::TakeWheel();
	if(wheel != 0.0f)
		view.target = Clamp(view.target - wheel*WHEEL_ROWS, 0.0f, GetMaxScroll());

	if(dragging == DRAG_SCROLLBAR){
		RwRect thumb = GetScrollThumb();
		float room = layout.scrollbar.h - thumb.h;
		if(room > 0.0f)
			view.target = Clamp((CDebugMenuInput::ms_fMouseY - dragOffset - layout.scrollbar.y)/room, 0.0f, 1.0f)*GetMaxScroll();
		view.scroll = view.target;
	}else if(dragging == DRAG_SLIDER)
		DragSlider(CDebugMenuInput::ms_fMouseX);
	else if(CDebugMenuInput::ms_nDevice == CDebugMenuInput::DEVICE_MOUSE && IsInRect(layout.list)){
		// What is under the cursor is selected, there is no second highlight that could stay behind
		int32 row = (int32)floorf((CDebugMenuInput::ms_fMouseY - layout.list.y)/layout.rowH + view.scroll);
		if(row >= 0 && row < numRows)
			view.selection = rows[row].index;
	}
}

static void
ProcessText(void)
{
	bool changed = false;
	char c;
	while(c = CDebugMenuInput::TakeChar()){
		int32 length = strlen(searchText);
		if(length < ARRAY_SIZE(searchText) - 1 && !(c == ' ' && length == 0)){
			searchText[length] = c;
			searchText[length + 1] = '\0';
			changed = true;
		}
	}
	if(changed)
		ListChanged(true);
}

static void
AdjustValue(int32 steps)
{
	int32 row = GetSelectedRow();
	if(row >= 0 && !picker && rows[row].entry->type == MENUVAR){
		MenuEntry_Var *entry = (MenuEntry_Var*)rows[row].entry;
		// Ten steps of on and off make no sense
		if(entry->strings && entry->GetNumOptions() <= PICKER_OPTIONS)
			steps = Clamp(steps, -1, 1);
		entry->Step(steps, entry->wrapAround);
	}else
		MoveSelection(steps < 0 ? -layout.visibleRows : layout.visibleRows, false);
}

static void
ProcessInput(uint32 time)
{
	uint32 repeated;
	uint32 actions = CDebugMenuInput::Update(time, repeated);
#define ACTION(name) (actions & 1 << CDebugMenuInput::ACTION_##name)
#define PRESSED(name) (!(repeated & 1 << CDebugMenuInput::ACTION_##name))

	ProcessText();
	ProcessMouse();

	if(ACTION(CLICK) && !(dragging != DRAG_NONE) && !ProcessClick(!PRESSED(CLICK)))
		return;
	if(ACTION(BACK)){
		LeaveList();
		return;
	}
	if(ACTION(CONFIRM)){
		Activate(GetSelectedRow());
		return;
	}
	if(ACTION(SEARCH)){
		CDebugMenuInput::ms_bTyping = !CDebugMenuInput::ms_bTyping;
		ListChanged(false);
	}
	if(ACTION(DELETE) && searchText[0] != '\0'){
		searchText[strlen(searchText) - 1] = '\0';
		ListChanged(true);
	}
	if(ACTION(UP))
		MoveSelection(-1, PRESSED(UP));
	if(ACTION(DOWN))
		MoveSelection(1, PRESSED(DOWN));
	if(ACTION(PAGE_UP))
		MoveSelection(-layout.visibleRows, false);
	if(ACTION(PAGE_DOWN))
		MoveSelection(layout.visibleRows, false);
	if(ACTION(HOME))
		MoveSelection(-numRows, false);
	if(ACTION(END))
		MoveSelection(numRows, false);
	if(ACTION(LEFT))
		AdjustValue(-1);
	if(ACTION(RIGHT))
		AdjustValue(1);
	if(ACTION(COARSE_LEFT))
		AdjustValue(-COARSE_STEPS);
	if(ACTION(COARSE_RIGHT))
		AdjustValue(COARSE_STEPS);
#undef ACTION
#undef PRESSED
}

/*
 * ****************
 * debug menu
 * ****************
 */

bool CDebugMenu::ms_bOpen;
bool CDebugMenu::ms_bPausedGame;
bool CDebugMenu::ms_bEnabled = true;
bool CDebugMenu::ms_bPauseGame;
float CDebugMenu::ms_fScale = 1.0f;

void
CDebugMenu::Open(void)
{
	ms_bOpen = true;
	CDebugMenuInput::Reset();
	ClearSearch();
	dragging = DRAG_NONE;
	flashEntry = nil;
	lastTime = RsTimer();
}

void
CDebugMenu::Close(void)
{
	ms_bOpen = false;
	CDebugMenuInput::HoldBack();
	// The pause menu takes care of it if that is open now
	if(ms_bPausedGame && !FrontEndMenuManager.m_bMenuActive)
		CTimer::EndUserPause();
	ms_bPausedGame = false;
}

void
CDebugMenu::UpdatePause(void)
{
	if(!CTimer::GetIsUserPaused())
		ms_bPausedGame = false; // somebody has started a new game
	if(ms_bPauseGame && !CTimer::GetIsUserPaused()){
		CTimer::StartUserPause();
		ms_bPausedGame = true;
	}
}

void
DebugMenuInit(void)
{
	// The texture is made when the menu opens, its size depends on the scale
}

void
DebugMenuShutdown(void)
{
	DestroyAtlas();
	toplevel.RemoveAll();
	memset(&toplevel.view, 0, sizeof(toplevel.view));
	currentMenu = &toplevel;
	picker = nil;
	flashEntry = nil;
	free(rows);
	rows = nil;
	numRows = maxRows = 0;
}

void
DebugMenuProcess(void)
{
	if(!CDebugMenu::IsOpen())
		return;

	// Not from CTimer, that also depends on the time scale and that can be changed in here
	uint32 time = RsTimer();
	float timeStep = Min(time - lastTime, 100u);
	lastTime = time;

	CDebugMenu::UpdatePause();
	BuildRows();
	UpdateLayout();
	GetSelectedRow();
	GetView().target = Clamp(GetView().target, 0.0f, GetMaxScroll()); // resolution was changed

	ProcessInput(time);
	if(!CDebugMenu::IsOpen())
		return;
	UpdateLayout(); // the search can be there now

	ListView &view = GetView();
	view.scroll += (view.target - view.scroll)*(1.0f - expf(-timeStep/SCROLL_TIME));
	if(Abs(view.target - view.scroll)*layout.rowH < 0.5f)
		view.scroll = view.target;
	view.scroll = Clamp(view.scroll, 0.0f, GetMaxScroll());

	CreateAtlas(Clamp((int32)ceilf(layout.scale), 1, MAX_ATLAS_SCALE));
}

static const RwRGBA colPanel = { 8, 8, 16, 205 };
static const RwRGBA colTitle = { 255, 150, 225, 255 };
static const RwRGBA colText = { 235, 235, 235, 255 };
static const RwRGBA colDim = { 155, 155, 170, 255 };
static const RwRGBA colSelected = { 150, 50, 125, 255 };
static const RwRGBA colFlash = { 225, 110, 195, 255 };
static const RwRGBA colField = { 255, 255, 255, 28 };
static const RwRGBA colSlider = { 255, 255, 255, 60 };
static const RwRGBA colSliderFull = { 255, 150, 225, 255 };

static void
DrawText(const char *str, int32 x, int32 y, int32 maxW, const RwRGBA &color)
{
	int32 length = strlen(str);
	int32 maxLength = Max(maxW/layout.charW, 0);
	y += (layout.rowH - layout.charH)/2;
	for(int32 i = 0; i < length && i < maxLength; i++, x += layout.charW){
		char c = str[i];
		if(length > maxLength && i >= maxLength - 2)
			c = '.';
		if(c <= ' ' || c > '~')
			continue;
		int32 glyph = c - ' ';
		DrawQuad(x, y, layout.charW, layout.charH,
			1 + glyph%ATLAS_COLUMNS*(CHAR_WIDTH + 1), 1 + glyph/ATLAS_COLUMNS*(CHAR_HEIGHT + 2), CHAR_WIDTH, CHAR_HEIGHT, color);
	}
}

static void
DrawTextRight(const char *str, const RwRect &r, const RwRGBA &color)
{
	int32 w = Min((int32)strlen(str)*layout.charW, r.w);
	DrawText(str, r.x + r.w - w, r.y, w, color);
}

static void
DrawRow(int32 index)
{
	const Row &row = rows[index];
	RwRect r = GetRowRect(index);
	bool selected = row.index == GetView().selection;
	if(selected || flashEntry && flashEntry == row.entry)
		DrawRect(r, flashEntry && flashEntry == row.entry && lastTime - flashTime < FLASH_TIME ? colFlash : selected ? colSelected : colField);

	int32 x = r.x + layout.pad;
	int32 w = r.w - 2*layout.pad;
	if(row.entry == nil){
		if(picker->GetOption() == row.index){
			RwRect mark = r;
			mark.w -= layout.pad;
			DrawTextRight("*", mark, colSliderFull);
		}
	}else if(row.entry->type == MENUSUB){
		RwRect arrow = r;
		arrow.w -= layout.pad;
		DrawTextRight(">", arrow, selected ? colText : colDim);
		w -= 2*layout.charW;
	}else if(row.entry->type == MENUVAR){
		MenuEntry_Var *entry = (MenuEntry_Var*)row.entry;
		char value[MAX_VALUE_LENGTH];
		ValueRects rects;
		GetValueRects(r, rects);
		entry->GetValue(value);
		DrawTextRight(value, rects.value, colText);
		if(selected){
			bool mouse = CDebugMenuInput::ms_nDevice == CDebugMenuInput::DEVICE_MOUSE;
			DrawText("<", rects.less.x + layout.charW/2, r.y, rects.less.w, mouse && IsInRect(rects.less) ? colSliderFull : colText);
			DrawText(">", rects.more.x + layout.charW/2, r.y, rects.more.w, mouse && IsInRect(rects.more) ? colSliderFull : colText);
		}
		w = rects.less.x - x;
		if(entry->HasSlider()){
			RwRect bar = rects.slider;
			bar.h = Scaled(4);
			bar.y += (r.h - bar.h)/2;
			DrawRect(bar, colSlider);
			bar.w = bar.w*entry->GetFraction();
			DrawRect(bar, colSliderFull);
			w = rects.slider.x - x - layout.charW;
		}
	}
	DrawText(row.name, x, r.y, w, colText);
}

static void
DrawTitle(void)
{
	char title[256];
	const Menu *path[16];
	int32 depth = 0;
	for(const Menu *m = currentMenu; m && depth < ARRAY_SIZE(path); m = m->parent)
		path[depth++] = m;

	title[0] = '\0';
	while(depth--){
		if(strlen(title) + strlen(path[depth]->name) + 4 >= sizeof(title))
			break;
		strcat(title, path[depth]->name);
		if(depth)
			strcat(title, " > ");
	}
	if(picker && strlen(title) + strlen(picker->name) + 4 < sizeof(title)){
		strcat(title, " > ");
		strcat(title, picker->name);
	}

	char position[32];
	sprintf(position, "%d/%d", GetSelectedRow() + 1, numRows);
	DrawTextRight(position, layout.title, colDim);
	DrawText(title, layout.title.x, layout.title.y, layout.title.w - ((int32)strlen(position) + 1)*layout.charW, colTitle);
}

static void
DrawSearch(void)
{
	RwRect field = layout.search;
	int32 space = Scaled(2);
	field.y += space;
	field.h -= 2*space;
	DrawRect(field, colField);

	char str[64];
	bool typing = CDebugMenuInput::ms_bTyping;
	if(typing || searchText[0] != '\0')
		sprintf(str, "Search: %s%s", searchText, typing && lastTime/400 & 1 ? "_" : "");
	else
		strcpy(str, "Search");
	DrawText(str, layout.search.x + layout.charW/2, layout.search.y, layout.search.w - layout.charW, typing ? colText : colDim);
}

static const char*
GetHints(void)
{
	if(CDebugMenuInput::ms_nDevice == CDebugMenuInput::DEVICE_PAD){
#if defined(PAD_SETTINGS) && defined(BUTTON_ICONS) && defined(GAMEPAD_MENU)
		switch(CPadSettings::GetPrompts()){
		case CPadSettings::PROMPTS_PLAYSTATION: return "Cross Select  Circle Back  L1/R1 x10, page";
		case CPadSettings::PROMPTS_NINTENDO: return "B Select  A Back  L/R x10, page";
		}
#endif
		return "A Select  B Back  LB/RB x10, page";
	}
	if(CDebugMenuInput::ms_bTyping)
		return "Enter Select  Esc Stop searching";
	if(CDebugMenuInput::ms_nDevice == CDebugMenuInput::DEVICE_MOUSE)
		return "Left Select  Right Back  Wheel Scroll";
	return "Enter Select  Esc Back  Tab Search";
}

static void
DrawCursor(void)
{
	int32 size = Scaled(CURSOR_SIZE);
	static const RwRGBA white = { 255, 255, 255, 255 };
	DrawQuad((int32)CDebugMenuInput::ms_fMouseX, (int32)CDebugMenuInput::ms_fMouseY, size, size, 1, ATLAS_CURSOR_Y, CURSOR_SIZE, CURSOR_SIZE, white);
}

void
DebugMenuRender(void)
{
	// It was opened, but there was no DebugMenuProcess yet
	if(!CDebugMenu::IsOpen() || FrontEndMenuManager.m_bMenuActive || atlas == nil || numAllRows == 0)
		return;

	RwCamera *cam = RwCameraGetCurrentCamera();
	nearScreenZ = RwIm2DGetNearScreenZ();
	nearCameraZ = RwCameraGetNearClipPlane(cam);
	recipCameraZ = 1.0f/nearCameraZ;

	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);

	clipTop = 0.0f;
	clipBottom = RsGlobal.maximumHeight;
	DrawRect(layout.panel, colPanel);
	DrawTitle();
	if(layout.hasSearch)
		DrawSearch();

	clipTop = layout.list.y;
	clipBottom = layout.list.y + layout.list.h;
	int32 first = (int32)GetView().scroll;
	for(int32 i = first; i < numRows && i <= first + layout.visibleRows; i++)
		DrawRow(i);
	if(numRows == 0)
		DrawText("Nothing found", layout.list.x + layout.pad, layout.list.y, layout.list.w, colDim);
	if(layout.hasScrollbar){
		RwRect track = layout.scrollbar;
		RwRect thumb = GetScrollThumb();
		bool active = dragging == DRAG_SCROLLBAR || CDebugMenuInput::ms_nDevice == CDebugMenuInput::DEVICE_MOUSE && IsInRect(track);
		int32 w = Scaled(active ? 6 : 3);
		track.x = thumb.x = track.x + (track.w - w)/2;
		track.w = thumb.w = w;
		DrawRect(track, colField);
		DrawRect(thumb, active ? colSliderFull : colDim);
	}

	clipTop = 0.0f;
	clipBottom = RsGlobal.maximumHeight;
	DrawText(GetHints(), layout.hints.x, layout.hints.y, layout.hints.w, colDim);
	if(CDebugMenuInput::ms_nDevice == CDebugMenuInput::DEVICE_MOUSE)
		DrawCursor();
	Flush();
}
#endif
