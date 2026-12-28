// Render 3D por software: triangulos, z-buffer, perspectiva, luz, niebla y animacion
#pragma once
#include <vector>
#include <cstring>
#include "game.h"
namespace ls {
inline float Sn(float a){return float(std::sin(a));}
inline float Cs(float a){return float(std::cos(a));}
struct V{float x,y,z;};
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline uint32_t mix(uint32_t a,uint32_t b,float t){t=std::clamp(t,0.f,1.f);int k=int(t*256),j=256-k;
 return ((((a&0xff00ff)*j+(b&0xff00ff)*k)>>8)&0xff00ff)|((((a&0xff00)*j+(b&0xff00)*k)>>8)&0xff00);}
inline uint32_t lit(uint32_t c,float l){int r=std::min(255,int((c>>16&255)*l)),g=std::min(255,int((c>>8&255)*l)),b=std::min(255,int((c&255)*l));return r<<16|g<<8|b;}
struct Part{V p;V v;float life,max,size;uint32_t c;bool soft;};
struct Corpse{float x,y,yaw,t;int type,id;};
struct View{
 static const int MW=960,MH=540;int RW=960,RH=540;float F=800;float cfy=1,sfy=0,cff=1,sff=0;std::vector<uint32_t>gm;
 void toggle(){bool hi=RW==960;RW=hi?640:960;RH=hi?360:540;F=hi?800*2/3.f:800;}uint32_t FOG=0x2a3038;int baked=0;float zk=1,mx_[3]={},my_[3]={},mw[3]={};
 uint32_t c[MW*MH];float zb[MW*MH];uint32_t tex[256*256];
 V cam{960,820,1220};float camx=960,camz=600,time=0,kick=0,hurt=0,walk=0,dead=0,flash=0,lx=0,lz=0;
 float ox=0,oz=0,yaw=0,sc=1,fall=0,tint=0;uint32_t tc=0;
 Ent prev[MAXE]{};float eyaw[MAXE]{},php=100,px=960,py=600;int pscore=0;
 std::vector<Part>fx;std::vector<Corpse>corpses;bool init=false;
 void makeTex(){uint32_t s=99;for(int y=0;y<256;y++)for(int x=0;x<256;x++){s=s*1103515245u+12345u;
   int n=(s>>16)&15;float big=Sn(x*.049f)*Sn(y*.074f)*6;int v=52+n+int(big);
   if((x%128)<2||(y%128)<2)v-=16; if(std::abs(x-y/2-60-int(9*Sn(y*.11f)))<1)v-=24;
   tex[y*256+x]=v<<16|(v+2)<<8|(v+4);}makeLights();bake();init=true;}
 V view(V p){V r=p-cam;return {r.x,r.y*.6f-r.z*.8f,-r.y*.8f-r.z*.6f};}
 bool proj(V p,float&x,float&y,float&iz){V v=view(p);if(v.z<80)return false;iz=1/v.z;x=RW/2+F*v.x*iz;y=RH/2-F*v.y*iz;return true;}
 void tri(V a,V b,V d,uint32_t col,const float*L=nullptr){
  float x0,y0,z0,x1,y1,z1,x2,y2,z2;if(!proj(a,x0,y0,z0)||!proj(b,x1,y1,z1)||!proj(d,x2,y2,z2))return;
  float ar=(x1-x0)*(y2-y0)-(y1-y0)*(x2-x0);if(std::fabs(ar)<.5f)return;
  int X0=std::max(0,int(std::min({x0,x1,x2}))),X1=std::min(RW-1,int(std::max({x0,x1,x2}))+1);
  int Y0=std::max(0,int(std::min({y0,y1,y2}))),Y1=std::min(RH-1,int(std::max({y0,y1,y2}))+1);
  float inv=1/ar;
  float du=(y1-y2)*inv,dv=(y2-y0)*inv,dw=-du-dv,dz=du*z0+dv*z1+dw*z2;
  float dl=L?du*L[0]+dv*L[1]+dw*L[2]:0;
  for(int y=Y0;y<=Y1;y++){float qx=X0+.5f,qy=y+.5f;
   float u=((x1-qx)*(y2-qy)-(y1-qy)*(x2-qx))*inv,v=((x2-qx)*(y0-qy)-(y2-qy)*(x0-qx))*inv,w=1-u-v,z=u*z0+v*z1+w*z2;
   float l=L?u*L[0]+v*L[1]+w*L[2]:0;bool in=false;for(int x=X0,i=y*RW+X0;x<=X1;x++,i++,u+=du,v+=dv,w+=dw,z+=dz,l+=dl){
    if(u<-.001f||v<-.001f||w<-.001f){if(in)break;continue;}in=true;if(z>zb[i]){zb[i]=z;if(L){uint32_t k=uint32_t(std::clamp(l,0.f,256.f));c[i]=((((col&0xff00ff)*k)>>8)&0xff00ff)|((((col&0xff00)*k)>>8)&0xff00);}else c[i]=col;}}}}
 // transforma del espacio del modelo al mundo (caida, giro, escala)
 V world(V p){V q{p.x,p.y*cff+p.z*sff,p.z*cff-p.y*sff};return {ox+(q.x*cfy+q.z*sfy)*sc,q.y*sc,oz+(-q.x*sfy+q.z*cfy)*sc};}
 void face(V*p,int n,V mid,uint32_t col,bool glow,const V*vn=nullptr){
  if(glow||RW<960)vn=nullptr;float L[12];
  if(vn)for(int i=0;i<n;i++){float m=std::sqrt(dot(vn[i],vn[i]))+.001f;L[i]=256*(.42f+.75f*std::max(0.f,dot(vn[i],V{-.45f,.8f,.4f})/m))/1.2f;}
  V a=p[1]-p[0],b=p[2]-p[0],nm{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
  float len=std::sqrt(dot(nm,nm));if(len<.01f){b=p[n-1]-p[0];nm={a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};len=std::sqrt(dot(nm,nm));if(len<.01f)return;}
  if(dot(nm,p[0]-mid)<0)nm={-nm.x,-nm.y,-nm.z};if(dot(nm,p[0]-cam)>0)return;
  if(!glow){float l=vn?1.2f:.5f+.65f*std::max(0.f,dot(nm,V{-.45f,.8f,.4f})/len);l*=.72f+.28f*std::min(1.f,p[0].y/40);
   float e=lamp(p[0].x,p[0].z);col=mix(lit(col,l*(.75f+.55f*e)),0xffb060,e*.18f);float dx=p[0].x-lx,dz=p[0].z-lz;float m=flash*std::max(0.f,1-(dx*dx+dz*dz)/90000);col=mix(col,0xffc060,m*.6f);
   col=mix(col,tc,tint);col=mix(col,FOG,(view(p[0]).z/zk-950)/1100);}
  for(int i=1;i+1<n;i++){if(vn){float t[3]={L[0],L[i],L[i+1]};tri(p[0],p[i],p[i+1],col,t);}else tri(p[0],p[i],p[i+1],col);}}
 // tronco de prisma: base en b, altura h; swing gira alrededor de su extremo superior (extremidades)
 void frus(V b,float h,float rx,float rz,float tx,float tz,int n,uint32_t col,float swing=0,bool glow=false){
  V lo[12],hi[12],q[4];float cs=Cs(swing),ss=Sn(swing),k=n==4?1.414f:1;
  auto T=[&](V p){float dy=p.y-(b.y+h),dz=p.z-b.z;return world({p.x,b.y+h+dy*cs-dz*ss,b.z+dy*ss+dz*cs});};
  for(int i=0;i<n;i++){float a=(i+.5f)*6.2832f/n,u=Cs(a)*k,v=Sn(a)*k;lo[i]=T({b.x+u*rx,b.y,b.z+v*rz});hi[i]=T({b.x+u*tx,b.y+h,b.z+v*tz});}
  V mid=T({b.x,b.y+h/2,b.z}),c0=T(b),c1=T({b.x,b.y+h,b.z});
  for(int i=0;i<n;i++){int j=(i+1)%n;q[0]=lo[i];q[1]=lo[j];q[2]=hi[j];q[3]=hi[i];V m_[4]={q[0]-c0,q[1]-c0,q[2]-c1,q[3]-c1};face(q,4,mid,col,glow,n>=6?m_:nullptr);}
  face(hi,n,mid,col,glow);}
 void place(float x,float z,float a,float s,float f=0){ox=x;oz=z;yaw=a;sc=s;fall=f;tint=0;cfy=Cs(a);sfy=Sn(a);cff=Cs(f);sff=Sn(f);}
 bool seen(float x,float z,float r){float X,Y,iz;if(!proj({x,30,z},X,Y,iz))return false;float m=F*r*iz;return X>-m&&X<RW+m&&Y>-m&&Y<RH+m;}
 void box(float x,float y,float z,float h,float rx,float rz,uint32_t col,bool glow=false){frus({x,y,z},h,rx,rz,rx,rz,4,col,0,glow);}
 void ball(V m,float rx,float ry,float rz,uint32_t col,bool glow=false){
  V a[9],b[9],q[4],mid=world(m);bool lo=std::max(rx,rz)<9||RW<960;int ns=lo?5:8,nr=lo?3:5;
  for(int j=0;j<=nr;j++){float t=-1.5708f+j*3.14159f/nr,y=m.y+Sn(t)*ry,k=Cs(t);
   for(int i=0;i<=ns;i++){float u=i*6.28318f/ns;b[i]=world({m.x+Cs(u)*rx*k,y,m.z+Sn(u)*rz*k});}
   if(j)for(int i=0;i<ns;i++){q[0]=a[i];q[1]=a[i+1];q[2]=b[i+1];q[3]=b[i];V m_[4];for(int k=0;k<4;k++)m_[k]=q[k]-mid;face(q,4,mid,col,glow,m_);}
   std::copy(b,b+9,a);}}
  void human(uint32_t skin,uint32_t shirt,uint32_t pants,float ph,float amp,bool zombie,float attack,int variant,bool gun,int type=-1,int wp=0,float rl=0){
  float W_=type==2?1.5f:type==1?.75f:type==3?1.15f:1;
  float sw=Sn(ph)*amp,bob=std::fabs(Cs(ph))*amp*4;
  for(int s=-1;s<=1;s+=2){float a_=sw*s,b_=a_+std::max(0.f,Cs(ph)*s)*amp*1.4f,ky=30-15*Cs(a_),kz=-15*Sn(a_),fy=ky-15*Cs(b_),fz=kz-15*Sn(b_);
   frus({s*8.f*W_,15,0},15,5.5f*W_,5.5f*W_,7*W_,7*W_,8,pants,a_);frus({s*8.f*W_,ky-15,kz},15,4*W_,4*W_,5.5f*W_,5.5f*W_,8,pants,b_);if(!zombie)ball({s*8.f*W_,ky,kz+3},5,5,4,0x22261c);frus({s*8.f*W_,std::max(0.f,fy),fz+3},6,6,9,5,8,4,0x1c1a18);}
  frus({0,28+bob,0},28,13*W_,8*W_,18*W_,10*W_,10,shirt);frus({0,28+bob,0},5,14,9,14,9,8,0x2a2018);
  float hz=type==1?11.f:1,hr=type==2?8.f:10;
  frus({0,54+bob,hz*.6f},9,5,5,5,5,8,skin);ball({0,67+bob,hz},hr,11,hr,skin);
  for(int s=-1;s<=1;s+=2){ball({s*17.f*W_,53+bob,0},7*W_,6,7*W_,shirt);if(zombie)ball({s*3.8f,68+bob,hz+hr-.5f},1.8f,1.8f,1.5f,0xff4020,true);}
  if(!zombie){ball({0,72+bob,0},11.5f,8,12,0x48523a);frus({0,70+bob,9},3,8,5,8,5,4,0x343c2a);
   frus({0,34+bob,1},20,16,11,17,12,10,0x3c4430);for(int i=-1;i<=1;i++)frus({i*8.f,34+bob,12},9,3,3,3,3,4,0x6a6040);
   ball({0,57+bob,-15},14,5,6,0x8a7a58);}
  else{if(type==5)for(int s=-1;s<=1;s+=2){frus({s*8.f,74+bob,2},18,3,3,0,0,6,0xe8d8b0);frus({s*22.f,54+bob,-2},20,6,6,0,0,6,0x30262a);ball({s*6.f,44+bob,9},4,4,3,0xff5018,true);}
   if(type==6){ball({0,44+bob,9},12,13,10,0xff8020,true);ball({0,70+bob,-6},6,6,6,0xffc040,true);}
   if(type==0)ball({3,75+bob,-2},8,4,8,0x2a2018);
   if(type==1){ball({0,60+bob,-4},8,8,8,lit(skin,.8f));for(int i=0;i<3;i++)frus({0,38+i*8+bob,-9},7,3,3,0,0,4,0xd8c8a0);}
   if(type==3){ball({0,70+bob,0},13,11,13,0x39444c);frus({0,66+bob,12},4,9,2,9,2,4,0x101820);frus({0,32+bob,2},27,20,13,23,14,8,0x46545e);}
   if(type==4){ball({0,42+bob,7},18,17,16,0xa89030);for(int i=0;i<6;i++)ball({Cs(i*1.9f)*16,40+i*5+bob,Sn(i*1.9f)*14},4,4,4,0xd8ff40,true);}}
  for(int s=-1;s<=1;s+=2){if(zombie&&variant==1&&s<0)continue;
   float a=zombie?-1.45f+attack*Sn(attack*9)*1.1f+sw*.2f*s:gun?(rl>0?(s<0?-1+Sn(time*14)*.5f:-.7f):-1.5f+kick*2):sw*-s;
   frus({s*20.f*W_,27+bob,0},28,3.5f*W_,3.5f*W_,6*W_,6*W_,8,shirt,a);frus({s*20.f*W_,21+bob,0},8,4*W_,4*W_,3,3,8,zombie?skin:0x1c1a18,a*.93f);
   if(zombie)frus({s*4.f,62+bob,10},3,2,1,2,1,4,0xff3020,0,true);}
  if(gun){const float len[10]={9,20,18,14,28,18,30,22,16,20},th[10]={3,3.5f,5,3.5f,6,7,6,5,9,5};const uint32_t gc[10]={0x202226,0x2c2e30,0x5a3a20,0x383c42,0x2a3024,0x204858,0x34363a,0x6a3020,0x4a5a30,0x303860};
   float l=len[wp],t=th[wp],y=(rl>0?36.f:47.f)+bob,z=30+l*.6f-kick*30;
   frus({9,y,z},6,t,l,t,l,4,gc[wp]);frus({9,y+2,z+l+6},2.5f,1.5f,7,1.5f,7,6,0x101012);
   if(wp)frus({9,y-10,z-2},11,2.5f,4,2.5f,4,4,0x141416);if(wp==6){box(17,y-14,z-4,13,6,8,0x4a5a30);for(int a=-1;a<=1;a+=2)box(9+a*3.f,y+2,z+l+10,2,1.5f,10,0x101012);}
   if(wp==7){for(int a=-1;a<=1;a+=2)frus({a*7.f,30+bob,-18},28,6,6,6,6,8,0xb83820);ball({9,y+2,z+l+14},3,3,3,0x40a0ff,true);}
   if(wp==8){frus({9,y-6,z},13,11,11,11,11,8,0x3a4428);ball({9,y+3,z+l+8},8,8,5,0x101012);}
   if(wp==9){for(int a=0;a<3;a++)ball({9,y+3,z+a*9.f+4},8,8,2.5f,0x70a0ff,true);for(int a=-1;a<=1;a+=2)box(9+a*5.f,y+2,z+l+10,2,1,9,0xc0c8d0);}
   if(wp==4)ball({9,y+9,z},3,3,9,0x101418);if(wp==5)ball({9,y+3,z+l},5,5,5,0x40f0ff,true);
   frus({0,32+bob,-15},24,11,7,12,7,8,0x4a5230);ball({0,57+bob,-15},9,4,6,0x303820);
   if(flash>.5f&&wp!=7){float fz=z+l+16,r=wp==2||wp==4?13.f:9;ball({9,y+3,fz},r*.6f,r*.6f,r,wp==5?0x80ffff:0xfff0a0,true);frus({9,y+2,fz+r},3,2,r,0,0,4,0xffa030,0,true);}}}
static const int LW=120,LH=72;float lm[LW*LH];
 void makeLights(){const float L[6][2]={{250,170},{760,170},{1270,170},{1750,170},{420,1040},{1500,1040}};
  for(int j=0;j<LH;j++)for(int i=0;i<LW;i++){float l=0;for(auto&p:L){float dx=i*16-p[0],dz=j*16-p[1];l+=std::max(0.f,1-(dx*dx+dz*dz)/130000);}lm[j*LW+i]=std::min(1.f,l);}}
 float lamp(float x,float z){return lm[std::clamp(int(z/16),0,LH-1)*LW+std::clamp(int(x/16),0,LW-1)];}
 void car(float x,float z,float a,uint32_t col){place(x,z,a,1);frus({0,14,0},26,60,30,56,28,4,col);frus({-6,40,0},22,36,27,24,24,4,lit(col,.8f));
  frus({-6,44,0},14,33,28,25,25,4,0x182430);for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)frus({i*38.f,0,j*28.f},28,13,7,13,7,8,j>0&&i>0?0x3a2a20:0x111111);}
 void burst(V p,uint32_t col,int n,float speed,float life,float size,bool soft){
  for(int i=0;i<n&&fx.size()<600;i++){float a=i*2.4f+time*7,r=speed*(.3f+(i*37%10)/14.f);
   fx.push_back({p,{Cs(a)*r,soft?r*.4f+30:speed*(.3f+(i*13%7)/7.f),Sn(a)*r},life,life,size,col,soft});}}
 void events(const Game&g,float dt){
  if(g.score<pscore){fx.clear();corpses.clear();for(auto&q:prev)q.on=false;dead=0;php=100;}pscore=g.score;
  if(g.snd&S_SHOT){kick=.12f;flash=1;}lx=g.p.x;lz=g.p.y;
  if(g.p.hp<php){hurt=.4f;burst({g.p.x,45,g.p.y},0xa01010,10,120,.5f,5,false);}php=g.p.hp;
  for(int i=0;i<MAXE;i++){const Ent&q=g.e[i];Ent&o=prev[i];
   if(q.on){float dx=g.p.x-q.x,dy=g.p.y-q.y;eyaw[i]=float(std::atan2(dx,dy));
    if(o.on&&q.hp<o.hp)burst({q.x,45,q.y},0x8a1008,8,150,.45f,5,false);}
   else if(o.on&&(g.st==PLAY||g.st==OVER)){corpses.push_back({o.x,o.y,eyaw[i],0,o.type,i});
    burst({o.x,40,o.y},0x6a0c08,18,170,.6f,6,false);
    if(o.type==2||o.type==4||o.type==6){burst({o.x,50,o.y},0xffa020,45,300,.7f,9,false);burst({o.x,30,o.y},0x555555,14,90,1.6f,26,true);flash=1;lx=o.x;lz=o.y;}}
   o=q;}
  static int tick=0;if(dt>0&&++tick%14==0){burst({520,50,400},0x505458,1,25,2.6f,20,true);burst({1430,50,760},0x606060,1,25,2.6f,20,true);burst({960,5,200},0x8a929c,1,200,3,45,true);}
  for(auto&p:fx){p.life-=dt;p.p.x+=p.v.x*dt;p.p.y+=p.v.y*dt;p.p.z+=p.v.z*dt;if(!p.soft){p.v.y-=500*dt;if(p.p.y<1){p.p.y=1;p.v={0,0,0};}}}
  fx.erase(std::remove_if(fx.begin(),fx.end(),[](const Part&p){return p.life<=0;}),fx.end());
  for(auto&k:corpses)k.t+=dt;while(!corpses.empty()&&(corpses[0].t>3||corpses.size()>25))corpses.erase(corpses.begin());}
 static const int GW=2560,GH=1408,GX=320,GZ=192;
 void bake(int m=0){baked=m;FOG=m==0?0x2a3038:m==1?0x35342a:0x101c24;gm.resize(GW*GH);
  for(int j=0;j<GH;j++)for(int i=0;i<GW;i++){int ix=i-GX,iz=j-GZ;uint32_t col=tex[(iz&255)<<8|(ix&255)];bool out=iz<120||ix<0||ix>1920||iz>1080;
   if(m==0){if(!out&&std::abs(iz-600)<7&&(ix&127)<70)col=mix(col,0xb89a30,.6f);}
   else if(m==1){col=mix(col,0x6a6038,.55f);if(!out&&(std::abs(iz-600)<60))col=mix(col,0x707068,.6f);
    if(!out&&std::abs(std::abs(iz-600)-70)<9)col=((ix+iz)/24&1)?0xc8a018:0x181810;}
   else{int n=tex[((iz*3)&255)<<8|((ix*3)&255)]&15;col=((ix&63)<3||(iz&63)<3)?0x3a4a50:((((ix>>6)+(iz>>6))&1)?0x8a9a9c:0x74868a);col=lit(col,.92f+n*.008f);
    if(!out&&(std::abs(ix-960)<5||std::abs(iz-600)<5))col=0x208a80;}
   if(out)col=lit(col,.55f);float e=lamp(float(ix),float(iz));uint32_t lc=m==0?0xc08040:m==1?0xc8d8ff:0xe02020;
   gm[j*GW+i]=mix(lit(col,.6f+.9f*e),lc,e*(m==2?.3f:.16f));}}
 void ground(){
  for(int y=0;y<RH;y++){float ry=(RH/2-y-.5f)/F,dy=ry*.6f-.8f,dz=-ry*.8f-.6f,t=-cam.y/dy,wz=cam.z+dz*t,fog=(t/zk-950)/1100;
   float wx=cam.x-RW/2*t/F,step=t/F;uint32_t*o=c+y*RW;std::fill(zb+y*RW,zb+y*RW+RW,0.f);
   const uint32_t*row_=&gm[std::clamp(int(wz)+GZ,0,GH-1)*GW];int fx_=int((wx+GX)*65536),sx=int(step*65536);
   if(fog<=0)for(int x=0;x<RW;x++,fx_+=sx)o[x]=row_[std::clamp(fx_>>16,0,GW-1)];
   else for(int x=0;x<RW;x++,fx_+=sx)o[x]=mix(row_[std::clamp(fx_>>16,0,GW-1)],FOG,fog);
   float ddz=wz-lz,rest=70000-ddz*ddz;if(flash>0&&rest>0){float half=std::sqrt(rest);
    for(int x=std::max(0,int((lx-half-wx)/step));x<std::min(RW,int((lx+half-wx)/step));x++){float ddx=wx+x*step-lx;o[x]=mix(o[x],0xffb050,std::max(0.f,flash*(1-(ddx*ddx+ddz*ddz)/70000))*.5f);}}}}
 void shadow(float x,float z,float r){float sx,sy,iz;if(!proj({x+r*.3f,0,z-r*.2f},sx,sy,iz))return;float a=F*r*iz,b=a*.7f;
  for(int y=std::max(0,int(sy-b));y<std::min(RH,int(sy+b));y++)for(int X=std::max(0,int(sx-a));X<std::min(RW,int(sx+a));X++){
   float u=(X-sx)/a,v=(y-sy)/b,d=u*u+v*v;if(d<1)c[y*RW+X]=mix(c[y*RW+X],0,(1-d)*.75f);}}
 void city(){
  for(int i=0;i<7;i++){if(!seen(120+i*285.f,10,260))continue;place(120+i*285.f,10,0,1);float h=150+(i*67%130);uint32_t col=i%3==0?0x6a4a3c:i%3==1?0x585c60:0x6e6450;
   frus({0,0,0},h,125,70,125,70,4,col);frus({-30,h,0},20+i%4*12.f,50,50,20,40,4,lit(col,.7f));
   for(int r=0;r<int(h/55);r++)for(int w=-2;w<=2;w+=2)frus({w*42.f,28+r*55.f,71},30,17,1,17,1,4,(i*7+r*3+w)%5==0?0xd8a850:0x10161c,0,(i*7+r*3+w)%5==0);}
  for(int i=0;i<5;i++)for(int s=0;s<2;s++){if(!seen(s?1990.f:-70.f,180+i*220.f,170))continue;place(s?1990.f:-70.f,180+i*220.f,0,1);frus({0,0,0},60+(i*41%70),55,90,45,80,4,0x4c4642);}
  for(int i=0;i<3;i++){const Obstacle&o=OBST[i];if(seen(o.x,o.y,110))car(o.x,o.y,i*1.1f+.3f,i==0?0x8a3a24:i==1?0x35607a:0x8a8a80);}
  for(int i=3;i<5;i++){if(!seen(OBST[i].x,OBST[i].y,90))continue;place(OBST[i].x,OBST[i].y,i*.9f,1);for(int j=-1;j<=1;j++){frus({j*30.f,0,0},22,16,14,12,10,6,0x8a7a50);frus({j*24.f,20,0},18,14,12,10,8,6,0x7a6a44);}
   frus({0,36,0},8,55,4,55,4,4,0xc8a020);}
  for(int i=5;i<OBSTN;i++){place(OBST[i].x,OBST[i].y,0,1);frus({0,0,0},48,18,18,18,18,10,0x7a3020);frus({0,20,0},8,19,19,19,19,10,0x2a2a2a);}
  for(int i=0;i<40;i++){if(!seen(float(i*263%1900),float(160+i*151%880),20))continue;place(float(i*263%1900),float(160+i*151%880),i*1.3f,1);frus({0,0,0},3+i%5,9,6,4,3,5,i%4?0x55504a:0x6a2e20);}
  for(int i=0;i<6;i++){float x=i<4?250+i*500.f:420+(i-4)*1080.f,z=i<4?128:1100;if(!seen(x,z,170))continue;place(x,z,i<4?0:3.14159f,1);
   frus({0,0,0},150,5,5,3,3,8,0x303438);frus({0,148,14},4,3,18,3,18,4,0x303438);ball({0,146,30},8,4,10,0xffe0a0,true);}
  for(int i=0;i<3;i++){place(90+i*870.f,105,0,1);frus({0,0,0},52,75,28,75,28,4,i==0?0x8a4a28:i==1?0x2c5a50:0x70302c);for(int k=-3;k<=3;k++)frus({k*20.f,3,29},46,2,1,2,1,4,0x2a2420);}
  for(int i=0;i<10;i++){if(!seen(i<5?-15.f:1935.f,200+(i%5)*200.f,90))continue;place(i<5?-15.f:1935.f,200+(i%5)*200.f,i*.7f,1);frus({0,0,0},45,6,6,4,4,6,0x3a2a1c);ball({0,62,0},30,26,30,0x2c4a26);ball({14,82,6},18,16,18,0x385a2c);}
  for(int i=0;i<4;i++){place(560+i*330.f,135,0,1);frus({0,0,0},60,3,3,3,3,6,0x808488);frus({0,52,0},30,18,2,18,2,8,i%2?0xc02818:0xd8a818);}
 }
 void military(){
  for(int i=0;i<5;i++){float x=180+i*390.f;if(!seen(x,20,230))continue;place(x,20,0,1);
   frus({0,0,0},100,170,90,120,55,4,i%2?0x5a6040:0x6a6a58);box(0,0,88,60,30,4,0x20241c);box(0,100,0,8,60,30,0x3a4030);}
  for(int i=0;i<4;i++){float x=i%2?1960.f:-40.f,z=i<2?260.f:900.f;if(!seen(x,z,180))continue;place(x,z,0,1);
   for(int a=-1;a<=1;a+=2)for(int c=-1;c<=1;c+=2)box(a*32.f,0,c*32.f,150,5,5,0x4a4438);box(0,150,0,50,48,48,0x55603c);frus({0,200,0},30,62,62,8,8,4,0x343a28);box(0,165,50,14,30,3,0xfff0b0,true);}
  for(int s_=0;s_<2;s_++)for(int i=0;i<8;i++){float x=s_?1945.f:-25.f,z=390+i*55.f;if(!seen(x,z,40))continue;place(x,z,0,1);box(0,0,0,42,18,25,i%2?0x808078:0x6a6a64);}
  for(int i=0;i<3;i++){const Obstacle&o=OBST[i];if(!seen(o.x,o.y,120))continue;place(o.x,o.y,i*1.3f+.2f,1);
   box(0,16,0,16,62,28,0x3c4428);box(36,32,0,36,22,27,0x4a5430);box(56,46,0,16,3,22,0x182430);frus({-20,32,0},44,40,30,30,20,6,0x6a6a44);
   for(int a=-1;a<=1;a++)for(int c=-1;c<=1;c+=2)frus({a*40.f,0,c*29.f},30,14,7,14,7,8,0x121210);}
  for(int i=3;i<5;i++){const Obstacle&o=OBST[i];place(o.x,o.y,i*1.6f,1);for(int r=0;r<3;r++)for(int j=-2+(r>0);j<=2-(r>1);j++)ball({j*22.f+r*6,9+r*15.f,0},14,9,11,r%2?0x8a7a50:0x7a6a44);}
  for(int i=5;i<OBSTN;i++){place(OBST[i].x,OBST[i].y,i*.4f,1);box(0,0,0,32,17,17,0x5a6030);box(0,32,0,4,19,19,0x343a20);box(0,10,18,12,9,1,0xd8c020);}
 }
 void lab(){bool red=std::fmod(time,1.2f)<.6f;
  for(int i=0;i<8;i++){float x=120+i*245.f;if(!seen(x,30,190))continue;place(x,30,0,1);box(0,0,0,150,118,30,0x5a6a72);box(0,55,32,55,80,1,i%3==1?0x103038:0x60d0c8,i%3!=1);
   box(0,150,0,10,122,34,0x2a343a);box(105,120,32,14,7,4,red?0xff2818:0x501008,red);}
  for(int s_=0;s_<2;s_++)for(int i=0;i<5;i++){float x=s_?1970.f:-50.f,z=240+i*200.f;if(!seen(x,z,120))continue;place(x,z,0,1);
   box(0,0,0,16,34,34,0x30383e);frus({0,16,0},95,24,24,24,24,10,i%2?0x50e080:0x40b8d0,0,true);ball({4,60,20},9,26,9,0x1c4030,true);box(0,111,0,18,32,32,0x40484e);}
  for(int i=0;i<3;i++){const Obstacle&o=OBST[i];if(!seen(o.x,o.y,130))continue;place(o.x,o.y,0,1);
   frus({0,0,0},24,58,58,50,50,10,0x3a444a);frus({0,24,0},72,38,38,38,38,10,0x48c890,0,true);ball({0,56,30},12,28,12,0x1a3a2c,true);frus({0,96,0},18,50,50,30,30,10,0x505a60);}
  for(int i=3;i<5;i++){const Obstacle&o=OBST[i];place(o.x,o.y,i==3?.3f:-.3f,1);box(0,26,0,6,52,28,0xc8d0d4);for(int a=-1;a<=1;a+=2)box(a*44.f,0,0,26,4,22,0x606a70);
   box(-18,32,-8,26,18,3,0x202830);box(-18,35,-4,20,15,1,0x40ff90,true);ball({22,40,4},8,9,8,0xd040c0,true);}
  for(int i=5;i<OBSTN;i++){place(OBST[i].x,OBST[i].y,0,1);for(int a=-1;a<=1;a+=2){frus({a*9.f,0,0},50,9,9,9,9,8,a<0?0xc0c8cc:0xd8b020);ball({a*9.f,50,0},9,7,9,0x808890);}}
 }
 void scene(const Game&g,float dt){
  if(!init)makeTex();if(baked!=g.map)bake(g.map);time+=dt;kick=std::max(0.f,kick-dt);hurt=std::max(0.f,hurt-dt);flash=std::max(0.f,flash-dt*10);events(g,dt);
  bool menu=g.st!=PLAY&&g.st!=PAUSE&&g.st!=OVER;float px_=menu?960:g.p.x,pz=menu?600:g.p.y,k=std::min(1.f,dt*5);
  float zt=1;if(!menu&&g.count()>1){float ax_=1e9f,bx=-1e9f,az=1e9f,bz=-1e9f;auto add=[&](const Ent&q){if(q.hp<=0)return;ax_=std::min(ax_,q.x);bx=std::max(bx,q.x);az=std::min(az,q.y);bz=std::max(bz,q.y);};
   add(g.p);for(auto&o:g.m)if(o.on)add(o.p);if(bx>=ax_){px_=(ax_+bx)/2;pz=(az+bz)/2;zt=std::clamp(std::max((bx-ax_+350)/1150,(bz-az+300)/560),1.f,1.65f);}}
  zk+=(zt-zk)*k;camx+=(std::clamp(px_+(menu?Sn(time*.25f)*260:g.ax*90),500+(zk-1)*700,1420-(zk-1)*700)-camx)*k;camz+=(std::clamp(pz+(menu?0:g.ay*70),380.f,830.f)-camz)*k;
  cam={camx,760*zk,camz+570*zk};ground();
  for(int i=0;i<OBSTN;i++)shadow(OBST[i].x,OBST[i].y,OBST[i].r*1.5f);
  if(!menu)shadow(g.p.x,g.p.y,32);for(auto&q:g.e)if(q.on&&!menu)shadow(q.x,q.y,KIND[q.type].size*1.4f);
  if(g.map==0)city();else if(g.map==1)military();else lab();
  for(auto&q:corpses){const Enemy&e=KIND[q.type];if(!seen(q.x,q.y,e.size*3))continue;place(q.x,q.y,q.yaw,e.size/22*1.05f,std::min(1.55f,q.t*4));
   tint=std::max(0.f,(q.t-1.5f)*.5f);tc=0x1c1e1c;human(lit(e.col,.9f),0x40382c,0x2a2a30,0,0,true,0,q.id%4,false,q.type);}
  if(menu){for(int i=0;i<3;i++){place(camx-180+i*180,650+(i%2)*70.f,Sn(time*.5f+i)*.5f,1.2f);human(KIND[i].col,0x403830,0x283040,time*3+i,.35f,true,0,i,false,i);}return;}
  for(int i=0;i<MAXE;i++){const Ent&q=g.e[i];if(!q.on)continue;const Enemy&e=KIND[q.type];if(!seen(q.x,q.y,e.size*3))continue;
   place(q.x,q.y,eyaw[i],e.size/22*(1+(i%5-2)*.04f));
   const uint32_t sh[7]={0x5a4a38,0x8a2a22,0x5a2a68,0x3a4852,0xc06018,0x2a1418,0x7a1a10};
   human(lit(e.col,.85f+i%3*.12f),sh[q.type],i%2?0x2a3040:0x3a3228,time*(q.type==1?13.f:q.type==2?5.f:8.f)+i,q.type==1?.8f:.45f,true,q.t>.4f?1.f:0.f,i%4,false,q.type);
  }
  float dx=g.p.x-px,dy=g.p.y-py,sp=dt>0?float(std::hypot(dx,dy))/dt:0;px=g.p.x;py=g.p.y;walk+=sp*dt*.05f;
  dead=g.p.hp<=0?std::min(1.55f,dead+dt*2.5f):0;
  place(g.p.x,g.p.y,float(std::atan2(g.ax,g.ay)),1.1f,dead>0?dead:hurt*.6f);tint=std::min(1.f,hurt*2);tc=0xff2020;
  const int h_=int(g.hero.equip);const uint32_t hs[4]={0x55663c,0x8a3a6a,0x48505c,0xc07820},hp_[4]={0x3a3c30,0x2a2a3a,0x22262c,0x30405a};sc*=h_==1?.93f:h_==2?1.18f:1.f;
  human(0xd8a880,hs[h_],hp_[h_],walk,std::min(.8f,sp/400),false,0,0,true,-1,g.weapon,g.reload);
  for(int i=0;i<3;i++){const auto&o=g.m[i];if(!o.on)continue;float v=dt>0?float(std::hypot(o.p.x-mx_[i],o.p.y-my_[i]))/dt:0;v=std::min(v,500.f);mx_[i]=o.p.x;my_[i]=o.p.y;mw[i]+=v*dt*.05f;
   const uint32_t col[3]={0xb03028,0x2868b8,0xc8a020};float f_=flash,k_=kick;flash=o.cool>WEAP[g.weapon].delay*.6f?1.f:0.f;kick=flash*.08f;
   if(o.p.hp>0)shadow(o.p.x,o.p.y,32);place(o.p.x,o.p.y,float(std::atan2(o.ax,o.ay)),1.1f,o.p.hp<=0?1.55f:0);
   human(0xd8a880,col[i],0x343a30,mw[i],std::min(.8f,v/400),false,0,0,true,-1,g.weapon,o.reload);flash=f_;kick=k_;}}
 int lastBoom=0;
 void shots(const Game&g){
  for(auto&z:g.b)if(z.on&&seen(z.x,z.y,30)){place(z.x,z.y,float(std::atan2(z.vx,z.vy)),1);
   if(z.type==7){float r=6+(.42f-z.t)*45;ball({0,40,0},r,r*.7f,r,z.t>.25f?0xffe060:z.t>.12f?0xff8a20:0xc83010,true);}
   else if(z.type==8)ball({0,42,0},8,8,11,0x5a6a30,true);
   else frus({0,40,-10},4,2,12,2,12,4,g.up[7]?0xff5020:z.type==5?0x60f0ff:z.type==9?0xa0b0ff:0xffe080,0,true);}
  for(auto&z:g.zap)if(z.on)for(int i=0;i<=12;i++){float k=i/12.f;place(z.x+(z.vx-z.x)*k+Sn(i*7+time*90)*9,z.y+(z.vy-z.y)*k+Cs(i*5+time*70)*9,0,1);ball({0,42,0},4,4,4,0xb0c8ff,true);}
  if(g.boomN>lastBoom){burst({g.boomX,30,g.boomY},0xffa020,50,330,.6f,10,false);burst({g.boomX,30,g.boomY},0x505050,14,100,1.5f,28,true);flash=1;lx=g.boomX;lz=g.boomY;}lastBoom=g.boomN;for(auto&z:g.acid)if(z.on&&seen(z.x,z.y,20)){place(z.x,z.y,0,1);ball({0,40,0},9,9,9,0x90ff30,true);}}
 void particles(){for(auto&p:fx){float x,y,iz;if(!proj(p.p,x,y,iz))continue;float a=p.life/p.max,r=std::max(1.f,F*p.size*iz*(p.soft?2-a:a));
  for(int Y=std::max(0,int(y-r));Y<std::min(RH,int(y+r+1));Y++)for(int X=std::max(0,int(x-r));X<std::min(RW,int(x+r+1));X++){
   int i=Y*RW+X;float d=((X-x)*(X-x)+(Y-y)*(Y-y))/(r*r);if(d<=1&&iz>zb[i])c[i]=mix(c[i],p.c,p.soft?(1-d)*a*.45f:1);}}}
 static void panel(uint32_t*f,int x,int y,int w,int h,float a=.65f){for(int j=std::max(y,0);j<std::min(y+h,H);j++)for(int i=std::max(x,0);i<std::min(x+w,W);i++)f[j*W+i]=0xff000000u|mix(f[j*W+i],0x0a0d12,a);
  rect(f,x,y,w,4,0xd63a2f);}
 static void icon(uint32_t*f,int x,int y,const char*name){
  static const struct{const char*key;uint8_t b[8];}I[]={
  {"VOLVER",{16,48,127,255,127,48,16,0}},{"ABANDONAR",{129,66,36,24,24,36,66,129}},{"CONTINUAR",{32,48,56,60,56,48,32,0}},{"JUGAR",{32,48,56,60,56,48,32,0}},
  {"LANZALLAMAS",{8,24,28,60,126,110,102,60}},{"GRANADAS",{6,8,60,126,126,126,60,0}},{"ELECTRICO",{14,28,56,126,28,56,112,64}},
  {"PISTOLA",{0,0,127,127,112,96,96,0}},{"SUBFUSIL",{0,4,255,126,104,72,8,0}},{"FUSIL",{0,2,255,254,212,196,128,0}},{"ESCOPETA",{0,0,255,255,108,192,128,0}},{"RIFLE",{24,60,255,254,212,196,128,0}},{"PLASMA",{24,60,126,255,255,126,60,24}},{"AMETRALLADORA",{0,2,255,255,120,120,48,0}},
  {"MUNICION",{24,60,60,60,60,0,126,126}},{"VIDA",{102,255,255,255,126,60,24,0}},{"CURAR",{24,24,24,255,255,24,24,24}},{"ESCUDO",{126,255,255,255,126,60,24,0}},{"VELOCIDAD",{48,48,48,56,62,63,255,0}},{"RECARGA",{60,66,145,157,129,66,60,0}},{"CARGADOR",{60,60,60,60,120,120,240,0}},
  {"DANO",{8,24,48,126,12,24,16,0}},{"MEJORAS",{24,60,126,255,60,60,60,0}},{"ARSENAL",{0,2,255,254,212,196,128,0}},{"ESTADISTICAS",{3,3,27,27,219,219,219,255}},{"MAPA",{60,126,102,102,126,60,24,24}},
  {"PERSONAJES",{24,60,24,126,189,60,36,102}},{"MODO",{255,129,189,129,189,129,255,0}},{"DIFICULTAD",{60,126,219,219,126,60,36,0}},{"LOGROS",{255,189,189,126,60,24,60,126}},
  {"ATAQUE",{1,3,6,140,216,112,96,144}},{"DEFENSA",{126,255,255,255,126,60,24,0}},{"BOTIN",{60,126,247,207,243,239,126,60}}};
  const uint8_t def[8]={24,24,126,255,126,60,102,66};const uint8_t*b=def;
  for(auto&i:I)if(std::strstr(name,i.key)){b=i.b;break;}
  for(int j=0;j<8;j++)for(int k=0;k<8;k++)if(b[j]>>(7-k)&1)rect(f,x+k*6,y+j*6,6,6,0xffd860);}
 static void row(uint32_t*f,int y,bool on,const char*a,const char*b){rect(f,440,y,1040,66,on?0xb8322a:0x151a22);icon(f,462,y+9,a);if(on)rect(f,440,y,8,66,0xffffff);text(f,540,y+18,a,6,0xffffff);
  int n=0;while(b[n])n++;text(f,1450-n*20,y+22,b,5,on?0xffffff:0xffd860);}
 void draw(const Game&g,uint32_t*f,float dt){
  if(g.st==PAUSE)dt=0;scene(g,dt);if(g.st==PLAY||g.st==PAUSE)shots(g);particles();
  int k_=W/RW;for(int y=0;y<RH;y++){uint32_t*o=f+y*k_*W,*d=o;for(int x=0;x<RW;x++){uint32_t v=0xff000000u|c[y*RW+x];*d++=v;*d++=v;if(k_==3)*d++=v;}for(int n=1;n<k_;n++)std::copy(o,o+W,o+n*W);}
  char t[64];
  if(g.st!=PLAY&&g.st!=PAUSE&&g.st!=OVER){panel(f,360,60,1200,210);center(f,95,"LAST SURVIVOR",18,0xe8483a);
   std::snprintf(t,64,"MONEDAS %d",g.sv.coins);center(f,220,t,6,0xffd860);{int n=1;for(bool c_:g.conn)n+=c_;if(n>1){std::snprintf(t,64,"%d JUGADORES",n);text(f,1600,40,t,6,0x48c860);}}
   if(g.st==MENU){const char*m[10]={"JUGAR","MEJORAS","ARSENAL","ESTADISTICAS",MAPNAME[g.map],"HABILIDADES","PERSONAJES",g.mode?"MODO 10 OLEADAS":"MODO INFINITO",g.level==0?"DIFICULTAD FACIL":g.level==1?"DIFICULTAD NORMAL":"DIFICULTAD DIFICIL","LOGROS"};for(int i=0;i<10;i++)row(f,285+i*72,g.sel==i,m[i],"");}
   else if(g.st==ACHS){for(int i=0;i<8;i++){char r[64];if(g.ach>>i&1)std::snprintf(r,64,"LOGRADO");else std::snprintf(r,64,"MAS %d",ACH[i].price);row(f,285+i*88,g.ach>>i&1,ACH[i].name,r);text(f,470,285+i*88+68,ACH[i].desc,3,0xc8d0d8);}}
   else if(g.st==SKILLS){for(int i=0;i<9;i++){char r[64];if(g.has(i))std::snprintf(r,64,"ACTIVA");else if(i%3&&!g.has(i-1))std::snprintf(r,64,"BLOQUEADA   %d",SKILL[i].price);else std::snprintf(r,64,"%d",SKILL[i].price);row(f,280+i*68,g.sel==i,SKILL[i].name,r);}
    row(f,892,g.sel==9,"VOLVER","");if(g.sel<9)center(f,985,SKILL[g.sel].desc,5,0xc8d0d8);}
   else if(g.st==CHARS_){for(int i=0;i<4;i++){char r[64];if(int(g.hero.equip)==i)std::snprintf(r,64,"ELEGIDO");else if(g.hero.owned>>i&1)std::snprintf(r,64,"ELEGIR");else std::snprintf(r,64,"%d",CHARS[i].price);row(f,340+i*90,g.sel==i,CHARS[i].name,r);}
    row(f,700,g.sel==4,"VOLVER","");if(g.sel<4)center(f,830,CHARS[g.sel].desc,6,0xc8d0d8);}
   else if(g.st==ARS){for(int i=0;i<10;i++){int w=ARSW[i];char r[64];if(int(g.ars.equip)==w){if(g.ext.lv[w]<3)std::snprintf(r,64,"NIVEL %d  MEJORAR %d",g.ext.lv[w],g.upPrice(w));else std::snprintf(r,64,"EQUIPADA AL MAXIMO");}else if(g.ars.owned>>w&1)std::snprintf(r,64,"EQUIPAR");else std::snprintf(r,64,"%d",ARSP[i]);row(f,280+i*68,g.sel==i,WEAP[w].name,r);}
    row(f,960,g.sel==10,"VOLVER","");}
   else if(g.st==UPG){for(int i=0;i<6;i++){char r[64];if(g.sv.lv[i]<5)std::snprintf(r,64,"NIVEL %d DE 5   %d",g.sv.lv[i],g.price(i,true));else std::snprintf(r,64,"MAXIMO");row(f,300+i*82,g.sel==i,PERM[i].name,r);}
    row(f,792,g.sel==6,"VOLVER","");if(g.sel<6)center(f,900,PERM[g.sel].desc,6,0xc8d0d8);}
   else{const char*n[6]={"MEJOR OLEADA","MEJOR PUNTUACION","ZOMBIS ELIMINADOS","JEFES DERROTADOS","PARTIDAS","MINUTOS"};
    int v[6]={g.sv.bestWave,g.sv.bestScore,g.sv.kills,g.sv.bosses,g.sv.games,g.sv.seconds/60};
    for(int i=0;i<6;i++){std::snprintf(t,64,"%d",v[i]);row(f,300+i*82,false,n[i],t);}
    const char*c_[3]={"DESAFIO  ZOMBIS EN UNA PARTIDA","DESAFIO  LLEGA A LA OLEADA","DESAFIO  JEFES EN UNA PARTIDA"};std::snprintf(t,64,"%s %d   PREMIO %d",c_[g.ext.chal%3],g.chalGoal(),g.chalPrize());center(f,850,t,5,0x48c860);}
   if(!g.saved)center(f,960,"NO SE PUDO GUARDAR",6,0xe8483a);else center(f,1030,"X ELEGIR  CIRCULO VOLVER",4,0x9aa4ae);return;}
  if(hurt>0)for(int i=0;i<60;i+=6){rect(f,i,0,3,H,0x901010);rect(f,W-i-3,0,3,H,0x901010);}
  panel(f,30,900,560,150);text(f,55,925,"VIDA",6,0xffffff);rect(f,160,922,400,36,0x301418);
  for(int i=0;i<int(g.p.hp*400/g.maxhp());i+=20)rect(f,160+i,922,std::min(17,int(g.p.hp*400/g.maxhp())-i),36,g.p.hp>35?0x48c860:0xe8483a);
  std::snprintf(t,64,"%s %d",g.reload>0?"RECARGANDO":WEAP[g.weapon].name,g.ammo);text(f,55,975,t,6,0xffd860);
  for(int i=0;i<std::min(g.ammo,32);i++)rect(f,55+i*16,1015,10,22,0xffd860);
  int alive=g.left;for(auto&q:g.e)alive+=q.on;
  panel(f,760,24,400,120);std::snprintf(t,64,"OLEADA %d",g.wave);center(f,45,t,9,0xffffff);std::snprintf(t,64,"ENEMIGOS %d",alive);center(f,108,t,5,0xe8483a);
  panel(f,1440,24,450,90);std::snprintf(t,64,"PUNTOS %d",g.score);text(f,1470,52,t,7,0xffffff);
  panel(f,1610,850,280,200);for(auto&q:g.e)if(q.on){rect(f,1610+int(q.x/7),880+int(q.y/7),8,8,0xe8483a);
    float x,y,iz;if(proj({q.x,40,q.y},x,y,iz)&&(x<0||x>RW||y<0||y>RH))rect(f,int(std::clamp(x*W/RW,10.f,W-34.f)),int(std::clamp(y*H/RH,160.f,860.f)),24,24,0xff3020);}
  rect(f,1610+int(g.p.x/7),880+int(g.p.y/7),12,12,0x50b0ff);
  if(g.count()>1){const uint32_t col[4]={0x48c860,0xf05040,0x50a0ff,0xf0c830};
   auto tag=[&](const Ent&q,int n){char s_[4]={'J',char('1'+n),0,0};float x,y,iz;if(proj({q.x,105,q.y},x,y,iz))text(f,int(x*W/RW)-20,int(y*H/RH),s_,6,col[n]);
    rect(f,1610+int(q.x/7),880+int(q.y/7),12,12,col[n]);};tag(g.p,0);
   for(int i=0;i<3;i++){const auto&o=g.m[i];if(!o.on)continue;tag(o.p,i+1);int y=140+i*80;panel(f,30,y,440,70);std::snprintf(t,64,"J%d  %d",i+2,o.ammo);text(f,50,y+22,t,5,col[i+1]);
    rect(f,250,y+24,200,22,0x301418);rect(f,250,y+24,int(std::max(0.f,o.p.hp)*200/g.maxhp()),22,col[i+1]);}}
  std::snprintf(t,64,"CREDITOS %d",g.credits);text(f,1470,125,t,5,0xffd860);
  {const char*n[3]={"ELIMINA ZOMBIS","SIN RECIBIR DANO","ELIMINA ESPECIALES"};panel(f,30,24,560,100);text(f,55,44,n[g.obj],5,0xffffff);
   if(g.done)std::snprintf(t,64,"COMPLETADO");else std::snprintf(t,64,"%d DE %d",int(g.prog),g.goal);text(f,55,86,t,5,g.done?0x48c860:0xffd860);}
  if(g.event&&g.st==PLAY)center(f,250,g.event==1?"EVENTO HORDA VELOZ":"EVENTO BOTIN DOBLE",5,0xffd860);
  for(auto&q:g.e)if(q.on&&q.type==5){panel(f,560,160,800,80);center(f,172,"JEFE",4,0xffffff);rect(f,580,200,int(760*std::max(0.f,q.hp)/g.bossMax),24,0xd63a2f);}
  if(g.st==PAUSE){panel(f,360,150,1200,840,.9f);center(f,180,"TIENDA",12,0xffffff);row(f,270,g.sel==0,"CONTINUAR","");
   for(int i=0;i<8;i++){char r[64];if(i==7&&g.up[7])std::snprintf(r,64,"ACTIVA");else if(i<5&&g.up[i]>=4)std::snprintf(r,64,"MAXIMO");else if(i<5)std::snprintf(r,64,"NIVEL %d DE 4   %d",g.up[i],g.price(i,false));else std::snprintf(r,64,"%d",g.price(i,false));row(f,340+i*66,g.sel==i+1,RUN[i].name,r);}
   row(f,868,g.sel==9,"ABANDONAR PARTIDA","");if(g.sel&&g.sel<9)center(f,945,RUN[g.sel-1].desc,5,0xc8d0d8);center(f,975,"X COMPRAR  OPTIONS O CIRCULO SEGUIR",4,0x9aa4ae);}
  if(g.st==OVER&&dead>1){panel(f,460,270,1000,520,.82f);center(f,330,g.won?"VICTORIA":"GAME OVER",22,g.won?0x48c860:0xe8483a);if(g.fresh){std::snprintf(t,64,"LOGROS NUEVOS %d",g.fresh);center(f,455,t,4,0x48c860);}std::snprintf(t,64,"OLEADA %d   PUNTOS %d",g.wave,g.score);center(f,500,t,8,0xffffff);
   if(g.chalDone)center(f,740,"DESAFIO SUPERADO",4,0x48c860);std::snprintf(t,64,"MONEDAS GANADAS %d",g.earned);center(f,590,t,8,0xffd860);center(f,700,"X REINTENTAR  CIRCULO MENU",7,0xc8d0d8);}
 }
};
}
