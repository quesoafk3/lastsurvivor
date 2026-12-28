// Musica y efectos sintetizados (originales), independientes de la plataforma
#pragma once
#include "game.h"
namespace ls {
struct Audio{
 static const int RATE=48000,NV=20;
 struct V{float t=0,len=0,f0=0,f1=0,noise=0,vol=0,ph=0,lp=0;int wave=0;}v[NV];
 int track=0,step=0,left=0,lastBoom=0;bool music=true,spat=false;float wind=0,groan=1,reloadWas=0;uint32_t seed=5;
 float rnd(){seed=seed*1103515245u+12345u;return ((seed>>16)&32767)/32767.f;}
 // wave: 0 cuadrada, 1 sierra, 2 seno; frecuencia de f0 a f1
 void play(float len,float f0,float f1,float noise,float vol,int wave=0){int best=0;for(int i=0;i<NV;i++){if(v[i].t>=v[i].len){best=i;break;}if(v[i].len-v[i].t<v[best].len-v[best].t)best=i;}
  v[best]={0,len,f0,f1,noise,vol,0,0,wave};}
 static float note(int n){return 55*float(std::pow(2.f,n/12.f));}
 void beat(){ // secuenciador de 16 pasos
  int s=step%16,bar=(step/16)%4;step++;const int root[3][4]={{0,-4,3,-2},{0,0,3,5},{0,1,0,6}};int r=root[track][bar];
  if(track==0){if(s==0){play(2.4f,note(r+12),note(r+12),0,.07f,1);play(2.4f,note(r+19),note(r+19),0,.04f,2);}if(s%4==2)play(.5f,note(r+36+(s>8?3:7)),note(r+36+(s>8?3:7)),0,.04f,2);return;}
  if(s%4==0||(track==2&&s%4==3))play(.14f,130,40,0,.28f,2);
  if(s%8==4)play(.12f,200,120,.8f,.13f);
  if(s%2==1)play(.03f,6000,6000,1,.04f);
  const int bass[16]={0,0,12,0,0,10,0,7,0,0,12,0,3,0,5,7};if(track==2||s%2==0)play(.13f,note(r+bass[s]),note(r+bass[s]),0,.09f,1);
  const int lead[8]={24,27,31,27,34,31,27,26};if(bar>1&&s%2==0)play(.18f,note(r+lead[s/2]+(track==2?1:0)),note(r+lead[s/2]),0,.035f,0);}
 void sfx(const Game&g){int s=g.snd;
  if(s&S_SHOT){const float w[10][4]={{.09f,260,90,.7f},{.07f,220,80,.7f},{.25f,160,40,.85f},{.06f,330,110,.6f},{.2f,150,35,.6f},{.25f,900,200,.1f},{.05f,190,70,.75f},{.1f,70,50,.97f},{.35f,110,30,.5f},{.18f,1500,300,.45f}};
   const float*p=w[g.weapon];play(p[0],p[1],p[2],p[3],.22f);}
  if(s&S_HIT)play(.05f,500,150,.4f,.08f);
  if(s&S_DIE)play(.3f,140,45,.45f,.18f,1);
  if(s&S_HURT)play(.25f,220,90,.2f,.25f);
  if(s&S_WAVE){play(.25f,note(36),note(36),0,.12f,2);play(.5f,note(43),note(43),0,.1f,2);}
  if(s&S_RELOAD){play(.06f,900,500,.5f,.14f);play(.2f,120,300,.3f,.08f);}
  if(s&S_BUY){play(.1f,note(48),note(48),0,.14f,2);play(.22f,note(55),note(55),0,.1f,2);}
  if(s&S_UNLOCK){play(.25f,note(36),note(48),0,.1f,0);play(.6f,note(52),note(52),0,.1f,2);play(.8f,note(55),note(55),0,.08f,2);}
  if(g.reload<=0&&reloadWas>0&&g.st==PLAY)play(.07f,1400,700,.3f,.15f);reloadWas=g.reload;
  if(g.boomN>lastBoom)play(.7f,90,25,.7f,.35f);lastBoom=g.boomN;}
 // llamar una vez por fotograma
 void update(const Game&g,float dt){
  bool boss=false;const Ent*alive[MAXE];int n=0;for(auto&q:g.e)if(q.on){alive[n++]=&q;boss|=q.type==5;}
  int t=(g.st==PLAY||g.st==PAUSE)?(boss?2:1):0;if(t!=track){track=t;step=0;left=0;}
  sfx(g);if(g.st!=PLAY)return;
  groan-=dt;if(groan<=0&&n){groan=.5f+rnd();const Ent&q=*alive[int(rnd()*(n-.01f))];
   const float z[7][4]={{.5f,95,70,.25f},{.22f,260,180,.3f},{.8f,60,40,.3f},{.35f,130,90,.6f},{.45f,330,120,.5f},{1,70,35,.2f},{.12f,880,880,0}};
   const float*p=z[q.type];play(p[0],p[1]*(.9f+rnd()*.2f),p[2],p[3],.09f,1);}
  bool sp=false;for(auto&a:g.acid)sp|=a.on&&a.t>2.15f;if(sp&&!spat)play(.3f,700,150,.6f,.13f);spat=sp;}
 void mix(int16_t*out,int frames,int map){
  const int len[3]={RATE*60/80/4,RATE*60/124/4,RATE*60/150/4};
  for(int i=0;i<frames;i++){if(left--<=0){left=len[track];if(music)beat();}
   float m=0;for(auto&c:v){if(c.t>=c.len)continue;float k=c.t/c.len,f=c.f0+(c.f1-c.f0)*k;c.ph+=f/RATE;c.ph-=int(c.ph);
    float o=c.wave==2?float(std::sin(c.ph*6.28318f)):c.wave==1?c.ph*2-1:(c.ph<.5f?1.f:-1.f);
    if(c.noise>0){c.lp+=(rnd()*2-1-c.lp)*(c.noise>.9f&&c.f0<100?.15f:.6f);o=o*(1-c.noise)+c.lp*c.noise*1.4f;}
    float env=(1-k)*std::min(1.f,c.t*400);m+=o*env*c.vol;c.t+=1.f/RATE;}
   wind+=(rnd()*2-1-wind)*(map==0?.01f:map==1?.02f:.003f);m+=wind*(map==2?.25f:.12f);
   out[i]=int16_t(std::clamp(m,-1.f,1.f)*30000);}}
};
}
