#include "engine.h"
#include "lauxlib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int trial,step_no;
#define CHECK(x) do { if(!(x)){fprintf(stderr,"seed=%d step=%d %s:%d: %s\n",trial,step_no,__FILE__,__LINE__,#x);exit(1);} } while(0)
static void script_test(const char *s){
    lua_State *L=state();
    if(luaL_dostring(L,s)){
        fprintf(stderr,"%s\n",lua_tostring(L,-1)); CHECK(0);
    }
}
static int get(const char *name){
    lua_State *L=state();
    lua_getglobal(L,"G");
    int value=field(L,name);
    lua_pop(L,1);
    return value;
}
static void run(int keys){
    CHECK(tick(keys,-1,-1)>=0);
}
static void start(int seed){
    CHECK(boot(seed,0)==0);
    CHECK(mode()==TITLE);
    run(START);
    CHECK(mode()==PLAY);
}
static void unit(void){
    CHECK(boot(7,-5)==0 && high()==0);
    CHECK(samples(-1)==0 && samples(7)==0);
    for(int k=0;k<7;k++){
        int16_t *pcm=tone(k);
        int peak=0;
        for(int i=0;i<samples(k);i++) if(abs(pcm[i])>peak) peak=abs(pcm[i]);
        CHECK(peak>500 && peak<=10000);
    }
    start(3);
    run(LEFT|RIGHT);
    CHECK(get("x")==192);
    for(int i=0;i<100;i++) run(LEFT|UP);
    CHECK(get("x")==11 && get("y")==46);
    run(PAUSE);
    int age=get("age");
    for(int i=0;i<10;i++) run(PAUSE|FIRE);
    CHECK(mode()==HOLD && get("age")==age);
    run(0);run(PAUSE);
    CHECK(mode()==PLAY);
    run(LOST);run(LOST);
    CHECK(mode()==HOLD);
    run(START);
    CHECK(mode()==PLAY);
    puts("Unit: audio, input, clamping, pause and focus OK");
}
static void integration(void){
    start(4);
    script_test("function obstacle(y,n) return {x=G.x,y=y,hp=n,dx=0,dy=0,r=8,lit=0,skin=0} end;"
                "G.rocks={obstacle(G.y-13,1)}");
    run(FIRE);
    CHECK(get("score")==60 && high()==60);
    script_test("G.rocks={obstacle(G.y,1),obstacle(G.y,1)}");
    run(0);
    CHECK(get("hp")==2 && get("inv")==105);
    script_test("G.drops={{x=G.x,y=G.y,kind=1},{x=G.x,y=G.y,kind=2}}");
    run(0);
    CHECK(get("hp")==3 && get("boost")==420);
    script_test("G.rocks={obstacle(55,3)};G.enemy={{x=1,y=1}}");
    run(PULSE);
    script_test("assert(#G.rocks==0 and #G.enemy==0 and G.charge==0)");
    run(0);run(PULSE);
    CHECK(get("charge")==2);
    script_test("G.inv=0;G.hp=1;G.rocks={obstacle(G.y,1)}");
    run(0);
    CHECK(mode()==DEAD && get("hp")==0);
    int old=high();
    frame();
    run(FIRE);
    CHECK(mode()==PLAY && get("hp")==3 && get("score")==0 && high()==old);
    script_test("G.left=0;G.stage=3");
    run(0);
    CHECK(get("stage")==4);
    script_test("G.boss.hp=6");
    run(PULSE);
    CHECK(mode()==WON && high()==4000);
    frame();
    puts("Integration: shots, damage, pickups, EMP, restart, boss and victory OK");
}
static unsigned rng;
static unsigned draw(void){ rng=rng*1664525u+1013904223u;return rng>>8; }
static unsigned replay(int seed){
    start(seed);
    rng=(unsigned)seed;
    unsigned digest=5381;
    int dir=0;
    for(step_no=0;step_no<2200;step_no++){
        if(step_no%21==0) dir=draw()&15;
        int buttons=dir | (draw()%5?FIRE:0) | (draw()%87==0?PULSE:0);
        if(draw()%151==0) buttons|=PAUSE;
        if(draw()%499==0) buttons|=LOST;
        if(mode()==HOLD) buttons=START;
        if(mode()>=DEAD) buttons=(step_no%2)?START:0;
        int old=high(),before=mode(),prev=get("score");
        int x=step_no%50<10?(int)(draw()%480):-1;
        CHECK(tick(buttons,x,(int)(draw()%400)-90)>=0);
        CHECK(mode()>=PLAY && mode()<=WON && high()>=old);
        if(before==PLAY || before==HOLD) CHECK(get("score")>=prev);
        CHECK(get("x")>=11 && get("x")<=373 && get("y")>=46 && get("y")<=204);
        CHECK(get("hp")>=0 && get("hp")<=3 && (get("hp")==0)==(mode()==DEAD));
        CHECK(get("charge")>=0 && get("charge")<=360);
        CHECK(get("combo")>=1 && get("combo")<=5);
        CHECK(get("stage")>=1 && get("stage")<=4);
        CHECK(get("score")<=high());
        digest=digest*33u+get("score")+get("hp")*31+get("x")*7+get("y");
        if(step_no%67==0){
            uint32_t *p=frame();
            for(int i=0;i<W*H;i+=53){
                CHECK((p[i]>>24)==255);
                digest=digest*33u+p[i];
            }
        }
        CHECK(lua_gettop(state())==0);
    }
    return digest;
}
static void campaign(void){
    // No writes to the game state. Track a target through the pointer API.
    for(int seed=1;seed<=10;seed++){
        start(seed);
        for(int i=0;i<10000 && mode()==PLAY;i++){
            lua_State *L=state();
            lua_getglobal(L,"G");
            int x=192;
            lua_getfield(L,-1,"boss");
            if(lua_istable(L,-1)) x=field(L,"x");
            else{
                lua_getfield(L,-2,"rocks");
                lua_rawgeti(L,-1,1);
                if(lua_istable(L,-1)) x=field(L,"x");
            }
            lua_settop(L,0);
            CHECK(tick(FIRE|(get("charge")==360 && i>300?PULSE:0),x,172)>=0);
            if(i%100==0) frame();
        }
        if(mode()==WON){
            printf("Full campaign: seed %d, %d points, victory OK\n",seed,high());
            return;
        }
    }
    CHECK(0);
}
int main(void){
    unit();integration();campaign();
    for(trial=1;trial<=32;trial++){
        unsigned a=replay(trial);
        CHECK(a==replay(trial));
    }
    puts("Properties: 32 seeds x 2200 steps x 2 runs OK");
    shutdown_game();
    return 0;
}
