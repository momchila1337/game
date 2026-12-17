#ifndef ENGINE_H
#define ENGINE_H
#include <stdint.h>
#include "lua.h"
enum { W=384,H=216, LEFT=1,RIGHT=2,UP=4,DOWN=8,FIRE=16,PULSE=32,PAUSE=64,START=128,LOST=256 };
enum { TITLE,PLAY,HOLD,DEAD,WON };
int boot(int seed,int high);
int tick(int buttons,int x,int y);
int mode(void);
int high(void);
void shutdown_game(void);
uint32_t *frame(void);
lua_State *state(void);
int field(lua_State *L,const char *key);
void render(lua_State *L,uint32_t *pixels);
int16_t *tone(int effect);
int samples(int effect);
#endif
