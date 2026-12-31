#include <d3d11_1.h>
#ifdef RW_D3D12
#include "d3d12gpu.h"
#endif
#include "hdr.h"
static float half2f(WORD h){ int e=h>>10&31; float m=h&1023; float v=e?ldexpf(1024+m,e-25):ldexpf(m,-24); return h&0x8000?-v:v; }
struct Px{ float r,g,b,a; };
static IDirect3DDevice9*DV(){ return rw::d3d::d3ddevice; }
static std::vector<BYTE> readTex(GpuTexture*t,UINT&w,UINT&h,DXGI_FORMAT&f){ D3D11_TEXTURE2D_DESC d; t->GetDesc(&d); w=d.Width;h=d.Height;f=d.Format; d.Usage=D3D11_USAGE_STAGING; d.BindFlags=0; d.CPUAccessFlags=D3D11_CPU_ACCESS_READ; d.MiscFlags=0; GpuTexture*s=0; DV()->device->CreateTexture2D(&d,0,&s); DV()->context->CopyResource(s,t); D3D11_MAPPED_SUBRESOURCE m; DV()->context->Map(s,0,D3D11_MAP_READ,0,&m); int bp=f==DXGI_FORMAT_R16G16B16A16_FLOAT?8:4; std::vector<BYTE> v(w*h*bp); for(UINT y=0;y<h;y++) memcpy(&v[y*w*bp],(BYTE*)m.pData+y*m.RowPitch,w*bp); DV()->context->Unmap(s,0); s->Release(); return v; }
// the frame buffer
static Px at2(int x,int y){ IDirect3DSurface9*s=DV()->backBuffer; if(s->desc.MultiSampleType){ DV()->getResolved(s); DV()->context->ResolveSubresource(DV()->resolved->resource,0,s->resource,0,(DXGI_FORMAT)s->format); s=DV()->resolved; } UINT w,h; DXGI_FORMAT f; auto v=readTex(s->resource,w,h,f); Px p={-1,-1,-1,-1}; if(f!=DXGI_FORMAT_R16G16B16A16_FLOAT) return p; WORD*q=(WORD*)&v[(y*w+x)*8]; p={half2f(q[0]),half2f(q[1]),half2f(q[2]),half2f(q[3])}; return p; }
static void dumpf(const char*n){ IDirect3DSurface9*s=DV()->backBuffer; if(s->desc.MultiSampleType) s=DV()->resolved; UINT w,h; DXGI_FORMAT f; auto v=readTex(s->resource,w,h,f); char b[99]; sprintf(b,"hdr_%s_%ux%u.f16",n,w,h); FILE*o=fopen(b,"wb"); fwrite(&v[0],1,v.size(),o); fclose(o); }
static void quad(float x0,float y0,float x1,float y1,int r,int g,int b,int a,int src,int dst){ RwIm2DVertex v[4]; float X[4]={x0,x1,x0,x1},Y[4]={y0,y0,y1,y1}; for(int i=0;i<4;i++){ RwIm2DVertexSetScreenX(&v[i],X[i]); RwIm2DVertexSetScreenY(&v[i],Y[i]); RwIm2DVertexSetScreenZ(&v[i],RwIm2DGetNearScreenZ()); RwIm2DVertexSetCameraZ(&v[i],1); RwIm2DVertexSetRecipCameraZ(&v[i],1); RwIm2DVertexSetIntRGBA(&v[i],r,g,b,a);} RwRenderStateSet(rwRENDERSTATETEXTURERASTER,nil); RwRenderStateSet(rwRENDERSTATEFOGENABLE,(void*)FALSE); RwRenderStateSet(rwRENDERSTATECULLMODE,(void*)rwCULLMODECULLNONE); RwRenderStateSet(rwRENDERSTATEZTESTENABLE,(void*)FALSE); RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,(void*)TRUE); RwRenderStateSet(rwRENDERSTATESRCBLEND,(void*)src); RwRenderStateSet(rwRENDERSTATEDESTBLEND,(void*)dst); RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP,v,4); DefinedState(); }
static double pq(double n){ double y=pow(n/10000,0.1593017578125); return pow((0.8359375+18.8515625*y)/(1+18.6875*y),78.84375); }
#define NEAR_(a,b,e) do{ double A=a,B=b; checks++; if(!(fabs(A-B)<=e)){ fails++; printf("  FAIL line %d: %s = %f, not %f\n",__LINE__,#a,A,B);} }while(0)
static double comp(double c,double P){ double R=P-1<.001?.001:P-1; return c<=1?c:1+R*(1-exp((1-c)/R)); }
// a grey wall, light on it, neon
static void picture(){ RwRGBA c={0,0,0,255}; RwCameraClear(Scene.camera,&c,rwCAMERACLEARIMAGE|rwCAMERACLEARZ); quad(0,0,1024,768,100,100,100,255,rwBLENDSRCALPHA,rwBLENDINVSRCALPHA); for(int i=0;i<3;i++) quad(100,100,300,300,153,153,153,255,rwBLENDSRCALPHA,rwBLENDONE); for(int i=0;i<4;i++) quad(400,100,600,300,204,20,102,255,rwBLENDONE,rwBLENDONE); }
static void present(){ RwCameraShowRaster(Scene.camera,PSGLOBAL(window),0); }
static void force(bool on){ rw::d3d::isHDRAvailable(nil); DV()->monitorHDR=on; DV()->monitorPeak=on?800:0; }
static int hdrRow(){ for(int i=0;i<NUM_MENUROWS;i++) if(!strcmp(aScreens[MENUPAGE_DISPLAY_SETTINGS].m_aEntries[i].m_EntryName,"FEM_HDR")) return i; return -1; }
static void setHdr(bool on,int ms){ CHDR::ms_bEnabled=CHDR::ms_bDisplayEnabled=on; F.m_nPrefsMSAALevel=F.m_nDisplayMSAALevel=ms; _psSelectScreenVM(F.m_nPrefsVideoMode); hookDev(); force(on); }
static void menuShot(const char*n,int screen,int row){ F.m_nCurrScreen=screen; F.m_nCurrOption=row; F.m_nMenuFadeAlpha=255; frames(4); F.m_nCurrOption=row; frame(); at2(0,0); dumpf(n); }
static void hdrTest(bool real){
	auto&D9=rw::d3d::d3d9Globals; frames(2); bool dis=false; int row=hdrRow(); CK(row>=0); printf("  real: available %d\n",rw::d3d::isHDRAvailable(nil)); CHDR::Draw(&dis,false); CK(dis); CHDR::Change(FEOPTION_ACTION_RIGHT); CK(!CHDR::IsPending());
	float pk; force(true); CK(rw::d3d::isHDRAvailable(&pk)&&pk==800); dis=false; CHDR::Draw(&dis,false); CK(!dis);
	// menu: apply, and time runs out
	F.SwitchToNewScreen(MENUPAGE_DISPLAY_SETTINGS); frames(2); CK(F.m_nCurrScreen==MENUPAGE_DISPLAY_SETTINGS); CK(CSettingsMenu::IsStagedOption(MENUPAGE_DISPLAY_SETTINGS,row)); CK(!CSettingsMenu::HasPendingChanges());
	CHDR::Change(FEOPTION_ACTION_RIGHT); CK(CSettingsMenu::HasPendingChanges()); CK(!DV()->hdr); int r0=resets; CSettingsMenu::Apply();  CK(CHDR::ms_bEnabled&&DV()->hdr); CK(CSettingsMenu::IsConfirmingVideo()); CK(DV()->backBuffer->format==DXGI_FORMAT_R16G16B16A16_FLOAT); frames(3); printf("  swap chain hdr %d, available %d\n",DV()->swapHDR,rw::d3d::isHDRAvailable(nil));
	CTimer::m_snTimeInMillisecondsPauseMode+=16000; CSettingsMenu::ProcessVideoConfirm(); CK(!CSettingsMenu::IsConfirmingVideo()); CK(!CHDR::ms_bEnabled&&!DV()->hdr&&!CHDR::ms_bDisplayEnabled); frames(2); CK(!DV()->swapHDR);
	// apply, revert button, reset, discard
	force(true); CHDR::Change(FEOPTION_ACTION_LEFT); CSettingsMenu::Apply(); CSettingsMenu::ms_bConfirmingVideo=false; CK(DV()->hdr); CHDR::ms_fGameBrightness=300; CHDR::ms_nPeak=4; CSettingsMenu::Revert(); CK(!DV()->hdr); CK(CHDR::ms_fGameBrightness==200&&CHDR::ms_nPeak==0); CSettingsMenu::ms_bConfirmingVideo=false; frames(2);
	force(true); CHDR::Change(FEOPTION_ACTION_LEFT); CSettingsMenu::DiscardPendingChanges(); CK(!CHDR::IsPending()); CHDR::Change(FEOPTION_ACTION_LEFT); CSettingsMenu::Apply(); CSettingsMenu::ms_bConfirmingVideo=false; CHDR::ms_fMenuBrightness=100; CHDR::ms_nPeak=2; CHDR::ResetPage(FEOPTION_ACTION_SELECT); CK(CHDR::ms_fMenuBrightness==200&&CHDR::ms_nPeak==0&&DV()->hdr); CHDR::ms_fMenuBrightness=100; CSettingsMenu::Reset(); CK(CHDR::ms_fMenuBrightness==200); CK(!DV()->hdr); CSettingsMenu::ms_bConfirmingVideo=false; frames(2);
	// saved
	setHdr(true,0); CHDR::ms_nPeak=5; CHDR::ms_fGameBrightness=240; F.SaveSettings(); CHDR::ms_bEnabled=false; CHDR::ms_nPeak=0; CHDR::ms_fGameBrightness=200; F.LoadSettings(); CK(CHDR::ms_bEnabled&&!CHDR::IsPending()&&CHDR::ms_nPeak==5); NEAR_(CHDR::ms_fGameBrightness,240,.01); CHDR::ms_nPeak=0; CHDR::ms_fGameBrightness=200;
	menuShot("menu",MENUPAGE_DISPLAY_SETTINGS,row); menuShot("page",MENUPAGE_HDR_SETTINGS,1); menuShot("page0",MENUPAGE_HDR_SETTINGS,0); { int32 q; CK(CHDR::GetNits(&CHDR::ms_nPeak,q)&&q==800); }
	F.m_nCurrScreen=MENUPAGE_DISPLAY_SETTINGS; force(false); menuShot("menu_no",MENUPAGE_DISPLAY_SETTINGS,row); CK(!DV()->swapHDR);
	F.m_bGameNotLoaded=false;
	for(int ms:{0,2}) for(int sc:{4,0,2,7}) for(int up:{0,1}) for(int fx:{0,1}){ if(sc==4&&up) continue; setHdr(true,ms); CK((D9.present.MultiSampleType!=0)==(ms!=0));
		CRenderScale::ms_nScale=sc; CRenderScale::ms_nUpscaling=up; CPostProcessing::ms_bFXAA=fx; CRenderScale::Begin(Scene.camera); RwCameraBeginUpdate(Scene.camera); picture(); CRenderScale::End(Scene.camera); CPostProcessing::Render(Scene.camera);
		float grey=100/255.f; Px l=at2(200,200),n=at2(500,200),w=at2(700,600); char t[50]; sprintf(t,"ms %d scale %d up %d fxaa %d",ms,sc,up,fx); int f0=fails; NEAR_(l.r,grey+1.8,.01); NEAR_(n.r,grey+3.2,.01); NEAR_(n.g,grey+80/255.,.01); NEAR_(n.b,grey+1.6,.01); NEAR_(w.r,grey,.005); CK(l.a<=1&&l.a>=0&&n.a<=1&&n.a>=0); if(fails!=f0) printf("   with %s: light %f neon %f %f %f wall %f alpha %f %f\n",t,l.r,n.r,n.g,n.b,w.r,l.a,n.a);
		if(sc==4||sc==0&&up){ CHDR::Render(Scene.camera); double P=800/200.; auto exp1=[&](double r,double g,double b,double*o){ double c[3]={pow(r,2.2),pow(g,2.2),pow(b,2.2)}; double m=c[0]>c[1]?c[0]:c[1]; if(c[2]>m)m=c[2]; for(int i=0;i<3;i++) o[i]=pow(.5*comp(c[i],P)+.5*c[i]*comp(m,P)/m,1/2.2); }; double o[3]; Px a=at2(200,200),b=at2(500,200),c=at2(700,600); exp1(l.r,l.g,l.b,o); NEAR_(a.r,o[0],.01); exp1(n.r,n.g,n.b,o); NEAR_(b.r,o[0],.01); NEAR_(b.g,o[1],.01); NEAR_(b.b,o[2],.01); NEAR_(c.r,grey,.004); CK(pow(b.r,2.2)*200<=800.5); if(ms==0&&!fx&&sc==4) printf("  light %.0f nits, neon %.0f %.0f %.0f nits, wall %.1f nits\n",pow(a.r,2.2)*200,pow(b.r,2.2)*200,pow(b.g,2.2)*200,pow(b.b,2.2)*200,pow(c.r,2.2)*200);
			quad(100,400,300,500,255,255,255,255,rwBLENDSRCALPHA,rwBLENDINVSRCALPHA); quad(100,100,200,300,0,0,0,128,rwBLENDSRCALPHA,rwBLENDINVSRCALPHA); NEAR_(at2(200,450).r,1,.002); NEAR_(at2(150,200).r,a.r*127/255,.01);
			// the signal
			RwCameraEndUpdate(Scene.camera); CHDR::SetHUDBrightness(); D3D11_TEXTURE2D_DESC d={}; d.Width=D9.present.BackBufferWidth;d.Height=D9.present.BackBufferHeight;d.MipLevels=d.ArraySize=1;d.Format=DXGI_FORMAT_R10G10B10A2_UNORM;d.SampleDesc.Count=1;d.BindFlags=D3D11_BIND_RENDER_TARGET; GpuTexture*t2=0; DV()->device->CreateTexture2D(&d,0,&t2); DV()->swapHDR=true; at2(0,0); CK(DV()->drawToSwapChain(t2)); DV()->swapHDR=false; UINT W,H; DXGI_FORMAT ff; auto v=readTex(t2,W,H,ff); t2->Release(); auto sig=[&](int x,int y,int k){ return (double)((*(DWORD*)&v[(y*W+x)*4]>>(k*10))&1023); }; NEAR_(sig(200,450,0),pq(200)*1023,1.1); NEAR_(sig(200,450,2),pq(200)*1023,1.1); NEAR_(sig(700,600,1),pq(200*pow(grey,2.2))*1023,1.6); NEAR_(sig(250,200,1),pq(200*pow(a.r,2.2))*1023,2.5);
			double L[3]={pow(b.r,2.2)*200,pow(b.g,2.2)*200,pow(b.b,2.2)*200}; NEAR_(sig(500,200,0),pq(.627404*L[0]+.329283*L[1]+.043313*L[2])*1023,2.5); NEAR_(sig(500,200,1),pq(.069097*L[0]+.91954*L[1]+.011362*L[2])*1023,2.5); NEAR_(sig(500,200,2),pq(.016391*L[0]+.088013*L[1]+.895595*L[2])*1023,2.5);
			// brighter HUD than game keeps the game's brightness
			RwCameraBeginUpdate(Scene.camera); }
		RwCameraEndUpdate(Scene.camera); present(); }
	CRenderScale::ms_nScale=4; CPostProcessing::ms_bFXAA=false; setHdr(true,0); CHDR::ms_fGameBrightness=150; CHDR::ms_fMenuBrightness=300; RwCameraBeginUpdate(Scene.camera); picture(); CHDR::Render(Scene.camera); NEAR_(pow(at2(700,600).r,2.2)*300,pow(100/255.,2.2)*150,.4); RwCameraEndUpdate(Scene.camera); CHDR::ms_fGameBrightness=CHDR::ms_fMenuBrightness=200;
	// extra passes keep light: sharpening, grain, colour, blur
	{ struct{const char*n;float*v;float x;} e[]={{"sharp",&CPostProcessing::ms_fSharpness,1},{"grain",&CPostProcessing::ms_fFilmGrain,1},{"vignette",&CPostProcessing::ms_fVignette,1},{"aberration",&CPostProcessing::ms_fChromaticAberration,1},{"contrast",&CPostProcessing::ms_fContrast,1.2f}};
	for(auto&q:e){ float o=*q.v; *q.v=q.x; RwCameraBeginUpdate(Scene.camera); picture(); CPostProcessing::Render(Scene.camera); Px l=at2(200,200),n=at2(500,300-100),w=at2(700,600); printf("  %s (%g->%g): light %.3f neon %.3f %.3f %.3f wall %.3f\n",q.n,o,q.x,l.r,n.r,n.g,n.b,w.r); CK(l.r>1.7&&l.r<2.4&&n.r>2.9&&n.r<3.8); RwCameraEndUpdate(Scene.camera); *q.v=o; }
	for(int k=0;k<6;k++){ int old=CPostFX::EffectSwitch; CPostFX::EffectSwitch=k; RwCameraBeginUpdate(Scene.camera); picture(); CMBlur::MotionBlurRender(Scene.camera,40,40,40,60,MOTION_BLUR_LIGHT_SCENE,0); Px l=at2(200,200),n=at2(500,200),w=at2(700,600); printf("  filter %d: light %.3f neon %.3f %.3f %.3f wall %.3f alpha %.3f\n",k,l.r,n.r,n.g,n.b,w.r,l.a); CK(l.r>1.2&&l.r<3&&l.a<=1); RwCameraEndUpdate(Scene.camera); CPostFX::EffectSwitch=old; } }
	// effects over the light, one after the other
	mkShadow(); for(int i=0;i<12;i++){ force(true); world(); frame(); } 
	// screenshots and textures
	setHdr(true,0); RwCameraBeginUpdate(Scene.camera); picture(); RwCameraEndUpdate(Scene.camera); { RwRaster*r=RwCameraGetRaster(Scene.camera); uint8*p=RwRasterLock(r,0,rwRASTERLOCKREAD); CK(p); uint8*q=p+200*r->stride+500*4; printf("  read back %d %d %d %d\n",q[0],q[1],q[2],q[3]); CK(q[2]==255&&q[0]==255&&abs(q[1]-180)<=1); q=p+600*r->stride+700*4; CK(q[0]==100&&q[1]==100&&q[2]==100); RwRasterUnlock(r); }
	// HDR stops while it's on, and the setting without such a screen
	force(false); frames(2); CK(!DV()->swapHDR); CK(!rw::d3d::isHDRActive()); worlds(2); edges(false); setHdr(true,2); force(false); worlds(3); edges(true); setHdr(false,0); worlds(2); edges(false);
	// everything else that's drawn
	if(!Scene.world){ RwBBox b={{-500,-500,-500},{500,500,500}}; Scene.world=RpWorldCreate(&b); } if(!((rw::Camera*)Scene.camera)->world) RpWorldAddCamera(Scene.world,Scene.camera); CustomPipes::CustomPipeInit(); setHdr(true,0); scene("a"); setHdr(true,2); scene("ms");
}
