// Progresion permanente y guardado (copia de seguridad + escritura por renombrado)
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
namespace ls {
struct Save{uint32_t magic=0x4c535631;int coins=0,lv[6]={},bestWave=0,bestScore=0,kills=0,bosses=0,games=0,seconds=0;uint32_t sum=0;
 uint32_t hash()const{const uint8_t*p=(const uint8_t*)this;uint32_t h=2166136261u;for(size_t i=0;i<sizeof(Save)-4;i++)h=(h^p[i])*16777619u;return h;}};
inline bool readSave(const std::string&f,Save&s){FILE*h=fopen(f.c_str(),"rb");if(!h)return false;Save t;
 bool ok=fread(&t,sizeof t,1,h)==1;fclose(h);ok=ok&&t.magic==Save().magic&&t.sum==t.hash()&&t.coins>=0;
 for(int i=0;ok&&i<6;i++)ok=t.lv[i]>=0&&t.lv[i]<=5;if(ok)s=t;return ok;}
inline void loadSave(const std::string&f,Save&s){if(!readSave(f,s))readSave(f+".bak",s);}
inline bool writeSave(const std::string&f,Save&s){s.sum=s.hash();std::string tmp=f+".tmp",bak=f+".bak";
 FILE*h=fopen(tmp.c_str(),"wb");if(!h)return false;bool ok=fwrite(&s,sizeof s,1,h)==1;ok=fclose(h)==0&&ok;if(!ok)return false;
 Save old;if(readSave(f,old)){remove(bak.c_str());rename(f.c_str(),bak.c_str());}else remove(f.c_str());
 return rename(tmp.c_str(),f.c_str())==0;}
struct Item{const char*name,*desc;int price;};
const Item PERM[6]={{"VIDA MAXIMA","MAS 15 DE VIDA",60},{"DANO","MAS 12 POR CIENTO",80},{"VELOCIDAD","MAS 4 POR CIENTO",50},{"RECARGA","8 POR CIENTO MAS RAPIDA",50},{"CARGADOR","MAS 10 POR CIENTO",60},{"REGENERACION","RECUPERA VIDA CADA SEGUNDO",100}};
const Item RUN[8]={{"DANO","MAS 15 POR CIENTO",80},{"CADENCIA","8 POR CIENTO MAS RAPIDA",90},{"RECARGA","10 POR CIENTO MAS RAPIDA",60},{"CARGADOR","MAS 20 POR CIENTO",60},{"VELOCIDAD","MAS 7 POR CIENTO",60},{"CURAR","RECUPERA 50 DE VIDA",50},{"ESCUDO","10 SEGUNDOS SIN DANO",100},{"MUNICION ESPECIAL","35 POR CIENTO MAS DANO ESTA OLEADA",90}};
}
namespace ls {
// Arsenal en archivo propio: el guardado principal no cambia de formato
struct Arsenal{uint32_t magic=0x41525331,owned=1,equip=0;};
const int ARSW[10]={0,3,1,2,4,5,6,7,8,9},ARSP[10]={0,150,300,400,700,1200,900,1100,1300,1500},RANK[10]={0,2,3,1,4,5,6,7,8,9};
inline void loadArsenal(const std::string&f,Arsenal&a){for(const char*x:{"",".bak"}){FILE*h=fopen((f+x).c_str(),"rb");if(!h)continue;Arsenal t;
  bool ok=fread(&t,sizeof t,1,h)==1;fclose(h);if(ok&&t.magic==Arsenal().magic&&t.owned<1024&&t.equip<10&&(t.owned>>t.equip&1)){a=t;return;}}}
inline bool writeArsenal(const std::string&f,const Arsenal&a){std::string tmp=f+".tmp";FILE*h=fopen(tmp.c_str(),"wb");if(!h)return false;
 bool ok=fwrite(&a,sizeof a,1,h)==1;ok=fclose(h)==0&&ok;if(!ok)return false;Arsenal old;FILE*o=fopen(f.c_str(),"rb");bool good=o&&fread(&old,sizeof old,1,o)==1&&old.magic==a.magic;if(o)fclose(o);
 if(good){remove((f+".bak").c_str());rename(f.c_str(),(f+".bak").c_str());}else remove(f.c_str());return rename(tmp.c_str(),f.c_str())==0;}
}
namespace ls {
// Personajes y habilidades, en archivo propio (.hero)
struct Hero{uint32_t magic=0x48455231,skills=0,owned=1,equip=0;};
const Item SKILL[9]={{"ATAQUE CRITICO","15 POR CIENTO DE DANO DOBLE",150},{"ATAQUE RECARGA","RECARGA 25 POR CIENTO MAS RAPIDA",300},{"ATAQUE FURIA","MAS DANO CON POCA VIDA",500},
 {"DEFENSA PIEL","15 POR CIENTO MENOS DANO",150},{"DEFENSA VAMPIRO","CADA BAJA RECUPERA 2 DE VIDA",300},{"DEFENSA REVIVIR","UNA VEZ POR PARTIDA",500},
 {"BOTIN SAQUEO","25 POR CIENTO MAS CREDITOS",150},{"BOTIN CONTRATO","20 POR CIENTO MAS MONEDAS",300},{"BOTIN ESCUDO","8 SEGUNDOS AL EMPEZAR OLEADA",500}};
const Item CHARS[4]={{"SOLDADO","EQUILIBRADO",0},{"EXPLORADORA","MAS VELOCIDAD Y MENOS VIDA",500},{"TANQUE","MAS VIDA Y MENOS VELOCIDAD",700},{"INGENIERO","RECARGA RAPIDA Y 100 CREDITOS",900}};
inline void loadHero(const std::string&f,Hero&h){for(const char*x:{"",".bak"}){FILE*i=fopen((f+x).c_str(),"rb");if(!i)continue;Hero t;bool ok=fread(&t,sizeof t,1,i)==1;fclose(i);
  if(ok&&t.magic==Hero().magic&&t.skills<512&&t.owned<16&&t.equip<4&&(t.owned>>t.equip&1)){h=t;return;}}}
inline bool writeHero(const std::string&f,const Hero&h){std::string tmp=f+".tmp";FILE*o=fopen(tmp.c_str(),"wb");if(!o)return false;bool ok=fwrite(&h,sizeof h,1,o)==1;ok=fclose(o)==0&&ok;if(!ok)return false;
 Hero old;FILE*i=fopen(f.c_str(),"rb");bool good=i&&fread(&old,sizeof old,1,i)==1&&old.magic==h.magic;if(i)fclose(i);
 if(good){remove((f+".bak").c_str());rename(f.c_str(),(f+".bak").c_str());}else remove(f.c_str());return rename(tmp.c_str(),f.c_str())==0;}
}
namespace ls {
// Logros internos, en archivo propio (.ach)
const Item ACH[8]={{"PRIMERA SANGRE","ELIMINA UN ZOMBI",50},{"EXTERMINADOR","500 ZOMBIS EN TOTAL",150},{"RESISTENTE","LLEGA A LA OLEADA 10",150},{"CAZAJEFES","3 JEFES EN TOTAL",200},
 {"VETERANO","20 PARTIDAS",200},{"SIN DESCANSO","60 MINUTOS EN TOTAL",250},{"VICTORIA","GANA EL MODO 10 OLEADAS",300},{"DE ACERO","OLEADA 5 EN DIFICIL",250}};
inline void loadAch(const std::string&f,uint32_t&m){FILE*i=fopen(f.c_str(),"rb");if(!i)return;uint32_t d[2];if(fread(d,4,2,i)==2&&d[0]==0x41434831&&d[1]<256)m=d[1];fclose(i);}
inline bool writeAch(const std::string&f,uint32_t m){std::string tmp=f+".tmp";FILE*o=fopen(tmp.c_str(),"wb");if(!o)return false;uint32_t d[2]={0x41434831,m};bool ok=fwrite(d,4,2,o)==2;ok=fclose(o)==0&&ok;if(!ok)return false;remove(f.c_str());return rename(tmp.c_str(),f.c_str())==0;}
}
namespace ls {
// Ajustes: mapa, modo, dificultad, musica y calidad
inline int loadCfg(const std::string&f){FILE*i=fopen(f.c_str(),"rb");if(!i)return 8;int d[2];bool ok=fread(d,4,2,i)==2;fclose(i);return ok&&d[0]==0x4346&&d[1]>=0&&d[1]<128?d[1]:8;}
inline void saveCfg(const std::string&f,int v){FILE*o=fopen(f.c_str(),"wb");if(!o)return;int d[2]={0x4346,v};fwrite(d,4,2,o);fclose(o);}
}
namespace ls {
// Mejoras de cada arma y desafios, en archivo propio (.ext)
struct Extra{uint32_t magic=0x45585431,chal=0;uint8_t lv[10]={},pad[2]={};};
inline void loadExtra(const std::string&f,Extra&e){for(const char*x:{"",".bak"}){FILE*i=fopen((f+x).c_str(),"rb");if(!i)continue;Extra t;bool ok=fread(&t,sizeof t,1,i)==1;fclose(i);ok=ok&&t.magic==Extra().magic&&t.chal<10000;for(int k=0;ok&&k<10;k++)ok=t.lv[k]<=3;if(ok){e=t;return;}}}
inline bool writeExtra(const std::string&f,const Extra&e){std::string tmp=f+".tmp";FILE*o=fopen(tmp.c_str(),"wb");if(!o)return false;bool ok=fwrite(&e,sizeof e,1,o)==1;ok=fclose(o)==0&&ok;if(!ok)return false;
 Extra old;FILE*i=fopen(f.c_str(),"rb");bool good=i&&fread(&old,sizeof old,1,i)==1&&old.magic==e.magic;if(i)fclose(i);if(good){remove((f+".bak").c_str());rename(f.c_str(),(f+".bak").c_str());}else remove(f.c_str());return rename(tmp.c_str(),f.c_str())==0;}
}
