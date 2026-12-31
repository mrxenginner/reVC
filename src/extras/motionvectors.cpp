#include "common.h"

#ifdef MOTION_VECTORS

#include "main.h"
#include "motionvectors.h"
#include "renderscale.h"

#define JITTER_PHASES 16	// without an upscaler
#define CUT_DISTANCE 10.0f	// 300 m/s at 30 fps
#define CUT_ANGLE 0.5f		// cosine, 60 degrees

int8 CMotionVectors::ms_nView = VIEW_OFF;
bool CMotionVectors::ms_bJitter = false;
bool CMotionVectors::ms_bActive = false;
bool CMotionVectors::ms_bUsed = false;
bool CMotionVectors::ms_bReset = true;
uint32 CMotionVectors::ms_nFrame = 0;
CVector CMotionVectors::ms_vecCamPos;
CVector CMotionVectors::ms_vecCamDir;
float CMotionVectors::ms_afJitter[2] = { 0.0f, 0.0f };

bool
CMotionVectors::IsNeeded(void)
{
	return ms_nView != VIEW_OFF || ms_bJitter || CRenderScale::GetNumJitterPhases() > 0;
}

// Halton sequence, fills the pixel evenly
static float
GetHalton(uint32 i, uint32 base)
{
	float f = 1.0f;
	float result = 0.0f;
	for (; i > 0; i /= base) {
		f /= base;
		result += f * (i % base);
	}
	return result;
}

bool
CMotionVectors::IsCameraCut(RwCamera *cam)
{
	RwMatrix *mat = RwFrameGetLTM(RwCameraGetFrame(cam));
	CVector pos = *RwMatrixGetPos(mat);
	CVector dir = *RwMatrixGetAt(mat);
	bool cut = (pos - ms_vecCamPos).MagnitudeSqr() > SQR(CUT_DISTANCE) || DotProduct(dir, ms_vecCamDir) < CUT_ANGLE;
	ms_vecCamPos = pos;
	ms_vecCamDir = dir;
	return cut;
}

void
CMotionVectors::Begin(RwCamera *cam)
{
	if (!IsNeeded()) {
		if (ms_bUsed)
			rw::d3d::freeMotionVectors();
		ms_bUsed = false;
		ms_bReset = true;
		return;
	}
	ms_bUsed = true;

	ms_afJitter[0] = ms_afJitter[1] = 0.0f;
	int32 phases = CRenderScale::GetNumJitterPhases();
	if (phases == 0 && ms_bJitter)
		phases = JITTER_PHASES;
	if (phases > 0) {
		uint32 i = ms_nFrame++ % phases + 1;
		ms_afJitter[0] = GetHalton(i, 2) - 0.5f;
		ms_afJitter[1] = GetHalton(i, 3) - 0.5f;
	}
	rw::d3d::setMotionJitter(ms_afJitter[0], ms_afJitter[1]);

	ms_bReset = IsCameraCut(cam);
	if (ms_bReset)
		rw::d3d::resetMotionVectors();
	ms_bActive = rw::d3d::beginMotionVectors(cam);
	if (!ms_bActive)
		ms_bReset = true; // MSAA is on
}

void
CMotionVectors::Cancel(RwCamera *cam)
{
	if (ms_bActive)
		rw::d3d::cancelMotionVectors(cam);
	ms_bActive = false;
}

void
CMotionVectors::End(RwCamera *cam)
{
	if (!ms_bActive)
		return;
	ms_bActive = false;

	PUSH_RENDERGROUP("CMotionVectors::End");

	if (rw::d3d::endMotionVectors(cam)) {
		switch (ms_nView) {
		case VIEW_VECTORS: rw::d3d::showMotionVectors(rw::d3d::MOTIONVIEW_VECTORS); break;
		case VIEW_DEPTH: rw::d3d::showMotionVectors(rw::d3d::MOTIONVIEW_DEPTH); break;
		case VIEW_ERROR: rw::d3d::showMotionVectors(rw::d3d::MOTIONVIEW_ERROR); break;
		}
	}

	POP_RENDERGROUP();
}

#endif
