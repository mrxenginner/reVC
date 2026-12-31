#define WITHD3D
#include "common.h"

#ifdef HDR_OUTPUT

#include "main.h"
#include "RwHelper.h"
#include "Frontend.h"
#include "postfx.h"
#include "postprocessing.h"
#include "settingsmenu.h"
#include "hdr.h"

// Some monitors don't tell their brightness, or say something that can't be true
#define PEAK_UNKNOWN 1000.0f
#define PEAK_MIN 250.0f
#define PEAK_MAX 10000.0f

bool CHDR::ms_bOpened = false;
bool CHDR::ms_bEnabled = false;
bool CHDR::ms_bDisplayEnabled = false;
int8 CHDR::ms_nPeak = 0;
float CHDR::ms_fGameBrightness = HDR_BRIGHTNESS_DEFAULT;
float CHDR::ms_fMenuBrightness = HDR_BRIGHTNESS_DEFAULT;

// Same order as hdrPeaks in MenuScreensCustom.cpp
static const float aPeaks[] = { 0.0f, 400.0f, 500.0f, 600.0f, 800.0f, 1000.0f, 1200.0f, 1500.0f, 2000.0f, 3000.0f, 4000.0f };

static void *copyShader;
static void *sceneShader;

bool
CHDR::GetDefault(const void *setting, float &value)
{
	if (setting == &ms_nPeak)
		value = 0.0f;
	else if (setting == &ms_fGameBrightness || setting == &ms_fMenuBrightness)
		value = HDR_BRIGHTNESS_DEFAULT;
	else
		return false;
	return true;
}

float
CHDR::GetPeakBrightness(void)
{
	if (ms_nPeak > 0 && ms_nPeak < (int8)ARRAY_SIZE(aPeaks))
		return aPeaks[ms_nPeak];

	float peak = 0.0f;
	rw::d3d::isHDRAvailable(&peak);
	return peak >= PEAK_MIN && peak <= PEAK_MAX ? peak : PEAK_UNKNOWN;
}

bool
CHDR::GetNits(const void *setting, int32 &nits)
{
	if (setting == &ms_nPeak)
		nits = GetPeakBrightness() + 0.5f;
	else if (setting == &ms_fGameBrightness || setting == &ms_fMenuBrightness)
		nits = *(const float*)setting + 0.5f;
	else
		return false;
	return true;
}

void
CHDR::SetEngineHDR(void)
{
	rw::d3d::setHDR(ms_bEnabled);
}

void
CHDR::SetHUDBrightness(void)
{
	rw::d3d::setHDRWhite(ms_fMenuBrightness);
}

void
CHDR::Open(void)
{
	ms_bOpened = true;
#include "shaders/d3d11/hdrCopy_PS.inc"
	copyShader = rw::d3d::createPixelShader(hdrCopy_PS_cso);
#include "shaders/d3d11/hdrScene_PS.inc"
	sceneShader = rw::d3d::createPixelShader(hdrScene_PS_cso);
}

void
CHDR::Close(void)
{
	CPostProcessing::DestroyShader(copyShader);
	CPostProcessing::DestroyShader(sceneShader);
	ms_bOpened = false;
}

void*
CHDR::GetCopyShader(void)
{
	if (!rw::d3d::isHDRActive())
		return nil;
	if (!ms_bOpened)
		Open();
	return copyShader;
}

void
CHDR::Render(RwCamera *cam)
{
	if (!rw::d3d::isHDRActive())
		return;

	PUSH_RENDERGROUP("CHDR::Render");

	if (CPostFX::pBackBuffer == nil)
		CPostFX::Open(cam);
	if (!ms_bOpened)
		Open();

	float consts[1][4] = {
		{ GetPeakBrightness() / ms_fGameBrightness, ms_fGameBrightness / ms_fMenuBrightness, 0.0f, 0.0f }
	};
	CPostProcessing::SetRenderStates();
	CPostProcessing::RenderPass(cam, sceneShader, consts, 1);

	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
	DefinedState();

	POP_RENDERGROUP();
}

// ---- Menu

wchar*
CHDR::Draw(bool *disabled, bool userHovering)
{
	if (!rw::d3d::isHDRAvailable(nil)) {
		*disabled = true;
		return CSettingsMenu::GetText("FEV_NAV");
	}
	return CSettingsMenu::GetText(ms_bDisplayEnabled ? "FEM_ON" : "FEM_OFF");
}

void
CHDR::Change(int8 action)
{
	if ((action == FEOPTION_ACTION_LEFT || action == FEOPTION_ACTION_RIGHT) && rw::d3d::isHDRAvailable(nil))
		ms_bDisplayEnabled = !ms_bDisplayEnabled;
}

void
CHDR::ResetPage(int8 action)
{
	if (action != FEOPTION_ACTION_SELECT)
		return;
	CSettingsMenu::ResetPage();
}

#endif
