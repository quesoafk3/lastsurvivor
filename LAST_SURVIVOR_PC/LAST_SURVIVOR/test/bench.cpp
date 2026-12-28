#include <chrono>
#include "../src/gfx.h"
static ls::View v;static uint32_t px[ls::W*ls::H];
int main(int argc,char**){static ls::Game g;g.start();
 for(int i=0;i<60;i++){g.left=1;g.addEnemy();g.e[i].x=560+(i%10)*90;g.e[i].y=380+(i/10)*80;}
 if(argc>1)v.toggle();
 v.draw(g,px,.016f);auto a=std::chrono::steady_clock::now();for(int i=0;i<300;i++)v.draw(g,px,.016f);
 printf("%.2f ms por fotograma\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count()/300);
 FILE*f=fopen("b.ppm","wb");fprintf(f,"P6 %d %d 255\n",ls::W,ls::H);for(auto c:px){fputc(c>>16,f);fputc(c>>8,f);fputc(c,f);}fclose(f);}
