// Version PC (Windows/Linux) con raton, mandos y multijugador en red. La de PS4 sigue en main.cpp.
#include "net.h"
#include <SDL2/SDL.h>
#include <vector>
#include "gfx.h"
#include "audio.h"
static ls::Audio snd_;static const ls::Game*game_=nullptr;
static void audio(void*,Uint8*out,int bytes){snd_.mix((int16_t*)out,bytes/2,game_?game_->map:0);}
static void dot(uint32_t*f,int y,const std::string&s,int k,uint32_t c){ // texto centrado con puntos
 int x=(ls::W-(int(s.size())*4-1)*k)/2;ls::rect(f,x-20,y-12,(int(s.size())*4-1)*k+40,5*k+24,0x101312);ls::text(f,x,y,s.c_str(),k,c);
 for(size_t i=0;i<s.size();i++)if(s[i]=='.')ls::rect(f,x+int(i)*4*k+k,y+4*k,k,k,c);}
int main(int,char**){
 if(SDL_Init(SDL_INIT_VIDEO))return 1;
 SDL_InitSubSystem(SDL_INIT_AUDIO); // sin audio el juego sigue
 SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);SDL_GameController*c=nullptr,*c2[3]={};
 SDL_Window*w=SDL_CreateWindow("LAST SURVIVOR",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,ls::W,ls::H,SDL_WINDOW_FULLSCREEN_DESKTOP);
 if(!w)return 1;
 static ls::Game g,rg;game_=&g;static ls::View view; // rg: copia de la partida del anfitrion
 net::init();static net::Host host;static net::Client cli;
 bool joining=false,split=false,useMouse=false,joined=false;std::string ip,msg,myIp;float msgT=0;
 char*dir=SDL_GetPrefPath("LastSurvivor","LastSurvivor");g.path=std::string(dir?dir:"")+"lastsurvivor.sav";SDL_free(dir);
 ls::loadSave(g.path,g.sv);ls::loadArsenal(g.path+".ars",g.ars);ls::loadHero(g.path+".hero",g.hero);ls::loadExtra(g.path+".ext",g.ext);ls::loadAch(g.path+".ach",g.ach);
 int cfg=ls::loadCfg(g.path+".cfg");g.setMap(cfg&3);g.mode=cfg>>2&1;g.level=(cfg>>3&3)%3;snd_.music=!(cfg>>5&1);if(cfg>>6&1)view.toggle();static std::vector<uint32_t>fb(ls::W*ls::H);
 SDL_Surface*img=SDL_CreateRGBSurfaceFrom(fb.data(),ls::W,ls::H,32,ls::W*4,0xff0000,0xff00,0xff,0);
 SDL_AudioSpec a{};a.freq=48000;a.format=AUDIO_S16SYS;a.channels=1;a.samples=1024;a.callback=audio;
 SDL_AudioDeviceID dev=SDL_OpenAudioDevice(nullptr,0,&a,nullptr,0);if(dev)SDL_PauseAudioDevice(dev,0);
 Uint32 last=SDL_GetTicks();bool run=true,seeded=false;float fps=60;
 while(run){Uint32 t0=SDL_GetTicks();ls::Input in;SDL_Event e;
  while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)run=false;
   if(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN)useMouse=true;
   if(e.type==SDL_KEYDOWN){SDL_Keycode s=e.key.keysym.sym;
    if(joining){
     if(((s>=SDLK_0&&s<=SDLK_9)||s==SDLK_PERIOD)&&ip.size()<15)ip+=char(s);
     if(s>=SDLK_KP_1&&s<=SDLK_KP_0&&ip.size()<15)ip+=char(s==SDLK_KP_0?'0':'1'+(s-SDLK_KP_1));
     if(s==SDLK_KP_PERIOD&&ip.size()<15)ip+='.';
     if(s==SDLK_BACKSPACE&&!ip.empty())ip.pop_back();
     if(s==SDLK_ESCAPE||s==SDLK_F6)joining=false;
     if(s==SDLK_RETURN||s==SDLK_KP_ENTER){joining=false;joined=cli.connectTo(ip);msgT=4;msg=joined?"CONECTANDO":"NO SE PUDO CONECTAR";if(joined){rg.st=ls::MENU;game_=&rg;}}
     continue;}
    if(s==SDLK_F2){split=!split;msgT=4;msg=split?"MANDOS  J2 A J4":"PRIMER MANDO  J1";}
    if(s==SDLK_F5&&!joined){msgT=4;if(host.on()){host.stop();msg="SERVIDOR CERRADO";}else if(host.start()){myIp=net::localIp();msg="SERVIDOR ABIERTO";}else msg="NO SE PUDO ABRIR EL SERVIDOR";}
    if(s==SDLK_F6){if(joined){cli.stop();joined=false;SDL_LockAudioDevice(dev);game_=&g;SDL_UnlockAudioDevice(dev);}
     else{host.stop();joining=true;if(g.st==ls::PLAY)g.st=ls::PAUSE;}}
    if(s==SDLK_F11){bool full=SDL_GetWindowFlags(w)&SDL_WINDOW_FULLSCREEN_DESKTOP;SDL_SetWindowFullscreen(w,full?0:SDL_WINDOW_FULLSCREEN_DESKTOP);if(full)SDL_SetWindowSize(w,1280,720);}
   }
   if((e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_m)||(e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_X))snd_.music=!snd_.music;
   if((e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_q)||(e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_Y))view.toggle();
   if(e.type==SDL_CONTROLLERDEVICEADDED){if(!c)c=SDL_GameControllerOpen(e.cdevice.which);else for(auto&x:c2)if(!x){x=SDL_GameControllerOpen(e.cdevice.which);break;}}
   if(e.type==SDL_CONTROLLERDEVICEREMOVED)for(auto&x:c2)if(x&&!SDL_GameControllerGetAttached(x)){SDL_GameControllerClose(x);x=nullptr;}
   if(e.type==SDL_CONTROLLERDEVICEREMOVED&&c&&!SDL_GameControllerGetAttached(c)){
     SDL_GameControllerClose(c);c=nullptr;if(g.st==ls::PLAY)g.st=ls::PAUSE;}
  }
  const Uint8*k=SDL_GetKeyboardState(nullptr); // teclado para pruebas
  in.mx=k[SDL_SCANCODE_D]-k[SDL_SCANCODE_A];in.my=k[SDL_SCANCODE_S]-k[SDL_SCANCODE_W];
  in.ax=k[SDL_SCANCODE_RIGHT]-k[SDL_SCANCODE_LEFT];in.ay=k[SDL_SCANCODE_DOWN]-k[SDL_SCANCODE_UP];
  in.fire=k[SDL_SCANCODE_SPACE];in.start=k[SDL_SCANCODE_ESCAPE];in.ok=k[SDL_SCANCODE_RETURN];in.back=k[SDL_SCANCODE_BACKSPACE];
  if(useMouse&&!in.ax&&!in.ay){ // apuntar con el raton: direccion desde el personaje al cursor
   const ls::Game&v=joined?rg:g;ls::Ent me=v.p;if(joined&&cli.slot>=0&&cli.slot<3)me=v.m[cli.slot].p;
   int mx,my,ww,wh;Uint32 mb=SDL_GetMouseState(&mx,&my);SDL_GetWindowSize(w,&ww,&wh);float x,y,iz;
   if((v.st==ls::PLAY)&&ww>0&&wh>0&&view.proj({me.x,40,me.y},x,y,iz)){float dx=mx*float(view.RW)/ww-x,dy=(my*float(view.RH)/wh-y)/.8f,d=std::hypot(dx,dy);if(d>4){in.ax=dx/d;in.ay=dy/d;}}
   in.fire|=(mb&SDL_BUTTON(SDL_BUTTON_LEFT))!=0;}
  if(c&&!split){auto ax=[&](SDL_GameControllerAxis x){float v=SDL_GameControllerGetAxis(c,x)/32767.f;return v;};
   auto bt=[&](SDL_GameControllerButton b){return SDL_GameControllerGetButton(c,b)!=0;};
   float x=ax(SDL_CONTROLLER_AXIS_LEFTX),y=ax(SDL_CONTROLLER_AXIS_LEFTY);if(std::hypot(x,y)>.2f){in.mx=x;in.my=y;}
   x=ax(SDL_CONTROLLER_AXIS_RIGHTX);y=ax(SDL_CONTROLLER_AXIS_RIGHTY);if(std::hypot(x,y)>.3f){in.ax=x;in.ay=y;}
   in.fire|=ax(SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>.3f;in.start|=bt(SDL_CONTROLLER_BUTTON_START);
   if(bt(SDL_CONTROLLER_BUTTON_DPAD_UP))in.my=-1;if(bt(SDL_CONTROLLER_BUTTON_DPAD_DOWN))in.my=1;
   in.ok|=bt(SDL_CONTROLLER_BUTTON_A);in.back|=bt(SDL_CONTROLLER_BUTTON_B);}
  {SDL_GameController*loc[4]={split?c:nullptr,c2[0],c2[1],c2[2]};bool taken[3]={};int i=0;
   for(int k=0;k<3;k++){g.conn[k]=false;g.pin[k]=ls::Input();}
   for(auto h:loc){if(!h||i>=3)continue;g.conn[i]=taken[i]=true;ls::Input&q=g.pin[i++];
    auto ax=[&](SDL_GameControllerAxis x){return SDL_GameControllerGetAxis(h,x)/32767.f;};
    q.mx=ax(SDL_CONTROLLER_AXIS_LEFTX);q.my=ax(SDL_CONTROLLER_AXIS_LEFTY);q.ax=ax(SDL_CONTROLLER_AXIS_RIGHTX);q.ay=ax(SDL_CONTROLLER_AXIS_RIGHTY);q.fire=ax(SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>.3f;}
   if(!joined)host.poll(taken,g.conn,g.pin);}
  if(!seeded&&(in.ok||in.start)){g.seed=SDL_GetTicks();seeded=true;}
  if(t0>last)fps+=(1000.f/(t0-last)-fps)*.05f;float dt=std::min((t0-last)/1000.f,.05f);last=t0;if(joining){in=ls::Input();}
  if(joined){cli.step(in,rg);
   if(!cli.c.on()){cli.stop();joined=false;msgT=4;msg="CONEXION PERDIDA";SDL_LockAudioDevice(dev);game_=&g;SDL_UnlockAudioDevice(dev);}
   else{ls::OBST=ls::MAPS[rg.map];}}
  else{ls::OBST=ls::MAPS[g.map];g.update(in,dt);host.send_(g);}
  ls::Game&shown=joined?rg:g;
  if(dev){SDL_LockAudioDevice(dev);snd_.update(shown,dt);SDL_UnlockAudioDevice(dev);}
  {int now=g.map|g.mode<<2|g.level<<3|(snd_.music?0:32)|(view.RW==640?64:0);if(now!=cfg){cfg=now;ls::saveCfg(g.path+".cfg",now);}}
  view.draw(shown,fb.data(),dt);
  if(msgT>0){msgT-=dt;dot(fb.data(),760,msg,7,0xffd860);}
  if(joining){dot(fb.data(),440,"ESCRIBE LA IP Y PULSA ENTER",8,0xffffff);dot(fb.data(),540,ip+"-",10,0x48c860);}
  else if(shown.st!=ls::PLAY){
   if(host.on()){dot(fb.data(),4,"TU IP  "+myIp,4,0x48c860);dot(fb.data(),36,"INVITADOS  "+std::to_string(host.players()),3,0xffffff);}
   else if(joined)dot(fb.data(),4,cli.slot>=0?"ERES EL JUGADOR "+std::to_string(cli.slot+2)+"   F6 SALIR":std::string("ESPERANDO HUECO"),4,0x48c860);
   else dot(fb.data(),4,"F5 CREAR PARTIDA   F6 UNIRSE   F2 MANDOS   F11 VENTANA",4,0x9aa4ae);}
  {char s_[48];std::snprintf(s_,48,"FPS %d  %s",int(fps+.5f),view.RW==960?"CALIDAD":"RENDIMIENTO");ls::text(fb.data(),760,1062,s_,3,0xffffff);}
  SDL_BlitScaled(img,nullptr,SDL_GetWindowSurface(w),nullptr);SDL_UpdateWindowSurface(w);
  Uint32 used=SDL_GetTicks()-t0;if(used<16)SDL_Delay(16-used);}
 host.stop();cli.stop();g.endRun();SDL_Quit();return 0;}

