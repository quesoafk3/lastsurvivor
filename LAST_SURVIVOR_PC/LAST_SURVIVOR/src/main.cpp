// Capa de plataforma: SDL2 (Windows/Linux/PS4). En PS4 el mando usa scePad.
#include <SDL2/SDL.h>
#include <vector>
#include "gfx.h"
#include "audio.h"
#ifdef PS4
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <cstring>
#include <orbis/Sysmodule.h>
#endif
static ls::Audio snd_;static const ls::Game*game_=nullptr;
static void audio(void*,Uint8*out,int bytes){snd_.mix((int16_t*)out,bytes/2,game_?game_->map:0);}
int main(int,char**){
 if(SDL_Init(SDL_INIT_VIDEO))return 1;
 SDL_InitSubSystem(SDL_INIT_AUDIO); // sin audio el juego sigue
#ifdef PS4
 int user=0;sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_PAD);
 sceUserServiceInitialize(nullptr);sceUserServiceGetInitialUser(&user);
 scePadInit();int pad=scePadOpen(user,0,0,nullptr);
 int uid[3]={-1,-1,-1},hd[3]={-1,-1,-1},frame=0;
 SDL_Window*w=SDL_CreateWindow("LAST SURVIVOR",0,0,ls::W,ls::H,0);
#else
 SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);SDL_GameController*c=nullptr,*c2[3]={};
 SDL_Window*w=SDL_CreateWindow("LAST SURVIVOR",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,ls::W,ls::H,SDL_WINDOW_FULLSCREEN_DESKTOP);
#endif
 if(!w)return 1;
 static ls::Game g;game_=&g;static ls::View view;
#ifdef PS4
 const char*paths[2]={"/data/lastsurvivor.sav","/download0/lastsurvivor.sav"};g.path=paths[0];
 for(const char*c_:paths){std::string probe=std::string(c_)+".probe";FILE*h=fopen(probe.c_str(),"wb");if(h){fclose(h);remove(probe.c_str());g.path=c_;break;}}
#else
 char*dir=SDL_GetPrefPath("LastSurvivor","LastSurvivor");g.path=std::string(dir?dir:"")+"lastsurvivor.sav";SDL_free(dir);
#endif
 ls::loadSave(g.path,g.sv);ls::loadArsenal(g.path+".ars",g.ars);ls::loadHero(g.path+".hero",g.hero);ls::loadExtra(g.path+".ext",g.ext);ls::loadAch(g.path+".ach",g.ach);
 int cfg=ls::loadCfg(g.path+".cfg");g.setMap(cfg&3);g.mode=cfg>>2&1;g.level=(cfg>>3&3)%3;snd_.music=!(cfg>>5&1);if(cfg>>6&1)view.toggle();static std::vector<uint32_t>fb(ls::W*ls::H);
 SDL_Surface*img=SDL_CreateRGBSurfaceFrom(fb.data(),ls::W,ls::H,32,ls::W*4,0xff0000,0xff00,0xff,0);
 SDL_AudioSpec a{};a.freq=48000;a.format=AUDIO_S16SYS;a.channels=1;a.samples=1024;a.callback=audio;
 SDL_AudioDeviceID dev=SDL_OpenAudioDevice(nullptr,0,&a,nullptr,0);if(dev)SDL_PauseAudioDevice(dev,0);
 Uint32 last=SDL_GetTicks();bool run=true,seeded=false,tri=false,sq=false;float fps=60;
 while(run){Uint32 t0=SDL_GetTicks();ls::Input in;SDL_Event e;
  while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)run=false;
   if((e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_m)||(e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_X))snd_.music=!snd_.music;
   if((e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_q)||(e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_Y))view.toggle();
#ifndef PS4
   if(e.type==SDL_CONTROLLERDEVICEADDED){if(!c)c=SDL_GameControllerOpen(e.cdevice.which);else for(auto&x:c2)if(!x){x=SDL_GameControllerOpen(e.cdevice.which);break;}}
   if(e.type==SDL_CONTROLLERDEVICEREMOVED)for(auto&x:c2)if(x&&!SDL_GameControllerGetAttached(x)){SDL_GameControllerClose(x);x=nullptr;}
   if(e.type==SDL_CONTROLLERDEVICEREMOVED&&c&&!SDL_GameControllerGetAttached(c)){
     SDL_GameControllerClose(c);c=nullptr;if(g.st==ls::PLAY)g.st=ls::PAUSE;}
#endif
  }
#ifdef PS4
  auto read=[](int h,ls::Input&in,unsigned&btn){OrbisPadData d{};if(h<0||scePadReadState(h,&d)!=0||!d.connected)return false;
   auto n=[](int v){return (v-128)/127.f;};in=ls::Input();btn=d.buttons;
   in.mx=n(d.leftStick.x);in.my=n(d.leftStick.y);in.ax=n(d.rightStick.x);in.ay=n(d.rightStick.y);
   in.fire=d.analogButtons.r2>60;in.start=d.buttons&ORBIS_PAD_BUTTON_OPTIONS;
   if(d.buttons&ORBIS_PAD_BUTTON_UP)in.my=-1;if(d.buttons&ORBIS_PAD_BUTTON_DOWN)in.my=1;
   in.ok=d.buttons&ORBIS_PAD_BUTTON_CROSS;in.back=d.buttons&ORBIS_PAD_BUTTON_CIRCLE;return true;};
  unsigned b=0;if(read(pad,in,b)){
   bool m_=b&ORBIS_PAD_BUTTON_SQUARE;if(m_&&!sq){SDL_LockAudioDevice(dev);snd_.music=!snd_.music;SDL_UnlockAudioDevice(dev);}sq=m_;
   bool t_=b&ORBIS_PAD_BUTTON_TRIANGLE;if(t_&&!tri)view.toggle();tri=t_;}
  if(frame++%60==0){OrbisUserServiceLoginUserIdList l{};int ids[4]={-1,-1,-1,-1};
   if(sceUserServiceGetLoginUserIdList(&l)==0)std::memcpy(ids,&l,sizeof ids);
   for(int id:ids){if(id==-1||id==user||id==uid[0]||id==uid[1]||id==uid[2])continue;
    for(int i=0;i<3;i++)if(uid[i]==-1){hd[i]=scePadOpen(id,0,0,nullptr);if(hd[i]>=0)uid[i]=id;break;}}}
  for(int i=0;i<3;i++){unsigned bb=0;g.conn[i]=read(hd[i],g.pin[i],bb);}
#else
  const Uint8*k=SDL_GetKeyboardState(nullptr); // teclado para pruebas
  in.mx=k[SDL_SCANCODE_D]-k[SDL_SCANCODE_A];in.my=k[SDL_SCANCODE_S]-k[SDL_SCANCODE_W];
  in.ax=k[SDL_SCANCODE_RIGHT]-k[SDL_SCANCODE_LEFT];in.ay=k[SDL_SCANCODE_DOWN]-k[SDL_SCANCODE_UP];
  in.fire=k[SDL_SCANCODE_SPACE];in.start=k[SDL_SCANCODE_ESCAPE];in.ok=k[SDL_SCANCODE_RETURN];in.back=k[SDL_SCANCODE_BACKSPACE];
  if(c){auto ax=[&](SDL_GameControllerAxis x){float v=SDL_GameControllerGetAxis(c,x)/32767.f;return v;};
   auto bt=[&](SDL_GameControllerButton b){return SDL_GameControllerGetButton(c,b)!=0;};
   float x=ax(SDL_CONTROLLER_AXIS_LEFTX),y=ax(SDL_CONTROLLER_AXIS_LEFTY);if(std::hypot(x,y)>.2f){in.mx=x;in.my=y;}
   x=ax(SDL_CONTROLLER_AXIS_RIGHTX);y=ax(SDL_CONTROLLER_AXIS_RIGHTY);if(std::hypot(x,y)>.3f){in.ax=x;in.ay=y;}
   in.fire|=ax(SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>.3f;in.start|=bt(SDL_CONTROLLER_BUTTON_START);
   if(bt(SDL_CONTROLLER_BUTTON_DPAD_UP))in.my=-1;if(bt(SDL_CONTROLLER_BUTTON_DPAD_DOWN))in.my=1;
   in.ok|=bt(SDL_CONTROLLER_BUTTON_A);in.back|=bt(SDL_CONTROLLER_BUTTON_B);}
  for(int i=0;i<3;i++){auto h=c2[i];g.conn[i]=h!=nullptr;if(!h)continue;ls::Input&q=g.pin[i];
   auto ax=[&](SDL_GameControllerAxis x){return SDL_GameControllerGetAxis(h,x)/32767.f;};
   q.mx=ax(SDL_CONTROLLER_AXIS_LEFTX);q.my=ax(SDL_CONTROLLER_AXIS_LEFTY);q.ax=ax(SDL_CONTROLLER_AXIS_RIGHTX);q.ay=ax(SDL_CONTROLLER_AXIS_RIGHTY);q.fire=ax(SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>.3f;}
#endif
  if(!seeded&&(in.ok||in.start)){g.seed=SDL_GetTicks();seeded=true;}
  if(t0>last)fps+=(1000.f/(t0-last)-fps)*.05f;float dt=std::min((t0-last)/1000.f,.05f);last=t0;g.update(in,dt);
  if(dev){SDL_LockAudioDevice(dev);snd_.update(g,dt);SDL_UnlockAudioDevice(dev);}
  {int now=g.map|g.mode<<2|g.level<<3|(snd_.music?0:32)|(view.RW==640?64:0);if(now!=cfg){cfg=now;ls::saveCfg(g.path+".cfg",now);}}
  view.draw(g,fb.data(),dt);
  {char s_[48];std::snprintf(s_,48,"FPS %d  %s",int(fps+.5f),view.RW==960?"CALIDAD":"RENDIMIENTO");ls::text(fb.data(),760,1062,s_,3,0xffffff);}
  SDL_BlitScaled(img,nullptr,SDL_GetWindowSurface(w),nullptr);SDL_UpdateWindowSurface(w);
  Uint32 used=SDL_GetTicks()-t0;if(used<16)SDL_Delay(16-used);}
 g.endRun();SDL_Quit();return 0;}
