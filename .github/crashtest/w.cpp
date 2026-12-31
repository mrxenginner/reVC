#include <windows.h>
#include <psapi.h>
#define WinMain GameWinMain
#include "skel/win/win.cpp"
#undef WinMain
#include <map>
#include <string>
#include <vector>
#include <math.h>
#include "TxdStore.h"
#include "Camera.h"
#include "MBlur.h"
#include "postfx.h"
#include "postprocessing.h"
#include "renderscale.h"
#include "ShadowCamera.h"
#include "settingsmenu.h"
#include "IniFile.h"
#undef F
#define F FrontEndMenuManager
#include "Font.h"
#define WITH_D3D
#include "rwd3dimpl.h"
#include "hook.inc"
static int fails,checks; void MultiSamplingButtonPress(int8);
#define CK(c) do{ checks++; if(!(c)){fails++; printf("  FAIL line %d: %s\n",__LINE__,#c);} }while(0)
static DWORD mainT=GetCurrentThreadId();
static LONG WINAPI crash(EXCEPTION_POINTERS*e){ printf("CRASH %08lx at %p (exe base %p)\n",e->ExceptionRecord->ExceptionCode,e->ExceptionRecord->ExceptionAddress,GetModuleHandle(0)); { HMODULE q=0; char n[260]=""; GetModuleHandleExA(6,(char*)e->ExceptionRecord->ExceptionAddress,&q); GetModuleFileNameA(q,n,260); printf("in %s+%llx access %llx %llx thread %lu main %lu\n",n,(char*)e->ExceptionRecord->ExceptionAddress-(char*)q,e->ExceptionRecord->ExceptionInformation[0],e->ExceptionRecord->ExceptionInformation[1],GetCurrentThreadId(),mainT); } { CONTEXT c=*e->ContextRecord; for(int i=0;i<24&&c.Rip;i++){ HMODULE q=0; char n[260]="?"; GetModuleHandleExA(6,(char*)c.Rip,&q); if(q)GetModuleFileNameA(q,n,260); char*b=strrchr(n,'\\'); printf("  #%d %s+%llx\n",i,b?b+1:n,q?c.Rip-(DWORD64)q:c.Rip); DWORD64 base; auto f=RtlLookupFunctionEntry(c.Rip,&base,0); if(!f){ c.Rip=*(DWORD64*)c.Rsp; c.Rsp+=8; } else { void*hd; DWORD64 es; RtlVirtualUnwind(0,base,c.Rip,f,&c,&hd,&es,0);} } } printf("END crash\n"); _exit(77); DWORD64*sp=(DWORD64*)e->ContextRecord->Rsp; HMODULE m=GetModuleHandle(0); DWORD64 b=(DWORD64)m; for(int i=0,n=0;i<600&&n<14;i++) if(sp[i]>b+0x1000&&sp[i]<b+0x900000){ printf(" %llx",sp[i]); n++; } puts(""); _exit(77); }
void FrontendIdle(void);
static const char*lastHV="start"; static void HV(const char*w){ static bool rep; if(!rep&&!HeapValidate(GetProcessHeap(),0,0)){ rep=true; printf("HEAP BROKEN between '%s' and '%s'\n",lastHV,w);} lastHV=w; }
#ifdef RW_D3D12
#include <d3d12.h>
#include <d3d12sdklayers.h>
static int dbgErrors;
static void dbgOn(){ if(!getenv("DBGD3D")) return; HMODULE m=LoadLibraryA("d3d12.dll"); auto g=(HRESULT(WINAPI*)(REFIID,void**))GetProcAddress(m,"D3D12GetDebugInterface"); ID3D12Debug*d=0; HRESULT h=g?g(__uuidof(ID3D12Debug),(void**)&d):E_FAIL; printf("debug layer %08lx\n",h); if(d){ d->EnableDebugLayer(); ID3D12Debug1*e=0; if(getenv("GBV")&&SUCCEEDED(d->QueryInterface(__uuidof(ID3D12Debug1),(void**)&e))){ e->SetEnableGPUBasedValidation(TRUE); puts("GPU validation"); } } }
static void dbg(const char*w){ static bool on=getenv("DBGD3D")!=0; if(!on) return; static ID3D12InfoQueue*q; static std::map<std::string,int> seen; ID3D12Device*d=(ID3D12Device*)rw::d3d::getD3D12Device(); if(!d) return; static ID3D12Device*last; if(d!=last){ last=d; q=0; d->QueryInterface(__uuidof(ID3D12InfoQueue),(void**)&q); printf("info queue %d\n",q!=0); if(q) q->SetMessageCountLimit(100000); }
	if(q){ UINT64 n=q->GetNumStoredMessages(); for(UINT64 i=0;i<n;i++){ SIZE_T l=0; q->GetMessage(i,0,&l); std::vector<char> b(l+1); D3D12_MESSAGE*m=(D3D12_MESSAGE*)&b[0]; if(FAILED(q->GetMessage(i,m,&l))||m->Severity>=D3D12_MESSAGE_SEVERITY_INFO) continue; if(m->Severity<=D3D12_MESSAGE_SEVERITY_ERROR) dbgErrors++; char k[40]; sprintf(k,"%d",m->ID); if(seen[k]++<3) printf("\nD3D12 sev %d id %d (%s): %s\n",m->Severity,m->ID,w,m->pDescription); } q->ClearStoredMessages(); }
	HRESULT r=d->GetDeviceRemovedReason(); static bool once; if(FAILED(r)&&!once){ once=true; printf("\nDEVICE REMOVED %08lx at %s\n",r,w); } }
#undef GetMessage
#else
static void dbgOn(){} static void dbg(const char*){}
#endif
static void frame(){ HV("frame begin"); FrontendIdle(); HV("frame end"); dbg("menu"); } static void frames(int n){ while(n--) frame(); }
static void mktxd(const char*path,std::vector<const char*> names){ RwTexDictionary*t=RwTexDictionaryCreate(); for(auto n:names){ RwImage*im=RwImageCreate(64,64,32); RwImageAllocatePixels(im); memset(im->pixels,200,64*im->stride); int w,h,d,f; RwImageFindRasterFormat(im,rwRASTERTYPETEXTURE,&w,&h,&d,&f); RwRaster*r=RwRasterCreate(w,h,d,f); RwRasterSetFromImage(r,im); RwTexture*x=RwTextureCreate(r); RwTextureSetName(x,n); RwTexDictionaryAddTexture(t,x);} RwStream*s=RwStreamOpen(rwSTREAMFILENAME,rwSTREAMWRITE,path); RwTexDictionaryStreamWrite(t,s); RwStreamClose(s,nil); }
static CShadowCamera sh[3]; static RpAtomic*at;
static void mkShadow(){ sh[0].Create(7); sh[1].Create(7); sh[2].Create(7);
	RpGeometry*g=RpGeometryCreate(3,2,rpGEOMETRYNORMALS); RwV3d*v=RpMorphTargetGetVertices(RpGeometryGetMorphTarget(g,0)),*n=RpMorphTargetGetVertexNormals(RpGeometryGetMorphTarget(g,0)); RwV3d p[3]={{-1,-1,5},{1,-1,5},{0,1,5}}; for(int i=0;i<3;i++){v[i]=p[i];n[i]=p[i];} RpTriangle*t=RpGeometryGetTriangles(g); RpMaterial*m=RpMaterialCreate(); RpGeometryTriangleSetVertexIndices(g,t,0,1,2); RpGeometryTriangleSetMaterial(g,t,m); RpGeometryTriangleSetVertexIndices(g,t+1,0,2,1); RpGeometryTriangleSetMaterial(g,t+1,m); RpGeometryUnlock(g); at=RpAtomicCreate(); RpAtomicSetFrame(at,RwFrameCreate()); RpAtomicSetGeometry(at,g,0); }
static void world(){ // what a game frame does with the devices
	HV("world"); sh[0].SetFrustum(3); sh[0].Update(at); sh[0].RasterResample(sh[1].GetRwRenderRaster()); sh[2].RasterBlur(sh[1].GetRwRenderRaster(),1);
	{ static int k; k++; CRenderScale::ms_nScale=k/2%CRenderScale::NUM_SCALES; CRenderScale::ms_nUpscaling=k/3%2; CPostProcessing::ms_bFXAA=k/5%2; } CRenderScale::Begin(Scene.camera); if(CRenderScale::ms_bActive!=(CRenderScale::ms_nScale!=4)) rep("scene buffer not used",0);
	RwRGBA c={10,20,30,255}; RwCameraClear(Scene.camera,&c,rwCAMERACLEARIMAGE|rwCAMERACLEARZ); HV("shadows"); if(RwCameraBeginUpdate(Scene.camera)){ RpAtomicRender(at); HV("atomic"); RwCameraEndUpdate(Scene.camera); sh[0].Update(at); RwCameraBeginUpdate(Scene.camera); RpAtomicRender(at); msCheck("scene"); CRenderScale::End(Scene.camera); HV("scale"); { int zt; RwRenderStateGet(rwRENDERSTATEZTESTENABLE,&zt); if(!zt) rep("ztest",0); } CMBlur::MotionBlurRender(Scene.camera,40,40,40,60,MOTION_BLUR_LIGHT_SCENE,0); HV("mblur"); CPostProcessing::Render(Scene.camera); HV("post"); RwCameraEndUpdate(Scene.camera);} RwCameraShowRaster(Scene.camera,PSGLOBAL(window),FrontEndMenuManager.m_PrefsVsync?rwRASTERFLIPWAITVSYNC:0); }
static void worlds(int n){ while(n--) world(); }
static int count(RwRaster*r,int mode){ // 0: pixels that aren't pure black or white, 1: pixels differing from the first
	uint8*p=RwRasterLock(r,0,rwRASTERLOCKREAD); if(!p) return -1; int n=0,st=r->stride,w=r->width,h=r->height; for(int y=0;y<h;y++) for(int x=0;x<w;x++){ uint8*q=p+y*st+x*4; if(mode) n+=abs(q[0]-p[0])+abs(q[1]-p[1])+abs(q[2]-p[2])>6; else n+=!((q[0]<3&&q[1]<3&&q[2]<3)||(q[0]>252&&q[1]>252&&q[2]>252)); } RwRasterUnlock(r); return n; }
static void edges(bool ms){ worlds(2); sh[0].SetFrustum(3); sh[0].Update(at); int shadow=count(sh[0].GetRwRenderRaster(),1); { RwRaster*r=sh[0].GetRwRenderRaster(); uint8*p=RwRasterLock(r,0,rwRASTERLOCKREAD); static int once; if(!once++) for(int y=0;y<128;y+=16){ for(int x=0;x<128;x+=16) printf("%02x%02x%02x%02x ",p[y*r->stride+x*4],p[y*r->stride+x*4+1],p[y*r->stride+x*4+2],p[y*r->stride+x*4+3]); puts(""); } RwRasterUnlock(r); }
	RwRGBA c={0,0,0,255}; RwCameraClear(Scene.camera,&c,rwCAMERACLEARIMAGE|rwCAMERACLEARZ); RwCameraBeginUpdate(Scene.camera); RwIm2DVertex v[3]; float X[3]={100,900,300},Y[3]={100,300,700}; for(int i=0;i<3;i++){ RwIm2DVertexSetScreenX(&v[i],X[i]); RwIm2DVertexSetScreenY(&v[i],Y[i]); RwIm2DVertexSetScreenZ(&v[i],RwIm2DGetNearScreenZ()); RwIm2DVertexSetCameraZ(&v[i],1); RwIm2DVertexSetRecipCameraZ(&v[i],1); RwIm2DVertexSetIntRGBA(&v[i],255,255,255,255);} RwRenderStateSet(rwRENDERSTATETEXTURERASTER,nil); RwRenderStateSet(rwRENDERSTATEFOGENABLE,(void*)FALSE); RwRenderStateSet(rwRENDERSTATECULLMODE,(void*)rwCULLMODECULLNONE); RwRenderStateSet(rwRENDERSTATEZTESTENABLE,(void*)FALSE); RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,(void*)FALSE); RwIm2DRenderPrimitive(rwPRIMTYPETRILIST,v,3); RwCameraEndUpdate(Scene.camera);
	int e=count(RwCameraGetRaster(Scene.camera),0),d=count(RwCameraGetRaster(Scene.camera),1); printf("  smoothed edge pixels %d, triangle %d, shadow pixels %d\n",e,d,shadow); CK(ms?e>500:e==0); CK(d>200000&&d<350000); CK(shadow>100); }
static void apply(int ms){ int b=badCalls; F.m_nPrefsMSAALevel=F.m_nDisplayMSAALevel=ms; printf(" msaa %dx\n",1<<ms); HV("before change"); _psSelectScreenVM(F.m_nPrefsVideoMode); HV("after change"); hookDev(); printf("  present ms %d %ux%u\n",rw::d3d::d3d9Globals.present.MultiSampleType,rw::d3d::d3d9Globals.present.BackBufferWidth,rw::d3d::d3d9Globals.present.BackBufferHeight); }
#include "scene.inc"
#ifdef HDR_OUTPUT
#include "hdr.inc"
#include "motion.inc"
#include "fsr.inc"
#endif
int main(int argc,char**argv){ if(getenv("OUTF")) freopen(getenv("OUTF"),"a",stdout); setvbuf(stdout,0,_IONBF,0); SetUnhandledExceptionFilter(crash); HV("main"); dbgOn(); std::string s=argv[1]; if(s=="steal"){ HWND h=CreateWindowA("STATIC","other",WS_OVERLAPPEDWINDOW|WS_VISIBLE,10,10,200,200,0,0,0,0); SetForegroundWindow(h); DWORD t=GetTickCount(); while(GetTickCount()-t<4000){ MSG m; while(PeekMessageA(&m,0,0,0,PM_REMOVE)) DispatchMessageA(&m); Sleep(10);} _exit(0); } HINSTANCE in=GetModuleHandle(0);
	if(RsEventHandler(rsINITIALIZE,nil)==rsEVENTERROR||!InitApplication(in)) return 9; PSGLOBAL(window)=InitInstance(in); PSGLOBAL(instance)=in; ControlsManager.MakeControllerActionsBlank(); ControlsManager.InitDefaultControlConfiguration(); _InputInitialiseMouse(false);
	if(RsEventHandler(rsRWINITIALIZE,PSGLOBAL(window))==rsEVENTERROR){puts("rw init failed");return 9;} HV("rw init"); hookD3D(); hookDev(); HV("hooked"); printf("started, max ms %d, now %d\n",RwD3D8EngineGetMaxMultiSamplingLevels(),rw::d3d::d3d9Globals.present.MultiSampleType);
	RwRect r={0,0,RsGlobal.maximumWidth,RsGlobal.maximumHeight}; RsEventHandler(rsCAMERASIZE,&r); ShowWindow(PSGLOBAL(window),SW_SHOW);
	auto lv=[]{ return (int)rw::d3d::d3d9Globals.present.MultiSampleType; };
	if(s=="gen"){ const char*l[][2]={{"models/fonts.txd","names.fonts.txd"},{"models/fonts_r.txd","names.fonts_r.txd"},{"models/hud.txd","names.hud.txd"},{"models/particle.txd","names.particle.txd"},{"models/generic.txd","names.generic.txd"},{"models/nswbtns.txd","names.nswbtns.txd"},{"models/ps3btns.txd","names.ps3btns.txd"},{"models/x360btns.txd","names.x360btns.txd"},{"neo/neo.txd","names.neo.txd"}}; for(auto&e:l){ static char b[64][64]; int n=0; char p[99]; sprintf(p,"../../%s",e[1]); std::vector<const char*> v; static std::vector<std::string> keep; keep.clear(); keep.reserve(500); FILE*f=fopen(p,"r"); char t[99]; while(f&&fgets(t,99,f)){ strtok(t,"\r\n"); keep.push_back(t);} for(auto&k:keep) v.push_back(k.c_str()); mktxd(e[0],v); } _exit(0); }
	mktxd("models/fronten1.txd",{"background","vc_logo","mouse"}); mktxd("models/fronten2.txd",{"mapTop01","mapTop02","mapTop03","mapMid01","mapMid02","mapMid03","mapBot01","mapBot02","mapBot03","wildstyle","flash","kchat","fever","vrock","vcpr","espantoso","emotion","wave103","mp3","downOff","downOn","upOff","upOn"});
	HV("txds"); TheText.Load(); HV("text"); CFont::Initialise(); CTimer::Initialise(); RwInitialised=TRUE; ForegroundApp=TRUE;
	F.m_bGameNotLoaded=true; F.m_bMenuActive=true; F.LoadAllTextures(); F.m_AllowNavigation=true;
	if(s.find("fail")!=std::string::npos) failLevel=2;
	if(s.find("menu")==0){ frames(3); for(int m:{1,2,3,0,2}){ apply(m); frames(5);} }
	if(s.find("game")==0){ frames(2); HV("gameloaded"); F.m_bGameNotLoaded=false; mkShadow(); HV("mkShadow"); worlds(3); for(int m:{1,2,3,0,2}){ apply(m); worlds(4); frames(3); edges(rw::d3d::d3d9Globals.present.MultiSampleType!=0);} CPostProcessing::ms_bFXAA=true; worlds(2); CMBlur::MotionBlurClose(); worlds(2); CMBlur::MotionBlurOpen(Scene.camera); worlds(2);
		RwRaster*cr=RwCameraGetRaster(Scene.camera); void*px=RwRasterLock(cr,0,rwRASTERLOCKREAD); printf("  lock %p\n",px); if(px) RwRasterUnlock(cr); for(auto&x:sh) x.Destroy(); mkShadow(); worlds(2); F.m_PrefsVsync^=1; worlds(3); }
	if(s.find("full")==0){ frames(2); HV("gameloaded"); F.m_bGameNotLoaded=false; mkShadow(); HV("mkShadow"); worlds(2); for(int w:{0,1,0}){ F.m_nPrefsWindowed=w; for(int m:s.find("no")!=std::string::npos?std::vector<int>{0,0,0}:std::vector<int>{2,0,3}){ printf(" windowed %d\n",w); apply(m); worlds(4); frames(2); edges(rw::d3d::d3d9Globals.present.MultiSampleType!=0);} } }
	if(s.find("resize")==0){ frames(2); F.m_bGameNotLoaded=false; mkShadow(); worlds(2); for(int k=0;k<6;k++) for(int m:{0,2}){ if(k%3==0) apply(m); CRenderScale::ms_nScale=k%2?7:0; CRenderScale::Begin(Scene.camera); CK(CRenderScale::ms_bActive); RwRGBA c={1,2,3,255}; RwCameraClear(Scene.camera,&c,rwCAMERACLEARIMAGE|rwCAMERACLEARZ); int r0=resets; SetWindowPos(PSGLOBAL(window),0,0,0,700+k*30,500+k*20,SWP_NOMOVE|SWP_NOZORDER|SWP_FRAMECHANGED); int r1=resets; RwCameraBeginUpdate(Scene.camera); printf("  resets %d %d\n",r1-r0,resets-r1); RpAtomicRender(at); msCheck("resized"); CRenderScale::End(Scene.camera); CK(!CRenderScale::ms_bActive); RwCameraEndUpdate(Scene.camera); RwCameraShowRaster(Scene.camera,0,0); worlds(3);} }
	if(s.find("card")==0){ frames(2); bool g=s.find("game")!=std::string::npos; if(g){ HV("gameloaded"); F.m_bGameNotLoaded=false; mkShadow(); HV("mkShadow"); worlds(2);} auto next=[&](int a){ MultiSamplingButtonPress(a); return (int)F.m_nDisplayMSAALevel; };
		// only 4x, like here
		F.m_nPrefsMSAALevel=F.m_nDisplayMSAALevel=0; std::string q; for(int i=0;i<4;i++) q+=char('0'+next(FEOPTION_ACTION_RIGHT)); q+=' '; for(int i=0;i<4;i++) q+=char('0'+next(FEOPTION_ACTION_LEFT)); printf("  menu here %s\n",q.c_str()); CK(q=="2020 2020");
		apply(1); worlds(g?3:0); frames(2); CK(lv()==0&&F.m_nPrefsMSAALevel==0); apply(4); worlds(g?3:0); frames(2); CK(lv()==4&&F.m_nPrefsMSAALevel==2); apply(0); CK(lv()==0&&F.m_nPrefsMSAALevel==0);
		maskC=1<<2|1<<4|1<<8; maskZ=maskC; q=""; for(int i=0;i<5;i++) q+=char('0'+next(FEOPTION_ACTION_RIGHT)); CK(q=="12301"); F.m_nDisplayMSAALevel=0; q=""; for(int i=0;i<5;i++) q+=char('0'+next(FEOPTION_ACTION_LEFT)); CK(q=="32103"); F.m_nDisplayMSAALevel=0;
		maskZ=1<<2; q=""; for(int i=0;i<3;i++) q+=char('0'+next(FEOPTION_ACTION_RIGHT)); CK(q=="101"); F.m_nDisplayMSAALevel=0; maskC=maskZ=1<<5; CK(next(FEOPTION_ACTION_RIGHT)==0); CK(next(FEOPTION_ACTION_LEFT)==0);
		// the check says 8x works but it doesn't
		maskC=maskZ=1<<8|1<<4; int oldBad=badCalls; failCreate=1; apply(3); worlds(g?3:0); frames(3); CK(lv()==0); if(g){ CK(CDisplayOptions::ms_bChangeFailed); badCalls=oldBad; } else CK(F.m_nPrefsMSAALevel==0); failCreate=0; maskC=0; apply(2); worlds(g?3:0); frames(3); CK(lv()==4&&F.m_nPrefsMSAALevel==2); CK(!CDisplayOptions::ms_bChangeFailed); }
	if(s=="start"||s=="start8"){ printf("  started with %d, pref %d\n",lv(),F.m_nPrefsMSAALevel); CK(lv()==4&&F.m_nPrefsMSAALevel==2); frames(3); }
	if(s=="focus"){ auto show=[&](const char*w){ RECT r; GetClientRect(PSGLOBAL(window),&r); POINT o={0,0}; ClientToScreen(PSGLOBAL(window),&o); auto&p=rw::d3d::d3d9Globals.present; printf("  %-9s windowed %d buffer %ux%u client %ldx%ld at %ld,%ld iconic %d desktop %dx%d style %lx level %lx\n",w,p.Windowed,p.BackBufferWidth,p.BackBufferHeight,r.right,r.bottom,o.x,o.y,IsIconic(PSGLOBAL(window)),GetSystemMetrics(0),GetSystemMetrics(1),GetWindowLong(PSGLOBAL(window),GWL_STYLE),(unsigned long)rw::d3d::d3ddevice->TestCooperativeLevel()); return r; };
		auto pump=[&](int ms){ DWORD t=GetTickCount(); while(GetTickCount()-t<ms){ MSG m; while(PeekMessageA(&m,0,0,0,PM_REMOVE)){ TranslateMessage(&m); DispatchMessageA(&m);} world(); } };
		frames(2); F.m_bGameNotLoaded=false; mkShadow(); pump(300); show("start"); CDisplayOptions::SetScreenMode(CDisplayOptions::SCREEN_FULLSCREEN); F.m_nPrefsWindowed=0; int n=_psGetNumVideModes(),best=-1; for(int i=0;i<n;i++){ RwVideoMode vm; RwEngineGetVideoModeInfo(&vm,i); printf("   mode %d %dx%dx%d flags %x\n",i,vm.width,vm.height,vm.depth,vm.flags); if((vm.flags&rwVIDEOMODEEXCLUSIVE)&&vm.width==800&&vm.height==600) best=i; } CK(best>=0); if(best>=0) F.m_nPrefsVideoMode=best;
		F.m_nPrefsMSAALevel=0; bool ok=true; _psSelectScreenVM(F.m_nPrefsVideoMode); printf("  change %d failed %d\n",ok,CDisplayOptions::ms_bChangeFailed); pump(500); RECT r=show("full"); CK(r.right==GetSystemMetrics(0)&&r.bottom==GetSystemMetrics(1)); CK(!rw::d3d::d3d9Globals.present.Windowed);
		STARTUPINFOA si={sizeof(si)}; PROCESS_INFORMATION pi; char cmd[400]; GetModuleFileNameA(0,cmd,300); strcat(cmd," steal"); CK(CreateProcessA(0,cmd,0,0,FALSE,0,0,0,&si,&pi)); pump(2500); show("lost"); CK(IsIconic(PSGLOBAL(window))); CK(GetSystemMetrics(0)==1280); CK(FAILED(rw::d3d::d3ddevice->TestCooperativeLevel()));
		WaitForSingleObject(pi.hProcess,10000); ShowWindow(PSGLOBAL(window),SW_RESTORE); SetForegroundWindow(PSGLOBAL(window)); pump(1500); r=show("back"); CK(!IsIconic(PSGLOBAL(window))); CK(r.right==GetSystemMetrics(0)&&r.bottom==GetSystemMetrics(1)); CK(rw::d3d::d3ddevice->TestCooperativeLevel()==0); edges(false);
		CDisplayOptions::SetScreenMode(CDisplayOptions::SCREEN_BORDERLESS); F.m_nPrefsWindowed=1; _psSelectScreenVM(F.m_nPrefsVideoMode); pump(500); r=show("borderless"); CK(r.right==1280&&r.bottom==1024); CK(GetSystemMetrics(0)==1280); F.m_PrefsVsync=1; pump(300); F.m_PrefsVsync=0; pump(300); show("vsync"); }
	if(s=="revert"){ auto pump=[&](int ms){ DWORD t=GetTickCount(); while(GetTickCount()-t<ms){ MSG m; while(PeekMessageA(&m,0,0,0,PM_REMOVE)){ TranslateMessage(&m); DispatchMessageA(&m);} world(); } };
		frames(2); F.m_bGameNotLoaded=false; mkShadow(); pump(300); F.m_nPrefsMSAALevel=0; int n=_psGetNumVideModes(),best=-1; for(int i=0;i<n;i++){ RwVideoMode vm; RwEngineGetVideoModeInfo(&vm,i); if((vm.flags&rwVIDEOMODEEXCLUSIVE)&&vm.width==800&&vm.height==600) best=i; } CK(best>=0);
		CDisplayOptions::ms_nScreenMode=0; F.m_nDisplayVideoMode=best; F.m_nPrefsVideoMode=best; F.m_nPrefsWindowed=0; _psSelectScreenVM(best); pump(300);
		CSettingsMenu::ms_bConfirmingVideo=true; CSettingsMenu::ProcessVideoConfirm(); CK(CSettingsMenu::IsConfirmingVideo());
		ShowWindow(PSGLOBAL(window),SW_MINIMIZE); pump(500); CK(IsIconic(PSGLOBAL(window)));
		CTimer::m_snTimeInMillisecondsPauseMode+=20000; CSettingsMenu::ProcessVideoConfirm(); CK(CSettingsMenu::IsConfirmingVideo()); pump(200);
		ShowWindow(PSGLOBAL(window),SW_RESTORE); SetForegroundWindow(PSGLOBAL(window)); pump(500); CSettingsMenu::ProcessVideoConfirm(); CK(CSettingsMenu::IsConfirmingVideo());
		CTimer::m_snTimeInMillisecondsPauseMode+=14000; CSettingsMenu::ProcessVideoConfirm(); CK(CSettingsMenu::IsConfirmingVideo());
		CTimer::m_snTimeInMillisecondsPauseMode+=2000; CSettingsMenu::ProcessVideoConfirm(); CK(!CSettingsMenu::IsConfirmingVideo()); pump(300); RECT r; GetClientRect(PSGLOBAL(window),&r); printf("  reverted client %ldx%ld iconic %d\n",r.right,r.bottom,IsIconic(PSGLOBAL(window))); CK(r.right>0); edges(false); }
	if(s=="mem"){ frames(2); F.m_bGameNotLoaded=false; mkShadow(); std::vector<RwRaster*> live; DWORD t0=GetTickCount(); int nf=0; const int N=argc>2?atoi(argv[2]):1500;
		for(int i=0;i<=N;i++){ for(int k=0;k<12;k++){ int z=16<<(rand()%6); RwRaster*r=RwRasterCreate(z,z,32,rwRASTERTYPETEXTURE|rwRASTERFORMAT8888|((k&1)?rwRASTERFORMATMIPMAP|rwRASTERFORMATAUTOMIPMAP:0)); CK(r!=nil); if(!r) break; RwUInt8*l=RwRasterLock(r,0,rwRASTERLOCKWRITE); if(l){ memset(l,i,((rw::Raster*)r)->stride*z); RwRasterUnlock(r);} live.push_back(r); }
			while(live.size()>800){ int n=rand()%live.size(); RwRasterDestroy(live[n]); live[n]=live.back(); live.pop_back(); }
			if(i%50==0){ RwRaster*c=RwRasterCreate(256+i%200,256,32,rwRASTERTYPECAMERATEXTURE); if(c) RwRasterDestroy(c); }
			RwCameraBeginUpdate(Scene.camera); for(int k=0;k<60;k++){ RwRaster*r=k<8?live[live.size()-1-k%live.size()]:live[rand()%live.size()]; RwIm2DVertex v[4]; float x=(k%10)*40,y=(k/10)*40; for(int q=0;q<4;q++){ RwIm2DVertexSetScreenX(&v[q],x+(q&1)*38); RwIm2DVertexSetScreenY(&v[q],y+(q>>1)*38); RwIm2DVertexSetScreenZ(&v[q],RwIm2DGetNearScreenZ()); RwIm2DVertexSetCameraZ(&v[q],1); RwIm2DVertexSetRecipCameraZ(&v[q],1); RwIm2DVertexSetU(&v[q],q&1,1); RwIm2DVertexSetV(&v[q],q>>1,1); RwIm2DVertexSetIntRGBA(&v[q],255,255,255,255);} RwRenderStateSet(rwRENDERSTATETEXTURERASTER,r); RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP,v,4); } RwRenderStateSet(rwRENDERSTATETEXTURERASTER,nil); RwCameraEndUpdate(Scene.camera);
			world(); nf++;
			if(i%(N/5)==0){ PROCESS_MEMORY_COUNTERS_EX m={}; HMODULE h=GetModuleHandleA("kernel32"); auto f=(BOOL(WINAPI*)(HANDLE,PROCESS_MEMORY_COUNTERS*,DWORD))GetProcAddress(h,"K32GetProcessMemoryInfo"); if(f) f(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof(m)); printf("  frame %d: %u MB private, %u ms per frame",i,(unsigned)(m.PrivateUsage>>20),(unsigned)((GetTickCount()-t0)/nf)); t0=GetTickCount(); nf=0;
#ifdef RW_D3D12
				::GpuDevice*g=DV()->context; int tp=0,bp=0; for(auto*p=g->texturePages;p;p=p->next)tp++; for(auto*p=g->bufferPages;p;p=p->next)bp++; UINT frag=0; for(auto*p=g->texturePages;p;p=p->next)frag+=p->free.num; printf(", texture pages %d (%u gaps), buffer pages %d, upload pages %u, allocators %u, waiting to be freed %u, pipelines %u, sampler tables %u, table uses %u, srv free %u of %u",tp,frag,bp,g->uploadPages.num,g->allocators.num,g->dead.num,g->numPipelines,g->samplerTables.num,g->tableUses.num,g->textureViews.free.num,g->textureViews.heaps.num*256);
#endif
				printf("\n"); fflush(stdout); } }
		for(auto r:live) RwRasterDestroy(r); world(); }
	if(s=="scene"){ frames(2); F.m_bGameNotLoaded=false; if(!Scene.world){ RwBBox b={{-500,-500,-500},{500,500,500}}; Scene.world=RpWorldCreate(&b); } if(!((rw::Camera*)Scene.camera)->world) RpWorldAddCamera(Scene.world,Scene.camera); CustomPipes::CustomPipeInit(); scene("a"); if(argc<3){ F.m_nPrefsMSAALevel=F.m_nDisplayMSAALevel=2; _psSelectScreenVM(F.m_nPrefsVideoMode); hookDev(); scene("ms"); } }
#ifdef HDR_OUTPUT
	if(s=="motion"){ frames(2); F.m_bGameNotLoaded=false; motionTest(); }
#ifdef FSR_UPSCALING
	if(s=="fsr"){ frames(2); F.m_bGameNotLoaded=false; fsrTest(argc>2?atoi(argv[2]):1); }
#endif
#ifdef RW_D3D12
	if(s=="fx"){ frames(2); fxTest(); }
#endif
	if(s=="hdr") hdrTest(argc>2);
#endif
	if(badCalls) fails++;
	printf("%d checks, %d failed\n",checks,fails);
	printf("END bad calls %d, resets %d, changeFailed %d\n",badCalls,resets,CDisplayOptions::ms_bChangeFailed); _exit(0); }
