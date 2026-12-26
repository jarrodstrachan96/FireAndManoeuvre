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
#include "GraphicsDriver/FamModel.h"
#include <chrono>
#include <algorithm>
#include <map>
#include <thread>
#include <cstring>
namespace FT=GeneralsX::Graphics::FamModel;
struct KV{ float x,y,z,nx,ny,nz; DWORD c; float u,v; }; static const DWORD KFVF=D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_DIFFUSE|D3DFVF_TEX1;
struct TankGpu{ struct P{ IDirect3DVertexBuffer8*vb; IDirect3DIndexBuffer8*ib; int nv,ni,surf,joint; std::string name; }; std::vector<P> p[3]; int design=0; float px=0,py=0; float team[3]={0.1f,0.25f,0.85f}; bool made=false; };
static std::map<int,FT::Picture> tankPic; static std::map<int,IDirect3DTexture8*> tankTex;
static std::vector<int> tankDesigns(){ std::vector<int> d; std::string s=getenv("DESIGNS")?getenv("DESIGNS"):"avleopard"; FT::Look w; size_t p; s+=","; while((p=s.find(','))!=std::string::npos){ int i=FT::find(s.substr(0,p).c_str(),w); if(i>=0) d.push_back(i); s=s.substr(p+1);} return d; }
static void tankPictures(){ auto d=tankDesigns(); std::vector<int> ps={FT::kTracks,FT::kLattice}; for(int i:d) ps.push_back(FT::pictureOf(i,{})); std::vector<std::thread> th; for(int i:ps) if(!tankPic.count(i)){ FT::Picture*q=&tankPic[i]; th.emplace_back([i,q]{ FT::makePicture(i,*q); }); } for(auto&t:th) t.join(); }
static void makeTank(IDirect3DDevice8*dev,TankGpu&T){ T.made=true; std::string n=FT::name(T.design); if(n=="avleopard") T.px=.5f; if(n=="avpaladin") T.px=-1.1f; if(n=="avhummer") T.px=-1.2f; if(n=="avtomahawk"){T.px=-2.3f;T.py=1.25f;} if(n=="avsentry") T.px=-2.6f;
  for(int w=0;w<3;w++){ std::vector<FT::Part> parts; FT::make(T.design,T.team,FT::Look{(FT::Wear)w},.262f,parts); for(auto&q:parts){ if(q.surface==FT::Light&&!strcmp(q.name,"LIGHTS")&&!getenv("DARK")) continue; if(!strcmp(q.name,"TURRET2")||!strcmp(q.name,"TUBES")) if(n=="avhummer") continue; TankGpu::P g; g.nv=q.vertices.size(); g.ni=q.index.size(); g.surf=q.surface; g.name=q.name; const std::string b=q.bones; g.joint=n!="avavnger"&&(b.find("TURRET")!=std::string::npos||b.find("BARREL")!=std::string::npos||b.find("MISSILE")!=std::string::npos||b.find("LASER")!=std::string::npos); std::vector<KV> v; for(auto&a:q.vertices) v.push_back({a.position[0],a.position[1],a.position[2],a.normal[0],a.normal[1],a.normal[2],0xff000000u|a.color[0]<<16|a.color[1]<<8|a.color[2],a.uv[0],a.uv[1]});
   BYTE*b2; dev->CreateVertexBuffer(g.nv*sizeof(KV),D3DUSAGE_WRITEONLY,KFVF,D3DPOOL_MANAGED,&g.vb); g.vb->Lock(0,0,&b2,0); memcpy(b2,v.data(),g.nv*sizeof(KV)); g.vb->Unlock(); dev->CreateIndexBuffer(g.ni*2,D3DUSAGE_WRITEONLY,D3DFMT_INDEX16,D3DPOOL_MANAGED,&g.ib); g.ib->Lock(0,0,&b2,0); memcpy(b2,q.index.data(),g.ni*2); g.ib->Unlock(); T.p[w].push_back(g); } }
  for(int k:{FT::pictureOf(T.design,{}),(int)FT::kTracks,(int)FT::kLattice}) if(!tankTex[k]){ FT::Picture&pic=tankPic[k]; dev->CreateTexture(64,64,0,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&tankTex[k]); printf("surface %s %d\n",FT::pictureName(k).c_str(),GeneralsX::Graphics::setTextureSurface(tankTex[k],pic.size,pic.color,pic.materialSize,pic.material)); } }
// at x,y; hull and turret turned; team colour
static void drawTank(IDirect3DDevice8*dev,TankGpu&T,float x,float y,float z,float yaw,float tyaw,const float*team,int wear=0){ if(!T.made) makeTank(dev,T);
  dev->SetVertexShader(KFVF); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_MODULATE); dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE); dev->SetTextureStageState(0,D3DTSS_COLORARG2,D3DTA_DIFFUSE);
  dev->SetTextureStageState(0,D3DTSS_MINFILTER,D3DTEXF_LINEAR); dev->SetTextureStageState(0,D3DTSS_MAGFILTER,D3DTEXF_LINEAR); dev->SetTextureStageState(0,D3DTSS_MIPFILTER,D3DTEXF_LINEAR); dev->SetTextureStageState(0,D3DTSS_ADDRESSU,D3DTADDRESS_WRAP); dev->SetTextureStageState(0,D3DTSS_ADDRESSV,D3DTADDRESS_WRAP);
  dev->SetRenderState(D3DRS_COLORVERTEX,TRUE); dev->SetRenderState(D3DRS_CULLMODE,getenv("TANKCULL")?atoi(getenv("TANKCULL")):D3DCULL_NONE);
  for(auto&g:T.p[wear]){ float c=cosf(yaw),s=sinf(yaw); float w[16]={c,s,0,0,-s,c,0,0,0,0,1,0,x,y,z,1};
    if(g.joint){ float a=yaw+tyaw,cc=cosf(a),ss=sinf(a),tx=T.px,ty=T.py; float m[16]={cc,ss,0,0,-ss,cc,0,0,0,0,1,0, x+c*tx-s*ty-(cc*tx-ss*ty), y+s*tx+c*ty-(ss*tx+cc*ty), z,1}; memcpy(w,m,64); }
    const bool tm=false; D3DMATERIAL8 m={}; if(tm) m.Diffuse={team[0],team[1],team[2],1}; else m.Diffuse={1,1,1,1}; m.Ambient=m.Diffuse; dev->SetMaterial(&m);
    dev->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE,tm?D3DMCS_MATERIAL:D3DMCS_COLOR1); dev->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE,tm?D3DMCS_MATERIAL:D3DMCS_COLOR1);
    dev->SetTransform(D3DTS_WORLD,(D3DMATRIX*)w); dev->SetTexture(0,tankTex[g.surf==FT::Track?(int)FT::kTracks:g.surf==FT::Lattice?(int)FT::kLattice:FT::pictureOf(T.design,{})]); dev->SetRenderState(D3DRS_ALPHATESTENABLE,g.surf==FT::Lattice); dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1); dev->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE); dev->SetRenderState(D3DRS_ALPHAREF,0x60); dev->SetRenderState(D3DRS_ALPHAFUNC,D3DCMP_GREATEREQUAL); if(g.surf==FT::Light){ m.Emissive={1,1,1,1}; dev->SetMaterial(&m); } dev->SetStreamSource(0,g.vb,sizeof(KV)); dev->SetIndices(g.ib,0); dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,g.nv,0,g.ni/3); }
  dev->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE); dev->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE); dev->SetTexture(0,nullptr); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG2); dev->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE,D3DMCS_MATERIAL); dev->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE,D3DMCS_MATERIAL); dev->SetVertexShader(D3DFVF_XYZ|D3DFVF_NORMAL|D3DFVF_DIFFUSE); }
