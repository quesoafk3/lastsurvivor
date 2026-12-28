#include <cassert>
#include <chrono>
#include <vector>
#include "../src/gfx.h"
#include "../src/audio.h"
static ls::View view;
int main(){
 {static ls::Game t;t.start();t.p.x=40;t.p.y=160;for(int i=0;i<100;i++){t.left=1;for(auto&z:t.e)z.on=false;t.addEnemy();assert(std::hypot(t.e[0].x-t.p.x,t.e[0].y-t.p.y)>=350);}
  t.score=50;ls::Input i;i.start=true;t.update(i,.01f);i={};i.back=true;t.update(i,.01f);assert(t.st==ls::PLAY);}
 static ls::Game g;ls::Input in;in.ok=true;g.update(in,1/60.f);assert(g.st==ls::PLAY);
 in={};in.start=true;g.update(in,1/60.f);assert(g.st==ls::PAUSE);
 g.update({},1/60.f);g.update(in,1/60.f);assert(g.st==ls::PLAY);
 {static ls::Game t;t.path="t.sav";t.sv.coins=200;assert(t.buy(0,true)&&t.sv.coins==140&&t.sv.lv[0]==1);assert(t.buy(0,true)&&!t.buy(0,true));
  ls::Save r;ls::loadSave("t.sav",r);assert(r.coins==20&&r.lv[0]==2);FILE*h=fopen("t.sav","wb");fputs("roto",h);fclose(h);ls::Save b;ls::loadSave("t.sav",b);assert(b.lv[0]==1);
  t.start();assert(t.p.hp==130);t.credits=80;assert(t.buy(0,false)&&t.credits==0&&!t.buy(0,false));
  t.wave=4;t.next();bool boss=false;for(auto&q:t.e)boss|=q.on&&q.type==5;assert(boss);t.path="";}
 {static ls::Game t;t.path="a.sav";t.sv.coins=200;t.arsenal(2);assert(t.sv.coins==200&&t.ars.equip==0);t.arsenal(1);assert(t.sv.coins==50&&t.ars.equip==3);
  ls::Arsenal a;ls::loadArsenal("a.sav.ars",a);assert(a.equip==3);t.path="";t.start();assert(t.weapon==3);
  t.obj=0;t.done=0;t.prog=0;t.goal=2;t.advance(0,2);assert(t.done&&t.bonus==5&&t.credits>0);
  static ls::View v;static uint32_t px[ls::W*ls::H];t.st=ls::ARS;v.draw(t,px,.016f);FILE*f=fopen("menu.ppm","wb");fprintf(f,"P6 %d %d 255\n",ls::W,ls::H);
  for(auto c:px){fputc(c>>16,f);fputc(c>>8,f);fputc(c,f);}fclose(f);}
 {static ls::Game t;t.start();auto one=[&](int k,float x){for(auto&q:t.e)q.on=false;t.left=1;t.spawn=99;t.p={960,600,0,0,100,0,0,true};t.e[0]={x,600,0,0,500,0,k,true};t.update({},.016f);};
  one(6,1000);assert(t.p.hp<100&&!t.e[0].on);one(4,1260);bool a=false;for(auto&z:t.acid)a|=z.on;assert(a);
  t.e[1]={1300,600,0,0,100,0,3,true};assert(t.guarded(t.e[0]));
  t.credits=999;t.reload=1;t.ammo=0;assert(t.buy(3,false)&&t.ammo==0);}
 {static ls::Game t;static ls::View v;static uint32_t px[ls::W*ls::H];
  for(int m=0;m<3;m++){t.setMap(m);t.start();t.left=0;for(int k=0;k<3;k++){t.e[k]={700+k*200.f,520,0,0,50,0,k,true};}v.draw(t,px,.016f);
   char n[16];snprintf(n,16,"m%d.ppm",m);FILE*f=fopen(n,"wb");fprintf(f,"P6 %d %d 255\n",ls::W,ls::H);for(auto c:px){fputc(c>>16,f);fputc(c>>8,f);fputc(c,f);}fclose(f);}
  float x=420,y=335;ls::collide(x,y,22);assert(x==420&&y==335||ls::OBST==ls::MAPS[2]);t.setMap(0);t.st=ls::MENU;t.sel=4;ls::Input i;i.ok=true;t.update(i,.016f);assert(t.map==1&&t.st==ls::MENU);t.setMap(0);}
 {static ls::Game t;t.start();
  for(int w=6;w<10;w++){for(auto&q:t.e)q.on=false;for(auto&z:t.b)z.on=false;t.left=1;t.spawn=99;t.p={600,600,0,0,100,0,0,true};t.weapon=w;t.ammo=50;t.cool=0;t.reload=0;
   t.e[0]={760,600,0,0,900,0,2,true};t.e[1]={760,690,0,0,900,0,0,true};ls::Input i;i.fire=true;i.ax=1;for(int k=0;k<30;k++){t.e[0].x=760;t.e[1].x=760;t.update(i,.016f);}
   assert(t.e[0].hp<900);if(w>=8)assert(t.e[1].hp<900);}
  t.path="";t.sv.coins=9999;t.arsenal(9);assert(t.ars.equip==9&&t.sv.coins==9999-1500);t.start();assert(t.weapon==9);}
 {static ls::Game t;static ls::Audio a;std::vector<int16_t>w,buf(800);int peak=0;
  for(int f=0;f<1500;f++){t.snd=0;if(f==360){t.start();t.spawn=99;t.left=1;t.e[0]={1,1,0,0,9,0,0,true};}if(f==840)t.e[1]={1,1,0,0,9,0,5,true};
   t.weapon=(f/150)%10;if(f>360&&f%30==0)t.snd=ls::S_SHOT;if(f==1320)t.snd=ls::S_UNLOCK;a.update(t,1/60.f);a.mix(buf.data(),800,0);for(int16_t s:buf){w.push_back(s);peak=std::max(peak,std::abs(int(s)));}}
  assert(peak>3000&&a.track==2);printf("audio pico=%d\n",peak);FILE*f=fopen("demo.raw","wb");fwrite(w.data(),2,w.size(),f);fclose(f);}
 {static ls::Game t;t.path="h.sav";t.sv.coins=5000;t.skill(1);assert(!t.has(1));t.skill(0);t.skill(1);assert(t.has(1)&&t.sv.coins==4550);
  t.character(2);assert(t.hero.equip==2&&t.maxhp()==150);ls::Hero h;ls::loadHero("h.sav.hero",h);assert(h.equip==2&&h.skills==3);
  t.path="";for(int i=2;i<9;i++)t.skill(i);assert(t.has(5));t.start();assert(t.shield==8&&t.credits==50);t.shield=0;t.p.hp=0;t.update({},.016f);assert(t.st==ls::PLAY&&t.p.hp>0);}
 {static ls::Game t;static ls::View v;static uint32_t px[ls::W*ls::H];t.path="l.sav";t.mode=1;t.start();t.wave=10;t.left=0;t.update({},.016f);assert(t.st==ls::OVER&&t.won&&(t.ach>>6&1));
  int c=t.sv.coins;t.awards();assert(t.sv.coins==c);uint32_t m=0;ls::loadAch("l.sav.ach",m);assert(m==t.ach);
  t.st=ls::MENU;v.draw(t,px,.016f);FILE*f=fopen("menu.ppm","wb");fprintf(f,"P6 %d %d 255\n",ls::W,ls::H);for(auto p:px){fputc(p>>16,f);fputc(p>>8,f);fputc(p,f);}fclose(f);}
 {ls::saveCfg("c.sav",77);assert(ls::loadCfg("c.sav")==77&&ls::loadCfg("nada")==8);static ls::Game t;static ls::View v;static uint32_t px[ls::W*ls::H];t.st=ls::ARS;v.draw(t,px,.016f);
  FILE*f=fopen("menu.ppm","wb");fprintf(f,"P6 %d %d 255\n",ls::W,ls::H);for(auto p:px){fputc(p>>16,f);fputc(p>>8,f);fputc(p,f);}fclose(f);}
 {static ls::Game t;t.start();t.wave=30;t.event=1;t.left=1;t.spawn=99;for(int k=0;k<ls::OBSTN;k++){}t.p={1800,600,0,0,100,0,0,true};t.e[0]={700,600,0,0,999,0,1,true};t.runTime=0;
  t.update({},.01f);assert(std::hypot(t.e[0].x-700,t.e[0].y-600)<=3.2f);}
 {static ls::Game t;t.path="x.sav";t.sv.coins=1000;t.arsenal(0);assert(t.ext.lv[0]==1&&t.sv.coins==850);ls::Extra x;ls::loadExtra("x.sav.ext",x);assert(x.lv[0]==1);
  t.start();assert(t.mag()==13);t.credits=500;assert(t.buy(7,false)&&!t.buy(7,false));t.next();assert(!t.up[7]);
  t.kills=40;t.sv.coins=0;t.endRun();assert(t.chalDone&&t.ext.chal==1&&t.sv.coins>=100);}
 {static ls::Game t;static ls::View v;static uint32_t px[ls::W*ls::H];for(bool&c:t.conn)c=true;t.start();assert(t.count()==4&&t.left==20);
  t.pin[0].fire=true;t.pin[0].mx=-1;float x=t.m[0].p.x;for(int i=0;i<30;i++)t.update({},1/60.f);assert(t.m[0].p.x<x&&t.m[0].ammo<t.mag()&&t.ammo==t.mag());
  t.p.hp=0;t.update({},.016f);assert(t.st==ls::PLAY);t.next();assert(t.p.hp>0);v.draw(t,px,.016f);FILE*f=fopen("mp.ppm","wb");fprintf(f,"P6 %d %d 255\n",ls::W,ls::H);for(auto c:px){fputc(c>>16,f);fputc(c>>8,f);fputc(c,f);}fclose(f);
  t.p.hp=0;for(auto&k:t.m)k.p.hp=0;t.update({},.016f);assert(t.st==ls::OVER);t.conn[0]=false;t.start();assert(t.count()==3);}
 std::vector<uint32_t>fb(ls::W*ls::H);int frames=0;double ms=0;
 for(;frames<36000&&g.st==ls::PLAY;frames++){in={};in.fire=true;float best=1e9;
  for(auto&q:g.e)if(q.on){float d=std::hypot(q.x-g.p.x,q.y-g.p.y);if(d<best){best=d;in.ax=q.x-g.p.x;in.ay=q.y-g.p.y;}}
  g.update(in,1/60.f);
  if(frames%10==0){auto a=std::chrono::steady_clock::now();view.draw(g,fb.data(),1/6.f>.05f?.05f:1/60.f);
   ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count();}
  if(frames==900){FILE*f=fopen("frame.ppm","wb");fprintf(f,"P6 %d %d 255\n",ls::W,ls::H);
   for(auto c:fb){fputc(c>>16,f);fputc(c>>8,f);fputc(c,f);}fclose(f);}}
 printf("OK frames=%d oleada=%d puntos=%d estado=%d render=%.2fms\n",frames,g.wave,g.score,g.st,ms/(frames/10+1));}
