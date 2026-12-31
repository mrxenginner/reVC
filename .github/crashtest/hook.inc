#ifdef RW_D3D11
#define GETBB
#else
#define GETBB d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&b);
#endif
#ifdef RW_D3D11
template<class T> static T patch(void*,int,T){ return nullptr; }
#else
#include <d3d9.h>
#endif
static int bad, badCalls, failLevel, resets, failAll, creates; static IDirect3DDevice9*dev;
static void rep(const char*w,HRESULT h){ static std::map<std::string,int> n; char b[200]; sprintf(b,"%s -> %08lx",w,(unsigned long)h); if(n[b]++<2) printf("  BAD %s\n",b); badCalls++; }
#ifndef RW_D3D11
template<class T> static T patch(void*obj,int i,T f){ void**v=*(void***)obj; DWORD o; T old=(T)v[i]; if((void*)old==(void*)f) return nullptr; VirtualProtect(v+i,8,PAGE_READWRITE,&o); v[i]=(void*)f; return old; }
#endif
#define D IDirect3DDevice9*d
static void msCheck(const char*w){ IDirect3DSurface9*r=0,*z=0; dev->GetRenderTarget(0,&r); dev->GetDepthStencilSurface(&z); D3DSURFACE_DESC a={},b={}; if(r)r->GetDesc(&a); if(z)z->GetDesc(&b);
	if(r&&z){ if(a.MultiSampleType!=b.MultiSampleType){ char c[100]; sprintf(c,"%s with colour %dx and depth %dx",w,a.MultiSampleType,b.MultiSampleType); rep(c,D3DERR_INVALIDCALL);} else if(b.Width<a.Width||b.Height<a.Height){ rep("depth smaller than colour",D3DERR_INVALIDCALL);} } if(r)r->Release(); if(z)z->Release(); }
static HRESULT (WINAPI*oReset)(D,D3DPRESENT_PARAMETERS*); static HRESULT WINAPI hReset(D,D3DPRESENT_PARAMETERS*p){ resets++; { IDirect3DSurface9*b=0; GETBB int n=b?b->Release():0; if(n) rep("someone still has the back buffer",n); } D3DPRESENT_PARAMETERS q=*p; if(failLevel&&p->MultiSampleType>=failLevel){ q.MultiSampleType=(D3DMULTISAMPLE_TYPE)13; } HRESULT h=oReset(d,q.MultiSampleType!=p->MultiSampleType?&q:p); printf("  Reset %ux%u ms %d windowed %d -> %08lx\n",p->BackBufferWidth,p->BackBufferHeight,p->MultiSampleType,p->Windowed,h); if(FAILED(h)&&!failLevel) rep("Reset",h); return h; }
#define H(name,args,call) static HRESULT (WINAPI*o##name) args; static HRESULT WINAPI h##name args { HRESULT h=o##name call; if(FAILED(h)) rep(#name,h); return h; }
#define HM(name,args,call) static HRESULT (WINAPI*o##name) args; static HRESULT WINAPI h##name args { msCheck(#name); HRESULT h=o##name call; if(FAILED(h)) rep(#name,h); return h; }
H(Present,(D,const RECT*a,const RECT*b,HWND c,const RGNDATA*e),(d,a,b,c,e))
static RECT full={0,0,0,0};
H(CreateTexture,(D,UINT a,UINT b,UINT c,DWORD e,D3DFORMAT f,D3DPOOL g,IDirect3DTexture9**i,HANDLE*j),(d,a,b,c,e,f,g,i,j))
H(CreateRT,(D,UINT a,UINT b,D3DFORMAT c,D3DMULTISAMPLE_TYPE e,DWORD f,BOOL g,IDirect3DSurface9**i,HANDLE*j),(d,a,b,c,e,f,g,i,j))
H(CreateDS,(D,UINT a,UINT b,D3DFORMAT c,D3DMULTISAMPLE_TYPE e,DWORD f,BOOL g,IDirect3DSurface9**i,HANDLE*j),(d,a,b,c,e,f,g,i,j))
H(GetRTData,(D,IDirect3DSurface9*a,IDirect3DSurface9*b),(d,a,b))
H(SetRT,(D,DWORD a,IDirect3DSurface9*b),(d,a,b))
H(SetDS,(D,IDirect3DSurface9*b),(d,b))
H(BeginScene,(D),(d))
H(EndScene,(D),(d))
HM(Clear,(D,DWORD a,const D3DRECT*b,DWORD c,D3DCOLOR e,float f,DWORD g),(d,a,b,c,e,f,g))
HM(DrawP,(D,D3DPRIMITIVETYPE a,UINT b,UINT c),(d,a,b,c))
HM(DrawIP,(D,D3DPRIMITIVETYPE a,INT b,UINT c,UINT e,UINT f,UINT g),(d,a,b,c,e,f,g))
static HRESULT (WINAPI*oStretch)(D,IDirect3DSurface9*,const RECT*,IDirect3DSurface9*,const RECT*,D3DTEXTUREFILTERTYPE); static HRESULT WINAPI hStretch(D,IDirect3DSurface9*s,const RECT*a,IDirect3DSurface9*t,const RECT*b,D3DTEXTUREFILTERTYPE f){ D3DSURFACE_DESC x,y; s->GetDesc(&x); t->GetDesc(&y); if(!a||!b){ HRESULT h=oStretch(d,s,a,t,b,f); if(FAILED(h)) rep("StretchRect whole",h); return h; } static std::map<std::string,int> n; char c[200]; sprintf(c,"StretchRect %ux%u fmt %d ms %d -> %ux%u fmt %d rect %ld,%ld,%ld,%ld",x.Width,x.Height,x.Format,x.MultiSampleType,y.Width,y.Height,y.Format,a->left,a->top,a->right,a->bottom); if(!n[c]++) printf("  %s\n",c);
	if((UINT)b->right>y.Width||(UINT)b->bottom>y.Height) rep("StretchRect outside",0); HRESULT h=oStretch(d,s,a,t,b,f); if(FAILED(h)) rep(c,h); return h; }
#undef D
static void hookDev(){ dev=rw::d3d::d3ddevice; if(!dev)return;
#define P(n,i) if(auto o=patch(dev,i,h##n)) o##n=o
	P(Reset,16);P(Present,17);P(CreateTexture,23);P(CreateRT,28);P(CreateDS,29);P(GetRTData,32);P(Stretch,34);P(SetRT,37);P(SetDS,39);P(BeginScene,41);P(EndScene,42);P(Clear,43);P(DrawP,81);P(DrawIP,82); }

// pretend to be another card: bit n = level n works; colour and depth can differ. failCreate: device can't be made with ms although the check says yes
static int maskC,maskZ,failCreate;
static HRESULT (WINAPI*oCheck)(IDirect3D9*,UINT,D3DDEVTYPE,D3DFORMAT,BOOL,D3DMULTISAMPLE_TYPE,DWORD*);
static HRESULT WINAPI hCheck(IDirect3D9*o,UINT a,D3DDEVTYPE t,D3DFORMAT f,BOOL w,D3DMULTISAMPLE_TYPE m,DWORD*q){ if(maskC&&m>1){ int k=f==D3DFMT_D24S8?maskZ:maskC; return k>>m&1?D3D_OK:D3DERR_NOTAVAILABLE; } return oCheck(o,a,t,f,w,m,q); }
static HRESULT (WINAPI*oCreate)(IDirect3D9*,UINT,D3DDEVTYPE,HWND,DWORD,D3DPRESENT_PARAMETERS*,IDirect3DDevice9**);
static HRESULT WINAPI hCreate(IDirect3D9*o,UINT a,D3DDEVTYPE t,HWND w,DWORD fl,D3DPRESENT_PARAMETERS*p,IDirect3DDevice9**d){ HRESULT h=(failCreate&&p->MultiSampleType)?E_OUTOFMEMORY:oCreate(o,a,t,w,fl,p,d); printf("  CreateDevice %ux%u ms %d windowed %d -> %08lx\n",p->BackBufferWidth,p->BackBufferHeight,p->MultiSampleType,p->Windowed,h); return h; }
static void hookD3D(){ if(auto o=patch(rw::d3d::d3d9Globals.d3d9,11,hCheck)) oCheck=o; if(auto o=patch(rw::d3d::d3d9Globals.d3d9,16,hCreate)) oCreate=o; }
