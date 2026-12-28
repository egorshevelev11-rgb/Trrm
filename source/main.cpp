#include <switch.h>
#include <SDL.h>
#include <cmath>
#include <cstdint>
#include <algorithm>

static constexpr int W=1280,H=720,LANES=4,STEPS=16;
static bool pattern[LANES][STEPS]{};
static int bpm=145, lane=0, stepPos=0;
static bool playing=false;
static SDL_AudioDeviceID audioDevice=0;
static uint64_t sampleClock=0;
static int lastStep=-1;
static float env[LANES]{}, phase[LANES]{};
static uint32_t rng=0x12345678u;

static float noise(){
 rng^=rng<<13; rng^=rng>>17; rng^=rng<<5;
 return (float)((int32_t)rng)/2147483648.0f;
}
static void trigger(int n){ env[n]=1.0f; phase[n]=0.0f; }
static void audioCallback(void*,Uint8* stream,int len){
 float* out=(float*)stream; int frames=len/(int)(sizeof(float)*2);
 const float sr=48000.0f;
 for(int i=0;i<frames;i++){
  if(playing){
   double perStep=sr*60.0/(double)bpm/4.0;
   int s=(int)((double)sampleClock/perStep)%STEPS;
   if(s!=lastStep){ lastStep=s; for(int n=0;n<LANES;n++) if(pattern[n][s]) trigger(n); }
  }
  float m=0.0f;
  if(env[0]>0.0005f){ float f=42.0f+115.0f*env[0]; m+=sinf(phase[0])*env[0]*0.85f; phase[0]+=6.2831853f*f/sr; env[0]*=0.99915f; }
  if(env[1]>0.0005f){ m+=noise()*env[1]*0.34f; env[1]*=0.9960f; }
  if(env[2]>0.0005f){ m+=noise()*env[2]*0.18f; env[2]*=0.982f; }
  if(env[3]>0.0005f){ m+=sinf(phase[3])*env[3]*0.62f; phase[3]+=6.2831853f*48.0f/sr; env[3]*=0.99972f; }
  m=tanhf(m*1.35f)*0.72f; out[i*2]=m; out[i*2+1]=m; ++sampleClock;
 }
}
static void rect(SDL_Renderer*r,int x,int y,int w,int h,Uint8 a,Uint8 b,Uint8 c){
 SDL_SetRenderDrawColor(r,a,b,c,255); SDL_Rect q{x,y,w,h}; SDL_RenderFillRect(r,&q);
}
static void draw(SDL_Renderer*r){
 SDL_SetRenderDrawColor(r,8,10,20,255); SDL_RenderClear(r);
 rect(r,24,22,1232,84,18,24,43); rect(r,24,22,8,84,0,220,210);
 rect(r,52,43,220,42,18,35,57);
 rect(r,68,55,10,18,0,240,220); rect(r,84,55,10,18,0,180,255); rect(r,100,55,10,18,160,90,255);
 rect(r,980,42,220,46,28,42,65);
 rect(r,320,42,140,46,playing?0:28,playing?115:42,playing?105:65);
 const int left=210,top=170,cw=57,ch=68,gap=9;
 for(int n=0;n<LANES;n++){
  int y=top+n*(ch+18); rect(r,28,y,160,ch,n==lane?25:17,n==lane?72:30,n==lane?86:48);
  rect(r,42,y+16,8,34,n==lane?0:70,n==lane?230:90,n==lane?210:110);
  for(int s=0;s<STEPS;s++){
   int x=left+s*(cw+gap); bool active=pattern[n][s],cursor=n==lane&&s==stepPos;
   Uint8 rr=active?(n==3?160:0):26,gg=active?(n==2?205:170):36,bb=active?(n==1?255:220):57;
   if(playing&&((int)((sampleClock/(48000.0*60.0/bpm/4.0)))%STEPS==s)){rr=235;gg=235;bb=245;}
   rect(r,x,y,cw,ch,rr,gg,bb); if(cursor)rect(r,x+5,y+5,cw-10,5,255,255,255);
   if(!active)rect(r,x+9,y+29,cw-18,8,40,56,76);
  }
 }
 rect(r,28,530,1224,150,15,21,38);
 rect(r,55,565,190,62,playing?0:20,playing?155:48,playing?130:70);
 rect(r,275,565,190,62,25,45,70); rect(r,505,565,250,62,25,45,70); rect(r,785,565,420,62,18,34,54);
 for(int s=0;s<16;s++) rect(r,805+s*24,585,15,22,pattern[lane][s]?0:45,pattern[lane][s]?220:65,pattern[lane][s]?210:85);
 SDL_RenderPresent(r);
}
static void toggle(int n,int s){ if(audioDevice)SDL_LockAudioDevice(audioDevice); pattern[n][s]=!pattern[n][s]; if(audioDevice)SDL_UnlockAudioDevice(audioDevice); }

int main(int,char**){
 romfsInit(); SDL_SetMainReady();
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_GAMECONTROLLER)!=0)return 1;
 SDL_Window*w=SDL_CreateWindow("NEONFORGE",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,SDL_WINDOW_FULLSCREEN);
 if(!w)return 2;
 SDL_Renderer*r=SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
 if(!r)return 3;
 SDL_AudioSpec want{},have{}; want.freq=48000;want.format=AUDIO_F32SYS;want.channels=2;want.samples=1024;want.callback=audioCallback;
 audioDevice=SDL_OpenAudioDevice(nullptr,0,&want,&have,0); if(audioDevice)SDL_PauseAudioDevice(audioDevice,0);
 bool running=true;
 while(running&&appletMainLoop()){
  SDL_Event e;
  while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT)running=false;
   if(e.type==SDL_FINGERDOWN){
    int px=(int)(e.tfinger.x*W),py=(int)(e.tfinger.y*H);
    const int left=210,top=170,cw=57,ch=68,gap=9;
    for(int n=0;n<LANES;n++){int y=top+n*(ch+18);if(py>=y&&py<y+ch){int rel=px-left,s=rel/(cw+gap);if(rel>=0&&s>=0&&s<16&&rel%(cw+gap)<cw){lane=n;stepPos=s;toggle(n,s);}}}
    if(py>=530&&px<245){playing=!playing;if(!playing&&audioDevice){SDL_LockAudioDevice(audioDevice);lastStep=-1;SDL_UnlockAudioDevice(audioDevice);}}
   }
   if(e.type==SDL_KEYDOWN){
    SDL_Keycode k=e.key.keysym.sym;
    if(k==SDLK_ESCAPE||k==SDLK_b)running=false;
    if(k==SDLK_LEFT)stepPos=(stepPos+15)%16;
    if(k==SDLK_RIGHT)stepPos=(stepPos+1)%16;
    if(k==SDLK_UP)lane=(lane+3)%4;
    if(k==SDLK_DOWN)lane=(lane+1)%4;
    if(k==SDLK_a||k==SDLK_RETURN)toggle(lane,stepPos);
    if(k==SDLK_l)lane=(lane+3)%4;
    if(k==SDLK_r)lane=(lane+1)%4;
    if(k==SDLK_PLUS||k==SDLK_EQUALS){playing=!playing;if(!playing&&audioDevice){SDL_LockAudioDevice(audioDevice);lastStep=-1;SDL_UnlockAudioDevice(audioDevice);}}
    if(k==SDLK_MINUS)bpm=std::max(60,bpm-1);
    if(k==SDLK_PAGEUP)bpm=std::min(200,bpm+1);
   }
  }
  draw(r); SDL_Delay(1);
 }
 if(audioDevice)SDL_CloseAudioDevice(audioDevice);
 SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();romfsExit();return 0;
}
