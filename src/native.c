#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "engine.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

static int16_t sound[7][9000];
static int pos[7];
static void SDLCALL mix_audio(void *unused,Uint8 *bytes,int len){
    (void)unused;
    int16_t *dst=(int16_t*)bytes;
    for(int i=0;i<len/2;i++){
        int sum=0;
        for(int j=0;j<7;j++) if(pos[j]<samples(j)) sum+=sound[j][pos[j]++];
        dst[i]=(int16_t)SDL_clamp(sum,-32768,32767);
    }
}
static SDL_AudioDeviceID audio_init(void){
    if(SDL_InitSubSystem(SDL_INIT_AUDIO)) return 0;
    for(int j=0;j<7;j++){
        pos[j]=samples(j);
        memcpy(sound[j],tone(j),pos[j]*sizeof(int16_t));
    }
    SDL_AudioSpec spec={0};
    spec.freq=22050; spec.format=AUDIO_S16SYS; spec.channels=1;
    spec.samples=512; spec.callback=mix_audio;
    SDL_AudioDeviceID dev=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
    if(dev) SDL_PauseAudioDevice(dev,0);
    return dev;
}
static int input(SDL_Scancode c){
    switch(c){
    case SDL_SCANCODE_A: case SDL_SCANCODE_LEFT: return LEFT;
    case SDL_SCANCODE_D: case SDL_SCANCODE_RIGHT: return RIGHT;
    case SDL_SCANCODE_W: case SDL_SCANCODE_UP: return UP;
    case SDL_SCANCODE_S: case SDL_SCANCODE_DOWN: return DOWN;
    case SDL_SCANCODE_SPACE: return FIRE;
    case SDL_SCANCODE_RETURN: return START;
    case SDL_SCANCODE_X: return PULSE;
    case SDL_SCANCODE_P: case SDL_SCANCODE_ESCAPE: return PAUSE;
    default: return 0;
    }
}
static int score_file(int write){
    char *dir=SDL_GetPrefPath("CinderRun","Arcade");
    if(!dir) return 0;
    char path[4096],buf[16]={0};
    SDL_snprintf(path,sizeof path,"%sbest.txt",dir);
    SDL_free(dir);
    SDL_RWops *file=SDL_RWFromFile(path,write?"wb":"rb");
    if(!file) return 0;
    if(write){
        SDL_snprintf(buf,sizeof buf,"%d",high());
        SDL_RWwrite(file,buf,1,strlen(buf));
    }else SDL_RWread(file,buf,1,sizeof buf-1);
    SDL_RWclose(file);
    long n=strtol(buf,NULL,10);
    return n<0 || n>9999999 ? 0 : (int)n;
}
int main(int argc,char **argv){
    int smoke=argc>1 && !strcmp(argv[1],"--smoke");
    SDL_SetMainReady();
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)) goto error;
    SDL_Window *w=SDL_CreateWindow("Cinder Run   /   P pause   X pulse   M audio   F11 fullscreen",
            SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W*3,H*3,
            SDL_WINDOW_RESIZABLE|(smoke?SDL_WINDOW_HIDDEN:0));
    if(!w) goto error;
    SDL_SetWindowMinimumSize(w,W,H);
    SDL_Renderer *r=SDL_CreateRenderer(w,-1,0);
    if(!r || SDL_RenderSetLogicalSize(r,W,H)) goto error;
    SDL_Texture *tex=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,W,H);
    if(!tex) goto error;
    SDL_AudioDeviceID dev=audio_init();
    int saved=smoke?0:score_file(0);
    if(boot((int)time(NULL),saved)<0) return 1;
    int running=1,muted=0,full=0,pressed=0,held=0,x=-1,y=-1,count=0;
    Uint64 prev=SDL_GetPerformanceCounter();
    double debt=1;
    while(running){
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT) running=0;
            if(e.type==SDL_WINDOWEVENT && e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){
                held=0; pressed=LOST; x=-1;
            }
            if(e.type==SDL_KEYDOWN && !e.key.repeat){
                SDL_Scancode c=e.key.keysym.scancode;
                pressed|=input(c);
                if(c==SDL_SCANCODE_M) muted=!muted;
                if(c==SDL_SCANCODE_F11){
                    full=!full;
                    SDL_SetWindowFullscreen(w,full?SDL_WINDOW_FULLSCREEN_DESKTOP:0);
                }
            }
            if(e.type==SDL_MOUSEBUTTONDOWN){
                if(e.button.button==SDL_BUTTON_LEFT){
                    held=FIRE;
                    pressed|=FIRE|(mode()==HOLD?START:0);
                    x=e.button.x; y=e.button.y;
                }else if(e.button.button==SDL_BUTTON_RIGHT) pressed|=PULSE;
            }
            if(e.type==SDL_MOUSEMOTION && held){x=e.motion.x;y=e.motion.y;}
            if(e.type==SDL_MOUSEBUTTONUP && e.button.button==SDL_BUTTON_LEFT){held=0;x=-1;}
        }
        Uint64 now=SDL_GetPerformanceCounter();
        debt+=(now-prev)*60.0/SDL_GetPerformanceFrequency();
        prev=now;
        if(debt>6) debt=6;
        if(smoke) debt=1;
        if(debt<1){SDL_Delay(1);continue;}
        const Uint8 *keys=SDL_GetKeyboardState(NULL);
        int mask=held;
        for(int k=0;k<SDL_NUM_SCANCODES;k++) if(keys[k]) mask|=input((SDL_Scancode)k);
        while(debt>=1){
            int fx=tick(smoke?FIRE:mask|pressed,x,y);
            if(fx<0) return 1;
            pressed=0;
            if(dev && !muted && fx){
                SDL_LockAudioDevice(dev);
                for(int j=0;j<7;j++) if(fx&(1<<j)) pos[j]=0;
                SDL_UnlockAudioDevice(dev);
            }
            debt--;
        }
        if(!smoke && mode()>=DEAD && high()>saved) saved=score_file(1);
        if(SDL_UpdateTexture(tex,NULL,frame(),W*4) || SDL_RenderClear(r) ||
           SDL_RenderCopy(r,tex,NULL,NULL)) goto error;
        SDL_RenderPresent(r);
        if(smoke && ++count==120) running=0;
    }
    if(!smoke && high()>saved) score_file(1);
    if(dev) SDL_CloseAudioDevice(dev);
    shutdown_game();
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(w);
    SDL_Quit();
    if(smoke) puts("SDL: 120 frames OK");
    return 0;
error:
    fprintf(stderr,"SDL: %s\n",SDL_GetError());
    SDL_Quit();
    return 1;
}
