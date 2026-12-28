from PIL import Image,ImageDraw,ImageFilter,ImageFont
import random,os
random.seed(7);S=1024
im=Image.new('RGB',(S,S));d=ImageDraw.Draw(im)
for y in range(S):
    t=min(1,y/700);d.line((0,y,S,y),fill=(int(18+190*t**2),int(8+62*t**3),int(14+8*t)))
def glow(x,y,r,c,a):
    m=Image.new('L',(S,S));ImageDraw.Draw(m).ellipse((x-r,y-r,x+r,y+r),fill=a)
    im.paste(Image.new('RGB',(S,S),c),(0,0),m.filter(ImageFilter.GaussianBlur(r/2)))
glow(512,560,300,(255,150,50),230);d=ImageDraw.Draw(im)
x=0
while x<S:
    w=random.randint(60,130);h=random.randint(120,380) if abs(x-450)>200 else random.randint(60,150);top=700-h
    d.polygon([(x,760),(x,top+30),(x+w*.3,top),(x+w*.5,top+45),(x+w,top+15),(x+w,760)],fill=(34,13,14))
    for wy in range(int(top)+70,660,38):
        for wx in range(x+14,x+w-18,30):
            if random.random()<.12:d.rectangle((wx,wy,wx+10,wy+16),fill=(240,130,40))
    x+=w
def person(x,base,h,col,rim,eyes):
    u=h/10;l=random.uniform(-.5,.5)*u
    def shape(ox,c):
        X=x+ox
        d.ellipse((X-u+l,base-h,X+u+l,base-h+2.2*u),fill=c)
        d.polygon([(X-2*u+l,base-h+2.3*u),(X+2*u+l,base-h+2.1*u),(X+1.3*u,base-4*u),(X-1.3*u,base-4*u)],fill=c)
        for s in(-1,1):
            d.line((X+s*.8*u,base-4.2*u,X+s*1.3*u,base),fill=c,width=int(u*.9))
            d.line((X+s*1.7*u+l,base-h+2.7*u,X+s*3*u,base-h+random.uniform(3,6)*u),fill=c,width=int(u*.65))
    st=random.getstate();shape(-4,rim);random.setstate(st);shape(0,col)
    if eyes:
        for s in(-.4,.4):d.ellipse((x+l+s*u-4,base-h+u-3,x+l+s*u+4,base-h+u+3),fill=(255,60,30))
for row,(base,h,col) in enumerate([(730,130,(60,22,18)),(790,180,(36,14,14)),(870,240,(18,8,10))]):
    for i in range(12-row*2):
        x=i*S/(11-row*2)+random.randint(-35,35)
        if row<2 or abs(x-512)>230:person(x,base+random.randint(-15,15),h*random.uniform(.85,1.15),col,(150,60,25),True)
glow(512,860,330,(110,30,15),120);d=ImageDraw.Draw(im)
def hero(o,c):
    X=512+o
    d.ellipse((X-72,390,X+72,545),fill=c)
    d.polygon([(X-190,620),(X-105,545),(X+105,545),(X+190,620),(X+150,1024),(X-150,1024)],fill=c)
    d.line((X-170,610,X-215,800,X-150,930),fill=c,width=80,joint='curve')
    d.line((X+170,610,X+235,730,X+200,850),fill=c,width=80,joint='curve')
hero(-9,(255,140,50));hero(9,(190,45,30));hero(0,(12,11,14))
d.rounded_rectangle((412,590,612,880),40,fill=(34,30,28),outline=(150,70,35),width=5)
d.rounded_rectangle((435,740,589,850),20,fill=(24,22,22),outline=(110,55,30),width=4)
d.rounded_rectangle((405,555,619,610),25,fill=(48,42,32))
for a,b,w in[((720,880),(800,620),46),((795,640),(862,430),22),((760,750),(815,790),30)]:
    d.line((*a,*b),fill=(8,8,10),width=w);d.line((a[0]-w//2,a[1],b[0]-w//2,b[1]),fill=(220,110,45),width=4)
F='/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf'
def title(t,y,w,col):
    f=ImageFont.truetype(F,100);b=f.getbbox(t,stroke_width=4)
    m=Image.new('RGBA',(b[2]-b[0],b[3]-b[1]));ImageDraw.Draw(m).text((-b[0],-b[1]),t,font=f,fill=col,stroke_width=4,stroke_fill=(10,4,4))
    m=m.resize((w,int(m.height*w/m.width*1.15)));im.paste(m,((S-w)//2,y),m)
title('LAST',20,370,(244,232,214));title('SURVIVOR',180,940,(232,62,36))
im.resize((512,512),Image.LANCZOS).save(os.path.join(os.path.dirname(os.path.abspath(__file__)),'sce_sys/icon0.png'))
