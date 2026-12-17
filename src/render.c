#include "engine.h"
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Coordinates in the virtual screen. All colors below are 0xRRGGBB.
static uint32_t *fb;
static uint32_t rgba(unsigned c){
    return 0xff000000u | ((c&255)<<16) | (c&0xff00) | (c>>16);
}
static void dot(int x,int y,unsigned c){
    if((unsigned)x<W && (unsigned)y<H) fb[y*W+x]=rgba(c);
}
static void box(int x,int y,int w,int h,unsigned c){
    for(int j=0;j<h;j++) for(int i=0;i<w;i++) dot(x+i,y+j,c);
}
static unsigned mix(unsigned a,unsigned b,int v){
    if(v<=0) return a;
    if(v>=256) return b;
    unsigned t=(unsigned)v;
    return ((((a&0xff00ff)*(256-t)+(b&0xff00ff)*t)>>8)&0xff00ff)
          |((((a&0xff00)*(256-t)+(b&0xff00)*t)>>8)&0xff00);
}
enum { WHITE=0xfff8de,MINT=0x70fff1,AMBER=0xffb349,RED=0xff545c,INK=0x0b0c21,BLUE=0x91a5ce };
static const unsigned char glyphs[][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
 {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14},{0,0,0,31,0,0,0},{1,1,2,4,8,16,16},
 {0,4,4,31,4,4,0},{0,8,4,2,4,8,0},{0,4,4,0,4,4,0}
};
static int glyph(char ch,int row){
    const char *abc="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-/+>:";
    const char *p=strchr(abc,ch);
    return p && ch ? glyphs[p-abc][row] : 0;
}
static void text(int x,int y,const char *s,int k,unsigned c){
    for(;*s;s++,x+=6*k){
        for(int j=0;j<7;j++){
            int bits=glyph(*s,j);
            for(int i=0;i<5;i++) if(bits&(16>>i)) box(x+i*k,y+j*k,k,k,c);
        }
    }
}
static void center(int y,const char *s,int k,unsigned c){
    text((W-(int)strlen(s)*6*k+k)/2,y,s,k,c);
}
static void logo(int x,int y,const char *s,unsigned top,unsigned bottom){
    for(int pass=4;pass>=0;pass--){
        for(int j=0;j<35;j++){
            unsigned c=pass ? (pass>=3?0x1a1032:0x8e3649) : mix(top,bottom,j*7);
            if(!pass && j%5==0) c=mix(c,0xffffff,50);
            for(int n=0;s[n];n++){
                int bits=glyph(s[n],j/5);
                for(int i=0;i<5;i++) if(bits&(16>>i))
                    box(x+n*30+i*5+(35-j)/4,y+j+pass,6,1,c);
            }
        }
    }
}
static uint32_t hash(int x,int y){
    uint32_t v=(unsigned)x*374761393u+(unsigned)y*668265263u;
    v=(v^(v>>13))*1274126177u;
    return v^(v>>16);
}
static unsigned sky[2][W*H];
static int ready[2];
static void paint_sky(int title){
    int cx=title?303:331,cy=title?82:76,r=title?59:45;
    for(int y=0;y<H;y++) for(int x=0;x<W;x++){
        int dx=x-cx,dy=y-cy;
        double d=sqrt(dx*dx+dy*dy);
        int noise=(int)(hash(x,y)%12);
        double cloud=sin(.046*x+.031*y)*9+sin(.13*x-.081*y)*4+sin(.32*y+.21*x)*1.4;
        int band=abs((int)(y+.4*x-210+cloud));
        unsigned c=mix(0x080c21,0x251d4b,y*150/H);
        c=mix(c,0x6a3689,130-band*2+noise);
        c=mix(c,0x2b8dbe,85-abs((int)(y+.46*x+cloud-252))*3+noise);
        c=mix(c,0xd3516e,170-(int)(d-r)*4+noise);
        // Rings have separate near and far halves so the planet occludes the back.
        double v=dy+.32*dx;
        int ring=(int)sqrt(dx*dx+v*v*18);
        if(d<=r){
            double z=sqrt(r*r-d*d);
            int lat=(int)(dy+.25*dx+.24*z+sin(dx*.13)*.9);
            double light=(-dx*.55-dy*.80+z*.12)/r;
            int grain=(int)(hash(5,lat)%30)+noise;
            c=mix(0x241939,0x863153,(int)(light*175)+grain+89);
            c=mix(c,0xfd6744,(int)(light*393)+grain-64);
            c=mix(c,0xffd27b,(int)(light*620)+grain-399);
            if((lat+100)%13<2) c=mix(c,0x4c2149,39);
            if(d>r-1.5) c=mix(c,0xffdb91,light>0?220:38);
        }
        if((d>r || v>0) && ring>r*1.25 && ring<r*2.07){
            int n=ring-r*5/4;
            int alpha=(n<4||n==10||n==32)?175:(n>12&&n<28?100:18);
            c=mix(c,n<28?0xffad77:0xec768b,alpha+(int)(hash(n,5)%37));
        }
        if(!title) c=mix(c,0x060c20,135);
        sky[title][y*W+x]=rgba(c);
    }
    ready[title]=1;
}
static void background(int title,int t){
    if(!ready[title]) paint_sky(title);
    memcpy(fb,sky[title],sizeof sky[0]);
    for(int i=0;i<235;i++){
        int x=hash(i,3)%W,y=(hash(i,7)%H+t/(3+i%14))%H;
        int dx=x-(title?303:331),dy=y-(title?82:76);
        if(dx*dx+dy*dy<(title?3600:2116)) continue;
        unsigned color=i%5==0?0xffdcac:0xb4dfff;
        dot(x,y,mix(0x151435,color,40+hash(i,2)%189));
        if(i%19==0){
            box(x-1,y,3,1,0x7089b2);
            box(x,y-2,1,5,0x7089b2);
            dot(x,y,WHITE);
        }
    }
}
static const char *ship[]={
 "..........1..........",".........161.........",".........161.........",
 "........16641........","........16641........",".......1655541.......",
 ".......1653341.......","....1..1633341..1....","....21.1643341.12....",
 "...122166444461221...","...126664222466621...","..12266422622466221..",
 "..12664126662146621..",".1264411666661144621.",".12411.1333331.11421.",
 "121....1755571....121","11.....71...17.....11"};
static void craft(int x,int y,int t,int hero){
    static const unsigned pal[]={0,0x16142d,0xf34c39,0x1766ab,0x8399c1,0x45f9ff,WHITE,AMBER};
    if(hero){
        for(int a=0;a<120;a++){
            int w=2+(120-a)/8;
            for(int b=-w;b<=w;b++){
                if(abs(b)*7+(int)(hash(a,t/3+b)%38)>120-a) continue;
                dot(x-12-a+b,y+12+a+b,abs(b)*8+a<28?WHITE:abs(b)*8+a<62?AMBER:0xea4845);
            }
        }
        for(int v=-40;v<=40;v++) for(int u=-40;u<=40;u++){
            int i=(u+v+46)/4,j=(v-u+42)/4;
            if(i>=0 && i<21 && j>=0 && j<17 && ship[j][i]!='.')
                dot(x+u,y+v,pal[ship[j][i]-'0']);
        }
    }else{
        for(int i=-2;i<=2;i++){
            int h=9-abs(i)*3+t%3;
            box(x+i,y+7,1,h,0xff5539);
            box(x+i,y+7,1,h/2,AMBER);
        }
        for(int j=0;j<17;j++) for(int i=0;i<21;i++)
            if(ship[j][i]!='.') dot(x+i-10,y+j-8,pal[ship[j][i]-'0']);
    }
}
static void rock(int x,int y,int r,int skin,int lit){
    static const unsigned pal[]={0x130f27,0x43324e,0x674962,0x986471,0xdb886f,0xffc385};
    for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i++){
        int a=i*16/r,b=j*16/r;
        int d=a*a+b*b;
        if(d>248 || a+b>20 || a-b>18 || a+b< -19 || b-a>18) continue;
        int k=(31-a-b+(int)(hash((a+19)/4,(b+17)/4+skin)%6))/10;
        int q=a+3-skin*2,p=b+4;
        int pit=q*q+p*p;
        if(pit<26 || (a+6)*(a+6)+(b-7)*(b-7)<12) k-=2;
        if(pit>=26 && pit<39 && p>0) k++;
        if(d>185) k=(a+b< -4)?5:0;
        if(k<0) k=0;
        if(k>5) k=5;
        dot(x+i,y+j,lit?WHITE:pal[k]);
    }
}
static void title_screen(int t,int best){
    char buf[32];
    rock(373,176+(int)(4*sin(t*.032)),24,2,0);
    rock(340,188-(int)(3*sin(t*.025)),7,0,0);
    rock(225,29+(int)(3*sin(t*.02)),11,1,0);
    rock(13,210,18,3,0);
    craft(264,122+(int)(3*sin(t*.05)),t,1);
    box(26,26,14,2,MINT);
    text(46,24,"ORBITAL ARCADE",1,MINT);
    logo(21,43,"CINDER",0xffffff,0xffcd86);
    logo(21,87,"RUN",0xffc147,0xff3938);
    for(int j=0;j<3;j++) for(int i=0;i<6;i++)
        box(123+i/3,113-j*10-i,42+j*7,1,j==0?RED:AMBER);
    box(23,144,139,24,0x9b3545);
    box(23,141,139,24,AMBER);
    text(30,150, t%70<52?"> PRESS SPACE TO PLAY":"  PRESS SPACE TO PLAY",1,INK);
    snprintf(buf,sizeof buf,"BEST  %07d",best);
    text(25,180,buf,1,WHITE);
    text(232,199,"3 WAVES / 1 GUARDIAN",1,WHITE);
}
#define GET(key) field(L,key)
static void objects(lua_State *L,const char *key,int kind){
    lua_getfield(L,-1,key);
    int n=(int)lua_rawlen(L,-1);
    for(int i=1;i<=n;i++){
        lua_rawgeti(L,-1,i);
        int x=GET("x"),y=GET("y");
        switch(kind){
        case 0: rock(x,y,GET("r"),GET("skin"),GET("lit")); break;
        case 1:
            box(x-1,y-2,3,7,0x1e85ad);
            box(x,y-2,1,5,MINT); dot(x,y-2,WHITE); break;
        case 2: {
            int hp=GET("kind")==1;
            box(x-6,y-6,13,13,hp?RED:MINT);
            box(x-5,y-5,11,11,INK);
            text(x-2,y-3,hp?"+":"3",1,hp?RED:MINT);
            break;
        }
        case 3:
            box(x-3,y-1,7,3,RED); box(x-1,y-3,3,7,RED);
            box(x-1,y-1,3,3,WHITE); break;
        case 4: {
            int k=GET("ttl")>10?2:1;
            int c=GET("color");
            box(x,y,k,k,c==2?MINT:c==1?RED:k==2?WHITE:AMBER);
            break;
        }
        }
        lua_pop(L,1);
    }
    lua_pop(L,1);
}
static void guardian(lua_State *L){
    lua_getfield(L,-1,"boss");
    if(lua_istable(L,-1)){
        int x=GET("x"),y=GET("y"),lit=GET("lit");
        for(int i=-25;i<=25;i++){
            int k=abs(i);
            int h=k<9?9-k/3:k<20?5:8;
            int p=y+(k<9?0:k/3);
            box(x+i,p-h,1,h*2,lit?WHITE:0x483453);
            box(x+i,p-h,1,3,lit?WHITE:0xda7280);
            if(k>19) box(x+i,p+h-3,1,4,AMBER);
        }
        box(x-7,y-3,15,8,INK); box(x-5,y-1,11,4,RED); box(x-2,y,5,2,WHITE);
        box(143,19,98,4,INK); box(144,20,GET("hp")*2,2,RED);
    }
    lua_pop(L,1);
}
static void hud(lua_State *L){
    char buf[32];
    box(0,0,W,16,INK);
    box(0,16,W,1,0x393455);
    for(int i=0;i<3;i++){
        int x=8+i*11;
        int c=i<GET("hp")?RED:0x48344f;
        box(x,6,9,3,c);box(x+1,5,3,1,c);box(x+5,5,3,1,c);
        for(int j=0;j<4;j++) box(x+1+j,9+j,7-j*2,1,c);
    }
    text(49,5,"EMP",1,MINT);
    box(72,6,39,5,0x263657);
    box(72,6,GET("charge")*39/360,5,GET("charge")==360?MINT:BLUE);
    snprintf(buf,sizeof buf,"WAVE %d/3",GET("stage"));
    center(5,GET("stage")==4?"GUARDIAN":buf,1,AMBER);
    if(GET("boost")) text(239,5,"3X",1,MINT);
    if(GET("combo")>1){
        snprintf(buf,sizeof buf,"X%d",GET("combo"));
        text(278,5,buf,1,AMBER);
    }
    snprintf(buf,sizeof buf,"%07d",GET("score")); text(334,5,buf,1,WHITE);
    if(GET("age")<75 && GET("mode")==PLAY){
        snprintf(buf,sizeof buf,"WAVE %d",GET("stage"));
        center(91,GET("stage")==4?"GUARDIAN":buf,2,WHITE);
        if(GET("stage")==1) center(114,"HOLD SPACE TO FIRE",1,MINT);
    }
}
static void overlay(lua_State *L,int mode){
    char buf[48];
    const char *name=mode==DEAD?"SHIP LOST":mode==HOLD?"PAUSED":"ORBIT CLEAR";
    for(int y=17;y<H;y++) for(int x=y%2;x<W;x+=2) dot(x,y,INK);
    box(79,61,226,105,0x394160);box(80,62,224,103,INK);
    box(157,61,70,2,mode==DEAD?RED:MINT);
    center(77,name,2,mode==DEAD?RED:WHITE);
    snprintf(buf,sizeof buf,"SCORE %07d   BEST %07d",GET("score"),GET("best"));
    center(104,buf,1,AMBER);
    center(126,mode==HOLD?"P / ENTER TO RESUME":"SPACE TO RETRY",1,MINT);
    center(146,"WASD MOVE   SPACE FIRE   X EMP",1,BLUE);
}
void render(lua_State *L,uint32_t *pixels){
    fb=pixels;
    int mode=GET("mode"),t=GET("t");
    background(mode==TITLE,t);
    if(mode==TITLE){title_screen(t,GET("best"));return;}
    objects(L,"rocks",0);
    objects(L,"shots",1);
    objects(L,"drops",2);
    guardian(L);
    objects(L,"enemy",3);
    objects(L,"sparks",4);
    int x=GET("x"),y=GET("y"),flash=GET("flash");
    if(flash){
        int rad=(24-flash)*17;
        for(int j=0;j<1500;j++){
            double a=j*.00419;
            dot(x+(int)(rad*cos(a)),y+(int)(rad*sin(a)),MINT);
        }
    }
    if(mode!=DEAD && GET("inv")%8<5) craft(x,y,t,0);
    hud(L);
    if(mode!=PLAY) overlay(L,mode);
}
