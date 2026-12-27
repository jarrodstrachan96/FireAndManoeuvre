/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// GeneralsX @feature Jarrod Strachan 24/12/2026 A made-up scene (ground, boxes, water, smoke, fire, our own models) drawn
// through the game's graphics drivers without the game or any of its data, to check drivers and compare their pictures.
// Settings come from the environment, for example:
//   DRIVER=enhanced SIZE=1600x900 HOUR=night SMOKY=40 RT=2 NATURAL=1 DUMP=out.bmp scene_test 4

#include <array>
#include "GraphicsDriver/FamGroundTiles.h"
#include "Common/FamFrameTimes.h"
#include <thread>
#include <chrono>
// Reproduces the game's per-frame graphics flow through the real D3D8 frontend + Metal backend.
#include <SDL3/SDL.h>
#include <d3d8.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <cstring>

#include "GraphicsDriver/PostFX.h"
#include "GraphicsDriver/GraphicsDriver.h"
#include "GraphicsDriver/Common/D3D8Frontend.h"
using namespace GeneralsX::Graphics;
struct V { float x,y,z, nx,ny,nz; DWORD c; };
// (numbers of our own, as rand() differs from system to system)
static unsigned s_dice=1; static void diceFrom(unsigned n){ s_dice=n; } static int dice(){ s_dice=s_dice*1103515245u+12345u; return static_cast<int>((s_dice>>8)&0x7fffffu); }
// HOUR: the map light of an hour of the day, for everything in the scene
struct Hour { const char*n; float a[3], d[3], to[3], h, night, over; };
static const Hour kHours[]={ {"noon",{0.36f,0.38f,0.42f},{0.80f,0.76f,0.68f},{0.38f,-0.36f,0.85f},0.8f,0,0}, {"morning",{0.33f,0.35f,0.42f},{0.82f,0.67f,0.49f},{0.62f,-0.48f,0.62f},0.35f,0,0},
 {"evening",{0.31f,0.29f,0.35f},{0.84f,0.53f,0.31f},{0.72f,-0.52f,0.46f},0.17f,0.25f,0}, {"dusk",{0.27f,0.27f,0.36f},{0.52f,0.38f,0.34f},{0.62f,-0.42f,0.66f},0.0f,0.55f,0}, {"night",{0.22f,0.27f,0.40f},{0.32f,0.37f,0.49f},{-0.45f,-0.5f,0.74f},-0.3f,1,0}, {"rainy",{0.28f,0.26f,0.24f},{0.36f,0.30f,0.24f},{0.98f,0.0f,0.2f},0.17f,0.25f,1.0f}, {"storm",{0.13f,0.13f,0.17f},{0.12f,0.12f,0.18f},{0.41f,-0.41f,0.82f},-0.3f,1,1.0f}, {"rainnight",{0.15f,0.18f,0.26f},{0.15f,0.18f,0.24f},{-0.45f,-0.5f,0.74f},-0.3f,1,1.0f}, {"overcast",{0.44f,0.46f,0.5f},{0.4f,0.4f,0.4f},{0.38f,-0.36f,0.85f},0.8f,0,0.9f} };
static const Hour*hourNow(){ static const Hour*h=[]()->const Hour*{ const char*e=getenv("HOUR"); if(e) for(const Hour&k:kHours) if(!strcmp(k.n,e)) return &k; return nullptr; }(); return h; }
static DWORD hourLit(DWORD c,float nx,float ny,float nz){ const Hour*h=hourNow(); if(!h) return c; float l=sqrtf(h->to[0]*h->to[0]+h->to[1]*h->to[1]+h->to[2]*h->to[2]); float d=(nx*h->to[0]+ny*h->to[1]+nz*h->to[2])/l; if(d<0)d=0; DWORD o=c&0xff000000u; for(int i=0;i<3;i++){ int sh=16-8*i; float k=h->a[i]+h->d[i]*d; if(k>1)k=1; o|=(DWORD)(((c>>sh)&255)*k)<<sh; } return o; }
static const DWORD FVF = D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_DIFFUSE;
static void lookAt(float*m,float ex,float ey,float ez,float ax,float ay,float az){
  float f[3]={ax-ex,ay-ey,az-ez}; float l=sqrtf(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]); for(float&v:f)v/=l;
  float up[3]={0,0,1}; float r[3]={up[1]*f[2]-up[2]*f[1],up[2]*f[0]-up[0]*f[2],up[0]*f[1]-up[1]*f[0]}; l=sqrtf(r[0]*r[0]+r[1]*r[1]+r[2]*r[2]); for(float&v:r)v/=l;
  float u[3]={f[1]*r[2]-f[2]*r[1],f[2]*r[0]-f[0]*r[2],f[0]*r[1]-f[1]*r[0]}; float e[3]={ex,ey,ez};
  float t[16]={r[0],u[0],f[0],0, r[1],u[1],f[1],0, r[2],u[2],f[2],0, -(r[0]*e[0]+r[1]*e[1]+r[2]*e[2]),-(u[0]*e[0]+u[1]*e[1]+u[2]*e[2]),-(f[0]*e[0]+f[1]*e[1]+f[2]*e[2]),1}; memcpy(m,t,64); }
template<class T> static void famSize(T&L,float v){ if constexpr(requires{L.sourceRadius;}) L.sourceRadius=v; }
static float famGL[3]={1,1,1};
static unsigned famLit(unsigned c){ if(const char*e=getenv("GLIGHT")) sscanf(e,"%f,%f,%f",&famGL[0],&famGL[1],&famGL[2]); unsigned o=c&0xff000000u; for(int i=0;i<3;i++){ int sh=16-8*i; float v=((c>>sh)&255)*famGL[i]; o|=(unsigned)(v>255?255:v)<<sh; } return o; }
#include "SceneTrees.h"
#include "SceneModels.h"
int main(int argc,char**argv){
  int W=3024,H=1964; if(const char*e=getenv("SIZE")) sscanf(e,"%dx%d",&W,&H); 
  const double seconds=argc>1?atof(argv[1]):16.0;
  if(getenv("TANKS")) tankPictures();
  if(!SDL_Init(SDL_INIT_VIDEO)){printf("sdl %s\n",SDL_GetError());return 1;}
  // DRIVER=enhanced, d3d11, metal ...: which graphics driver draws (the best there is, if not said)
  const char*driver=getenv("DRIVER"); char why[256]="";
  if(driver&&!probeGraphicsDriver(driver,why,sizeof(why))){ printf("driver %s cannot run here: %s\n",driver,why); return 1; }
  if(driver) setCommandLineGraphicsDriver(driver);
  if(!preInitGraphicsDriver()){ printf("no driver starts: %s\n",getLastGraphicsDriverError()); return 1; }
  const SDL_WindowFlags dense=getActiveGraphicsDriverCaps().needsHighPixelDensity?SDL_WINDOW_HIGH_PIXEL_DENSITY:0;
  SDL_Window*win=SDL_CreateWindow("Fire & Manoeuvre scene test",dense?W/2:W,dense?H/2:H,getActiveGraphicsWindowFlags()|SDL_WINDOW_HIDDEN);
  if(!win){ printf("no window: %s\n",SDL_GetError()); return 1; }
  setSDLWindow(win);
  IDirect3D8*d3d=createDirect3D8(D3D_SDK_VERSION); if(!d3d){printf("no d3d: %s\n",getLastGraphicsDriverError());return 1;}
  printf("driver: %s\n",getActiveGraphicsDriverName());
  D3DPRESENT_PARAMETERS pp={}; pp.BackBufferWidth=W; pp.BackBufferHeight=H; pp.BackBufferFormat=D3DFMT_X8R8G8B8; pp.EnableAutoDepthStencil=TRUE; pp.AutoDepthStencilFormat=D3DFMT_D24S8; pp.Windowed=TRUE; pp.SwapEffect=D3DSWAPEFFECT_DISCARD;
  IDirect3DDevice8*dev=nullptr; if(d3d->CreateDevice(0,D3DDEVTYPE_HAL,nullptr,D3DCREATE_HARDWARE_VERTEXPROCESSING,&pp,&dev)!=D3D_OK){printf("no device\n");return 1;}
  IDirect3DTexture8*sceneTex=nullptr; dev->CreateTexture(W,H,1,D3DUSAGE_RENDERTARGET,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&sceneTex);
  IDirect3DSurface8*sceneSurf=nullptr; sceneTex->GetSurfaceLevel(0,&sceneSurf);
  IDirect3DSurface8*depthSurf=nullptr; dev->CreateDepthStencilSurface(W,H,D3DFMT_D24S8,D3DMULTISAMPLE_NONE,&depthSurf);
  IDirect3DSurface8*backBuf=nullptr; dev->GetRenderTarget(&backBuf); IDirect3DSurface8*backDepth=nullptr; dev->GetDepthStencilSurface(&backDepth);
  // terrain: 160x160 grid (51k tris) gently rolling
  const int N=160; const float S=10.f; std::vector<V> tv; std::vector<WORD> ti;
  for(int y=0;y<=N;y++)for(int x=0;x<=N;x++){ float px=(x-N/2)*S, py=(y-N/2)*S, pz=6*sinf(px*0.02f)*cosf(py*0.017f) + (getenv("BUMPS")? 9.f*sinf(px*0.05f+1)*sinf(py*0.043f)+floorf(5.f*sinf(px*0.021f)*sinf(py*0.03f))*0.625f : 0.f) - (getenv("BASIN")? 30.f*expf(-((px*px)/(220.f*220.f)+((py+300)*(py+300))/(90.f*90.f))) : 0.f); if(getenv("CLIFF")) pz+=55.f/(1.f+expf(-(py-150.f)/9.f)); DWORD gc=0xff7a6e58; if(getenv("GRASSY")){ float n=0.5f+0.5f*sinf(px*0.031f+2*sinf(py*0.023f))*cosf(py*0.027f+px*0.011f), m=0.85f+0.3f*((dice()&255)/255.f); int R=(int)((52+n*34)*m),G=(int)((62+n*10)*m),B=(int)((34+n*18)*m); gc=0xff000000u|(R<<16)|(G<<8)|B; if(const Hour*h=hourNow()) gc=hourLit(gc,0,0,1); } tv.push_back({px,py,pz,0,0,1,gc}); }
  std::vector<std::vector<WORD>> chunks; // index buffers limited to 16-bit: split terrain into 4 vertex buffers by rows
  IDirect3DVertexBuffer8*tvb=nullptr; dev->CreateVertexBuffer(tv.size()*sizeof(V),D3DUSAGE_WRITEONLY,FVF,D3DPOOL_MANAGED,&tvb); { BYTE*p; tvb->Lock(0,0,&p,0); memcpy(p,tv.data(),tv.size()*sizeof(V)); tvb->Unlock(); }
  const int rowsPerChunk=40; std::vector<IDirect3DIndexBuffer8*> tib; std::vector<int> tibCount, tibBase;
  for(int r0=0;r0<N;r0+=rowsPerChunk){ std::vector<WORD> ix; int base=r0*(N+1); for(int y=r0;y<r0+rowsPerChunk;y++)for(int x=0;x<N;x++){ int a=y*(N+1)+x-base,b=a+1,c=a+(N+1),d=c+1; WORD q[6]={(WORD)a,(WORD)b,(WORD)d,(WORD)a,(WORD)d,(WORD)c}; ix.insert(ix.end(),q,q+6);} 
    IDirect3DIndexBuffer8*ib=nullptr; dev->CreateIndexBuffer(ix.size()*2,D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&ib); BYTE*p; ib->Lock(0,0,&p,0); memcpy(p,ix.data(),ix.size()*2); ib->Unlock(); tib.push_back(ib); tibCount.push_back((int)ix.size()); tibBase.push_back(base); }
  // unit/building mesh: box with 12 tris; ~200 instances
  V bv[24]; WORD bi[36]; { float c[8][3]={{0,0,0},{1,0,0},{1,1,0},{0,1,0},{0,0,1},{1,0,1},{1,1,1},{0,1,1}}; int f[6][4]={{4,5,6,7},{0,3,2,1},{0,1,5,4},{1,2,6,5},{2,3,7,6},{3,0,4,7}}; float n[6][3]={{0,0,1},{0,0,-1},{0,-1,0},{1,0,0},{0,1,0},{-1,0,0}};
    for(int i=0;i<6;i++){ for(int k=0;k<4;k++){ bv[i*4+k]={c[f[i][k]][0],c[f[i][k]][1],c[f[i][k]][2],n[i][0],n[i][1],n[i][2],0xffa0a0a0}; } WORD q[6]={(WORD)(i*4),(WORD)(i*4+1),(WORD)(i*4+2),(WORD)(i*4),(WORD)(i*4+2),(WORD)(i*4+3)}; memcpy(bi+i*6,q,12);} }
  IDirect3DVertexBuffer8*bvb=nullptr; dev->CreateVertexBuffer(sizeof(bv),D3DUSAGE_WRITEONLY,FVF,D3DPOOL_MANAGED,&bvb); { BYTE*p; bvb->Lock(0,0,&p,0); memcpy(p,bv,sizeof(bv)); bvb->Unlock(); }
  IDirect3DIndexBuffer8*bib=nullptr; dev->CreateIndexBuffer(sizeof(bi),D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&bib); { BYTE*p; bib->Lock(0,0,&p,0); memcpy(p,bi,sizeof(bi)); bib->Unlock(); }
  struct B{float x,y,sx,sy,h;}; std::vector<B> boxes; diceFrom(3); const int nBoxes=getenv("BOXES")?atoi(getenv("BOXES")):200; for(int i=0;i<nBoxes;i++) boxes.push_back({(float)(dice()%700-350),(float)(dice()%500-150),6.f+dice()%30,6.f+dice()%30,5.f+dice()%35}); if(getenv("ROCKS")) for(int i=0;i<26;i++) boxes.push_back({(float)(dice()%200-100),(float)(dice()%70-385),4.f+dice()%16,4.f+dice()%14,24.f+dice()%14});
  if(getenv("SHIPS")){ boxes.push_back({-225,-345,50,30,14}); boxes.push_back({75,-345,50,30,14}); boxes.push_back({-80,-228,40,26,12}); }
  // water quad
  const float wz=getenv("WATERZ")?atof(getenv("WATERZ")):3.f;
  const unsigned wc=getenv("WCOL")?(unsigned)strtoul(getenv("WCOL"),0,16):0x80305070u; V wv[4]={{-400,-420,wz,0,0,1,wc},{400,-420,wz,0,0,1,wc},{400,-180,wz,0,0,1,wc},{-400,-180,wz,0,0,1,wc}};
  IDirect3DVertexBuffer8*wvb=nullptr; dev->CreateVertexBuffer(sizeof(wv),D3DUSAGE_WRITEONLY,FVF,D3DPOOL_MANAGED,&wvb); { BYTE*p; wvb->Lock(0,0,&p,0); memcpy(p,wv,sizeof(wv)); wvb->Unlock(); }
  PostFXSettings s; if(getenv("AIR")&&getenv("FLY")){ float fz=atof(getenv("FLY")); for(size_t k=1;k<boxes.size()&&s.airborneCount<kMaxPostFXAirborne;k+=4){ if(k%5==0) continue; B b=boxes[k]; auto&a=s.airborne[s.airborneCount++]; a.position[0]=b.x+b.sx*0.5f; a.position[1]=b.y+b.sy*0.5f; a.position[2]=fz+4; a.ground=0; a.radius=std::max(b.sx,b.sy)*0.5f+22; } }
  s.ambientOcclusion=true; s.aoQuality=PostFXQuality::Medium; s.bloom=true; s.filmic=true; s.antiAliasing=true; s.sharpen=true;
  s.sunShadows=true; s.shadowQuality=PostFXQuality::High; s.sunDirection[0]=-0.5f; s.sunDirection[1]=getenv("SUNFRONT")?-0.6f:0.45f; s.sunDirection[2]=-0.74f; s.rayTracing=3; s.dynamicLights=true; s.waterReflections=true;
  if(getenv("RT")) s.rayTracing=atoi(getenv("RT")); if(getenv("NOAO")) s.ambientOcclusion=false; if(getenv("NOSHADOW")) s.sunShadows=false; if(getenv("NOREFL")) s.waterReflections=false; if(getenv("NOLIGHTS")) s.dynamicLights=false;
  { const bool nw=!getenv("NONEW"); s.globalIllumination=nw?3:0; s.temporalAA=nw; s.softParticles=nw; s.heatDistortion=nw; s.lightShafts=nw; s.atmosphericHaze=nw; }
  if(getenv("GI")) s.globalIllumination=atoi(getenv("GI")); if(getenv("NOTAA")) s.temporalAA=false; if(getenv("NOSOFT")) s.softParticles=false;
  if(getenv("NOHEAT")) s.heatDistortion=false; if(getenv("NOSHAFTS")) s.lightShafts=false; if(getenv("NOHAZE")) s.atmosphericHaze=false;
  s.sunDiffuseLuma=getenv("DARK")?0.12f:0.75f; s.sunAmbientLuma=getenv("DARK")?0.12f:0.35f; s.colourGrading=s.filmic;
  if(getenv("STRENGTH")){ const float k=atof(getenv("STRENGTH")); s.aoIntensity*=k; s.bloomIntensity*=k; s.exposure*=0.75f+0.25f*k;
    s.contrast=1+(s.contrast-1)*k; s.saturation=1+(s.saturation-1)*k; s.warmth*=k; s.vignette=true; s.vignetteStrength*=k; s.sharpenAmount*=k; s.shadowIntensity*=k;
    s.dynamicLightStrength=k; s.reflectionStrength=k; s.bounceStrength=k; s.softParticleStrength=k; s.heatStrength=k; s.lightShaftStrength=k; s.hazeStrength=k; }
  if(getenv("CLOUDS")){ s.cloudShadows=true; s.cloudShadowStrength=atof(getenv("CLOUDS")); }
  if(getenv("WET")) s.wetness=atof(getenv("WET"));
  if(getenv("DETAIL")){ s.surfaceDetail=true; s.surfaceDetailStrength=atof(getenv("DETAIL")); }
  if(getenv("WATER")){ s.waterDetail=true; s.waterDetailStrength=atof(getenv("WATER")); }
  if(getenv("HDR")){ s.hdrOutput=true; s.hdrStrength=atof(getenv("HDR")); }
  if(getenv("SCALE")) s.renderScale=atof(getenv("SCALE"));
  if(getenv("NOBLOOM")) s.bloom=false; if(getenv("NOPOST")){ s.bloom=s.filmic=s.antiAliasing=s.sharpen=false; }
  // particle texture: soft radial blob
  IDirect3DTexture8*ptex=nullptr; dev->CreateTexture(64,64,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&ptex);
  { D3DLOCKED_RECT lr; ptex->LockRect(0,&lr,nullptr,0); for(int y=0;y<64;y++)for(int x=0;x<64;x++){ float dx=(x-31.5f)/31.5f, dy=(y-31.5f)/31.5f; float a=fmaxf(0.f,1-sqrtf(dx*dx+dy*dy)); a=a*a; DWORD A=(DWORD)(a*255); ((DWORD*)((BYTE*)lr.pBits+y*lr.Pitch))[x]=(A<<24)|0xffffff; } ptex->UnlockRect(0); }
  struct PV{ float x,y,z; DWORD c; float u,v; }; const DWORD PFVF=D3DFVF_XYZ|D3DFVF_DIFFUSE|D3DFVF_TEX1;
  // GROUND=a,b,atA (material numbers of FamGroundTiles): the new grounds, a on the left, b on the right
  IDirect3DTexture8*gtex[2]={nullptr,nullptr}; int gk[2]={0,0}; if(getenv("GROUND")) sscanf(getenv("GROUND"),"%d,%d",&gk[0],&gk[1]);
  for(int q=0;q<2&&gk[0];q++){ static const int base[6][3]={{120,120,120},{52,96,82},{78,104,128},{118,160,186},{104,112,118},{226,216,212}}; std::vector<uint8_t> src(128*128*4),o; for(int i=0;i<128*128;i++){ int v=int(9*sinf(i%128*0.0491f)*sinf(i/128*0.0491f)); for(int c=0;c<3;c++) src[i*4+c]=(uint8_t)(base[gk[q]][c]+v); src[i*4+3]=255; }
    if(!GeneralsX::Graphics::FamGround::makeGround((GeneralsX::Graphics::FamGround::Kind)gk[q],src.data(),128,2,o)) printf("ground failed\n");
    dev->CreateTexture(512,512,3,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&gtex[q]); int sz=512; for(int L=0;L<3;L++){ D3DLOCKED_RECT lr; gtex[q]->LockRect(L,&lr,nullptr,0); for(int y=0;y<sz;y++) memcpy((BYTE*)lr.pBits+y*lr.Pitch,&o[size_t(y)*sz*4],sz*4); gtex[q]->UnlockRect(L); std::vector<uint8_t> m(size_t(sz/2)*(sz/2)*4); for(int y=0;y<sz/2;y++)for(int x=0;x<sz/2;x++)for(int c=0;c<4;c++) m[(size_t(y)*(sz/2)+x)*4+c]=(o[(size_t(2*y)*sz+2*x)*4+c]+o[(size_t(2*y)*sz+2*x+1)*4+c]+o[(size_t(2*y+1)*sz+2*x)*4+c]+o[(size_t(2*y+1)*sz+2*x+1)*4+c]+2)/4; o.swap(m); sz/=2; } }
  // textured terrain (TERRTEX): same grid with UVs and a procedural pebbly ground texture
  IDirect3DVertexBuffer8*ttvb=nullptr; IDirect3DTexture8*ttex=nullptr;
  if(getenv("TERRTEX")){
    std::vector<PV> pt; for(const V&v:tv) pt.push_back({v.x,v.y,v.z,getenv("GREEN")?(v.x<0?famLit(atoi(getenv("GREEN"))==2?0xffaac86eu:0xff74a048u):famLit(0xffc8b468u)):0xffd8ccb0u,v.x/48.f,v.y/48.f}), pt.back().c=hourLit(pt.back().c,v.nx,v.ny,v.nz);
    if(gk[0]) for(PV&q:pt){ float n=sinf(q.y*0.045f)*25+sinf(q.y*0.11f)*10, a=(q.x+n+22)/44; a=a<0?0:(a>1?1:a); { const V&v=tv[&q-pt.data()]; q.c=(hourLit(famLit(0xfff0f0f0u),v.nx,v.ny,v.nz)&0xffffffu)|((DWORD)(a*255)<<24); } q.u=q.x/40; q.v=q.y/40; }
    dev->CreateVertexBuffer(pt.size()*sizeof(PV),D3DUSAGE_WRITEONLY,PFVF,D3DPOOL_MANAGED,&ttvb); BYTE*p; ttvb->Lock(0,0,&p,0); memcpy(p,pt.data(),pt.size()*sizeof(PV)); ttvb->Unlock();
    dev->CreateTexture(256,256,getenv("MIPS")?0:1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&ttex); D3DLOCKED_RECT lr; ttex->LockRect(0,&lr,nullptr,0);
    auto h=[](int x,int y){ unsigned n=(unsigned)(x*374761393u+y*668265263u); n=(n^(n>>13))*1274126177u; return ((n^(n>>16))&1023)/1023.f; };
    for(int y=0;y<256;y++)for(int x=0;x<256;x++){ float v=0,amp=0.5f; for(int o=0;o<4;o++){ int f=8<<o; float fx=x*f/256.f, fy=y*f/256.f; int ix=(int)fx, iy=(int)fy; float tx=fx-ix, ty=fy-iy; tx=tx*tx*(3-2*tx); ty=ty*ty*(3-2*ty);
        auto g=[&](int a,int b){ return h(a%f,b%f); }; float a0=g(ix,iy)+(g(ix+1,iy)-g(ix,iy))*tx, a1=g(ix,iy+1)+(g(ix+1,iy+1)-g(ix,iy+1))*tx; v+=amp*(a0+(a1-a0)*ty); amp*=0.5f; }
      int c=(int)(80+150*v); c=c<0?0:(c>255?255:c); ((DWORD*)((BYTE*)lr.pBits+y*lr.Pitch))[x]=0xff000000|(c<<16)|(c<<8)|c; }
    if(getenv("MIPS")){ int n=ttex->GetLevelCount(); std::vector<DWORD> prev(256*256); for(int y=0;y<256;y++) memcpy(&prev[y*256],(BYTE*)lr.pBits+y*lr.Pitch,256*4); ttex->UnlockRect(0); int sz=256;
      for(int L=1;L<n;L++){ int ns=sz/2; if(ns<1) break; std::vector<DWORD> cur(ns*ns); D3DLOCKED_RECT l2; ttex->LockRect(L,&l2,nullptr,0);
        for(int y=0;y<ns;y++)for(int x=0;x<ns;x++){ unsigned sum=0; for(int k=0;k<4;k++){ DWORD c=prev[(2*y+(k>>1))*sz+2*x+(k&1)]; sum+=c&255; } unsigned c=sum/4; cur[y*ns+x]=0xff000000|(c<<16)|(c<<8)|c; ((DWORD*)((BYTE*)l2.pBits+y*l2.Pitch))[x]=cur[y*ns+x]; }
        ttex->UnlockRect(L); prev.swap(cur); sz=ns; }
    } else ttex->UnlockRect(0);
    if(getenv("TEXUP")) GeneralsX::Graphics::setTextureUpgrade(true, (float)atof(getenv("TEXUP")));
  }
  DWORD terrPS=0;
  if(ttex&&getenv("TERRPS")){ const DWORD code[]={0xFFFF0101u, 0x42u,0xB00F0000u, 0x42u,0xB00F0001u, 0x12u,0x800F0000u,0x90FF0000u,0xB0E40001u,0xB0E40000u, 0x5u,0x800F0000u,0x80E40000u,0x90E40000u, 0x0000FFFFu};
    HRESULT hr=dev->CreatePixelShader(code,&terrPS); fprintf(stderr,"terrain PS create hr=%x handle=%u\n",(unsigned)hr,(unsigned)terrPS); }
  IDirect3DVertexBuffer8*pvb=nullptr; dev->CreateVertexBuffer(4*64*sizeof(PV),D3DUSAGE_WRITEONLY|D3DUSAGE_DYNAMIC,PFVF,D3DPOOL_DEFAULT,&pvb);
  IDirect3DIndexBuffer8*pib=nullptr; dev->CreateIndexBuffer(6*64*2,D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&pib); { WORD*p; pib->Lock(0,0,(BYTE**)&p,0); for(int i=0;i<64;i++){ WORD q[6]={(WORD)(i*4),(WORD)(i*4+1),(WORD)(i*4+2),(WORD)(i*4),(WORD)(i*4+2),(WORD)(i*4+3)}; memcpy(p+i*6,q,12);} pib->Unlock(); }
  float proj[16]={0}; { float fov=0.87f, asp=(float)W/H, zn=10, zf=3000; proj[0]=1/(tanf(fov/2)*asp); proj[5]=1/tanf(fov/2); proj[10]=zf/(zf-zn); proj[11]=1; proj[14]=-zn*zf/(zf-zn); }
  if(getenv("VPCUT")){ proj[5]/=0.8f; proj[9]=-0.25f; }
  const char*dump=getenv("DUMP"); IDirect3DTexture8*outTex=nullptr; IDirect3DSurface8*outSurf=nullptr;
  if(dump){ dev->CreateTexture(W,H,1,D3DUSAGE_RENDERTARGET,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&outTex); outTex->GetSurfaceLevel(0,&outSurf); }
  Uint64 t0=SDL_GetTicks(); int frames=0;
  while(SDL_GetTicks()-t0<seconds*1000){
    SDL_Event ev; while(SDL_PollEvent(&ev)){}
    float t=getenv("MOVE")?1.0f+frames/60.0f:(getenv("DUMP")?1.0f:(SDL_GetTicks()-t0)*0.001f);
    resetNativeSceneState();
    s.lightCount=4; for(int i=0;i<4;i++){ PostFXLight&L=s.lights[i]; L.position[0]=-200+i*120+20*sinf(t*3+i); L.position[1]=-100+40*i; L.position[2]=12; L.innerRadius=10; L.outerRadius=60+20*(i%2); L.color[0]=1; L.color[1]=0.6f; L.color[2]=0.3f; }
    if(getenv("NOFIRELIGHT")) for(int i=0;i<4;i++){ s.lights[i].color[0]=s.lights[i].color[1]=s.lights[i].color[2]=0; }
    if(getenv("SMALLFIRE")){ s.lightCount=0; const float sl=s.sunAmbientLuma+0.7f*s.sunDiffuseLuma, k=1.74f; for(int i=0;i<10;i++){ PostFXLight&L=s.lights[s.lightCount++]; L.position[0]=-260+i*55; L.position[1]=-110+30*(i%3); L.position[2]=2.5f+(i%2)*3; float am=sqrtf(0.05f+0.1f*(i%3)); L.innerRadius=2; L.outerRadius=42+40*am; float fl=0.75f+0.13f*sinf(t*13+i)+0.12f*sinf(t*29.3f+i*2.3f); float f=sl*k*(1.4f+1.0f*am)*fl; L.color[0]=f; L.color[1]=0.5f*f; L.color[2]=0.17f*f; } }
    if(getenv("LAMPS")){ s.lightCount=0; int nl=atoi(getenv("LAMPS")); for(int i=0;i<nl&&i<(int)kMaxPostFXLights;i++){ PostFXLight&L=s.lights[s.lightCount++]; L=PostFXLight{}; L.position[0]=-280+(i*97)%560; L.position[1]=-200+(i*61)%400; L.position[2]=30; L.innerRadius=8; L.outerRadius=140; L.direction[2]=-1; L.spotCos=0.2f; const float f=0.3f; L.color[0]=f; L.color[1]=0.8f*f; L.color[2]=0.5f*f; L.steadyStrength=1+i; L.lasting=true; } }
    if(getenv("SKY")){ s.dynamicSky=true; s.skyStrength=1; s.night=atof(getenv("SKY")); s.overcast=getenv("OVERCAST")?atof(getenv("OVERCAST")):0; s.cloudCover=getenv("COVER2")?atof(getenv("COVER2")):0.45f; s.windOffset[0]=t*9; s.windOffset[1]=t*3; s.waterReflections=true; }
    if(getenv("NIGHTL")){ s.lightCount=0; const float sl=s.sunAmbientLuma+0.7f*s.sunDiffuseLuma; for(int i=0;i<8;i++){ PostFXLight&L=s.lights[s.lightCount++]; float a=0.6f*i; float fx=cosf(a), fy=sinf(a); L.position[0]=-280+i*70; L.position[1]=-160+25*(i%3); L.position[2]=6*sinf(L.position[0]*0.02f)*cosf(L.position[1]*0.017f)+3; float n=sqrtf(1+0.09f); L.direction[0]=fx/n; L.direction[1]=fy/n; L.direction[2]=-0.3f/n; L.spotCos=0.66f; L.innerRadius=3; L.outerRadius=105; float f=sl*2.0f; L.color[0]=f; L.color[1]=0.93f*f; L.color[2]=0.8f*f; }
      for(int i=0;i<4;i++){ PostFXLight&L=s.lights[s.lightCount++]; L.position[0]=-150+i*110; L.position[1]=60; L.position[2]=55; L.direction[2]=-1; L.spotCos=0.2f; L.outerRadius=150; L.innerRadius=9; float f=sl*0.85f; L.color[0]=0.82f*f; L.color[1]=0.9f*f; L.color[2]=f; } }
    if(getenv("MANYLIGHTS")){ for(int i=s.lightCount;i<48;i++){ PostFXLight&L=s.lights[i]; L.position[0]=-300+(i%8)*80; L.position[1]=-150+(i/8)*60; L.position[2]=10; L.innerRadius=4; L.outerRadius=50; L.color[0]=1.0f*(i%3==0); L.color[1]=0.7f; L.color[2]=1.0f*(i%3==2); } s.lightCount=48; }
    if(const char*be=getenv("BATTLE")){ // n weak fires round the middle, then an explosion and a missile
      const int nf=atoi(be); s.lightCount=0; auto put=[&](float x,float y,float z,float r,float g,float b,float in,float out,bool last,float size){ PostFXLight&L=s.lights[s.lightCount++]; L=PostFXLight{}; L.position[0]=x;L.position[1]=y;L.position[2]=z;L.color[0]=r;L.color[1]=g;L.color[2]=b;L.innerRadius=in;L.outerRadius=out;L.lasting=last;
        L.steadyStrength=(0.2126f*r+0.7152f*g+0.0722f*b)*out; famSize(L,size); };
      for(int i=0;i<nf;i++){ float an=i*2.39996f, ra=14.f*sqrtf(i+0.5f); put(-20+ra*cosf(an),-30+ra*sinf(an),9,0.10f,0.05f,0.017f,14,190,true,0); }
      if(!getenv("NOFLASH")){ put(-20,-30,26,2.2f,1.36f,0.66f,30,260,false,12); put(170,-60,40,1.3f,0.72f,0.29f,6,getenv("NEARMISSILE")?60:130,false,1); } }
    s.timeSeconds=t;
    if(getenv("LITSMOKE")){ s.litSmoke=true; s.litSmokeStrength=atof(getenv("LITSMOKE")); }
    if(getenv("RAIN")) s.rain=atof(getenv("RAIN"));
    if(getenv("FLASH")) s.lightning=atof(getenv("FLASH"));
    if(getenv("COVER")) s.cloudCover=atof(getenv("COVER"));
    if(getenv("DOF")){ s.depthOfField=true; s.depthOfFieldStrength=atof(getenv("DOF")); }
    if(getenv("MB")){ s.motionBlur=true; s.motionBlurStrength=atof(getenv("MB")); }
    auto groundZ=[](float px,float py){ return 6*sinf(px*0.02f)*cosf(py*0.017f); };
    if(getenv("CRATER")){ s.craters=true; s.craterStrength=atof(getenv("CRATER")); s.craterCount=3; for(int i=0;i<3;i++){ PostFXCrater&c=s.crater[i]; c.position[0]=s.lights[i].position[0]+40; c.position[1]=s.lights[i].position[1]-30; c.position[2]=groundZ(c.position[0],c.position[1]); c.radius=18+8*i; c.seed=0.17f*i+0.1f; } }
    if(getenv("SPARKS")||getenv("FIREBALL")){ s.sparks=getenv("SPARKS")!=nullptr; s.fireballs=getenv("FIREBALL")!=nullptr; s.sparkStrength=s.sparks?atof(getenv("SPARKS")):1; s.fireballStrength=s.fireballs?atof(getenv("FIREBALL")):1;
      const float fixedAge=getenv("EXAGE")?atof(getenv("EXAGE")):-1; s.explosionCount=4; for(int i=0;i<4;i++){ PostFXExplosion&e=s.explosion[i]; e.position[0]=s.lights[i].position[0]; e.position[1]=s.lights[i].position[1]; e.ground=groundZ(e.position[0],e.position[1]); e.position[2]=e.ground+2; e.reach=60+30*i; e.age=fixedAge>=0?fixedAge+0.15f*i:fmodf(t*0.8f+i*0.7f,3.0f); e.seed=0.13f+0.21f*i; } }
    if(const char*ge=getenv("GASCLOUD")){ s.gasClouds=true; s.gasStrength=atof(ge); s.plumeCount=0; if(getenv("ONLYGAS")) s.lightCount=0; const float pos[4][5]={{-110,20,34,0,0},{40,-60,26,1,0},{150,60,40,0,0},{-20,95,20,2,0}}; const float col[4][3]={{0.5f,1,0.18f},{1,0.3f,0.85f},{0.3f,0.65f,1},{0.55f,0.16f,1}};
      float gp2[4][5]; for(int i=0;i<4;i++) for(int k=0;k<5;k++) gp2[i][k]=pos[i][k]; int gn=4; if(const char*ga=getenv("GASAT")){ gn=0; while(*ga&&gn<4){ int c=0; if(sscanf(ga,"%f,%f,%f,%f%n",&gp2[gn][0],&gp2[gn][1],&gp2[gn][2],&gp2[gn][3],&c)<4) break; ++gn; ga+=c; if(*ga==';')++ga; } }
      for(int i=0;i<gn;i++){ const float(&pos)[4][5]=gp2; PostFXPlume&p=s.plume[s.plumeCount++]; p=PostFXPlume{}; p.gas=true; p.position[0]=pos[i][0]; p.position[1]=pos[i][1]; p.position[2]=6*sinf(p.position[0]*0.02f)*cosf(p.position[1]*0.017f); p.radius=pos[i][2]; p.height=-2; p.age=20+(getenv("GAGE")?atof(getenv("GAGE")):0); p.seed=0.17f+0.2f*i; p.density=s.gasStrength; const float*c=col[(int)pos[i][3]]; for(int k=0;k<3;k++) p.color[k]=c[k];
        if(s.lightCount<kMaxPostFXLights){ PostFXLight&L=s.lights[s.lightCount++]; L=PostFXLight{}; L.position[0]=p.position[0]; L.position[1]=p.position[1]; L.position[2]=p.position[2]+5+p.radius*0.25f; const float q=0.75f*std::max(s.sunAmbientLuma+0.7f*s.sunDiffuseLuma,0.15f)*s.gasStrength; for(int k=0;k<3;k++) L.color[k]=c[k]*q; L.innerRadius=p.radius*0.35f; L.outerRadius=p.radius*1.7f+18; L.lasting=true; L.sourceRadius=p.radius*0.35f; } } }
    if(getenv("PUFFS")){ s.puffCount=0; struct Q{float p[3],r,fl,sm,sd,ag;}; std::vector<Q> qs; for(int k=0;k<5;k++){ const float a=k*1.31f+.3f, T=0.35f+.28f*k, out=34+9*k, up=34-3*k; for(float b=0;b<1.6f&&b<T;b+=0.045f){ const float t=T-b, life=1.5f, u=b/life; if(u>=1) break; Q q; q.p[0]=cosf(a)*out*t-20; q.p[1]=sinf(a)*out*t-20; q.p[2]=10+up*t-16*t*t+5*b; const float sz=1.4f+.7f*k; q.r=sz*(0.8f+2*sqrtf(u)); q.fl=0.95f*std::max(0.f,1-b/0.42f); auto e=[](float x,float y,float z){ float w=std::clamp((z-x)/(y-x),0.f,1.f); return w*w*(3-2*w); }; q.sm=0.34f*e(0,.12f,u)*(1-e(.35f,1,u)); q.sd=fmodf(b*7.3f+k*.37f,1); q.ag=b; if(q.p[2]>1) qs.push_back(q);} } for(int i=(int)qs.size()-1;i>=0&&s.puffCount<kMaxPostFXPuffs;i--){ PostFXPuff&o=s.puff[s.puffCount++]; for(int c=0;c<3;c++) o.position[c]=qs[i].p[c]; o.radius=qs[i].r; o.flame=qs[i].fl; o.smoke=qs[i].sm; o.seed=qs[i].sd; o.age=qs[i].ag; } }
    if(const char*be=getenv("BEAMS")){ s.energyBeams=true; s.beamCount=0; s.beamStrength=atof(be); const float bs[5][8]={{-170,-40,14,-60,60,8,0.8f,0},{-150,-70,14,30,-20,10,2.0f,1},{180,-60,16,70,70,8,3.0f,2},{0,150,170,0,30,4,9.0f,3},{60,-90,12,200,20,10,1.2f,4}}; const float col[5][3]={{1,0.15f,0.1f},{0.3f,0.6f,1},{0.35f,1,0.3f},{1,0.55f,0.15f},{0.75f,0.35f,1}};
      for(int i=0;i<5;i++){ PostFXBeam&b=s.beam[s.beamCount++]; for(int k=0;k<3;k++){ b.start[k]=bs[i][k]; b.end[k]=bs[i][3+k]; b.color[k]=col[i][k]; } b.width=bs[i][6]; b.arc=i==4?18:0; b.seed=0.13f*i+0.05f; } }
    if(getenv("GLOW")){ s.fireGlow=true; s.fireGlowStrength=atof(getenv("GLOW")); }
    if(getenv("PLUME")){ s.volumetricSmoke=true; s.smokeStrength=atof(getenv("PLUME")); s.plumeCount=0;
      const float pa=getenv("PAGE")?atof(getenv("PAGE")):fmodf(t,10.0f);
      if(!getenv("COLONLY")) for(int i=0;i<2;i++){ PostFXPlume&p=s.plume[s.plumeCount++]; p.position[0]=s.lights[i].position[0]; p.position[1]=s.lights[i].position[1]; p.position[2]=6*sinf(p.position[0]*0.02f)*cosf(p.position[1]*0.017f); p.radius=28+10*i; p.height=0; p.age=pa+1.5f*i; p.life=12; p.seed=0.3f+0.2f*i; p.heat=1.0f; p.density=1; p.darkness=0.55f; }
      for(int i=2;i<4;i++){ PostFXPlume&p=s.plume[s.plumeCount++]; p.position[0]=s.lights[i].position[0]; p.position[1]=s.lights[i].position[1]; p.position[2]=6*sinf(p.position[0]*0.02f)*cosf(p.position[1]*0.017f); p.radius=14+4*i; p.height=180; p.age=20; p.life=0; p.seed=0.1f*i; p.heat=(i==2)?1.2f:0.2f; p.density=0.9f; p.darkness=(i==2)?0.85f:0.4f; }
      if(getenv("OVERLAP")){ PostFXPlume q=s.plume[0]; q.position[0]+=30; q.position[1]+=12; q.age+=0.8f; q.seed=0.77f; q.darkness=0.8f; s.plume[s.plumeCount++]=q; PostFXPlume c=s.plume[2]; c.position[0]=s.plume[0].position[0]-40; c.position[1]=s.plume[0].position[1]; c.drift[0]=getenv("DRIFT")?atof(getenv("DRIFT")):0; s.plume[s.plumeCount++]=c; }
      s.skyColor[0]=0.8f; s.skyColor[1]=0.88f; s.skyColor[2]=1.0f; }
    if(const char*fa=getenv("FIREAT")){ s.volumetricSmoke=true; s.smokeStrength=1; if(!getenv("GASCLOUD")) s.plumeCount=0; while(*fa){ float x,y,r,h; int c=0; if(sscanf(fa,"%f,%f,%f,%f%n",&x,&y,&r,&h,&c)<4) break; fa+=c; if(*fa==';')++fa; PostFXPlume&p=s.plume[s.plumeCount++]; p=PostFXPlume{}; p.position[0]=x;p.position[1]=y;p.position[2]=6*sinf(x*0.02f)*cosf(y*0.017f)+1; p.radius=r;p.height=170;p.age=20;p.life=0;p.seed=.3f;p.heat=h;p.density=.75f;p.darkness=.6f; } }
    if(const char*sm=getenv("SMOKY")){ s.volumetricSmoke=true; s.dustDebris=true; s.dustStrength=1; s.smokeStrength=1; if(!getenv("GASCLOUD")) s.plumeCount=0; const int n=atoi(sm); for(int i=0;i<n&&s.plumeCount<64;i++){ PostFXPlume&p=s.plume[s.plumeCount++]; p=PostFXPlume{}; auto H=[&](int k){ return fmodf(sinf(i*12.9898f+k*78.233f)*43758.5453f,1.f)*.5f+.5f; }; p.position[0]=-330+660*H(1); p.position[1]=-300+520*H(2); p.position[2]=6*sinf(p.position[0]*0.02f)*cosf(p.position[1]*0.017f)+1; p.seed=H(3); const int kind=i%5; if(kind<2){ p.radius=9+9*H(4); p.height=130+80*H(5); p.age=20; p.heat=kind?1.f:.2f; p.density=.5f+.4f*H(6); p.darkness=.3f+.5f*H(7); } else if(kind==2){ p.radius=22+16*H(4); p.height=0; p.age=9*H(5)+.3f; p.life=12; p.heat=1; p.density=1; p.darkness=.55f; } else { p.radius=11; p.height=-1; p.age=3*H(5)+.2f; p.life=3.4f; p.density=1; p.darkness=.3f; p.earth=.85f; } } s.skyColor[0]=.8f; s.skyColor[1]=.88f; s.skyColor[2]=1; }
    if(getenv("DUST")){ s.dustDebris=true; s.dustStrength=atof(getenv("DUST")); if(!getenv("PLUME")) s.plumeCount=0;
      const bool fast=getenv("FAST")!=nullptr; for(int i=0;i<(fast?7:13);i++){ PostFXPlume&p=s.plume[s.plumeCount++]; p.position[0]=s.lights[1].position[0]-60+(fast?26:9)*i; p.position[1]=s.lights[1].position[1]-70+2*i; p.position[2]=6*sinf(p.position[0]*0.02f)*cosf(p.position[1]*0.017f); p.radius=fast?24:12; p.height=-1; p.age=fast?(2.9f-0.43f*i):(3.2f-0.24f*i); p.life=fast?3.0f:3.4f; p.life=3.4f; p.seed=0.13f*i+0.05f; p.heat=0; p.density=1; p.darkness=0.3f; p.earth=0.85f; }
      if(getenv("DIRT")){ for(uint32_t i=0;i<s.explosionCount;i++) s.explosion[i].dirt=1.0f; } }
    if(!getenv("NOFIELD")){ static std::vector<float> hg; if(hg.empty()) for(int y=0;y<=N;y++)for(int x=0;x<=N;x++) hg.push_back(tv[y*(N+1)+x].z); s.heightField=hg.data(); s.heightFieldSize[0]=N+1; s.heightFieldSize[1]=N+1; s.heightFieldOrigin[0]=-(N/2)*S; s.heightFieldOrigin[1]=-(N/2)*S; s.heightFieldSpacing=S; s.heightFieldVersion=1; }
    if(getenv("GRASS")){ static std::vector<float> hf; if(hf.empty()){ for(int y=0;y<=N;y++)for(int x=0;x<=N;x++) hf.push_back(getenv("WRONGMAP")?6*sinf(x*0.31f+2)*cosf(y*0.27f+1)+(N-y)*0.35f:tv[y*(N+1)+x].z); }
      s.groundDetail=true; s.groundDetailStrength=atof(getenv("GRASS")); if(getenv("GLIGHT")&&!getenv("OLDLIGHT")){ float m=(famGL[0]+famGL[1]+famGL[2])/3; for(int i=0;i<3;i++) s.groundLight[i]=famGL[i]/m; } s.heightField=hf.data(); s.heightFieldSize[0]=N+1; s.heightFieldSize[1]=N+1; s.heightFieldOrigin[0]=-(N/2)*S; s.heightFieldOrigin[1]=-(N/2)*S; s.heightFieldSpacing=S; s.heightFieldVersion=1;
      s.windVelocity[0]=getenv("WIND")?atof(getenv("WIND")):8.f; s.windVelocity[1]=3.f; s.timeSeconds=t;
      s.pusherCount=0; if(getenv("PUSH")){ for(int i=0;i<4;i++){ auto&q=s.pusher[s.pusherCount++]; q.position[0]=-260+40*i+fmodf(t*10,40); q.position[1]=-120; q.radius=10; q.strength=1; } auto&b=s.pusher[s.pusherCount++]; b.position[0]=-120; b.position[1]=-40; b.radius=50; b.strength=1.5f; } }
    if(getenv("WR")){ s.worldReactions=true; s.worldReactionStrength=atof(getenv("WR")); s.rippleCount=0; if(!getenv("PLUME")&&!getenv("DUST")) s.plumeCount=0; if(!getenv("SPARKS")) s.explosionCount=0; if(!getenv("CRATER")) s.craterCount=0; const float rage=getenv("RAGE")?atof(getenv("RAGE")):0.f;
      for(int i=0;i<3;i++){ PostFXRipple&r=s.ripple[s.rippleCount++]; r.position[0]=-200+150*i; r.position[1]=-330; r.position[2]=wz; r.age=0.6f+1.2f*i+rage; r.size=80; r.strength=1; r.kind=0; r.life=7; }
      { const float bx=-150+fmodf(t*20,300); for(int j=0;j<40;j++){ float age=6.0f*j/20.0f; if(age>=7) break; PostFXRipple&r=s.ripple[s.rippleCount++]; r.position[0]=bx-6*j; r.position[1]=-215; r.position[2]=wz; r.age=age; r.size=14; r.strength=0.8f; r.kind=1; r.life=7; } }
      { PostFXPlume&p=s.plume[s.plumeCount++]; p.position[0]=-200; p.position[1]=-330; p.position[2]=wz; p.radius=13; p.height=-1; p.age=getenv("SPRAYAGE")?atof(getenv("SPRAYAGE")):0.6f; p.life=2.6f; p.seed=0.4f; p.heat=0; p.density=1; p.darkness=0; p.earth=-1; }
      { PostFXExplosion&e=s.explosion[s.explosionCount++]; e.position[0]=-50; e.position[1]=-330; e.position[2]=wz; e.ground=wz; e.reach=80; e.age=getenv("DROPAGE")?atof(getenv("DROPAGE")):0.35f; e.seed=0.5f; e.dirt=-1; }
      { int n=0; for(size_t k=0;k<boxes.size()&&n<6;k++){ B b=boxes[k]; if(b.y>-60||b.h<20) continue; PostFXCrater&c=s.crater[s.craterCount++]; c.position[0]=b.x+b.sx*0.5f; c.position[1]=b.y; c.position[2]=b.h*0.35f; c.radius=16; c.seed=0.3f+0.1f*n; c.kind=1; c.pad=s.worldReactionStrength; s.craters=true; n++; } }
      if(getenv("CRATER")) for(int i=0;i<3;i++) s.crater[i].heat=s.worldReactionStrength; }
    if(getenv("SHOCK")){ s.shockwaves=true; s.shockwaveCount=2; float R=getenv("SHOCKR")?atof(getenv("SHOCKR")):90; for(int i=0;i<2;i++){ PostFXShockwave&w=s.shockwave[i]; int L=i*2; w.position[0]=s.lights[L].position[0]; w.position[1]=s.lights[L].position[1]; w.position[2]=5; w.radius=R*(i?0.6f:1.0f); w.amplitude=atof(getenv("SHOCK")); w.width=18; w.brightness=0.08f; } }
    if(const Hour*h=hourNow()){ float l=sqrtf(h->to[0]*h->to[0]+h->to[1]*h->to[1]+h->to[2]*h->to[2]); s.mapLights.count=1; s.sunDiffuseLuma=0.2126f*h->d[0]+0.7152f*h->d[1]+0.0722f*h->d[2]; s.sunAmbientLuma=0.2126f*h->a[0]+0.7152f*h->a[1]+0.0722f*h->a[2]; for(int i=0;i<3;i++){ s.mapLights.ambient[i]=h->a[i]; s.mapLights.diffuse[0][i]=h->d[i]; s.mapLights.toward[0][i]=h->to[i]/l; s.sunDirection[i]=-h->to[i]/l; } s.sunHeight=h->h; s.night=h->night; s.overcast=h->over; if(!getenv("NOLIGHTS")&&h->night<0.3f&&!getenv("BATTLE")) s.lightCount=0; { static const float ex=s.exposure; s.exposure=ex*(1.0f+0.55f*h->night); } }
    if(getenv("GLOSS")){ s.surfaceReflections=true; s.surfaceReflectionStrength=atof(getenv("GLOSS")); }
    if(getenv("NATURAL")){ s.naturalLight=true; s.naturalLightStrength=atof(getenv("NATURAL")); }
    if(getenv("GRADE")){ float g[5]={1,1,1,1,0}; sscanf(getenv("GRADE"),"%f,%f,%f,%f,%f",&g[0],&g[1],&g[2],&g[3],&g[4]); s.dynamicGrading=true; s.gradeTint[0]=g[0]; s.gradeTint[1]=g[1]; s.gradeTint[2]=g[2]; s.gradeSaturation=g[3]; s.gradeContrast=g[4]; }
    if(getenv("AUTOEXP")){ s.autoExposure=true; s.autoExposureStrength=atof(getenv("AUTOEXP")); }
    if(getenv("TOGGLE")){ const int f=atoi(getenv("TOGGLE")); if(((frames/f)%2)==1){ s.lights[2].color[0]=s.lights[2].color[1]=s.lights[2].color[2]=0; } }
    static float baseL[4][3]; for(int i=0;i<4;i++) for(int j=0;j<3;j++) baseL[i][j]=s.lights[i].position[j];
    if(getenv("PUSH")){ const int n=atoi(getenv("PUSH")); for(int i=(int)s.lightCount-1;i>=0;i--) if(i+n<64) s.lights[i+n]=s.lights[i]; for(int i=0;i<n;i++){ PostFXLight&L=s.lights[i]; L=PostFXLight(); L.position[0]=5000+100*i; L.position[1]=5000; L.position[2]=10; L.innerRadius=2; L.outerRadius=40; L.color[0]=1; L.color[1]=0.5f; L.color[2]=0.2f; } s.lightCount=(s.lightCount+n<64)?s.lightCount+n:64; }
    dev->SetRenderTarget(sceneSurf,depthSurf); dev->Clear(0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER|D3DCLEAR_STENCIL,0xff8090a0,1,0);
    beginNativePostFXScene(dev,sceneTex,s);
    dev->BeginScene();
    if(getenv("VP80")||getenv("VPCUT")){ D3DVIEWPORT8 v80={0,0,(DWORD)W,(DWORD)(H*0.8f),0,1}; dev->SetViewport(&v80); }
    float view[16]; const float pan=getenv("MOVE")?atof(getenv("MOVE"))*t:30*sinf(t*0.2f); if(getenv("TANKCAM")){ float e[3]={10,-215,48}; sscanf(getenv("TANKCAM"),"%f,%f,%f",&e[0],&e[1],&e[2]); float q[3]={10,-142,4}; if(getenv("AIM")) sscanf(getenv("AIM"),"%f,%f,%f",&q[0],&q[1],&q[2]); lookAt(view, e[0],e[1],e[2], q[0],q[1],q[2]); } else if(getenv("LOWCAM")) lookAt(view, pan, -620, 70, pan, 200, 60); else lookAt(view, pan, -560, 430, pan, -60, 0);
    s.pictureShift[0]=s.pictureShift[1]=0;
    { float ox=0,oy=0; if(const char*nu=getenv("NUDGE")) sscanf(nu,"%f,%f",&ox,&oy);
      if(const char*sq=getenv("SWAYPIC")){ float A=0; int age=0; sscanf(sq,"%f,%d",&A,&age); const int k=frames-((getenv("DUMPAT")?atoi(getenv("DUMPAT")):30)-age); if(k>=0){ const float tt=k/60.f, o=A/0.02029f/31.4159f*expf(-10*tt)*sinf(31.4159f*tt); ox=o*0.825f; oy=o*0.565f; } }
      if(ox||oy){ auto pr=[&](float x,float y,float z,float o[2]){ float v[4],c[4]; for(int j=0;j<4;j++) v[j]=x*view[j]+y*view[4+j]+z*view[8+j]+view[12+j]; for(int j=0;j<4;j++) c[j]=v[0]*proj[j]+v[1]*proj[4+j]+v[2]*proj[8+j]+v[3]*proj[12+j]; o[0]=c[0]/c[3]; o[1]=c[1]/c[3]; }; float a[2],b[2]; pr(10,-142,4,a); pr(10-ox,-142-oy,4,b); s.pictureShift[0]=(b[0]-a[0])*0.5f; s.pictureShift[1]=(a[1]-b[1])*0.5f; } }
    if(const char*co=getenv("CAMOFF")){ float ox=0,oy=0; sscanf(co,"%f,%f",&ox,&oy); for(int c=0;c<3;c++) view[12+c]-=ox*view[c]+oy*view[4+c]; }
    if(const char*gl=getenv("GLIDE")){ // the camera moving steadily: units a frame; at the same place on frame DUMPAT
      const int gd=(getenv("DUMPAT")?atoi(getenv("DUMPAT")):30), ge=getenv("GSTOP")?atoi(getenv("GSTOP")):0; const float o=atof(gl)*((frames<gd-ge?frames:gd-ge)-(gd-ge)), ox=o*0.825f, oy=o*0.565f; for(int c=0;c<3;c++) view[12+c]-=ox*view[c]+oy*view[4+c]; }
    if(const char*sh=getenv("SHAKE")){ // the game's camera shake: "size,frames since it began": over and back 30 times a second, a quarter weaker each time
      float A=0; int age=0; sscanf(sh,"%f,%d",&A,&age); const int f0=(getenv("DUMPAT")?atoi(getenv("DUMPAT")):30)-age, n=(frames-f0)>=0?(frames-f0)/2:-1;
      if(n>=0){ float o=A*powf(0.75f,(float)n); if(const char*sw=getenv("SWAY")){ float hz=5,dk=8.6f; sscanf(sw,"%f,%f",&hz,&dk); const float tt=(frames-f0)/60.f, w=6.2832f*hz, tp=atanf(w/dk)/w, pk=expf(-dk*tp)*sinf(w*tp); o=A*expf(-dk*tt)*sinf(w*tt)/pk; if(A*expf(-dk*tt)<0.05f) o=0; } if(fabsf(o)>1e-4f){ if((n&1)&&!getenv("SWAY")) o=-o; const float ang=getenv("SHAKEDIR")?atof(getenv("SHAKEDIR")):0.6f, ox=o*cosf(ang), oy=o*sinf(ang); for(int c=0;c<3;c++) view[12+c]-=ox*view[c]+oy*view[4+c]; } } }
    float ident[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    dev->SetTransform(D3DTS_VIEW,(D3DMATRIX*)view); dev->SetTransform(D3DTS_PROJECTION,(D3DMATRIX*)proj); dev->SetTransform(D3DTS_WORLD,(D3DMATRIX*)ident);
    auto drawLine=[&](){ // a rally-point line as the game draws it: additive, no depth test, no depth write, above the ground
      struct LV{ float x,y,z; DWORD c; float u,v; }; LV lv[64]; static IDirect3DTexture8*ltex=nullptr;
      if(!ltex){ dev->CreateTexture(4,4,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&ltex); D3DLOCKED_RECT lr; ltex->LockRect(0,&lr,nullptr,0); for(int y=0;y<4;y++) for(int x=0;x<4;x++) ((DWORD*)((BYTE*)lr.pBits+y*lr.Pitch))[x]=0xffffffff; ltex->UnlockRect(0); } int n=0; const float x0=-250,y0=-40,x1=250,y1=40,hw=1.5f; const DWORD col=0xff4080ff;
      for(int i=0;i<=15;i++){ float f=i/15.f; float x=x0+(x1-x0)*f, y=y0+(y1-y0)*f; float z=groundZ(x,y)+12; float nx=-(y1-y0), ny=(x1-x0); float nl=sqrtf(nx*nx+ny*ny); nx*=hw/nl; ny*=hw/nl;
        lv[n++]={x-nx,y-ny,z,col,f,0}; lv[n++]={x+nx,y+ny,z,col,f,1}; }
      if(getenv("LINETEX")) dev->SetTexture(0,ltex); else dev->SetTexture(0,nullptr); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1); dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);
      dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1); dev->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
      dev->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE); dev->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE); dev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
      dev->SetRenderState(D3DRS_ZFUNC,D3DCMP_ALWAYS); dev->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
      dev->SetVertexShader(D3DFVF_XYZ|D3DFVF_DIFFUSE|D3DFVF_TEX1); dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,n-2,lv,sizeof(LV));
      dev->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL); dev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA); dev->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
      dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE); dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE); dev->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);
      dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_MODULATE); dev->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE); dev->SetRenderState(D3DRS_ZWRITEENABLE,TRUE); dev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE); dev->SetTexture(0,nullptr); dev->SetVertexShader(FVF); };
    dev->SetRenderState(D3DRS_ZENABLE,TRUE); dev->SetRenderState(D3DRS_ZWRITEENABLE,TRUE); dev->SetRenderState(D3DRS_LIGHTING,FALSE); dev->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE); dev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
    dev->SetVertexShader(FVF); dev->SetStreamSource(0,tvb,sizeof(V));
    if(ttvb){ dev->SetVertexShader(PFVF); dev->SetStreamSource(0,ttvb,sizeof(PV)); dev->SetTexture(0,ttex); dev->SetTextureStageState(0,D3DTSS_MINFILTER,D3DTEXF_LINEAR); dev->SetTextureStageState(0,D3DTSS_MAGFILTER,D3DTEXF_LINEAR); dev->SetTextureStageState(0,D3DTSS_MIPFILTER,getenv("MIPS")?D3DTEXF_POINT:D3DTEXF_NONE); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE); dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE); dev->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE); }
    if(ttvb&&terrPS){ dev->SetTexture(1,ttex); dev->SetPixelShader(terrPS); }
    if(ttvb&&gk[0]){ dev->SetTexture(0,gtex[0]); dev->SetTexture(1,gtex[1]); dev->SetTextureStageState(0,D3DTSS_MIPFILTER,D3DTEXF_LINEAR); for(int st=D3DTSS_MAGFILTER;st<=D3DTSS_MINFILTER;st++) dev->SetTextureStageState(1,(D3DTEXTURESTAGESTATETYPE)st,D3DTEXF_LINEAR); dev->SetTextureStageState(1,D3DTSS_MIPFILTER,D3DTEXF_LINEAR); dev->SetTextureStageState(1,D3DTSS_TEXCOORDINDEX,0); }
    static std::vector<IDirect3DTexture8*> many; const int nMany=getenv("MANYTEX")?atoi(getenv("MANYTEX")):0;
    if(nMany&&ttvb&&frames==(getenv("MANYAT")?atoi(getenv("MANYAT")):100)){ for(int q=0;q<nMany;q++){ IDirect3DTexture8*mt=nullptr; dev->CreateTexture(512,512,0,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&mt); diceFrom(1000+q); std::vector<DWORD> lv(512*512); for(int y=0;y<512;y++)for(int x=0;x<512;x++){ int v=90+60*sinf(x*0.05f*(1+q%5))*cosf(y*0.04f*(1+q%3))+dice()%50; lv[y*512+x]=0xff000000|(v<<16)|((v*3/4)<<8)|(v/2); }
        for(int L=0,sz=512;L<(int)mt->GetLevelCount();L++,sz=sz>1?sz/2:1){ D3DLOCKED_RECT r2; mt->LockRect(L,&r2,nullptr,0); for(int y=0;y<sz;y++) for(int x=0;x<sz;x++) ((DWORD*)((BYTE*)r2.pBits+y*r2.Pitch))[x]=lv[(size_t)(y*512/sz)*512+x*512/sz]; mt->UnlockRect(L); }
        char nm[32]; snprintf(nm,32,"many%02d.tga",q); GeneralsX::Graphics::nameTexture((IDirect3DBaseTexture8*)mt,nm); many.push_back(mt);} }
    for(size_t k=0;k<tib.size();k++){ if(!many.empty()) dev->SetTexture(0,many[(k+frames)%many.size()]); dev->SetIndices(tib[k],tibBase[k]); dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,(rowsPerChunk+1)*(N+1),0,tibCount[k]/3); }
    if(getenv("LINE")&&getenv("LINEEARLY")){ drawLine(); }
    if(ttvb&&terrPS){ dev->SetPixelShader(0); dev->SetTexture(1,nullptr); }
    if(ttvb){ dev->SetTexture(0,nullptr); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG2); dev->SetVertexShader(FVF); }
    dev->SetStreamSource(0,bvb,sizeof(V)); dev->SetIndices(bib,0);
    const bool matMode=getenv("MAT")!=nullptr;
    { GeneralsX::Graphics::SceneLightingSettings sl; sl.perPixelLighting=matMode; sl.materials=matMode&&atof(getenv("MAT"))>0; sl.materialStrength=matMode?atof(getenv("MAT")):1; sl.surfaceReflections=getenv("GLOSS")!=nullptr; sl.wetness=getenv("WETU")?atof(getenv("WETU")):0.0f; if(getenv("RELIEF")){ sl.relief=true; sl.reliefStrength=atof(getenv("RELIEF")); } if(getenv("CLOSE")){ sl.closeupDetail=true; sl.closeupDetailStrength=atof(getenv("CLOSE")); } sl.sunToward[0]=0.5f; sl.sunToward[1]=getenv("SUNFRONT")?0.6f:-0.45f; sl.sunToward[2]=0.74f; sl.sunDiffuse=0.75f; sl.sunAmbient=0.35f; if(const Hour*h=hourNow()){ for(int i=0;i<3;i++) sl.sunToward[i]=h->to[i]; sl.sunDiffuse=0.2126f*h->d[0]+0.7152f*h->d[1]+0.0722f*h->d[2]; sl.sunAmbient=0.2126f*h->a[0]+0.7152f*h->a[1]+0.0722f*h->a[2]; } if(ttex) GeneralsX::Graphics::markNativeTerrainTexture(ttex); if(gk[0]){ const bool hh=!getenv("NOHEIGHT"); for(int q=0;q<2;q++) GeneralsX::Graphics::markNativeTerrainTexture(gtex[q],hh); sl.groundHeightStrength=hh?(getenv("GDEPTH")?atof(getenv("GDEPTH")):1.0f):0; } if(getenv("AIUP")) GeneralsX::Graphics::setAiTextureUpscaling(true,(float)atof(getenv("AIUP")),getenv("AIMODEL")?getenv("AIMODEL"):"assets/upscaler/FamUpscaler.bin",getenv("AICACHE")?getenv("AICACHE"):""); GeneralsX::Graphics::setNativeSceneLighting(dev,sl);
      static bool prepDone=false; if(getenv("PREP") && !prepDone && GeneralsX::Graphics::aiTextureUpscaling().enabled){ prepDone=true; GeneralsX::Graphics::resetAiUpscalingPrepareProgress(); auto t0=std::chrono::steady_clock::now(); unsigned q0=GeneralsX::Graphics::prepareLoadedTexturesForUpscaling(); unsigned again=GeneralsX::Graphics::prepareLoadedTexturesForUpscaling(); uint32_t d=0,q=0; for(;;){ GeneralsX::Graphics::allowFullSpeedUpscaling(); GeneralsX::Graphics::aiUpscalingPrepareProgress(d,q); if(d>=q) break; std::this_thread::sleep_for(std::chrono::milliseconds(20)); } fprintf(stderr,"PREP queued %u (again %u), done %u/%u in %.2f s\n",q0,again,d,q,std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()); } }
    if(matMode){ dev->SetRenderState(D3DRS_LIGHTING,TRUE); dev->SetRenderState(D3DRS_AMBIENT,0xff606878); dev->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE,D3DMCS_MATERIAL); dev->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE,D3DMCS_MATERIAL);
      D3DLIGHT8 L={}; L.Type=D3DLIGHT_DIRECTIONAL; L.Diffuse={1.0f,0.95f,0.85f,1}; L.Direction={-0.5f,0.6f,-0.62f}; if(const Hour*h=hourNow()){ L.Diffuse={h->d[0],h->d[1],h->d[2],1}; L.Direction={-h->to[0],-h->to[1],-h->to[2]}; dev->SetRenderState(D3DRS_AMBIENT,0xff000000u|((DWORD)(h->a[0]*255)<<16)|((DWORD)(h->a[1]*255)<<8)|(DWORD)(h->a[2]*255)); } dev->SetLight(0,&L); dev->LightEnable(0,TRUE); }
    for(size_t k=0;k<boxes.size();k++){ B b=boxes[k];
      if(matMode){ static const float cols[4][3]={{0.55f,0.56f,0.58f},{0.62f,0.12f,0.08f},{0.07f,0.08f,0.1f},{0.2f,0.45f,0.15f}}; const float*c=cols[k%4]; D3DMATERIAL8 m={}; m.Diffuse={c[0],c[1],c[2],1}; m.Ambient=m.Diffuse; dev->SetMaterial(&m); } if(k%5==0) b.x+=15*sinf(t+k); float fz=(getenv("FLY")&&k%4==1)?atof(getenv("FLY")):0; if(fz>0){b.h=std::min(b.h,8.f);} float shx=0,shy=0; if(getenv("ROCKS")&&b.y<-300){ fz=-34; b.h+=34; shx=((int)(k*7)%13-6)*3.f; shy=((int)(k*5)%9-2)*3.5f; b.x-=shx*0.5f; b.y-=shy*0.5f; } float w[16]={b.sx,0,0,0, 0,b.sy,0,0, shx,shy,b.h,0, b.x,b.y,fz,1}; if(fz<0) fz=0; dev->SetTransform(D3DTS_WORLD,(D3DMATRIX*)w); dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,24,0,12);
      if(fz>0&&getenv("ROTOR")){ for(int bl=0;bl<2;bl++){ float ang=t*25.f+bl*1.5708f+k; float c=cosf(ang),sn=sinf(ang); float L=40,Wd=1.5f; float cx=b.x+b.sx*0.5f,cy=b.y+b.sy*0.5f; float r[16]={L*c,L*sn,0,0, -Wd*sn,Wd*c,0,0, 0,0,0.5f,0, cx-(0.5f*L*c-0.5f*Wd*sn), cy-(0.5f*L*sn+0.5f*Wd*c), fz+b.h+2,1}; dev->SetTransform(D3DTS_WORLD,(D3DMATRIX*)r); dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,24,0,12);} } }
    if(matMode){
      static IDirect3DVertexBuffer8*svb=nullptr; static IDirect3DIndexBuffer8*sib=nullptr; static int sN=0, sI=0;
      if(!svb){ const int R=24,C=48; std::vector<V> sv; std::vector<WORD> si;
        for(int r=0;r<=R;r++) for(int c=0;c<=C;c++){ float th=3.14159f*r/R, ph=6.28318f*c/C; float x=sinf(th)*cosf(ph), y=sinf(th)*sinf(ph), z=cosf(th); sv.push_back({x,y,z,x,y,z,0xffffffff}); }
        for(int r=0;r<R;r++) for(int c=0;c<C;c++){ WORD i0=r*(C+1)+c, i1=i0+1, i2=i0+C+1, i3=i2+1; si.insert(si.end(),{i0,i2,i1,i1,i2,i3}); }
        sN=(int)sv.size(); sI=(int)si.size();
        dev->CreateVertexBuffer(sN*sizeof(V),D3DUSAGE_WRITEONLY,FVF,D3DPOOL_MANAGED,&svb); BYTE*q; svb->Lock(0,0,&q,0); memcpy(q,sv.data(),sN*sizeof(V)); svb->Unlock();
        dev->CreateIndexBuffer(sI*2,D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&sib); sib->Lock(0,0,&q,0); memcpy(q,si.data(),sI*2); sib->Unlock(); }
      dev->SetStreamSource(0,svb,sizeof(V)); dev->SetIndices(sib,0);
      static const float cols[4][3]={{0.55f,0.56f,0.58f},{0.62f,0.12f,0.08f},{0.07f,0.08f,0.1f},{0.2f,0.45f,0.15f}};
      for(int k=0;k<4;k++){ const float*c=cols[k]; D3DMATERIAL8 m={}; m.Diffuse={c[0],c[1],c[2],1}; m.Ambient=m.Diffuse; dev->SetMaterial(&m);
        const float rr=26; float w[16]={rr,0,0,0, 0,rr,0,0, 0,0,rr,0, pan-150+100.f*k,-260,rr+4,1}; dev->SetTransform(D3DTS_WORLD,(D3DMATRIX*)w); dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,sN,0,sI/3); }
    }
    if(getenv("TANKS")){ static TankGpu TGs[64]; static const std::vector<int> ds=tankDesigns(); static const float cols[4][3]={{0.1f,0.25f,0.85f},{0.8f,0.1f,0.08f},{0.1f,0.6f,0.15f},{0.9f,0.75f,0.1f}}; const int n=atoi(getenv("TANKS"));
      for(int i=0;i<n;i++){ float x,y,a,ta; if(n<=6){ static const float px[6]={-24,8,38,-12,22,52},py[6]={-150,-160,-146,-118,-116,-120},yw[6]={-1.0f,-2.3f,0.4f,2.2f,-0.4f,3.4f},tw[6]={0.2f,0.6f,0,-0.5f,0,0.3f}; x=px[i];y=py[i];a=yw[i];ta=tw[i]; } else { x=-300+(i%16)*40; y=-250+(i/16)*34; a=i*0.7f; ta=i*0.3f; } if(getenv("LAYOUT")){ static std::vector<std::array<float,3>> lay=[]{ std::vector<std::array<float,3>> o; const char*c=getenv("LAYOUT"); float q[3]; while(sscanf(c,"%f,%f,%f",q,q+1,q+2)==3){ o.push_back({q[0],q[1],q[2]}); c=strchr(c,';'); if(!c) break; c++; } return o; }(); if(i<(int)lay.size()){ x=lay[i][0];y=lay[i][1];a=lay[i][2];ta=0; } } float gz=6*sinf(x*0.02f)*cosf(y*0.017f); if(getenv("MOVX")){ static const float mvx=atof(getenv("MOVX")); static const int da=getenv("DUMPAT")?atoi(getenv("DUMPAT")):30; x+=mvx*(frames-da)*((getenv("MIX")&&(i&1))?-1.f:1.f); } if(getenv("FLYZ")){ const float ground=gz; gz+=atof(getenv("FLYZ")); if(i==0) s.airborneCount=0; if(s.airborneCount<kMaxPostFXAirborne){ auto&q=s.airborne[s.airborneCount++]; q.position[0]=x;q.position[1]=y;q.position[2]=gz;q.ground=ground;q.radius=30; } } const int kd=i%(int)ds.size(),kc=getenv("ALLBLUE")?0:i%4; TankGpu&TG=TGs[(kd*4+kc)%64]; if(!TG.made) TG.design=ds[kd]; memcpy(TG.team,cols[kc],12); drawTank(dev,TG,x,y,gz+0.05f,a,ta,cols[kc],n<=6&&i==4&&!getenv("NOWRECK")?2:0); } 
      // FREED=1: a texture and its material map are let go of while they are being drawn with, then other shaders come and go
      if(getenv("FREED")){ const FT::Picture&pic=tankPic[FT::pictureOf(ds[0],{})]; IDirect3DTexture8*mine=nullptr; dev->CreateTexture(64,64,0,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&mine); GeneralsX::Graphics::setTextureSurface(mine,pic.size,pic.color,pic.materialSize,pic.material);
        const auto all=tankTex; for(auto&q:tankTex) q.second=mine; drawTank(dev,TGs[0],60,-170,8,0,0,cols[0],0); tankTex=all; mine->Release();
        dev->SetStreamSource(0,bvb,sizeof(V)); dev->SetIndices(bib,0); dev->SetVertexShader(FVF); if(terrPS){ dev->SetTexture(0,ttex); dev->SetTexture(1,ttex); dev->SetPixelShader(terrPS); dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,24,0,12); dev->SetPixelShader(0); dev->SetTexture(0,nullptr); dev->SetTexture(1,nullptr); dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,24,0,12); } }
      dev->SetStreamSource(0,bvb,sizeof(V)); }
    if(getenv("STENCIL")){ dev->SetRenderState(D3DRS_STENCILENABLE,TRUE); dev->SetRenderState(D3DRS_STENCILFUNC,D3DCMP_ALWAYS); dev->SetRenderState(D3DRS_STENCILREF,8); dev->SetRenderState(D3DRS_STENCILMASK,0xffffffff); dev->SetRenderState(D3DRS_STENCILWRITEMASK,0xffffffff); dev->SetRenderState(D3DRS_STENCILPASS,D3DSTENCILOP_REPLACE); dev->SetRenderState(D3DRS_STENCILFAIL,D3DSTENCILOP_KEEP); dev->SetRenderState(D3DRS_STENCILZFAIL,D3DSTENCILOP_KEEP); }
    if(getenv("CARS")){ // vehicles: corners that stay as they are, moved by their matrix
      static const float step=getenv("STEP")?atof(getenv("STEP")):0.45f; static const int da=getenv("DUMPAT")?atoi(getenv("DUMPAT")):30; dev->SetStreamSource(0,bvb,sizeof(V)); dev->SetIndices(bib,0); dev->SetVertexShader(FVF); dev->SetTexture(0,nullptr);
      D3DMATERIAL8 mt={}; mt.Diffuse={0,0,0,1}; mt.Ambient=mt.Diffuse; mt.Emissive={0.7f,0.05f,0.7f,1}; dev->SetMaterial(&mt);
      for(int m=0;m<atoi(getenv("CARS"));m++){ const float yaw=(m%3)*0.7f-0.4f+(m&1)*3.14f, go=getenv("FREEZE")?0:step*(frames-da), X=(m%8)*26-90+go*cosf(yaw), Y=-60+(m/8)*24+go*sinf(yaw), G=6*sinf(X*0.02f)*cosf(Y*0.017f), c=cosf(yaw), n=sinf(yaw), L=15, Wd=8, Hh=6; float w[16]={L*c,L*n,0,0, -Wd*n,Wd*c,0,0, 0,0,Hh,0, X,Y,G,1}; dev->SetTransform(D3DTS_WORLD,(D3DMATRIX*)w); dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,24,0,12); } }
    if(getenv("SQUAD")){ // soldiers: their corners written anew each frame, in world space, one buffer for all, every part a draw of its own
      static IDirect3DVertexBuffer8*mvb=nullptr; static IDirect3DIndexBuffer8*mib=nullptr; const int men=atoi(getenv("SQUAD")), parts=5; static const float step=getenv("STEP")?atof(getenv("STEP")):0.45f; static const int da=getenv("DUMPAT")?atoi(getenv("DUMPAT")):30;
      static const float bx[5][6]={{-0.9f,0.9f,-0.9f,0.9f,11.6f,13.9f},{-0.9f,0.9f,-1.5f,1.5f,7.6f,11.6f},{-0.6f,0.6f,0.1f,1.2f,0,7.6f},{-0.6f,0.6f,-1.2f,-0.1f,0,7.6f},{-1.9f,-0.9f,-1.1f,1.1f,8.2f,11.2f}}; static const float pc[5][3]={{0.05f,0.75f,0.8f},{0.7f,0.62f,0.45f},{0.15f,0.25f,0.6f},{0.15f,0.25f,0.6f},{0.45f,0.25f,0.1f}};
      if(!mvb){ dev->CreateVertexBuffer(men*parts*24*sizeof(V),D3DUSAGE_WRITEONLY|D3DUSAGE_DYNAMIC,FVF,D3DPOOL_DEFAULT,&mvb); std::vector<WORD> ix; for(int p=0;p<parts;p++) for(int f=0;f<6;f++){ WORD o=p*24+f*4; ix.insert(ix.end(),{o,(WORD)(o+1),(WORD)(o+2),o,(WORD)(o+2),(WORD)(o+3)}); } BYTE*q; dev->CreateIndexBuffer(ix.size()*2,D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&mib); mib->Lock(0,0,&q,0); memcpy(q,ix.data(),ix.size()*2); mib->Unlock(); }
      V*v; mvb->Lock(0,0,(BYTE**)&v,D3DLOCK_DISCARD);
      for(int m=0;m<men;m++){ const bool still=getenv("STAND")!=nullptr; const float yaw=(m%3)*0.7f-0.4f+(m&1)*3.14f, go=(still||getenv("FREEZE"))?0:step*(frames-da), X=(m%8)*26-90+go*cosf(yaw), Y=-60+(m/8)*24+go*sinf(yaw), G=6*sinf(X*0.02f)*cosf(Y*0.017f), sw=still?0:0.6f*sinf((getenv("FREEZE")?da:frames)*0.28f+m);
        for(int p=0;p<parts;p++){ const float*b=bx[p]; const float an=p==2?sw:p==3?-sw:0; static const int fc[6][4]={{0,2,3,1},{4,5,7,6},{0,1,5,4},{2,6,7,3},{0,4,6,2},{1,3,7,5}}; static const float fn[6][3]={{0,0,-1},{0,0,1},{0,-1,0},{0,1,0},{-1,0,0},{1,0,0}};
          for(int f=0;f<6;f++) for(int c=0;c<4;c++){ const int k=fc[f][c]; float x=b[k&1],y=b[2+((k>>1)&1)],z=b[4+(k>>2)]; const float dz=z-7.6f, x2=x*cosf(an)-dz*sinf(an), z2=an!=0?7.6f+x*sinf(an)+dz*cosf(an):z; *v++={X+x2*cosf(yaw)-y*sinf(yaw),Y+x2*sinf(yaw)+y*cosf(yaw),G+z2,fn[f][0]*cosf(yaw)-fn[f][1]*sinf(yaw),fn[f][0]*sinf(yaw)+fn[f][1]*cosf(yaw),fn[f][2],0xffffffff}; } } }
      mvb->Unlock(); dev->SetTransform(D3DTS_WORLD,(D3DMATRIX*)ident); dev->SetStreamSource(0,mvb,sizeof(V)); dev->SetVertexShader(FVF); dev->SetTexture(0,nullptr);
      for(int m=0;m<men;m++){ dev->SetIndices(mib,m*parts*24); for(int p=0;p<parts;p++){ D3DMATERIAL8 mt={}; mt.Diffuse={pc[p][0],pc[p][1],pc[p][2],1}; mt.Ambient=mt.Diffuse; if(getenv("FLAT")){ mt.Diffuse={0,0,0,1}; mt.Ambient=mt.Diffuse; mt.Emissive={0.7f,0.05f,0.7f,1}; } dev->SetMaterial(&mt); dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,p*24,24,p*36,12); } } dev->SetStreamSource(0,bvb,sizeof(V)); }
    if(getenv("STENCIL")) dev->SetRenderState(D3DRS_STENCILENABLE,FALSE);
    dev->SetTransform(D3DTS_WORLD,(D3DMATRIX*)ident);
    if(matMode){ dev->SetRenderState(D3DRS_LIGHTING,FALSE); }
    if(getenv("TREES")){ static TestTrees TT; static bool made=false; if(!made){ made=true; const bool dk=getenv("DARK")!=nullptr; const float st[3]={0.5f,getenv("SUNFRONT")?0.6f:-0.45f,0.74f}, lk[3]={0,0.82f,-0.57f}; float td=dk?0.12f:0.75f,ta=dk?0.12f:0.35f; float s2[3]={st[0],st[1],st[2]}; if(const Hour*h=hourNow()){ for(int i=0;i<3;i++) s2[i]=h->to[i]; td=0.2126f*h->d[0]+0.7152f*h->d[1]+0.0722f*h->d[2]; ta=0.2126f*h->a[0]+0.7152f*h->a[1]+0.0722f*h->a[2]; } buildTrees(dev,TT,atof(getenv("TREES")),s2,lk,td,ta); } drawTrees(dev,TT); }
    setNativeWaterCapture(dev,true);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE); dev->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA); dev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA); dev->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
    static WORD qi[6]={0,1,2,0,2,3}; static IDirect3DIndexBuffer8*wib=nullptr; if(!wib){ dev->CreateIndexBuffer(12,D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&wib); BYTE*p; wib->Lock(0,0,&p,0); memcpy(p,qi,12); wib->Unlock(); }
    dev->SetStreamSource(0,wvb,sizeof(V)); dev->SetIndices(wib,0); dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,4,0,2);
    setNativeWaterCapture(dev,false);
    if(getenv("LINE")&&!getenv("LINEEARLY")) drawLine();
    // particles: 24 additive fire blobs at the lights, 24 alpha-blended smoke puffs, billboards
    if(getenv("ATLAS")){
      // The game's particle path with the texture atlas: one premultiplied batch (One / InvSrcAlpha),
      // smoke and additive fire (alpha 0) together, sprites rotated, second UV set = sprite corners.
      static IDirect3DTexture8*atex=nullptr; static IDirect3DVertexBuffer8*avb=nullptr;
      struct AV{ float x,y,z; DWORD c; float u,v,u1,v1; }; const DWORD AFVF=D3DFVF_XYZ|D3DFVF_DIFFUSE|D3DFVF_TEX2;
      if(!atex){ dev->CreateTexture(256,256,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&atex); D3DLOCKED_RECT lr; atex->LockRect(0,&lr,nullptr,0);
        for(int y=0;y<256;y++)for(int x=0;x<256;x++){ int cell=(y/64)*4+(x/64); float dx=((x%64)-31.5f)/31.5f, dy=((y%64)-31.5f)/31.5f; float a=1.f;
          if(cell==5||cell==6){ a=fmaxf(0.f,1-sqrtf(dx*dx+dy*dy)); a=a*a; }
          DWORD A=(DWORD)(a*255); ((DWORD*)((BYTE*)lr.pBits+y*lr.Pitch))[x]=(A<<24)|(A<<16)|(A<<8)|A; }
        atex->UnlockRect(0); dev->CreateVertexBuffer(4*64*sizeof(AV),D3DUSAGE_WRITEONLY|D3DUSAGE_DYNAMIC,AFVF,D3DPOOL_DEFAULT,&avb); }
      setNativeParticleCapture(dev,true);
      float rx=view[0], ry=view[4], rz=view[8], ux=view[1], uy=view[5], uz=view[9];
      float rot0=getenv("ROT")?atof(getenv("ROT")):0.f;
      AV*pv; avb->Lock(0,0,(BYTE**)&pv,D3DLOCK_DISCARD);
      for(int i=0;i<48;i++){ bool fire=i<12; int L=i%4; float cx=s.lights[L].position[0]+((i*37)%23-11)*2.5f, cy=s.lights[L].position[1]+((i*53)%19-9)*2.5f, cz=fire?4.f+(i%5)*3:20.f+(i%6)*8; float sz=fire?10.f:30.f+(i%4)*8;
        float al=fire?0.f:0.75f; DWORD c=fire?0x00ff9040:((DWORD)(al*255)<<24|(DWORD)(al*0x80)<<16|(DWORD)(al*0x80)<<8|(DWORD)(al*0x80));
        float ang=rot0+i*0.7f; float ca=cosf(ang), sa=sinf(ang);
        float cs[4][2]={{-1,-1},{1,-1},{1,1},{-1,1}}; float uvs[4][2]={{0,1},{1,1},{1,0},{0,0}}; int cell=fire?6:5; float u0=(cell%4)*0.25f, v0=(cell/4)*0.25f;
        for(int k=0;k<4;k++){ float ox=cs[k][0]*ca-cs[k][1]*sa, oy=cs[k][0]*sa+cs[k][1]*ca;
          pv[i*4+k]={cx+(rx*ox+ux*oy)*sz, cy+(ry*ox+uy*oy)*sz, cz+(rz*ox+uz*oy)*sz, c, u0+uvs[k][0]*0.25f, v0+uvs[k][1]*0.25f, getenv("NOCORNER")?0.f:uvs[k][0], getenv("NOCORNER")?0.f:uvs[k][1]}; } }
      avb->Unlock();
      dev->SetTexture(0,atex); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE); dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE); dev->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);
      dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_MODULATE); dev->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE); dev->SetTextureStageState(0,D3DTSS_ALPHAARG2,D3DTA_DIFFUSE);
      dev->SetTextureStageState(1,D3DTSS_TEXCOORDINDEX,1);
      dev->SetVertexShader(AFVF); dev->SetStreamSource(0,avb,sizeof(AV)); dev->SetIndices(pib,0);
      dev->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE); dev->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
      dev->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_ONE); dev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
      dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,192,0,96);
      dev->SetTexture(0,nullptr); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG2); dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG2);
      setNativeParticleCapture(dev,false);
      dev->SetVertexShader(FVF);
    } else
    if(!getenv("NOPART")){
      setNativeParticleCapture(dev,true);
      float rx=view[0], ry=view[4], rz=view[8], ux=view[1], uy=view[5], uz=view[9];
      PV*pv; pvb->Lock(0,0,(BYTE**)&pv,D3DLOCK_DISCARD);
      for(int i=0;i<48;i++){ bool fire=i<24; int L=i%4; float cx=baseL[L][0]+((i*37)%23-11)*1.5f, cy=baseL[L][1]+((i*53)%19-9)*1.5f, cz=fire?4.f+(i%5)*3:14.f+(i%6)*6; float sz=fire?10.f+(i%3)*4:(getenv("BIGSMOKE")?40.f+(i%4)*10:24.f+(i%4)*6); if(!fire&&getenv("BIGSMOKE")) cz+=20;
        const char*tox=getenv("TOXIN"); if(tox&&fire){ cx=-60+(i%6)*30; cy=-70+(i/6)*28; sz=26; cz=atof(tox); } if(const char*pa=getenv("PARTAT")){ float ox=0,oy=0; sscanf(pa,"%f,%f",&ox,&oy); cx+=ox; cy+=oy; }
        DWORD c=fire?(tox?0xc08020ff:0xc0ff9040):(getenv("BIGSMOKE")?0xd0909090:0x70606060); float cs[4][2]={{-1,-1},{1,-1},{1,1},{-1,1}}; float uvs[4][2]={{0,1},{1,1},{1,0},{0,0}};
        for(int k=0;k<4;k++) pv[i*4+k]={cx+(rx*cs[k][0]+ux*cs[k][1])*sz, cy+(ry*cs[k][0]+uy*cs[k][1])*sz, cz+(rz*cs[k][0]+uz*cs[k][1])*sz, c, uvs[k][0], uvs[k][1]}; }
      pvb->Unlock();
      dev->SetTexture(0,ptex); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE); dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE); dev->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);
      dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_MODULATE); dev->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE); dev->SetTextureStageState(0,D3DTSS_ALPHAARG2,D3DTA_DIFFUSE);
      dev->SetVertexShader(PFVF); dev->SetStreamSource(0,pvb,sizeof(PV)); dev->SetIndices(pib,0);
      dev->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE); dev->SetRenderState(D3DRS_ZWRITEENABLE,FALSE);
      dev->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA); dev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
      dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,96,96,144,48);  // smoke (particles 24..47)
      dev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);
      dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,96,0,48);   // fire (verts 0..95)
      dev->SetTexture(0,nullptr); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG2); dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG2);
      setNativeParticleCapture(dev,false);
      dev->SetVertexShader(FVF);
    }
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE); dev->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
    if(getenv("SCENEDIM")){ struct QV{float x,y,z,w; DWORD c;}; const DWORD a=(DWORD)(255*atof(getenv("SCENEDIM")))<<24; QV q[4]={{0,0,0,1,a},{(float)W,0,0,1,a},{(float)W,(float)H,0,1,a},{0,(float)H,0,1,a}};
      dev->SetTexture(0,nullptr); dev->SetRenderState(D3DRS_ZENABLE,FALSE); dev->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE); dev->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA); dev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
      dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG2); dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG2); dev->SetVertexShader(D3DFVF_XYZRHW|D3DFVF_DIFFUSE); dev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,2,q,sizeof(QV));
      dev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE); dev->SetRenderState(D3DRS_ZENABLE,TRUE); }
    dev->EndScene();
    const bool dumpNow = dump && frames==(getenv("DUMPAT")?atoi(getenv("DUMPAT")):30);
    const bool viaScreen = getenv("SCREENDUMP")!=nullptr && (!getenv("PILLAR")||getenv("BLIT"));
    dev->SetRenderTarget(((dumpNow&&!viaScreen)||(dump&&getenv("PILLAR")))?outSurf:backBuf,nullptr); D3DVIEWPORT8 vp={0,0,(DWORD)W,(DWORD)H,0,1}; dev->SetViewport(&vp);
    if(dumpNow&&getenv("CAPTURE")) GeneralsX::Graphics::requestFrameCapture();
    const auto show=[&](IDirect3DTexture8*from){ struct BV{float x,y,z,w,u,v;}; BV q[4]={{-0.5f,-0.5f,0,1,0,0},{W-0.5f,-0.5f,0,1,1,0},{-0.5f,H-0.5f,0,1,0,1},{W-0.5f,H-0.5f,0,1,1,1}};
      dev->SetTexture(0,from); dev->SetRenderState(D3DRS_ZENABLE,FALSE); dev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE); dev->SetRenderState(D3DRS_LIGHTING,FALSE); dev->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE); dev->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1); dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
      dev->SetPixelShader(0); dev->SetVertexShader(D3DFVF_XYZRHW|D3DFVF_TEX1); dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(BV)); dev->SetTexture(0,nullptr); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG2); dev->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE); dev->SetRenderState(D3DRS_ZENABLE,TRUE); };
    // (a driver without our effects: the 3D view goes onto the screen as it is, like in the game)
    if(!applyNativePostFX(dev,sceneTex,s)) { static int warned=0; if(!warned++) printf("applyNativePostFX declined\n"); show(sceneTex); }
    dev->SetRenderTarget(backBuf,backDepth);
    if(getenv("BLIT")) show(outTex);
    if(getenv("HALF")){ struct QV{float x,y,z,w; DWORD c;}; QV q[4]={{0,0,0,1,0x80000000},{(float)W,0,0,1,0x80000000},{(float)W,(float)H,0,1,0x80000000},{0,(float)H,0,1,0x80000000}};
      dev->SetTexture(0,nullptr); dev->SetRenderState(D3DRS_ZENABLE,FALSE); dev->SetRenderState(D3DRS_ALPHABLENDENABLE,TRUE); dev->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA); dev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
      dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG2); dev->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE); dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG2); dev->SetTextureStageState(0,D3DTSS_ALPHAARG2,D3DTA_DIFFUSE); dev->SetVertexShader(D3DFVF_XYZRHW|D3DFVF_DIFFUSE); dev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,2,q,sizeof(QV));
      dev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE); dev->SetRenderState(D3DRS_ZENABLE,TRUE); }
    if(dumpNow){ IDirect3DSurface8*img=nullptr; dev->CreateImageSurface(W,H,D3DFMT_A8R8G8B8,&img); RECT r={0,0,W,H}; POINT p0={0,0};
      HRESULT hr=viaScreen?dev->GetFrontBuffer(img):dev->CopyRects(outSurf,&r,1,img,&p0); D3DLOCKED_RECT lr; if(hr==D3D_OK && img->LockRect(&lr,nullptr,D3DLOCK_READONLY)==D3D_OK){
        std::vector<uint8_t> px(W*H*4); for(int y=0;y<H;y++){ const uint8_t*row=(const uint8_t*)lr.pBits+y*lr.Pitch; for(int x=0;x<W;x++){ px[(y*W+x)*4]=row[x*4+2]; px[(y*W+x)*4+1]=row[x*4+1]; px[(y*W+x)*4+2]=row[x*4]; px[(y*W+x)*4+3]=255; } } img->UnlockRect();
        SDL_Surface*pic=SDL_CreateSurfaceFrom(W,H,SDL_PIXELFORMAT_RGBA32,px.data(),W*4); const bool kept=pic&&SDL_SaveBMP(pic,dump); SDL_DestroySurface(pic); if(!kept) printf("not saved: %s\n",SDL_GetError()); else printf("dumped %s\n",dump);
      } else printf("dump failed hr=%x\n",(unsigned)hr); }
    if(getenv("CPUTEST")){ auto spin=[](double ms){ auto t1=std::chrono::steady_clock::now(); while(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t1).count()<ms){} };
      { FAM_FRAME_TIME("outer 1 ms"); spin(1); { FAM_FRAME_TIME("inner 2 ms, 30 once"); spin(frames==200?30:2); } }
      static auto fl=std::chrono::steady_clock::now(); auto fn=std::chrono::steady_clock::now(); GeneralsX::Graphics::FrameCpuPart fp[32]; for(int i=0;i<FamFrameTimes::s_count;i++){ fp[i]={FamFrameTimes::s_parts[i].name,FamFrameTimes::s_parts[i].ms}; FamFrameTimes::s_parts[i].ms=0; } GeneralsX::Graphics::setFrameCpuTimes(fp,FamFrameTimes::s_count,std::chrono::duration<double,std::milli>(fn-fl).count()); fl=fn; }
    { static auto pw=std::chrono::steady_clock::now(); auto nw=std::chrono::steady_clock::now(); static double mx=0; static int over=0; double ms=std::chrono::duration<double,std::milli>(nw-pw).count(); pw=nw; if(getenv("MANYTEX")&&frames>101){ if(ms>mx){mx=ms;} if(ms>16.7) over++; if((SDL_GetTicks()-t0)>(seconds-0.5)*1000){ static bool once=false; if(!once){ once=true; printf("after the textures appear: longest frame %.1f ms, %d frames over 16.7 ms\n",mx,over);} } } }
    dev->Present(nullptr,nullptr,nullptr,nullptr); frames++;
    if(isGraphicsCardLost()){ printf("the graphics card is lost\n"); for(const auto&f:getGraphicsCardLostFacts()) printf("  %s: %s\n",f.first.c_str(),f.second.c_str()); fflush(stdout); break; }
  }
  printf("frames %d (%.1f fps)\n",frames,frames/seconds);
  return 0; }
