// Usage: lapi_demos 1 > take.f32 (stereo interleaved 48000 Hz, 1..18)
#include "Lapivalaisu.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
struct Patch { int material; float heat,pressure,motion,depth,brightness,attack,release,echo,detune,offset,memory; };
static constexpr Patch patches[]={
 {1,.16,.44,.47,.86,.54,1.8,5,.06,.02,0,.24},
 {2,.32,.71,.67,.95,.77,1.2,5,.04,.04,0,.2},
 {3,.05,.22,.35,.76,.58,2,6,.05,.01,0,.3},
 {6,.29,.82,.39,.85,.66,1.6,4,.09,.03,0,.4},
 {7,.31,.26,.56,.95,.62,1.5,4,.05,.02,0,.3},
 {5,.14,.62,.49,.79,.43,1,4,.12,.08,0,.27},
 {8,.3,.85,.18,.88,.57,1.1,5,.15,.025,0,1},
 {2,.16,.23,.95,.68,.94,2.1,5,.24,.055,0,.1},
 {1,.51,.12,.8,1,.75,1,4,.28,.05,1,.14},
 {3,.65,.38,.43,.83,.62,1.4,6,.08,.04,0,.15},
 {4,.32,.76,.24,.83,.94,.003,2.8,.04,.37,11,.17},
 {7,.25,.68,.8,.82,.79,.007,1.7,.1,.11,0,.2},
 {5,.42,.3,.9,.81,.65,.009,.43,.09,.12,0,.3},
 {6,.12,.5,.5,.84,.83,.02,.68,.87,.09,0,.3},
 {8,.31,.64,.65,.96,.8,.035,1.6,.38,.03,0,1},
 {4,.52,.52,.72,.69,.97,.002,.32,.32,.86,37,.2},
 {1,.47,.41,.81,.92,.72,.18,1.7,.1,.055,0,.3},
 {5,.33,.6,.84,.94,.8,.34,2,.56,.48,-21,.27}
};
int main(int argc,char** argv){
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    int k=argc>1?std::atoi(argv[1])-1:-1;
    if(k<0||k>=18)return 1;
    auto q=patches[k];
    lapi::Engine s(48000);
    lapi::Params p;
    p.medium=q.material;p.temperature=q.heat;p.motion=q.motion;p.depth=q.depth;
    p.pressure=q.pressure;p.brightness=q.brightness;p.attack=q.attack;p.release=q.release;
    p.echo=q.echo;p.disorder=q.detune;p.offsetHz=q.offset;p.memory=q.memory;
    p.period=k==13?.25f:k==17?.147f:.375f;
    const int duration=k<10?2700:1300;
    const int shapes[][5]={{0,7,14,16,23},{0,7,10,15,21},{0,9,14,19,23},{0,7,12,17,22},{0,12,16,19,26},{0,7,14,15,22}};
    const int roots[][4]={{38,35,31,33},{33,29,36,31},{36,32,39,34},{41,36,38,34},{35,31,38,33},
        {28,31,26,33},{36,36,36,36},{41,43,38,36},{33,40,38,31},{31,38,35,33}};
    const int type[][4]={{0,5,2,3},{1,0,4,3},{5,2,0,3},{2,4,1,0},{1,0,2,3},
        {5,2,3,1},{0,0,0,0},{0,3,1,2},{5,3,0,2},{2,3,1,3}};
    const int phrase[]={0,7,14,19,16,11,7,2,4,11,16,21,19,14,9,7};
    std::vector<std::vector<std::pair<int,float>>> ev(duration+1200);
    auto note=[&](int t,int n,int len,float v){ev[t].push_back({n,v});ev[t+len].push_back({n,0});};
    if(k<10){
        for(int i=0;i<4;i++)for(int j=0;j<5;j++){
            int delay=k==1?j*21:k==4?(4-j)*26:k==8?j*37:j*6;
            note(i*580+delay,roots[k][i]+shapes[type[k][i]][j],548-delay,
                 k==6?.37f+i*.19f:.86f-j*.06f);
        }
    }else if(k==16||k==17){
        for(int n:{38,45,54,61})note(0,n,1120,.83f);
    }else{
        int step=k==12?15:k==15?16:k==13?100:k==14?75:k==11?32:55;
        for(int i=0;i*step<1140;i++){
            int n=(k==12?29:k==15?33:48)+phrase[(i*5+k)%16];
            if(k==12)n=29+std::array<int,8>{0,0,12,0,7,10,3,5}[i%8];
            if(k==14)n=55+(i%3)*7;
            if(k==15)n=i%4==0?31:65+(i*7)%27;
            note(i*step,n,k==13?94:k==14?49:k==15?4:k==12?10:k==10?16:21,
                k==14?(i<6?.99f:.51f):i%4==0?.93f:.63f);
        }
    }
    for(int t=0;t<duration;t++){
        float f=float(t)/duration;
        p.temperature=std::clamp(q.heat+.16f*std::sin(f*6.28f),0.f,1.f);
        if(k==2)p.temperature=.03f+.94f*f;
        if(k==9){p.temperature=.92f-.8f*f;p.medium=t<1250?3:7;}
        if(k==5||k==17||k==12)p.pressure=.5f+.46f*std::sin(f*(k==12?45.f:11.f));
        if(k==14&&t==600)s.anneal();
        if(k==16){
            if(t==230)s.calibrate();
            p.residual=std::clamp((t-230)/40.f,0.f,1.f);
            p.temperature=.23f+.62f*std::clamp((t-325)/650.f,0.f,1.f);
            p.motion=0;
        }
        s.setParams(p);
        for(auto [n,v]:ev[t]){if(v>0)s.noteOn(n,v);else s.noteOff(n);}
        float l[480],r[480],out[960];s.render(l,r,480);
        for(int j=0;j<480;j++){
            float fade=std::clamp((duration-t-j/480.f)/(k<10?260.f:90.f),0.f,1.f);
            out[2*j]=fade*l[j];out[2*j+1]=fade*r[j];
        }
        std::fwrite(out,sizeof(float),960,stdout);
    }
}
