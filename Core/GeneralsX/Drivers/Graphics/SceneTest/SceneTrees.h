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

#pragma once

#include "GraphicsDriver/FamLeaves.h"

#include <algorithm>
#include <chrono>
namespace FL=GeneralsX::Graphics::FamLeaves;
struct TV{ float x,y,z; DWORD c; float u,v; };
struct TestTrees{ IDirect3DTexture8*tex=nullptr; IDirect3DVertexBuffer8*vb=nullptr; IDirect3DIndexBuffer8*ib=nullptr; int nv=0,ni=0; };
static float tnoise(float x,float y,int s){ auto h=[&](int a,int b){ unsigned n=(unsigned)(a*374761393+b*668265263+s*974711); n=(n^(n>>13))*1274126177u; return ((n^(n>>16))&1023)/1023.f; }; int ix=(int)floorf(x),iy=(int)floorf(y); float fx=x-ix,fy=y-iy; float a=h(ix,iy)+(h(ix+1,iy)-h(ix,iy))*fx,b=h(ix,iy+1)+(h(ix+1,iy+1)-h(ix,iy+1))*fx; return a+(b-a)*fy; }

struct TOld{ const char*name; float w,h,crown; float c[3]; int shape; };
static const TOld tolds[8]={ {"PTMaple01",15,40,.7f,{60,90,40},0},{"PTDogwod02",15,30,.7f,{120,130,50},0},{"PTXBirch01",10,40,.7f,{80,110,50},0},
 {"PTSpruce01",10,30,.9f,{40,60,40},1},{"PTXPine05",10,50,.9f,{60,80,40},1},{"PTBush03",5,5,.9f,{70,100,40},0},{"PTDeadTree01",15,30,.8f,{100,80,60},3},{"PTPalm07",20,50,.4f,{80,110,50},0} };
static void buildTrees(IDirect3DDevice8*dev,TestTrees&T,float strength,const float sunT[3],const float look[3],float sunK,float ambK){
  const int A=1024; std::vector<uint8_t> px(A*A*4,0); FL::Crown C[8]; std::vector<float> P[8],U[8]; FL::Mesh M[8];
  for(int k=0;k<8;k++){ const TOld&o=tolds[k]; const int ox=(k%4)*256,oy=(k/4)*256;
   for(int y=0;y<256;y++)for(int x=0;x<256;x++){ float u=x/255.f*2-1,t=1-y/255.f,nn=tnoise(x/11.f,y/11.f,k)*.6f+tnoise(x/5.f,y/5.f,k+9)*.4f; float ct=(t-(1-o.crown))/o.crown; bool leaf=false; if(o.shape==0) leaf=ct>0&&u*u*.95f+(2*ct-1)*(2*ct-1)<.7f+.5f*nn; if(o.shape==1) leaf=ct>0&&fabsf(u)<(1-ct)*(.75f+.4f*nn); bool twig=o.shape==3&&ct>0&&u*u+(2*ct-1)*(2*ct-1)<1&&nn>.45f; bool wood=fabsf(u)<.05f&&t<.8f; if(!leaf&&!wood&&!twig)continue; float d=.6f+.7f*tnoise(x/6.f,y/6.f,k+50); const float bk[3]={92,72,52}; const float*c=leaf||twig?o.c:bk; uint8_t*p=&px[((size_t)(oy+y)*A+ox+x)*4]; for(int q=0;q<3;q++) p[2-q]=(uint8_t)std::min(255.f,c[q]*d); p[3]=255; }
   for(int q=0;q<2;q++){ for(int c=0;c<4;c++){ float s=(c==1||c==2)?1:-1; P[k].insert(P[k].end(),{q?0:s*o.w,q?s*o.w:0,c>=2?o.h:0}); U[k].insert(U[k].end(),{(ox+(s>0?255.5f:.5f))/A,(oy+(c>=2?.5f:255.5f))/A}); } for(unsigned i:{0u,1u,2u,0u,2u,3u}) M[k].index.push_back(q*4+i); } M[k].position=P[k].data();M[k].uv=U[k].data();M[k].vertexCount=8; }
  std::vector<uint8_t> sh; for(int k=0;k<7;k++){ FL::makeSheet((FL::Sheet)k,sh); int ox=(k%4)*256,oy=512+(k/4)*256; for(int y=0;y<256;y++) memcpy(&px[((size_t)(oy+y)*A+ox)*4],&sh[y*256*4],256*4); }
  auto t0=std::chrono::steady_clock::now(); for(int k=0;k<8;k++){ FL::Picture pic; pic.bgra=px.data();pic.width=pic.height=A;pic.pitch=A*4;pic.reach=256; bool ok=FL::grow(FL::kindFromName(tolds[k].name),M[k],pic,C[k]); printf("%s grown %d\n",tolds[k].name,ok); }
  printf("growing took %.2f ms\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()*1000);
  dev->CreateTexture(A,A,0,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&T.tex); std::vector<uint8_t> lv=px; int sz=A; float want[16];
  for(int b=0;b<16;b++) want[b]=FL::coverage(&px[((size_t)(b/4)*256*A+(b%4)*256)*4],A*4,256,256,96);
  for(int L=0;L<(int)T.tex->GetLevelCount();L++){ if(L){ std::vector<uint8_t> m((size_t)(sz/2)*(sz/2)*4); for(int y=0;y<sz/2;y++)for(int x=0;x<sz/2;x++)for(int c=0;c<4;c++) m[((size_t)y*(sz/2)+x)*4+c]=(lv[((size_t)2*y*sz+2*x)*4+c]+lv[((size_t)2*y*sz+2*x+1)*4+c]+lv[((size_t)(2*y+1)*sz+2*x)*4+c]+lv[((size_t)(2*y+1)*sz+2*x+1)*4+c]+2)/4; lv.swap(m); sz/=2; }
    std::vector<uint8_t> o=lv; int tl=256>>L; if(L&&strength>0&&tl>=4) for(int b=0;b<16;b++) FL::matchCoverage(&o[((size_t)(b/4)*tl*sz+(b%4)*tl)*4],sz*4,tl,tl,96,want[b]);
    D3DLOCKED_RECT lr; T.tex->LockRect(L,&lr,nullptr,0); for(int y=0;y<sz;y++) memcpy((BYTE*)lr.pBits+y*lr.Pitch,&o[(size_t)y*sz*4],sz*4); T.tex->UnlockRect(L); }
  std::vector<TV> V; std::vector<WORD> I; diceFrom(11); auto t1=std::chrono::steady_clock::now(); int trees=0; const int per=getenv("TREEN")?atoi(getenv("TREEN")):60;
  for(int i=0;i<per&&V.size()<64000;i++){ float x=-330+660.f*(dice()%1000)/1000,y=-330+560.f*(dice()%1000)/1000; int k=dice()%8; if(i<8){ x=-130+i*38; y=-215-(i&1)*22; k=i; } float a=6.28f*(dice()%1000)/1000,sc=0.8f+0.4f*(dice()%1000)/1000,cs=cosf(a),sn=sinf(a); float gz=6*sinf(x*0.02f)*cosf(y*0.017f)-0.5f; const FL::Crown&cr=C[k]; bool full=strength>0&&!cr.limbs.empty();
    FL::Light L; for(int c=0;c<3;c++) L.ambient[c]=ambK; L.sun[0]=sunK;L.sun[1]=sunK*0.95f;L.sun[2]=sunK*0.85f; auto turn=[&](const float*v,float*o){ o[0]=v[0]*cs+v[1]*sn;o[1]=v[1]*cs-v[0]*sn;o[2]=v[2]; }; turn(sunT,L.toSun); turn(look,L.look);
    auto put=[&](const float*p,const float*col,float u,float v){ auto q=[](float f){ return (DWORD)std::clamp(f*255,0.f,255.f); }; V.push_back({x+(p[0]*cs-p[1]*sn)*sc,y+(p[1]*cs+p[0]*sn)*sc,gz+p[2]*sc,0xff000000|(q(col[0])<<16)|(q(col[1])<<8)|q(col[2]),u,v}); };
    auto uvOf=[&](FL::Sheet s,const float*uv,float*o){ int n=(int)s; o[0]=((n%4)+uv[0])*.25f; o[1]=(2+(n/4)+uv[1])*.25f; };
    size_t b=V.size(); if(!full){ for(size_t j=0;j<M[k].vertexCount;j++){ float col[3]; for(int c=0;c<3;c++) col[c]=ambK+sunK*L.toSun[2]; put(&P[k][j*3],col,U[k][j*2],U[k][j*2+1]); } for(unsigned j:M[k].index) I.push_back(b+j); }
    else { for(const FL::Solid&s:cr.solid){ float l[3],uv[2]; FL::shadeSolid(cr,L,s,l); for(int q=0;q<3;q++) l[q]*=s.color[q]/255.f/FL::kSheetMean; uvOf(s.sheet,s.uv,uv); put(s.position,l,uv[0],uv[1]); } for(auto j:cr.index) I.push_back(b+j);
      size_t n=FL::cardCount(cr,strength); for(size_t j=0;j<n;j++){ const FL::Card&cd=cr.cards[j]; FL::Corner co[4]; FL::corners(cd,L.look,co); b=V.size(); for(unsigned c=0;c<4;c++){ float s[3],uv[2]; FL::shade(cr,L,co[c].position,cd.round,s); for(int q=0;q<3;q++) s[q]*=co[c].bright*cd.color[q]/255.f/FL::kSheetMean; uvOf(cd.sheet,co[c].uv,uv); put(co[c].position,s,uv[0],uv[1]); } for(unsigned q:{0u,1u,2u,0u,2u,3u}) I.push_back(b+q); } }
    trees++; }
  printf("%d trees, %zu vertices, filled in %.2f ms\n",trees,V.size(),std::chrono::duration<double>(std::chrono::steady_clock::now()-t1).count()*1000);
  T.nv=V.size();T.ni=I.size(); BYTE*q; dev->CreateVertexBuffer(T.nv*sizeof(TV),D3DUSAGE_WRITEONLY,D3DFVF_XYZ|D3DFVF_DIFFUSE|D3DFVF_TEX1,D3DPOOL_MANAGED,&T.vb); T.vb->Lock(0,0,&q,0); memcpy(q,V.data(),T.nv*sizeof(TV)); T.vb->Unlock();
  dev->CreateIndexBuffer(T.ni*2,D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&T.ib); T.ib->Lock(0,0,&q,0); memcpy(q,I.data(),T.ni*2); T.ib->Unlock(); }
static void drawTrees(IDirect3DDevice8*dev,TestTrees&T){ dev->SetVertexShader(D3DFVF_XYZ|D3DFVF_DIFFUSE|D3DFVF_TEX1); dev->SetStreamSource(0,T.vb,sizeof(TV)); dev->SetIndices(T.ib,0); dev->SetTexture(0,T.tex);
  dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE); dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE); dev->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE); dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1); dev->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);
  dev->SetTextureStageState(0,D3DTSS_MINFILTER,D3DTEXF_LINEAR); dev->SetTextureStageState(0,D3DTSS_MAGFILTER,D3DTEXF_LINEAR); dev->SetTextureStageState(0,D3DTSS_MIPFILTER,D3DTEXF_LINEAR);
  dev->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE); dev->SetRenderState(D3DRS_ALPHATESTENABLE,TRUE); dev->SetRenderState(D3DRS_ALPHAREF,0x60); dev->SetRenderState(D3DRS_ALPHAFUNC,D3DCMP_GREATEREQUAL);
  dev->SetRenderState(D3DRS_ZBIAS,1);
  dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,T.nv,0,T.ni/3); dev->SetRenderState(D3DRS_ZBIAS,0); dev->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE); dev->SetTexture(0,nullptr); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG2); dev->SetVertexShader(D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_DIFFUSE); }
