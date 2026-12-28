// LAST SURVIVOR - logica y render por software (sin dependencias de plataforma)
#pragma once
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include "meta.h"
namespace ls {
const int W=1920,H=1080,MAXE=120,MAXB=256;
struct Input{float mx=0,my=0,ax=0,ay=0;bool fire=false,start=false,ok=false,back=false;};
enum State{MENU,PLAY,PAUSE,OVER,UPG,STATS,ARS,SKILLS,CHARS_,ACHS};
enum Sound{S_SHOT=1,S_HIT=2,S_DIE=4,S_HURT=8,S_WAVE=16,S_RELOAD=32,S_BUY=64,S_UNLOCK=128};
struct Ent{float x,y,vx,vy,hp,t;int type;bool on;};
struct Weapon{const char*name;float delay,dmg;int mag,pellets;};
const Weapon WEAP[10]={{"PISTOLA",.28f,34,12,1},{"FUSIL",.10f,22,30,1},{"ESCOPETA",.65f,20,6,7},{"SUBFUSIL",.075f,16,40,1},{"RIFLE PESADO",.3f,80,15,1},{"PLASMA",.4f,55,20,3},{"AMETRALLADORA",.065f,19,100,1},{"LANZALLAMAS",.06f,5,90,3},{"LANZAGRANADAS",.8f,140,4,1},{"RAYO ELECTRICO",.4f,70,14,1}};
struct Enemy{float speed,hp,dmg,size;int pts;uint32_t col;};
const Enemy KIND[7]={{120,60,12,24,10,0x5a9e3c},{235,35,8,19,20,0xc9b23a},{70,260,30,40,50,0x8a3f8f},{90,180,16,28,40,0x7a8a72},{105,110,20,27,60,0xb8a040},{80,2200,35,75,500,0x8a2a2a},{190,30,30,20,30,0xd8482a}};
struct Obstacle{float x,y,r;};
const int OBSTN=8;
const Obstacle MAPS[3][OBSTN]={
 {{520,400,58},{1430,760,58},{1380,330,58},{560,850,50},{960,300,50},{250,620,20},{1700,520,20},{1100,880,20}},
 {{420,330,58},{1500,330,58},{960,890,58},{660,600,50},{1260,600,50},{300,850,20},{1620,850,20},{960,300,20}},
 {{560,450,58},{1360,450,58},{960,850,58},{560,780,50},{1360,780,50},{960,330,20},{250,450,20},{1670,450,20}}};
inline const Obstacle*OBST=MAPS[0];
const char*const MAPNAME[3]={"MAPA CIUDAD","MAPA BASE MILITAR","MAPA LABORATORIO"};
inline void collide(float&x,float&y,float r){for(int i=0;i<OBSTN;i++){const Obstacle&o=OBST[i];float dx=x-o.x,dy=y-o.y,d=float(std::hypot(dx,dy)),m=o.r+r;if(d<m&&d>.01f){x=o.x+dx/d*m-dy/d*2;y=o.y+dy/d*m+dx/d*2;}}}
struct Game{
 State st=MENU; Ent p{},e[MAXE]{},b[MAXB]{},acid[64]{},zap[16]{};int boomN=0;float boomX=0,boomY=0;float overT=0;
 int wave=0,score=0,best=0,ammo=12,weapon=0,left=0,snd=0;
 float cool=0,reload=0,spawn=0,ax=1,ay=0; bool ps=false,po=false,pb=false; uint32_t seed=7;
 float rnd(){seed=seed*1103515245u+12345u;return ((seed>>16)&32767)/32767.f;}
 Save sv;std::string path;int credits=0,kills=0,bosses=0,up[8]={},sel=0,nav=0,earned=0;float runTime=0,shield=0;bool saved=true,running=false;
 Arsenal ars;int obj=0,goal=0,done=0,bonus=0;float prog=0;
 void newObj(){obj=wave<2?int(rnd()*1.99f):int(rnd()*2.99f);prog=0;goal=obj==0?6+wave*2:obj==1?20:2+wave/3;}
 void advance(int type,float n){if(obj!=type||done)return;prog+=n;if(prog>=goal){done=1;credits+=60+10*wave;bonus+=5;snd|=S_WAVE;}}
 void arsenal(int i){int w=ARSW[i];if(int(ars.equip)==w){upgradeWeapon(w);return;}bool isNew=!(ars.owned>>w&1);if(isNew&&sv.coins<ARSP[i])return;Arsenal n=ars;n.owned|=1u<<w;n.equip=w;
  if(!path.empty()&&!writeArsenal(path+".ars",n)){saved=false;return;}ars=n;snd|=isNew?S_UNLOCK:S_BUY;if(isNew){sv.coins-=ARSP[i];persist();}}
 int map=0;void setMap(int m){map=m%3;OBST=MAPS[map];}
 struct Mate{Ent p{};float cool=0,reload=0,ax=1,ay=0;int ammo=0;bool init=false,on=false;} m[3];
 Input pin[3];bool conn[3]={};float bossMax=1;
 int count()const{int n=1;for(auto&k:m)n+=k.on;return n;}
 Ent*target(float x,float y){Ent*t=&p;float bd=p.hp>0?float(std::hypot(p.x-x,p.y-y)):1e9f;
  for(auto&k:m)if(k.on&&k.p.hp>0){float d=float(std::hypot(k.p.x-x,k.p.y-y));if(d<bd){bd=d;t=&k.p;}}return t;}
 void swapMate(Mate&k){std::swap(p,k.p);std::swap(cool,k.cool);std::swap(reload,k.reload);std::swap(ax,k.ax);std::swap(ay,k.ay);std::swap(ammo,k.ammo);}
 void spawnMate(int i){Mate&k=m[i];k.on=true;if(k.init)return;k.init=true;k.p={p.x+(i-1)*70.f,std::min(p.y+70,H-30.f),0,0,maxhp(),0,0,true};k.ammo=mag();k.cool=k.reload=0;}
 Extra ext;bool chalDone=false;
 bool storeExtra(const Extra&n){if(!path.empty()&&!writeExtra(path+".ext",n)){saved=false;return false;}ext=n;return true;}
 int chalGoal()const{int t=ext.chal%3,r=ext.chal/3;return t==0?40+20*r:t==1?5+2*r:1+r;}
 int chalPrize()const{return 100+30*int(ext.chal);}
 int upPrice(int w)const{return 150*(ext.lv[w]+1);}
 void upgradeWeapon(int w){int c=upPrice(w);if(ext.lv[w]>=3||sv.coins<c)return;Extra n=ext;n.lv[w]++;if(!storeExtra(n))return;sv.coins-=c;snd|=S_BUY;persist();}
 void challenge(){int t=ext.chal%3,have=t==0?kills:t==1?wave:bosses;chalDone=false;if(have<chalGoal())return;int prize=chalPrize();Extra n=ext;n.chal++;if(!storeExtra(n))return;sv.coins+=prize;earned+=prize;chalDone=true;snd|=S_UNLOCK;}
 Hero hero;bool revived=false,won=false;int mode=0,level=1,event=0,fresh=0;uint32_t ach=0;
 float diff()const{return level==0?.75f:level==2?1.35f:1.f;}
 void awards(){const bool ok[8]={sv.kills>=1,sv.kills>=500,sv.bestWave>=10,sv.bosses>=3,sv.games>=20,sv.seconds>=3600,won,level==2&&wave>=5};
  uint32_t m=ach;int gain=0;fresh=0;for(int i=0;i<8;i++)if(ok[i]&&!(m>>i&1)){m|=1u<<i;gain+=ACH[i].price;fresh++;}
  if(!fresh)return;if(!path.empty()&&!writeAch(path+".ach",m)){saved=false;fresh=0;return;}ach=m;sv.coins+=gain;earned+=gain;snd|=S_UNLOCK;}
 bool has(int i)const{return hero.skills>>i&1;}
 bool branch(int b)const{return ((hero.skills>>(b*3))&7)==7;}
 float maxhp()const{return 100+15*sv.lv[0]+(hero.equip==1?-20:hero.equip==2?50:0)+(branch(1)?20:0);}
 float spd()const{return hero.equip==1?1.12f:hero.equip==2?.9f:1.f;}
 float reloadMul()const{return (has(1)?.75f:1.f)*(hero.equip==3?.85f:1.f);}
 bool storeHero(const Hero&n){if(!path.empty()&&!writeHero(path+".hero",n)){saved=false;return false;}hero=n;return true;}
 void skill(int i){int c=SKILL[i].price;if(has(i)||(i%3&&!has(i-1))||sv.coins<c)return;Hero n=hero;n.skills|=1u<<i;if(!storeHero(n))return;sv.coins-=c;snd|=S_UNLOCK;persist();}
 void character(int i){bool isNew=!(hero.owned>>i&1);int c=CHARS[i].price;if(isNew&&sv.coins<c)return;Hero n=hero;n.owned|=1u<<i;n.equip=i;if(!storeHero(n))return;
  snd|=isNew?S_UNLOCK:S_BUY;if(isNew){sv.coins-=c;persist();}}
 int mag()const{return int(WEAP[weapon].mag*(1+.2f*up[3]+.1f*sv.lv[4])*(1+.08f*ext.lv[weapon])+.5f);}
 void persist(){if(!path.empty())saved=writeSave(path,sv);}
 void endRun(){if(!running)return;running=false;earned=(wave-1)*8+kills/8+bosses*40+int(runTime/30)+bonus;if(has(7))earned=earned*6/5;if(won)earned+=150;earned=int(earned*(level==0?.7f:level==2?1.4f:1.f));
  sv.coins+=earned;sv.kills+=kills;sv.bosses+=bosses;sv.games++;sv.seconds+=int(runTime);
  sv.bestWave=std::max(sv.bestWave,wave);sv.bestScore=std::max(sv.bestScore,score);awards();challenge();persist();}
 int price(int i,bool perm)const{return perm?PERM[i].price*(sv.lv[i]+1):RUN[i].price*(i<5?up[i]+1:1);}
 bool wounded()const{bool w=p.hp<maxhp();for(auto&k:m)w|=k.on&&k.p.hp<maxhp();return w;}
 bool buy(int i,bool perm){int c=price(i,perm);
  if(perm){if(sv.lv[i]>=5||sv.coins<c)return false;sv.coins-=c;sv.lv[i]++;snd|=S_BUY;persist();return true;}
  if((i<5&&up[i]>=4)||(i==5&&!wounded())||(i==6&&shield>0)||(i==7&&up[7])||credits<c)return false;credits-=c;snd|=S_BUY;
  if(i<5){int old=mag();up[i]++;if(i==3&&reload<=0){ammo+=mag()-old;for(auto&k:m)k.ammo+=mag()-old;}}else if(i==7)up[7]=1;else if(i==5){p.hp=std::min(maxhp(),p.hp+50);for(auto&k:m)if(k.on)k.p.hp=std::min(maxhp(),k.p.hp+50);}else shield=10;return true;}
 void hurtP(Ent&p,float d){if(shield>0||p.hp<=0)return;d*=diff();p.hp-=has(3)?d*.85f:d;snd|=S_HURT;if(obj==1&&!done)prog=0;}
 void spit(float x,float y,float ang){for(auto&z:acid)if(!z.on){z={x,y,float(std::cos(ang))*380,float(std::sin(ang))*380,0,2.2f,0,true};return;}}
 void reward(const Ent&q){score+=KIND[q.type].pts;kills++;advance(0,1);if(q.type)advance(2,1);credits+=int((2+KIND[q.type].pts/10)*(has(6)?1.25f:1.f)*(event==2?2.f:1.f)+.5f);if(q.type==5){bosses++;credits+=150;}if(has(4)){if(p.hp>0)p.hp=std::min(maxhp(),p.hp+2);for(auto&k:m)if(k.on&&k.p.hp>0)k.p.hp=std::min(maxhp(),k.p.hp+2);}snd|=S_DIE;}
 void explode(const Ent&s){if(std::hypot(p.x-s.x,p.y-s.y)<130)hurtP(p,KIND[6].dmg);
  for(auto&k:m)if(k.on&&std::hypot(k.p.x-s.x,k.p.y-s.y)<130)hurtP(k.p,KIND[6].dmg);
  for(auto&q:e)if(q.on&&q.type!=6&&std::hypot(q.x-s.x,q.y-s.y)<140){q.hp-=60;if(q.hp<=0){q.on=false;reward(q);}}}
 bool guarded(const Ent&q)const{if(q.type==3||q.type==5)return false;for(auto&g:e)if(g.on&&g.type==3&&std::hypot(g.x-q.x,g.y-q.y)<150)return true;return false;}
 float power()const{return (1+.15f*up[0]+.12f*sv.lv[1]+(branch(0)?.1f:0))*(has(2)&&p.hp<maxhp()*.35f?1.3f:1.f);}
 void damage(Ent&q,float d){if(!q.on)return;if(has(0)&&rnd()<.15f)d*=2;d*=(1+.1f*ext.lv[weapon])*(up[7]?1.35f:1.f);q.hp-=d*power()*(guarded(q)?.5f:1);snd|=S_HIT;if(q.hp<=0){q.on=false;reward(q);if(q.type==6)explode(q);}}
 void grenade(float x,float y){boomN++;boomX=x;boomY=y;for(auto&q:e)if(q.on&&std::hypot(q.x-x,q.y-y)<140+KIND[q.type].size)damage(q,WEAP[8].dmg);}
 void chain(Ent*first){Ent*seenE[4]={first};float x=first->x,y=first->y;damage(*first,WEAP[9].dmg);
  for(int n=1;n<4;n++){Ent*best_=nullptr;float bd=200;for(auto&q:e){if(!q.on||&q==seenE[1]||&q==seenE[2]||&q==first)continue;float d=float(std::hypot(q.x-x,q.y-y));if(d<bd){bd=d;best_=&q;}}
   if(!best_)return;seenE[n]=best_;for(auto&z:zap)if(!z.on){z={x,y,best_->x,best_->y,0,.15f,0,true};break;}x=best_->x;y=best_->y;damage(*best_,WEAP[9].dmg*.7f);}}
 void start(){p={W/2.f,H/2.f,0,0,100,0,0,true};for(auto&z:e)z.on=false;for(auto&z:b)z.on=false;
  wave=score=weapon=0;credits=kills=bosses=sel=0;runTime=shield=0;revived=won=chalDone=false;fresh=0;credits=(hero.equip==3?100:0)+(branch(2)?50:0);bonus=0;overT=0;for(int i=0;i<3;i++){m[i]=Mate();}for(auto&z:acid)z.on=false;for(auto&z:zap)z.on=false;for(int&u:up)u=0;running=true;cool=reload=0;st=PLAY;for(int i=0;i<3;i++)if(conn[i])spawnMate(i);next();p.hp=maxhp();}
 void next(){if(wave>0)credits+=20+5*wave;wave++;left=int((5+wave*3)*(1+.5f*(count()-1)));spawn=1.5f;weapon=wave>=12?5:wave>=9?4:wave>=6?2:wave>=3?1:wave>=2?3:0;
  if(RANK[ars.equip]>RANK[weapon])weapon=ars.equip;
  done=0;newObj();up[7]=0;event=(wave>2&&rnd()<.25f)?(rnd()<.5f?1:2):0;if(has(8))shield=8;ammo=mag();reload=0;
  for(auto&k:m){k.ammo=mag();k.reload=0;if(k.init)k.p.hp=k.p.hp<=0?maxhp()*.5f:std::min(maxhp(),k.p.hp+20);}
  if(wave>1&&p.hp<=0)p.hp=maxhp()*.5f-20;
  if(wave%5==0)for(auto&z:e)if(!z.on){z={p.x<W/2?W-80.f:80.f,600,0,0,(bossMax=KIND[5].hp*(wave/5)*diff()*(1+.6f*(count()-1))),0,5,true};break;}
  p.hp=std::min(maxhp(),p.hp+20);snd|=S_WAVE;}
 void addEnemy(){for(auto&z:e)if(!z.on){float r=rnd();int k=(wave>=4&&r<.15f)?2:(wave>=2&&r<.45f)?1:(wave>=5&&r<.6f)?3:(wave>=7&&r<.68f)?4:(wave>=4&&r>.9f)?6:0;
   int side=int(rnd()*3.99f);float x=side<2?rnd()*W:(side==2?30:W-30),y=side>=2?150+rnd()*(H-180):(side==0?150:H-30);
   Ent*n_=target(x,y);if(std::hypot(x-n_->x,y-n_->y)<350){x=W-x;y=H+120-y;}z={x,y,0,0,KIND[k].hp*(1+.12f*(wave-1))*diff(),0,k,true};left--;return;}}
 void act(const Input&in,float dt){
  float mx=in.mx,my=in.my,m=std::hypot(mx,my);if(m<.2f)mx=my=0;else if(m>1){mx/=m;my/=m;}
  p.x=std::clamp(p.x+mx*340*spd()*(1+.07f*up[4]+.04f*sv.lv[2])*dt,30.f,W-30.f);p.y=std::clamp(p.y+my*340*spd()*(1+.07f*up[4]+.04f*sv.lv[2])*dt,150.f,H-30.f);
  collide(p.x,p.y,22);
  float a=std::hypot(in.ax,in.ay);if(a>.3f){ax=in.ax/a;ay=in.ay/a;}
  const Weapon&w=WEAP[weapon];cool-=dt;
  if(reload>0){reload-=dt;if(reload<=0)ammo=mag();}
  else if(in.fire&&cool<=0){cool=w.delay*(1-.08f*up[1]);ammo--;snd|=S_SHOT;
   for(int i=0;i<w.pellets;i++){float ang=std::atan2(ay,ax)+(w.pellets>1?(i-(w.pellets-1)*.5f)*(weapon==7?.16f:.07f)+(weapon==7?(rnd()-.5f)*.2f:0):(rnd()-.5f)*(weapon==6?.1f:.04f));
    for(auto&z:b)if(!z.on){float sp=weapon==7?560.f:weapon==8?650.f:1300.f;z={p.x,p.y,float(std::cos(ang))*sp,float(std::sin(ang))*sp,0,weapon==7?.42f:weapon==8?.7f:.8f,weapon,true};break;}}
   if(ammo<=0){reload=(weapon==6?2.4f:weapon==7?1.9f:weapon==8?2.2f:weapon==9?1.6f:1.2f)*(1-.1f*up[2])*(1-.08f*sv.lv[3])*reloadMul();snd|=S_RELOAD;}}
 }
 void update(const Input&in,float dt){
  snd=0;bool s=in.start&&!ps,o=in.ok&&!po,bk=in.back&&!pb;ps=in.start;po=in.ok;pb=in.back;
  int d=in.my>.5f?1:in.my<-.5f?-1:0;int move=d!=nav?d:0;nav=d;
  auto pick=[&](int n){sel=(sel+move+n)%n;};
  if(st==MENU){pick(10);if(s||(o&&sel==0))start();else if(o&&sel==7)mode^=1;else if(o&&sel==8)level=(level+1)%3;else if(o&&sel==9){st=ACHS;sel=0;}else if(o&&sel>=5){st=sel==5?SKILLS:CHARS_;sel=0;}else if(o&&sel==4)setMap(map+1);else if(o){st=sel==1?UPG:sel==2?ARS:STATS;sel=0;}return;}
  if(st==ACHS){if(o||bk){st=MENU;sel=0;}return;}
  if(st==SKILLS){pick(10);if(bk||(o&&sel==9)){st=MENU;sel=0;}else if(o)skill(sel);return;}
  if(st==CHARS_){pick(5);if(bk||(o&&sel==4)){st=MENU;sel=0;}else if(o)character(sel);return;}
  if(st==ARS){pick(11);if(bk||(o&&sel==10)){st=MENU;sel=0;}else if(o)arsenal(sel);return;}
  if(st==UPG){pick(7);if(bk||(o&&sel==6)){st=MENU;sel=0;}else if(o)buy(sel,true);return;}
  if(st==STATS){if(o||bk){st=MENU;sel=0;}return;}
  if(st==OVER){overT+=dt;if(overT<1.2f)return;if(o||s)start();else if(bk){st=MENU;sel=0;}return;}
  if(st==PAUSE){pick(10);if(s||bk||(o&&sel==0))st=PLAY;else if(o&&sel==9){best=std::max(best,score);endRun();st=MENU;sel=0;}else if(o)buy(sel-1,false);return;}
  if(s){st=PAUSE;sel=0;return;}
  runTime+=dt;advance(1,dt);shield=std::max(0.f,shield-dt);if(p.hp>0)p.hp=std::min(maxhp(),p.hp+sv.lv[5]*.6f*dt);
  for(int i=0;i<3;i++){if(conn[i]&&!m[i].on)spawnMate(i);else if(!conn[i])m[i].on=false;}
  if(p.hp>0)act(in,dt);
  for(int i=0;i<3;i++)if(m[i].on&&m[i].p.hp>0){swapMate(m[i]);act(pin[i],dt);swapMate(m[i]);p.hp=std::min(maxhp(),p.hp);m[i].p.hp=std::min(maxhp(),m[i].p.hp+sv.lv[5]*.6f*dt);}
  spawn-=dt;if(left>0&&spawn<=0){addEnemy();spawn=std::max(.15f,.9f-wave*.05f)/(1+.3f*(count()-1));}
  for(auto&z:b){if(!z.on)continue;z.t-=dt;
   for(int step=0;step<3&&z.on;step++){z.x+=z.vx*dt/3;z.y+=z.vy*dt/3;
    for(auto&q:e)if(q.on&&std::hypot(q.x-z.x,q.y-z.y)<KIND[q.type].size+6){z.on=false;
      if(z.type==8)grenade(z.x,z.y);else if(z.type==9)chain(&q);else damage(q,WEAP[z.type].dmg);break;}}
   if(z.on&&(z.t<=0||z.x<0||z.x>W||z.y<0||z.y>H)){z.on=false;if(z.type==8)grenade(z.x,z.y);}}
  for(auto&z:zap){z.t-=dt;if(z.t<=0)z.on=false;}
  int alive=0;
  for(auto&q:e){if(!q.on)continue;alive++;const Enemy&k=KIND[q.type];
   Ent&t_=*target(q.x,q.y);float dx=t_.x-q.x,dy=t_.y-q.y,d=std::hypot(dx,dy)+.01f,v=k.speed*std::min(1.6f,1+.04f*(wave-1))*(event==1?1.25f:1.f);
   v=std::min(v,310.f);
   bool rage=q.type==5&&q.hp<bossMax*.5f;
   if(q.type==5&&std::fmod(runTime,rage?3.f:5.f)>(rage?2.f:3.8f))v*=3.5f;
   float mx_=dx/d,my_=dy/d;
   if(q.type==1&&d>150){float z=float(std::sin(runTime*5+int(&q-e)))*.9f;mx_-=dy/d*z;my_+=dx/d*z;}
   bool stay=q.type==4&&d<450&&d>180;
   if(!stay&&d>k.size+18){q.x+=mx_*v*dt;q.y+=my_*v*dt;}
   collide(q.x,q.y,k.size*.8f);q.t-=dt;
   if(q.type==6){if(d<70){q.on=false;snd|=S_DIE;explode(q);continue;}}
   else if(stay){if(q.t<=0){spit(q.x,q.y,float(std::atan2(dy,dx)));q.t=2.5f;}}
   else if(d<k.size+22&&q.t<=0){hurtP(t_,k.dmg);q.t=.8f;}
   if(rage){q.vx-=dt;if(q.vx<=0){q.vx=4;for(int i=0;i<10;i++)spit(q.x,q.y,i*.628f);
     int n=0;for(auto&z_:e)if(!z_.on&&n<3){z_={q.x+(n-1)*60.f,q.y+50,0,0,KIND[1].hp,0,1,true};n++;}}}
   for(auto&r:e)if(r.on&&&r!=&q){float ex=q.x-r.x,ey=q.y-r.y,dd=std::hypot(ex,ey),mn=k.size+KIND[r.type].size;
     if(dd<mn&&dd>.01f){q.x+=ex/dd*(mn-dd)*.25f;q.y+=ey/dd*(mn-dd)*.25f;}}}
  for(auto&z:acid){if(!z.on)continue;z.x+=z.vx*dt;z.y+=z.vy*dt;z.t-=dt;if(z.t<=0)z.on=false;else{Ent&v_=*target(z.x,z.y);if(v_.hp>0&&std::hypot(v_.x-z.x,v_.y-z.y)<30){z.on=false;hurtP(v_,12);}}}
  if(p.hp<=0&&has(5)&&!revived&&count()==1){revived=true;p.hp=maxhp()*.5f;shield=3;snd|=S_UNLOCK;}
  for(auto&k:m)if(k.on&&k.p.hp<0)k.p.hp=0;if(p.hp<0)p.hp=0;
  bool any=p.hp>0;for(auto&k:m)any|=k.on&&k.p.hp>0;
  if(!any){best=std::max(best,score);endRun();st=OVER;}
  else if(left==0&&alive==0){if(mode==1&&wave>=10){won=true;best=std::max(best,score);endRun();st=OVER;}else next();}
 }
};
inline void rect(uint32_t*f,int x,int y,int w,int h,uint32_t c){
 int x0=std::max(x,0),y0=std::max(y,0),x1=std::min(x+w,W),y1=std::min(y+h,H);
 if(x1<=x0)return;
 for(int j=y0;j<y1;j++)std::fill(f+j*W+x0,f+j*W+x1,0xff000000u|c);}
// prisma visto desde arriba con inclinacion: cara frontal + techo + sombra
inline void box(uint32_t*f,float x,float y,int s,int h,uint32_t c){
 int X=int(x)-s,Y=int(y)-s;rect(f,X+10,Y+12,s*2,s*2,0x14181a);
 rect(f,X,Y+s*2-h,s*2,h,(c>>1)&0x7f7f7f);rect(f,X,Y-h,s*2,s*2,c);}
// fuente 3x5: cada glifo son 15 bits
inline void text(uint32_t*f,int x,int y,const char*s,int k,uint32_t c){
 static const uint16_t D[10]={31599,11415,29671,29647,23497,31183,31215,29257,31727,31695};
 static const uint16_t L[26]={11245,27566,14627,27502,31143,31140,14699,23533,29847,4714,23469,18727,24557,27501,11114,27556,11123,27565,14478,29842,23407,23402,23549,23213,23186,29351};
 for(;*s;s++,x+=4*k){int g=*s>='0'&&*s<='9'?D[*s-'0']:*s>='A'&&*s<='Z'?L[*s-'A']:0;
  for(int i=0;i<15;i++)if(g>>(14-i)&1)rect(f,x+(i%3)*k,y+(i/3)*k,k,k,c);}}
inline void center(uint32_t*f,int y,const char*s,int k,uint32_t c){int n=0;while(s[n])n++;text(f,(W-(n*4-1)*k)/2,y,s,k,c);}
inline void render(const Game&g,uint32_t*f){
 rect(f,0,0,W,H,0x252b27);
 for(int x=0;x<W;x+=120)rect(f,x,120,2,H,0x303833);
 for(int y=120;y<H;y+=120)rect(f,0,y,W,2,0x303833);
 if(g.st==MENU){center(f,260,"LAST SURVIVOR",26,0xd63a2f);center(f,620,"PULSA X PARA JUGAR",10,0xffffff);
  center(f,760,"L MOVER  R APUNTAR  R2 DISPARAR  OPTIONS PAUSA",5,0x9aa59e);return;}
 const Ent*o[MAXE+1];int n=0;o[n++]=&g.p;for(auto&q:g.e)if(q.on)o[n++]=&q;
 std::sort(o,o+n,[](const Ent*a,const Ent*b){return a->y<b->y;});
 for(int i=0;i<n;i++){const Ent&q=*o[i];
  if(&q==&g.p){box(f,q.x,q.y,22,26,0x2f7fd0);box(f,q.x,q.y-26,11,14,0xe0b08a);
   for(int d=2;d<7;d++)rect(f,int(q.x+g.ax*d*9)-5,int(q.y-20+g.ay*d*9)-5,10,10,0x111111);}
  else{int s=int(KIND[q.type].size);box(f,q.x,q.y,s,s,KIND[q.type].col);
   rect(f,int(q.x)-s/2,int(q.y)-s*2+8,6,6,0xff2020);rect(f,int(q.x)+s/2-6,int(q.y)-s*2+8,6,6,0xff2020);}}
 for(auto&z:g.b)if(z.on)rect(f,int(z.x)-4,int(z.y)-24,8,8,0xffe680);
 char t[64];rect(f,0,0,W,110,0x101312);
 text(f,40,20,"VIDA",6,0xffffff);rect(f,160,20,400,30,0x401515);rect(f,160,20,int(g.p.hp*4),30,0xd63a2f);
 std::snprintf(t,64,"%s %d  %s",WEAP[g.weapon].name,g.ammo,g.reload>0?"RECARGANDO":"");text(f,40,66,t,6,0xffe680);
 std::snprintf(t,64,"OLEADA %d",g.wave);center(f,30,t,9,0xffffff);
 std::snprintf(t,64,"PUNTOS %d",g.score);text(f,1420,35,t,8,0xffffff);
 if(g.st==PAUSE){center(f,420,"PAUSA",24,0xffffff);center(f,640,"X SEGUIR  CIRCULO MENU",8,0xffffff);}
 if(g.st==OVER){center(f,360,"GAME OVER",24,0xd63a2f);std::snprintf(t,64,"RECORD %d",g.best);center(f,560,t,10,0xffffff);
  center(f,700,"X REINTENTAR  CIRCULO MENU",8,0xffffff);}
}
}
