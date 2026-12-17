#include "engine.h"
#include "lauxlib.h"
#include "lualib.h"
#include "script.h"
#include <stdio.h>
#include <math.h>

static lua_State *vm;
static int screen,record;
static uint32_t pixels[W*H];

lua_State *state(void){return vm;}
int mode(void){return screen;}
int high(void){return record;}
void shutdown_game(void){
    if(vm) lua_close(vm);
    vm=NULL;
}

static int fail(void){
    if(vm) fprintf(stderr,"Lua: %s\n",lua_tostring(vm,-1));
    shutdown_game();
    return -1;
}

int boot(int seed,int best){
    shutdown_game();
    vm=luaL_newstate();
    if(!vm) return -1;
    luaL_requiref(vm,"_G",luaopen_base,1);
    luaL_requiref(vm,"math",luaopen_math,1);
    luaL_requiref(vm,"table",luaopen_table,1);
    lua_settop(vm,0);
    if(luaL_loadbufferx(vm,(const char*)script,sizeof script,"@run.lua","t") ||
       lua_pcall(vm,0,0,0)) return fail();
    screen=TITLE;
    record=best>=0 && best<=9999999 ? best : 0;
    lua_getglobal(vm,"reset");
    lua_pushinteger(vm,seed);
    lua_pushinteger(vm,record);
    if(lua_pcall(vm,2,0,0)) return fail();
    return 0;
}

int tick(int buttons,int x,int y){
    if(!vm) return -1;
    lua_getglobal(vm,"step");
    lua_pushinteger(vm,buttons);
    lua_pushinteger(vm,x);
    lua_pushinteger(vm,y);
    if(lua_pcall(vm,3,3,0)) return fail();
    int sfx=(int)lua_tointeger(vm,-3);
    screen=(int)lua_tointeger(vm,-2);
    record=(int)lua_tointeger(vm,-1);
    lua_pop(vm,3);
    return sfx;
}

int field(lua_State *L,const char *key){
    lua_getfield(L,-1,key);
    int n=(int)lua_tonumber(L,-1);
    lua_pop(L,1);
    return n;
}

uint32_t *frame(void){
    if(vm){
        lua_getglobal(vm,"G");
        render(vm,pixels);
        lua_pop(vm,1);
    }
    return pixels;
}

// Short mono PCM samples at 22050 Hz, shared by SDL and Web Audio.
static const int lengths[]={1400,3900,6800,4300,8000,9000,2700};
int samples(int i){return i>=0 && i<7 ? lengths[i] : 0;}
int16_t *tone(int i){
    static int16_t data[9000];
    static const int freq[]={980,160,90,520,160,330,380};
    uint32_t noise=85;
    double phase=0;
    int n=samples(i);
    for(int j=0;j<n;j++){
        double t=(double)j/n;
        double f=freq[i]*(1-.73*t);
        if(i==3||i==5) f=freq[i]*(1+0.5*(int)(t*4));
        if(i==4) f=120+820*t;
        phase+=f/22050;
        double a=phase-(int)phase<.4 ? .65 : -.65;
        noise=noise*1664525u+1013904223u;
        if(i==1||i==2) a=.55*a+((double)(noise>>16)/65536-.5);
        data[j]=(int16_t)(a*(1-t)*(i==0?3300:9000));
    }
    return data;
}
