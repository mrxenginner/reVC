#include <windows.h>
#include "ffx_api.h"
#include "ffx_upscale.h"
extern "C" {
__declspec(dllexport) int mCreated, mAlive, mUp, mMask, mFail; __declspec(dllexport) unsigned long long mId; __declspec(dllexport) unsigned mFlags;
__declspec(dllexport) ffxReturnCode_t ffxCreateContext(ffxContext*c,ffxCreateContextDescHeader*d,const ffxAllocationCallbacks*){ if(mFail==1) return 3; *c=(void*)8; mCreated++; mAlive++; for(auto*h=d;h;h=h->pNext){ if(h->type==FFX_API_DESC_TYPE_OVERRIDE_VERSION) mId=((ffxOverrideVersion*)h)->versionId; if(h->type==FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE) mFlags=((ffxCreateContextDescUpscale*)h)->flags; } return 0; }
__declspec(dllexport) ffxReturnCode_t ffxDestroyContext(ffxContext*c,const ffxAllocationCallbacks*){ mAlive--; *c=0; return 0; }
__declspec(dllexport) ffxReturnCode_t ffxQuery(ffxContext*,ffxQueryDescHeader*d){ auto*q=(ffxQueryDescGetVersions*)d; const char*n[]={"FSR 4.0.3","4.1.2 *","3.1.6","3.1.5 *","2.3.4"}; int c=5; if((int)*q->outputCount<c) c=*q->outputCount; for(int i=0;i<c;i++){ q->versionIds[i]=100+i; q->versionNames[i]=n[i]; } *q->outputCount=c; return 0; }
__declspec(dllexport) ffxReturnCode_t ffxDispatch(ffxContext*,const ffxDispatchDescHeader*d){ if(mFail==2) return 2; if(d->type==FFX_API_DISPATCH_DESC_TYPE_UPSCALE) mUp++; else mMask++; return 0; }
}
