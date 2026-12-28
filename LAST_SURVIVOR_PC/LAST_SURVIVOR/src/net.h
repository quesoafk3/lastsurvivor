// Multijugador en red (PC). El anfitrion simula la partida; los invitados envian su mando y reciben el estado.
#pragma once
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sock_t;
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
typedef int sock_t;
#define INVALID_SOCKET (-1)
#endif
#include <cstring>
#include <string>
#include <vector>
#include "game.h"
namespace net {
const int PORT=47777;
const uint32_t MAGIC=0x4C530001;
inline void init(){
#ifdef _WIN32
 WSADATA d;WSAStartup(MAKEWORD(2,2),&d);
#endif
}
inline void shut(sock_t&s){if(s==INVALID_SOCKET)return;
#ifdef _WIN32
 closesocket(s);
#else
 close(s);
#endif
 s=INVALID_SOCKET;}
inline bool wouldBlock(){
#ifdef _WIN32
 return WSAGetLastError()==WSAEWOULDBLOCK;
#else
 return errno==EWOULDBLOCK||errno==EAGAIN||errno==EINPROGRESS;
#endif
}
inline void setup(sock_t s){int one=1;setsockopt(s,IPPROTO_TCP,TCP_NODELAY,(const char*)&one,sizeof one);
#ifdef _WIN32
 u_long nb=1;ioctlsocket(s,FIONBIO,&nb);
#else
 fcntl(s,F_SETFL,fcntl(s,F_GETFL,0)|O_NONBLOCK);
#endif
}
struct Conn{
 sock_t s=INVALID_SOCKET;std::vector<char>in,out;
 bool on()const{return s!=INVALID_SOCKET;}
 void drop(){shut(s);in.clear();out.clear();}
 void flush(){while(on()&&!out.empty()){
#ifdef MSG_NOSIGNAL
   int n=send(s,out.data(),int(out.size()),MSG_NOSIGNAL);
#else
   int n=send(s,out.data(),int(out.size()),0);
#endif
   if(n>0)out.erase(out.begin(),out.begin()+n);else{if(!wouldBlock())drop();return;}}}
 void push(const void*p,size_t n){out.insert(out.end(),(const char*)p,(const char*)p+n);}
 void pull(){char b[16384];while(on()){int n=recv(s,b,sizeof b,0);
   if(n>0){in.insert(in.end(),b,b+n);if(in.size()>(1u<<21))drop();}else{if(n==0||!wouldBlock())drop();return;}}}
 bool take(void*p,size_t n){if(in.size()<n)return false;std::memcpy(p,in.data(),n);in.erase(in.begin(),in.begin()+n);return true;}
};
// ---- copia del estado: todo Game menos la ruta de guardado (es un std::string local) ----
inline size_t pathOff(const ls::Game&g){return size_t((const char*)&g.path-(const char*)&g);}
inline size_t stateSize(){return sizeof(ls::Game)-sizeof(std::string);}
inline void pack(const ls::Game&g,std::vector<char>&v){const char*p=(const char*)&g;size_t a=pathOff(g),b=a+sizeof(std::string);
 v.assign(p,p+a);v.insert(v.end(),p+b,p+sizeof(ls::Game));}
inline void unpack(const char*v,ls::Game&g){char*p=(char*)(void*)&g;size_t a=pathOff(g),b=a+sizeof(std::string);
 std::memcpy(p,v,a);std::memcpy(p+b,v+a,sizeof(ls::Game)-b);
 // no fiarse de los indices que llegan por la red
 auto lim=[](int&x,int n){if(x<0||x>=n)x=0;};
 lim(g.map,3);lim(g.weapon,10);lim(g.obj,3);lim(g.sel,11);if(int(g.st)<0||int(g.st)>9)g.st=ls::MENU;
 for(auto&q:g.e)lim(q.type,7);for(auto&q:g.b)lim(q.type,10);
 if(g.ars.equip>9)g.ars.equip=0;if(g.hero.equip>3)g.hero.equip=0;}
struct Host{
 sock_t ls_=INVALID_SOCKET;Conn c[3];int slot[3]={-1,-1,-1};ls::Input in[3];int snd[3]={};
 bool on()const{return ls_!=INVALID_SOCKET;}
 bool start(){ls_=socket(AF_INET,SOCK_STREAM,0);if(!on())return false;int one=1;
#ifndef _WIN32
  setsockopt(ls_,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);
#endif
  (void)one;sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(PORT);a.sin_addr.s_addr=htonl(INADDR_ANY);
  if(bind(ls_,(sockaddr*)&a,sizeof a)||listen(ls_,3)){shut(ls_);return false;}setup(ls_);return true;}
 void stop(){for(auto&x:c)x.drop();shut(ls_);}
 // taken[i]: hueco ocupado por un mando local. Devuelve los huecos usados por la red en conn/pin.
 void poll(const bool taken[3],bool conn[3],ls::Input pin[3]){
  if(!on())return;
  sock_t s=accept(ls_,nullptr,nullptr);
  if(s!=INVALID_SOCKET){int i=0;while(i<3&&c[i].on())i++;if(i==3)shut(s);else{setup(s);c[i].s=s;slot[i]=-1;in[i]={};
    uint32_t h[2]={MAGIC,uint32_t(stateSize())};c[i].push(h,sizeof h);}}
  bool used[3]={taken[0],taken[1],taken[2]};
  for(int i=0;i<3;i++){if(!c[i].on()){slot[i]=-1;continue;}c[i].pull();while(c[i].take(&in[i],sizeof(ls::Input))){}
   if(slot[i]>=0&&used[slot[i]])slot[i]=-1;if(slot[i]>=0)used[slot[i]]=true;}
  for(int i=0;i<3;i++){if(!c[i].on())continue;if(slot[i]<0)for(int j=0;j<3;j++)if(!used[j]){slot[i]=j;used[j]=true;break;}
   if(slot[i]>=0){conn[slot[i]]=true;pin[slot[i]]=in[i];}}
 }
 void send_(const ls::Game&g){if(!on())return;std::vector<char>v;
  for(int i=0;i<3;i++){if(!c[i].on())continue;snd[i]|=g.snd;c[i].flush();if(!c[i].on()||!c[i].out.empty())continue;
   if(v.empty())pack(g,v);int32_t h[2]={slot[i],snd[i]};snd[i]=0;c[i].push(h,sizeof h);c[i].push(v.data(),v.size());c[i].flush();}}
 int players()const{int n=0;for(auto&x:c)n+=x.on();return n;}
};
struct Client{
 Conn c;bool hello=false;int slot=-1;
 bool connectTo(const std::string&ip){stop();addrinfo h{},*r=nullptr;h.ai_family=AF_INET;h.ai_socktype=SOCK_STREAM;
  if(getaddrinfo(ip.c_str(),std::to_string(PORT).c_str(),&h,&r)||!r)return false;
  sock_t s=socket(AF_INET,SOCK_STREAM,0);if(s==INVALID_SOCKET){freeaddrinfo(r);return false;}setup(s);
  int rc=connect(s,r->ai_addr,int(r->ai_addrlen));freeaddrinfo(r);
  if(rc){fd_set w,x;FD_ZERO(&w);FD_ZERO(&x);FD_SET(s,&w);FD_SET(s,&x);timeval t{4,0};
   int err=0;socklen_t n=sizeof err;
   if(!wouldBlockConnect()||select(int(s)+1,nullptr,&w,&x,&t)<=0||FD_ISSET(s,&x)||getsockopt(s,SOL_SOCKET,SO_ERROR,(char*)&err,&n)||err){shut(s);return false;}}
  c.s=s;return true;}
 static bool wouldBlockConnect(){
#ifdef _WIN32
  return WSAGetLastError()==WSAEWOULDBLOCK;
#else
  return errno==EINPROGRESS;
#endif
 }
 void stop(){c.drop();hello=false;slot=-1;}
 // envia el mando y aplica el estado mas reciente. snd acumula los sonidos recibidos.
 bool step(const ls::Input&in,ls::Game&g){if(!c.on())return false;
  if(c.out.empty())c.push(&in,sizeof in);c.flush();c.pull();
  if(!hello){uint32_t h[2];if(!c.take(h,sizeof h))return false;if(h[0]!=MAGIC||h[1]!=uint32_t(stateSize())){stop();return false;}hello=true;}
  size_t pk=8+stateSize();bool got=false;int snd=0;
  while(c.in.size()>=pk){int32_t h[2];std::memcpy(h,c.in.data(),8);slot=h[0];snd|=h[1];unpack(c.in.data()+8,g);c.in.erase(c.in.begin(),c.in.begin()+pk);got=true;}
  g.snd=got?snd:0;return got;}
};
inline std::string localIp(){char n[256]={};if(gethostname(n,255))return "";addrinfo h{},*r=nullptr;h.ai_family=AF_INET;
 if(getaddrinfo(n,nullptr,&h,&r))return "";std::string out;
 for(auto*p=r;p;p=p->ai_next){std::string s=inet_ntoa(((sockaddr_in*)p->ai_addr)->sin_addr);if(s.rfind("127.",0)){if(!out.empty())out+="  ";out+=s;}}
 freeaddrinfo(r);return out;}
}
