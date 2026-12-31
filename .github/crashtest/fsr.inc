#ifdef FSR_UPSCALING
#include "fsr.h"
typedef std::vector<uint8> Pic; typedef std::vector<float> FPic;
static float gt,gc; // time of objects and camera
static void flipJitter(){ CMotionVectors::ms_afJitter[0]*=-1; CMotionVectors::ms_afJitter[1]*=-1; }
static void noMotion(){ auto dv=rw::d3d::d3ddevice; IDirect3DTexture9*t=rw::d3d::getMotionTexture(); if(!t) return; IDirect3DSurface9*s; t->GetSurfaceLevel(0,&s); float c[4]={0,0,0,0}; dv->context->ClearRenderTargetView(s->rtv,c); s->Release(); }
static void addTo(FPic&f,const Pic&p,float w){ if(f.size()!=p.size()) f.assign(p.size(),0); for(size_t i=0;i<p.size();i++) f[i]+=powf(p[i]/255.f,2.2f)*w; }
// many frames with all pixels, each moved a bit. This is what upscalers should come close to
static FPic truth(float t,float c){ int8 sc=CRenderScale::ms_nScale,up=CRenderScale::ms_nUpscaling; CRenderScale::ms_nScale=CRenderScale::SCALE_100; CRenderScale::ms_nUpscaling=0; bool j=CMotionVectors::ms_bJitter; CMotionVectors::ms_bJitter=true; FPic f; for(int i=0;i<16;i++){ mframe(t,c,false); addTo(f,pic2,1/16.f); } for(auto&x:f) x=powf(x,1/2.2f)*255; CMotionVectors::ms_bJitter=j; CRenderScale::ms_nScale=sc; CRenderScale::ms_nUpscaling=up; return f; }
static double psnr(const FPic&a,const Pic&b){ if(a.size()!=b.size()) return 0; double e=0; size_t n=0; for(size_t i=0;i<a.size();i++) if((i&3)!=3){ double d=a[i]-b[i]; e+=d*d; n++; } return 10*log10(255*255/(e/n+1e-9)); }
static double still(int up,int sc,int n=1,const char*sh=nil){ CRenderScale::ms_nUpscaling=up; CRenderScale::ms_nScale=sc; FPic tr=truth(3,3); mframe(200,3,false); for(int i=0;i<n;i++) mframe(3,3,false,nil); if(sh) shot(sh); return psnr(tr,pic2); }
static double moving(int up,int sc,int n,void(*h)()=nil,const char*sh=nil){ FPic tr=truth(3+n*.25f,3+n*.2f); CRenderScale::ms_nUpscaling=up; CRenderScale::ms_nScale=sc; preUp=h; mframe(200,3,false); for(int i=1;i<=n;i++) mframe(3+i*.25f,3+i*.2f,false); preUp=nil; if(sh) shot(sh); return psnr(tr,pic2); }
// how far the picture is away from the right one, in pixels
static void shift(const FPic&t,const Pic&p,double*o){ int W=RwRasterGetWidth(RwCameraGetRaster(Scene.camera)),H=RwRasterGetHeight(RwCameraGetRaster(Scene.camera)); double xx=0,yy=0,xy=0,xd=0,yd=0; for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){ size_t i=(y*W+x)*4+1; double gx=(t[i+4]-t[i-4])/2,gy=(t[i+W*4]-t[i-W*4])/2,d=p[i]-t[i]; if(fabs(gx)+fabs(gy)>40) continue; xx+=gx*gx; yy+=gy*gy; xy+=gx*gy; xd-=gx*d; yd-=gy*d; } double q=xx*yy-xy*xy; o[0]=(xd*yy-yd*xy)/q; o[1]=(yd*xx-xd*xy)/q; }
static int msgs; static size_t memKB(){ PROCESS_MEMORY_COUNTERS p; GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof p); return p.PagefileUsage/1024; }
static void quad(float x,float y,int s,RwRGBA c){ RwIm2DVertex q[4]; for(int j=0;j<4;j++){ RwIm2DVertexSetScreenX(&q[j],x+(j&1?s:0)); RwIm2DVertexSetScreenY(&q[j],y+(j>>1?s:0)); RwIm2DVertexSetScreenZ(&q[j],RwIm2DGetNearScreenZ()); RwIm2DVertexSetCameraZ(&q[j],1); RwIm2DVertexSetRecipCameraZ(&q[j],1); RwIm2DVertexSetIntRGBA(&q[j],c.red,c.green,c.blue,c.alpha);} RwRenderStateSet(rwRENDERSTATETEXTURERASTER,nil); RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP,q,4); }
static void hud(){ RwRGBA c={10,200,30,255}; quad(400,300,50,c); mo[0].a->render(); }
static int lightX; static bool mark; static void light(){ if(mark) CRenderScale::BeforeLights(); RwRGBA c={255,250,240,255}; DefinedState(); quad(lightX,350,40,c); DefinedState(); }
static bool pix(int x,int y,int r,int g,int b){ int W=RwRasterGetWidth(RwCameraGetRaster(Scene.camera)); uint8*p=&pic2[(y*W+x)*4]; return abs(p[2]-r)<4&&abs(p[1]-g)<4&&abs(p[0]-b)<4; }
#define FSR3 CRenderScale::UPSCALING_FSR3
void DoFade(void);
static void gameFrame(int i){ int8 u=CRenderScale::ms_nUpscaling; mframe(i%7,i%5,false); RwRGBA c={0,0,0,255}; if(!CPostFX::pBackBuffer) CPostFX::Open(Scene.camera); RwCameraBeginUpdate(Scene.camera); CPostFX::GetBackBuffer(Scene.camera); CMBlur::MotionBlurRender(Scene.camera,40,40,40,60,MOTION_BLUR_LIGHT_SCENE,0); CPostProcessing::Render(Scene.camera); CHDR::Render(Scene.camera); DoFade(); RwCameraEndUpdate(Scene.camera); RwCameraShowRaster(Scene.camera,PSGLOBAL(window),0); dbg("game"); }
static void fxTest(){ motionScene(); setvbuf(stdout,0,_IONBF,0); F.m_bGameNotLoaded=false; CMotionVectors::ms_nView=0;
	int modes[][3]={{4,1,0},{2,1,0},{2,2,0},{4,2,0},{4,1,2}}; for(auto&m:modes){ if(getenv("FXMODE")&&atoi(getenv("FXMODE"))!=&m-modes) continue; CRenderScale::ms_nScale=m[0]; CRenderScale::ms_nUpscaling=m[1]; if(F.m_nPrefsMSAALevel!=m[2]){ F.m_nPrefsMSAALevel=F.m_nDisplayMSAALevel=m[2]; _psSelectScreenVM(F.m_nPrefsVideoMode); hookDev(); } printf("mode %d %d %d\n",m[0],m[1],m[2]); for(int i=0;i<4;i++) gameFrame(i);
		for(int pg=0;pg<MENUPAGES;pg++) for(int r=0;r<NUM_MENUROWS;r++){ int a=aScreens[pg].m_aEntries[r].m_Action; if(a==MENUACTION_NOTHING) break; if(a!=MENUACTION_BRIGHTNESS&&a!=MENUACTION_CFO_SLIDER) continue; const char*n=aScreens[pg].m_aEntries[r].m_EntryName; F.m_bMenuActive=true; F.SwitchToNewScreen(pg); frames(2); F.m_nMenuFadeAlpha=255; F.m_nCurrOption=r; printf("  %s\n",n); for(int k=0;k<8;k++){ F.CheckSliderMovement(k<6?1:-1); F.m_nCurrOption=r; frame(); } F.m_bMenuActive=false; for(int i=0;i<5;i++) gameFrame(i); CK(rw::d3d::d3ddevice->TestCooperativeLevel()==0); }
		puts(""); CMenuManager&q=F; } }
static void fsrTest(int part){ bool nodll=part==0; motionScene(); setvbuf(stdout,0,_IONBF,0);
	CMotionVectors::ms_nView=0; CRenderScale::ms_nScale=CRenderScale::SCALE_100; CRenderScale::ms_nUpscaling=1; mframe(1,1); Pic off=pic2;
	printf("  available: 3.1 %d, 4 %d\n",CFSR::IsAvailable(0),CFSR::IsAvailable(1));
	CCFOSelect*sel=nil; for(int i=0;i<MENUPAGES;i++) for(int j=0;j<NUM_MENUROWS;j++){ auto&e=aScreens[i].m_aEntries[j]; if(e.m_Action==MENUACTION_CFO_SELECT&&e.m_CFO->value==&CRenderScale::ms_nUpscaling) sel=e.m_CFOSelect; } CK(sel!=nil&&sel->numRightTexts==4);
	if(part==11){ HMODULE h=GetModuleHandleA("amd_fidelityfx_loader_dx12.dll"); auto I=[&](const char*n){ return (int*)GetProcAddress(h,n); }; int&up=*I("mUp"),&mask=*I("mMask"),&alive=*I("mAlive"),&cr=*I("mCreated"),&fail=*I("mFail"),&id=*I("mId"),&fl=*I("mFlags");
		CK(CFSR::IsAvailable(0)&&CFSR::IsAvailable(1)); sel->displayedValue=1; int w[]={2,3,0,1}; for(int v:w){ sel->ChangeDisplayedValue(1); CK(sel->displayedValue==v); }
		CRenderScale::ms_nScale=2; CRenderScale::ms_nUpscaling=3; preUp=[]{ CRenderScale::BeforeLights(); }; for(int i=0;i<10;i++) mframe(i,i); CK(id==101); CK(up==10&&mask==0&&cr==1&&alive==1); CK(CFSR::ms_pOpaque==nil&&CFSR::ms_pReactive==nil);
		CRenderScale::ms_nUpscaling=2; for(int i=0;i<10;i++) mframe(i,i); CK(id==102&&up==20&&mask==10&&cr==2&&alive==1);
		// errors: FSR 1 instead, and not tried again and again
		CRenderScale::ms_nUpscaling=1; mframe(1,1); Pic f1=pic2; CK(alive==0); fail=1; CRenderScale::ms_nUpscaling=3; mframe(1,1); mframe(1,1); CK(alive==0); CK(pic2==f1); CK(CRenderScale::GetNumJitterPhases()==0); fail=0; mframe(1,1); CK(cr==2); CRenderScale::ms_nUpscaling=2; mframe(1,1); CK(cr==3&&alive==1); fail=2; mframe(1,1); mframe(1,1); CK(pic2==f1); fail=0; mframe(1,1); CK(pic2==f1); CRenderScale::ms_nScale=3; int u=up; mframe(1,1); CK(alive==1&&up==u+1); CRenderScale::ms_nUpscaling=1; mframe(1,1); CK(alive==0); preUp=nil; CRenderScale::ms_nScale=4; mframe(1,1); CK(pic2==off); return; }
#ifdef HDR_OUTPUT
	if(part==10){ force(true); setHdr(true,0); CK(DV()->hdr); CRenderScale::ms_nScale=2; preUp=[]{ quad(100,350,40,{255,255,255,255}); quad(100.f,350.f,140.f,390.f,255,255,255,255,rwBLENDSRCALPHA,rwBLENDONE); quad(100.f,350.f,140.f,390.f,255,255,255,255,rwBLENDSRCALPHA,rwBLENDONE); DefinedState(); }; Px r[2]; for(int u=1;u<3;u++){ CRenderScale::ms_nUpscaling=u; mframe(200,3,false); for(int i=0;i<30;i++){ force(true); mframe(3,3,false); if(u==2) CK(CFSR::ms_bHDR); } r[u-1]=at2(120,370); Px g=at2(20,740); printf("  HDR %d: light %.3f %.3f %.3f, background %.3f %.3f %.3f\n",u,r[u-1].r,r[u-1].g,r[u-1].b,g.r,g.g,g.b); dumpf(u==1?"f1":"f3"); } printf("  active %d\n",rw::d3d::isHDRActive()); CK(CFSR::ms_pContext!=nil); CK(r[1].r>1.5f&&fabs(r[0].r-r[1].r)<r[0].r*.05f); { for(int i=0;i<2;i++) mframe(3,3,false); CK(!CFSR::ms_bHDR); force(true); mframe(3,3,false); CK(CFSR::ms_bHDR); } setHdr(false,0); mframe(3,3,false); mframe(3,3,false); CK(CFSR::ms_pContext!=nil); preUp=nil; return; }
#endif
	if(part==12){ CRenderScale::ms_nScale=0; CRenderScale::ms_nUpscaling=3; int pg=-1,rw=-1; for(int i=0;i<MENUPAGES;i++) for(int j=0;j<NUM_MENUROWS;j++) if(aScreens[i].m_aEntries[j].m_Action==MENUACTION_CFO_SELECT&&aScreens[i].m_aEntries[j].m_CFOSelect==sel){ pg=i; rw=j; } sel->displayedValue=3; F.SwitchToNewScreen(pg); frames(3); F.m_nMenuFadeAlpha=255; F.m_nCurrOption=rw; frames(3); shot("menu"); for(int i=0;i<3;i++) mframe(3,3,false); for(int m=0;m<2;m++){ mframe(4,4,false); } CK(CFSR::ms_pContext!=nil); return; }
	if(nodll){ CK(!CFSR::IsAvailable(0)); CK(!CFSR::IsAvailable(1)); sel->displayedValue=0; sel->ChangeDisplayedValue(1); CK(sel->displayedValue==1); sel->ChangeDisplayedValue(1); CK(sel->displayedValue==0); sel->ChangeDisplayedValue(-1); CK(sel->displayedValue==1); sel->displayedValue=3; CK(sel->GetUsedValue(3)==1); sel->ChangeDisplayedValue(1); CK(sel->displayedValue==0);
		CRenderScale::ms_nScale=0; CRenderScale::ms_nUpscaling=1; mframe(1,1); Pic a=pic2; CRenderScale::ms_nUpscaling=3; mframe(1,1); CK(a==pic2); CRenderScale::ms_nScale=4; mframe(1,1); CK(pic2==off); return; }
	CK(CFSR::IsAvailable(0)); CK(!CFSR::IsAvailable(1)); 
	{ sel->displayedValue=1; sel->ChangeDisplayedValue(1); CK(sel->displayedValue==2); sel->ChangeDisplayedValue(1); CK(sel->displayedValue==0); sel->ChangeDisplayedValue(-1); CK(sel->displayedValue==2); sel->displayedValue=3; CK(sel->GetUsedValue(3)==2); sel->ChangeDisplayedValue(-1); CK(sel->displayedValue==1); }
	if(part==8||part==9){ CRenderScale::ms_nScale=2; float sp[]={.1f,.03f,.01f,0}; double last=-9; for(int q=0;q<4;q++){ float v=sp[q]; int n=20; float e=5; FPic tr=truth(e,e*.8f); double r[2]; for(int u=0;u<2;u++){ CRenderScale::ms_nUpscaling=u?FSR3:1; mframe(200,3,false); for(int i=n;i>=0;i--) mframe(part==8?e-v*i:e,(part==8?e-v*i:e-v*4*i)*.8f+(part==8?0:e*.0f),false); r[u]=psnr(tr,pic2); double o[2]; shift(tr,pic2,o); printf("    shift %.3f %.3f\n",o[0],o[1]); char nm[30]; sprintf(nm,"sp%d_%d_%d",part,q,u); shot(nm); } printf("  %s, speed %.2f: FSR 1 %.2f, FSR 3.1 %.2f\n",part==8?"all":"camera",v,r[0],r[1]); if(q==3) CK(r[1]>r[0]+1); } }
	if(part==13){ CRenderScale::ms_nScale=2; CRenderScale::ms_nUpscaling=FSR3; float sp[]={.1f,.03f,.01f,.003f}; for(int c=0;c<2;c++) for(float v:sp){ double x=0,y=0,mx=0; for(int i=6;i>=0;i--){ float e=5; mframe(c?e:e-v*i,(c?e-v*4*i:e-v*i)*.8f,i<4); if(i<4){ double q=check("m",.03); mx=Max(mx,q); x+=biasX/4; y+=biasY/4; } } printf("  BIAS %d speed %.3f: %.5f %.5f, max %.4f\n",c,v,x,y,mx); } }
	if(part==1){
	double b=still(0,0,1,"fsr_bil"),f=still(1,0,1,"fsr_1"),t=still(FSR3,0,48,"fsr_3"); printf("  50%%, still: bilinear %.2f, FSR 1 %.2f, FSR 3.1 %.2f dB\n",b,f,t); CK(t>f+1&&t>b+.3); CK(CRenderScale::ms_bDidFXAA);
	{ double l=1e9,h=0; FPic tr=truth(3,3); mframe(200,3,false); for(int i=0;i<48;i++) mframe(3,3,false); Pic p=pic2; double worst=1e9; for(int i=0;i<32;i++){ mframe(3,3,false); FPic q(p.begin(),p.end()); worst=Min(worst,psnr(q,pic2)); } printf("  picture that stands still changes: %.2f dB\n",worst); CK(worst>28); }
	for(int k=0;k<4;k++){ static void (*fn[])()={[]{ CMotionVectors::ms_afJitter[0]*=-1; },[]{ CMotionVectors::ms_afJitter[1]*=-1; },[]{ CMotionVectors::ms_afJitter[0]=CMotionVectors::ms_afJitter[1]=0; },[]{ float*j=CMotionVectors::ms_afJitter,x=j[0]; j[0]=j[1]; j[1]=x; }}; preUp=fn[k]; double x=still(FSR3,0,40); preUp=nil; printf("  wrong jitter %d: %.2f\n",k,x); CK(x<t); }
	{ preUp=flipJitter; double x=still(FSR3,0,48,"fsr_flip"); preUp=nil; printf("  with wrong jitter %.2f\n",x); CK(x<t-1); }
	}
	if(part==2){
	for(int sc:{1,2,3,4}){ double x=still(FSR3,sc,40),y=still(1,sc); printf("  scale %d: FSR 1 %.2f, FSR 3.1 %.2f\n",sc,y,x); CK(x>y); }
	}
	if(part==3){
	double mb=moving(0,0,24),mf=moving(1,0,24,nil,"fsr_m1"),mt=moving(FSR3,0,24,nil,"fsr_m3"),mn=moving(FSR3,0,24,noMotion,"fsr_mn"); printf("  50%%, moving: bilinear %.2f, FSR 1 %.2f, FSR 3.1 %.2f, without vectors %.2f\n",mb,mf,mt,mn); CK(mt>mf-.3); CK(mt>mn+1);
	}
	if(part==4){
	// What's drawn after it has all pixels, and nothing of the state is lost
	CRenderScale::ms_nUpscaling=FSR3; CRenderScale::ms_nScale=0; postUp=hud; mframe(1,1); mframe(1,1); CK(pix(400,300,10,200,30)&&pix(449,349,10,200,30)&&!pix(399,300,10,200,30)&&!pix(450,349,10,200,30)); shot("fsr_hud"); postUp=nil;
	// lights without motion vectors
	for(int m=0;m<2;m++){ mark=m; preUp=light; mframe(200,3,false); for(int i=0;i<20;i++){ lightX=100+i*20; mframe(3,3,false); } Pic p=pic2; preUp=nil; int W=1024; int ghost=0; mframe(200,3,false); for(int i=0;i<20;i++) mframe(3,3,false); for(int y=352;y<388;y++)for(int x=300;x<475;x++) ghost+=abs((int)p[(y*W+x)*4+1]-(int)pic2[(y*W+x)*4+1]); printf("  trail of a light, mask %d: %.2f\n",m,ghost/(36.*175)); static int g0; if(m) CK(ghost<=g0*1.05); g0=ghost; }
	}
	if(part==5){
	// back to how it was
	CRenderScale::ms_nScale=4; CRenderScale::ms_nUpscaling=1; mframe(1,1); mframe(1,1); CK(pic2==off); CK(CFSR::ms_pContext==nil&&CFSR::ms_pOutput==nil);
	{ size_t a=0; for(int i=0;i<36;i++){ CRenderScale::ms_nUpscaling=i%2?FSR3:1; CRenderScale::ms_nScale=i%5; mframe(1,1,false); mframe(1,2,false); if(i==11) a=memKB(); } size_t e=memKB(); printf("  memory after switching %d -> %d KB\n",(int)a,(int)e); CK((int)(e-a)<40000); }
	}
	if(part==6){
	CRenderScale::ms_nUpscaling=FSR3; CRenderScale::ms_nScale=2; { for(int i=0;i<30;i++) mframe(i%7,i%5,false); size_t a=memKB(); for(int i=0;i<150;i++) mframe(i%7,i%5,false); size_t e=memKB(); printf("  memory while running %d -> %d KB\n",(int)a,(int)e); CK((int)(e-a)<4000); }
	}
	if(part==7){ CRenderScale::ms_nUpscaling=FSR3; CRenderScale::ms_nScale=2;
	{ RECT r; SetWindowPos(PSGLOBAL(window),0,0,0,900,700,SWP_NOZORDER); MSG m; while(PeekMessage(&m,0,0,0,PM_REMOVE)) DispatchMessage(&m); mframe(1,1); mframe(2,2); printf("  size %d %d\n",CFSR::ms_nScreenWidth,CFSR::ms_nScreenHeight); CK(CFSR::ms_pContext!=nil&&CFSR::ms_nScreenWidth<900); double x=moving(FSR3,2,16),y=moving(1,2,16); printf("  other size: FSR 1 %.2f, FSR 3.1 %.2f\n",y,x); CK(x>y-1); }
	F.m_nPrefsMSAALevel=F.m_nDisplayMSAALevel=2; _psSelectScreenVM(F.m_nPrefsVideoMode); hookDev(); { FPic tr; CRenderScale::ms_nUpscaling=FSR3; CRenderScale::ms_nScale=2; for(int i=0;i<30;i++) mframe(3,3,false); Pic p=pic2; CK(CFSR::ms_pContext!=nil); F.m_nPrefsMSAALevel=F.m_nDisplayMSAALevel=0; _psSelectScreenVM(F.m_nPrefsVideoMode); hookDev(); tr=truth(3,3); double x=psnr(tr,p); mframe(200,3,false); for(int i=0;i<30;i++) mframe(3,3,false); double y=psnr(tr,pic2); printf("  with MSAA on %.2f, off %.2f\n",x,y); CK(fabs(x-y)<1.5); }
	CRenderScale::ms_nScale=5; mframe(1,1); CK(CFSR::ms_pContext==nil); CRenderScale::ms_nScale=2; mframe(1,1); CPostFX::Close(); mframe(1,1); CK(CFSR::ms_pContext!=nil);
	}
}
#endif
