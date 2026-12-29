#include <switch.h>
#include <SDL.h>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <cstdio>
static constexpr int W=1280,H=720,N=4,S=16;
static bool pat[N][S]{},notes[N][12][S]{},muted[N]{},playing=false,delayOn=false,driveOn=true,spaceOn=false;
static int bpm=145,page=0,selected=0,selectedTrack=0,noteLength=2,dragStart=-1,dragRow=-1; static int trackVoice[N]={0,1,2,3};
static float level[N]={.9f,.75f,.55f,.85f},env[N]{},phase[N]{},cutoff=.85f,filterState=0,synthFreq=110;static int soundType[N]={0,0,0,0};
static float character=.48f,warp=.22f,fat=.62f,crunch=.18f,space=.25f,air=.35f;static uint64_t noteOff=0;
static float touchSX=0,touchSY=0;static bool touchHeld=false,touchKnob=false;
static SDL_AudioDeviceID dev=0;static uint64_t clockSamples=0;static int last=-1;static uint32_t rng=0x12345678;
static float dl[24000]{},dr[24000]{};static unsigned dp=0;
static float noise(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return(float)(int32_t)rng/2147483648.f;}
static void hit(int n){env[n]=1;phase[n]=0;}
static void audio(void*,Uint8*buf,int len){float*out=(float*)buf;int frames=len/8;for(int i=0;i<frames;i++){if(playing){int st=(int)(clockSamples/(48000.0*60.0/bpm/4.0))%S;if(st!=last){last=st;for(int n=0;n<N;n++)if(!muted[n]&&pat[n][st])hit(trackVoice[n]);for(int n=0;n<N;n++)if(!muted[n])for(int p=0;p<12;p++)if(notes[n][p][st]){int voice=trackVoice[n];hit(voice);if(voice==3)synthFreq=55.0f*powf(1.059463f,11-p);noteOff=clockSamples+(uint64_t)(48000.0*60.0/bpm/4.0*noteLength);}}}float m=0;
if(env[0]>.0005f){m+=sinf(phase[0])*(.85f*env[0]*level[0]);phase[0]+=6.28318f*((soundType[0]==0?42:soundType[0]==1?55:soundType[0]==2?35:70)+115*env[0])/48000;env[0]*=(soundType[0]==2?.997f:.99915f);}
if(env[1]>.0005f){m+=noise()*env[1]*(soundType[1]==1?.5f:.34f)*level[1];env[1]*=(soundType[1]==2?.99f:.996f);}
if(env[2]>.0005f){m+=noise()*env[2]*(soundType[2]==1?.28f:.18f)*level[2];env[2]*=(soundType[2]==2?.95f:.982f);}
if(env[3]>.0005f){float ph=phase[3];float fm=sinf(ph+sinf(ph*2.0f)*warp*5.0f);float saw=2.0f*(ph/6.2831853f)-1.0f;float tri=2.0f/3.1415926f*asinf(sinf(ph));float tone=fm*(1.0f-character*.55f)+saw*(character*.28f)+tri*(character*.27f);float sub=sinf(ph*.5f)*fat*.65f;m+=(tone+sub)*env[3]*.62f*level[3];phase[3]+=6.28318f*synthFreq/48000;env[3]*=.99972f;}filterState+=(m-filterState)*std::max(.002f,std::min(.99f,cutoff));m=filterState;
float drive=1.0f+crunch*11.0f;if(driveOn)drive*=1.6f;m=tanhf(m*drive)/(1.0f+crunch*.65f);float echo=dl[dp];float v=m+(delayOn?echo*.3f:0);dl[dp]=m+(delayOn?echo*.38f:0);dr[dp]=v;dp=(dp+1)%24000;if(spaceOn||space>.01f)v=(v+echo*space*.32f)*(.98f-space*.12f);v=tanhf(v*1.25f)*.72f;out[i*2]=out[i*2+1]=v;clockSamples++;}}
static void box(SDL_Renderer*r,int x,int y,int w,int h,int a,int b,int c){SDL_SetRenderDrawColor(r,a,b,c,255);SDL_Rect q{x,y,w,h};SDL_RenderFillRect(r,&q);}
static void edge(SDL_Renderer*r,int x,int y,int w,int h,int a,int b,int c){SDL_SetRenderDrawColor(r,a,b,c,255);SDL_Rect q{x,y,w,h};SDL_RenderDrawRect(r,&q);}
static const char* glyph(char c){switch(c){
case 'A':return"010101111101101";case 'B':return"110101110101110";case 'C':return"011100100100011";case 'D':return"110101101101110";case 'E':return"111100110100111";case 'F':return"111100110100100";case 'G':return"011100101101011";case 'H':return"101101111101101";case 'I':return"111010010010111";case 'J':return"001001001101010";case 'K':return"101101110101101";case 'L':return"100100100100111";case 'M':return"101111111101101";case 'N':return"101111111111101";case 'O':return"010101101101010";case 'P':return"110101110100100";case 'Q':return"010101101111011";case 'R':return"110101110101101";case 'S':return"011100010001110";case 'T':return"111010010010010";case 'U':return"101101101101111";case 'V':return"101101101101010";case 'W':return"101101111111101";case 'X':return"101101010101101";case 'Y':return"101101010010010";case 'Z':return"111001010100111";
case '0':return"111101101101111";case '1':return"010110010010111";case '2':return"110001010100111";case '3':return"110001010001110";case '4':return"101101111001001";case '5':return"111100110001110";case '6':return"011100110101010";case '7':return"111001010010010";case '8':return"010101010101010";case '9':return"010101011001110";case '-':return"000000111000000";case '+':return"000010111010000";case ' ':return"000000000000000";default:return"000000000000000";}}
static void label(SDL_Renderer*r,int x,int y,const char*s,int scale,SDL_Color col){SDL_SetRenderDrawColor(r,col.r,col.g,col.b,255);for(;*s;s++){const char*g=glyph(*s);for(int yy=0;yy<5;yy++)for(int xx=0;xx<3;xx++)if(g[yy*3+xx]=='1'){SDL_Rect q{x+xx*scale,y+yy*scale,scale,scale};SDL_RenderFillRect(r,&q);}x+=5*scale;}}
static void card(SDL_Renderer*r,int x,int y,int w,int h){box(r,x,y,w,h,17,27,43);edge(r,x,y,w,h,38,66,85);}
static void btn(SDL_Renderer*r,int x,int y,int w,int h,bool on){box(r,x,y,w,h,on?0:26,on?155:46,on?139:66);edge(r,x,y,w,h,on?0:58,on?235:85,on?220:110);}
static void panel(SDL_Renderer*r,int x,int y,int w,int h){box(r,x,y,w,h,15,20,34);edge(r,x,y,w,h,34,48,70);}
static void draw(SDL_Renderer*r){
 box(r,0,0,W,H,7,10,19);
 for(int x=0;x<W;x+=40)box(r,x,0,1,H,12,18,29);
 for(int y=0;y<H;y+=40)box(r,0,y,W,1,12,18,29);
 box(r,0,0,W,82,10,15,27);box(r,0,80,W,2,0,205,190);
 label(r,28,20,"NEONFORGE",5,{80,240,220,255});label(r,30,55,"2099 / POCKET WORKSTATION",2,{100,130,160,255});
 panel(r,790,14,465,54);label(r,810,34,"TEMPO",2,{110,145,170,255});
 btn(r,895,22,42,38,false);label(r,910,34,"-",3,{235,245,255,255});
 char bt[8];std::snprintf(bt,sizeof(bt),"%d",bpm);label(r,957,32,bt,4,{245,250,255,255});
 btn(r,1005,22,42,38,false);label(r,1018,34,"+",3,{235,245,255,255});
 btn(r,1080,22,150,38,playing);label(r,playing?1118:1110,34,playing?"STOP":"PLAY",3,{255,255,255,255});
 panel(r,20,105,170,550);
 const char* nav[5]={"01 BEAT","02 MIXER","03 EFFECTS","04 KEYS","05 AI SYNTH"};
 for(int i=0;i<5;i++){bool on=page==i;box(r,32,115+i*62,146,50,on?25:13,on?55:20,on?64:32);if(on)box(r,32,125+i*76,4,60,0,225,205);label(r,52,132+i*62,nav[i],2,on?SDL_Color{90,245,225,255}:SDL_Color{125,150,175,255});}
 panel(r,32,565,146,75);label(r,50,580,"SYNTH",2,{90,140,165,255});label(r,50,610,"ONLINE",3,{90,240,220,255});
 panel(r,210,105,1045,550);
 if(page==0){
 label(r,235,128,"STEP SEQUENCER",3,{225,240,250,255});label(r,235,160,"PROGRAM YOUR RHYTHM / 16 STEPS",2,{100,140,165,255});
 const int col[4][3]={{0,220,195},{65,145,255},{175,105,255},{255,145,85}};
 int left=350,top=205,cw=51,g=5,ch=82;int current=playing?(int)(clockSamples/(48000.0*60.0/bpm/4.0))%16:-1;
 for(int s=0;s<16;s++){int x=left+s*(cw+g);box(r,x,181,cw,16,(s%4==0)?35:20,(s%4==0)?65:30,(s%4==0)?80:43);char t[4];std::snprintf(t,sizeof(t),"%02d",s+1);label(r,x+15,185,t,2,{125,155,180,255});}
 for(int n=0;n<4;n++){int y=top+n*96;box(r,230,y,105,ch,20,27,42);box(r,230,y,4,ch,col[n][0],col[n][1],col[n][2]);label(r,242,y+18,n==0?"TRACK 1":n==1?"TRACK 2":n==2?"TRACK 3":"TRACK 4",2,{220,235,245,255});label(r,242,y+48,trackVoice[n]==0?"KICK":trackVoice[n]==1?"SNARE":trackVoice[n]==2?"HAT":"808",2,{90,235,215,255});if(n==selectedTrack)edge(r,230,y,105,ch,0,235,205);
 for(int s=0;s<16;s++){int x=left+s*(cw+g);bool on=pat[n][s];box(r,x,y,cw,ch,on?col[n][0]/5+13:17,on?col[n][1]/5+18:25,on?col[n][2]/5+24:39);edge(r,x,y,cw,ch,s==current?0:38,s==current?235:48,s==current?205:64);if(on){box(r,x+7,y+24,cw-14,34,col[n][0]/2,col[n][1]/2,col[n][2]/2);box(r,x+7,y+24,cw-14,3,col[n][0],col[n][1],col[n][2]);}}}
 box(r,230,595,995,1,35,48,66);label(r,245,615,"PATTERN A",2,{100,165,180,255});btn(r,390,602,120,35,false);label(r,416,615,"CLEAR",2,{230,240,250,255});label(r,545,615,"TAP A CELL TO TOGGLE",2,{110,145,170,255});
 }else if(page==1){
 label(r,235,128,"CHANNEL MIXER",3,{225,240,250,255});label(r,235,160,"LEVEL / MUTE EACH CHANNEL",2,{100,140,165,255});
 for(int n=0;n<4;n++){int x=235+n*250;panel(r,x,205,225,385);label(r,x+22,230,n==0?"TRACK 1":n==1?"TRACK 2":n==2?"TRACK 3":"TRACK 4",2,{220,235,245,255});btn(r,x+135,220,70,30,muted[n]);label(r,x+153,231,"MUTE",1,{245,250,255,255});label(r,x+22,260,n==0?"KICK":n==1?"SNARE":n==2?"HAT":"808",2,{90,235,215,255});box(r,x+28,285,169,235,20,29,44);int fill=(int)(level[n]*190);box(r,x+40,510-fill,145,fill,0,145+n*15,140+n*20);box(r,x+28,525,169,2,45,65,85);char p[8];std::snprintf(p,sizeof(p),"%d%%",(int)(level[n]*100));label(r,x+80,550,p,3,{90,235,215,255});}
 }else if(page==2){
 label(r,235,128,"EFFECTS RACK",3,{225,240,250,255});label(r,235,160,"BUILT-IN PROCESSORS / REALTIME",2,{100,140,165,255});
 bool v[3]={delayOn,driveOn,spaceOn};for(int i=0;i<3;i++){int x=235+i*335;panel(r,x,215,305,330);label(r,x+22,245,i==0?"STEREO DELAY":i==1?"HYPER DRIVE":"DREAM SPACE",2,{225,240,250,255});box(r,x+22,290,261,100,20,31,47);for(int k=0;k<8;k++){int h=18+(k%4)*13;box(r,x+36+k*29,370-h,15,h,v[i]?0:55,v[i]?160+k*8:70,v[i]?155+k*7:90);}btn(r,x+22,455,261,50,v[i]);label(r,x+112,474,v[i]?"ACTIVE":"BYPASS",2,{245,250,255,255});}
 }else if(page==4){
 label(r,235,128,"AI SOUND DESIGNER",3,{90,245,225,255});label(r,235,160,"PROCEDURAL SYNTH / LIVE MACRO MORPHING",2,{100,140,165,255});
 const char* names[6]={"CHARACTER","WARP","FAT","CRUNCH","SPACE","AIR"};float vals[6]={character,warp,fat,crunch,space,air};
 for(int i=0;i<6;i++){int x=245+i*165;panel(r,x,220,145,275);label(r,x+14,245,names[i],2,{220,240,250,255});box(r,x+28,300,88,135,22,34,49);int fy=420-(int)(vals[i]*110);box(r,x+42,fy,60,8,0,220,195);edge(r,x+28,300,88,135,45,75,90);char vv[8];std::snprintf(vv,sizeof(vv),"%02d",(int)(vals[i]*100));label(r,x+55,455,vv,3,{90,240,220,255});}
 btn(r,410,535,270,55,false);label(r,465,555,"GENERATE NEW TONE",2,{245,250,255,255});label(r,720,555,"TOUCH A FADER TO MORPH SOUND",2,{110,150,175,255});
 }else{
 label(r,235,128,"PIANO ROLL",3,{90,245,225,255});label(r,235,160,"CHOOSE TRACK + SOUND / TAP GRID TO EDIT NOTES",2,{100,140,165,255});
 const char* voiceNames[4]={"KICK","SNARE","HAT","808"};for(int v=0;v<4;v++){btn(r,735+v*112,130,100,34,trackVoice[selectedTrack]==v);label(r,748+v*112,142,voiceNames[v],2,{235,245,255,255});}
 const int left=285,top=195,cw=55,ch=31,gx=3,gy=2;
 for(int n=0;n<N;n++){int yy=195+n*92;btn(r,235,yy,42,38,n==selectedTrack);char z[3];std::snprintf(z,sizeof(z),"%d",n+1);label(r,250,yy+12,z,2,{245,250,255,255});}
 const char* keyNames[12]={"B","A","A","G","G","F","F","E","D","D","C","C"};const char* keyMarks[12]={"","b","","b","","","b","","","b","","b"};for(int s=0;s<S;s++){int sx=left+s*(cw+gx);char step[4];std::snprintf(step,sizeof(step),"%02d",s+1);label(r,sx+17,179,step,1,{110,150,175,255});}for(int p=0;p<12;p++){int y=top+p*(ch+gy);label(r,240,y+10,keyNames[p],2,{120,160,185,255});if(keyMarks[p][0])label(r,255,y+10,keyMarks[p],1,{120,160,185,255});for(int s=0;s<S;s++){int x=left+s*(cw+gx);bool on=notes[selectedTrack][p][s];box(r,x,y,cw,ch,on?75:18,on?75:29,on?220:43);edge(r,x,y,cw,ch,s%4==0?0:42,s%4==0?205:55,s%4==0?185:72);if(on)box(r,x+5,y+5,cw-10,ch-10,120,75,235);}}
 label(r,285,610,"16 STEPS / 12 NOTES / ACTIVE TRACK ONLY",2,{100,155,180,255});
 }
 box(r,0,680,W,40,9,14,24);label(r,24,694,"NEONFORGE / AUDIO ENGINE ONLINE",2,{80,150,165,255});label(r,1050,694,"SWITCH EDITION",2,{100,130,155,255});SDL_RenderPresent(r);
}
static void toggle(int n,int s){if(dev)SDL_LockAudioDevice(dev);pat[n][s]=!pat[n][s];if(dev)SDL_UnlockAudioDevice(dev);}
int main(int,char**){romfsInit();SDL_SetMainReady();if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_GAMECONTROLLER))return 1;SDL_Window*w=SDL_CreateWindow("NEONFORGE",0,0,W,H,SDL_WINDOW_FULLSCREEN);if(!w)return 2;SDL_Renderer*r=SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);if(!r)return 3;SDL_AudioSpec a{},b{};a.freq=48000;a.format=AUDIO_F32SYS;a.channels=2;a.samples=1024;a.callback=audio;dev=SDL_OpenAudioDevice(nullptr,0,&a,&b,0);if(dev)SDL_PauseAudioDevice(dev,0);bool run=true;while(run&&appletMainLoop()){SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)run=false;if(e.type==SDL_FINGERDOWN){touchSX=e.tfinger.x;touchSY=e.tfinger.y;touchHeld=true;int tx=e.tfinger.x*W,ty=e.tfinger.y*H;touchKnob=(page==4&&tx>=273&&tx<1200&&ty>=290&&ty<=440)||(page==1&&tx>=235&&tx<1210&&ty>=285&&ty<520);int x=tx,y=ty;if(x>=32&&x<178&&y>=115&&y<165)page=0;else if(x>=32&&x<178&&y>=177&&y<227)page=1;else if(x>=32&&x<178&&y>=239&&y<289)page=2;else if(x>=32&&x<178&&y>=301&&y<351)page=3;else if(x>=32&&x<178&&y>=363&&y<413)page=4;else if(x>=32&&x<178&&y>=425&&y<475)page=4;else if(y<80){if(x>=895&&x<940)bpm=std::max(60,bpm-1);else if(x>=1005&&x<1050)bpm=std::min(200,bpm+1);else if(x>=1080){playing=!playing;last=-1;}}else if(page==0){int top=205,left=350,cw=51,g=5,ch=82;for(int n=0;n<N;n++){int yy=top+n*96;if(y>=yy&&y<yy+ch){if(x<340){selectedTrack=n;trackVoice[n]=(trackVoice[n]+1)%4;}else{int rel=x-left,s=rel/(cw+g);if(rel>=0&&s>=0&&s<S&&rel%(cw+g)<cw){selected=s;toggle(n,s);}}}}if(y>=595&&y<645&&x<520)for(int n=0;n<N;n++)for(int s=0;s<S;s++)pat[n][s]=false;}else if(page==1){for(int n=0;n<N;n++){int x0=235+n*250;if(x>=x0+130&&x<x0+215&&y>=215&&y<255)muted[n]=!muted[n];else if(x>=x0&&x<x0+225&&y>=285&&y<520)level[n]=std::max(0.f,std::min(1.f,(520-y)/235.f));}}else if(page==2&&y>=455&&y<510){if(x<540)delayOn=!delayOn;else if(x<875)driveOn=!driveOn;else spaceOn=!spaceOn;}else if(page==3){if(x>=735&&x<1183&&y>=130&&y<164){int v=(x-735)/112;if(v>=0&&v<4)trackVoice[selectedTrack]=v;}else if(x>=235&&x<280&&y>=195&&y<563){selectedTrack=std::max(0,std::min(3,(y-195)/92));}else if(x>=285&&x<1210&&y>=195&&y<590){int s=(x-285)/58,p=(y-195)/33;if(s>=0&&s<S&&p>=0&&p<12)notes[selectedTrack][p][s]=!notes[selectedTrack][p][s];}}else if(page==4){if(y>=300&&y<=435&&x>=273&&x<1200){int i=(x-245)/165;if(i>=0&&i<6){float v=std::max(0.f,std::min(1.f,(420.f-y)/110.f));if(i==0)character=v;else if(i==1)warp=v;else if(i==2)fat=v;else if(i==3)crunch=v;else if(i==4)space=v;else{air=v;cutoff=.15f+air*.8f;}}}else if(y>=535&&y<600){rng^=(uint32_t)clockSamples+0x9e3779b9u;character=.15f+(rng%7000)/10000.f;rng=rng*1664525u+1013904223u;warp=(rng%9000)/10000.f;rng=rng*1664525u+1013904223u;fat=.2f+(rng%8000)/10000.f;rng=rng*1664525u+1013904223u;crunch=(rng%7500)/10000.f;rng=rng*1664525u+1013904223u;space=(rng%8000)/10000.f;rng=rng*1664525u+1013904223u;air=(rng%9000)/10000.f;cutoff=.15f+air*.8f;}}}if(e.type==SDL_FINGERMOTION&&touchHeld){int x=e.tfinger.x*W,y=e.tfinger.y*H;if(touchKnob&&page==4&&y>=285&&y<=445){int i=(x-245)/165;if(i>=0&&i<6){float v=std::max(0.f,std::min(1.f,(420.f-y)/110.f));if(i==0)character=v;else if(i==1)warp=v;else if(i==2)fat=v;else if(i==3)crunch=v;else if(i==4)space=v;else{air=v;cutoff=.15f+air*.8f;}}}else if(touchKnob&&page==1){for(int n=0;n<N;n++){int x0=235+n*250;if(x>=x0&&x<x0+225)level[n]=std::max(0.f,std::min(1.f,(520-y)/235.f));}}}if(e.type==SDL_FINGERUP&&touchHeld){float dx=e.tfinger.x-touchSX,dy=e.tfinger.y-touchSY;if(!touchKnob&&std::fabs(dx)>.12f&&std::fabs(dy)<.12f){page=(page+(dx<0?1:4))%5;}touchHeld=false;touchKnob=false;}if(e.type==SDL_KEYDOWN){int k=e.key.keysym.sym;if(k==SDLK_ESCAPE||k==SDLK_b)run=false;if(k==SDLK_LEFT)selected=(selected+15)%16;if(k==SDLK_RIGHT)selected=(selected+1)%16;if(k==SDLK_UP)page=(page+4)%5;if(k==SDLK_DOWN)page=(page+1)%5;if(k==SDLK_a||k==SDLK_RETURN)toggle(0,selected);if(k==SDLK_PLUS||k==SDLK_EQUALS)playing=!playing;if(k==SDLK_MINUS)bpm=std::max(60,bpm-1);if(k==SDLK_PAGEUP)bpm=std::min(200,bpm+1);}}draw(r);SDL_Delay(1);}if(dev)SDL_CloseAudioDevice(dev);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();romfsExit();return 0;}
