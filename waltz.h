#pragma once
// P. I. Tchaikovsky, op. 71a, Valse des fleurs, Cantabile.
// Piano reduction by Stepan Esipoff, ed. Carl Deis, G. Schirmer, 1922, p. 36.
// https://archive.org/details/nutcrackersuiteo00tcha/page/36/mode/1up
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace waltz {
constexpr int rate=arctic::kAudioSampleRate;
constexpr double beat=60./160;
constexpr int loopFrames=int(32*3*beat*rate);
constexpr double tau=6.283185307179586;

enum Instrument { Bass, Harp, Bell, Bow };
// PCG64 state for the original arrangement (NumPy seed 1892). Preserve
// phrasing, detuning and vibrato without consuming the game's RNG.
struct Random {
  using U128=unsigned __int128;
  U128 state=(U128(0x7f0a31dc6bbc26baULL)<<64)|0x54a387309b42f1beULL;
  double next(){
    constexpr U128 mul=(U128(0x2360ed051fc65da4ULL)<<64)|0x4385df649fccf645ULL;
    constexpr U128 inc=(U128(0xbd1da55de33f11c3ULL)<<64)|0xae54ebaef1b7ed9fULL;
    state=state*mul+inc;
    uint64_t value=uint64_t(state>>64)^uint64_t(state);
    int shift=int(state>>122);
    return (((value>>shift)|(value<<((-shift)&63)))>>11)*0x1p-53;
  }
};
struct Note {
  int start, key;
  double duration, gain, pan;
  Instrument instrument;
  Random variation;
};
struct Chord {
  int keys[4]={};
  int size()const{
    int n=0;
    while(n<4 && keys[n])++n;
    return n;
  }
};
struct Phrase { double at,length; Chord keys; };
struct Bar { Chord bass,chord; double gain; Phrase melody[6]; };
constexpr Bar score[]={
  {{54},{57,60,64},.92,{{0,2,{76,88}},{2,1,{69,81}}}},
  {{50},{54,60,62},.76,{{1,1,{71,83}},{2,1,{72,84}}}},
  {{55},{59,62},1.03,{{0,2,{74,86}},{2,1,{67,79}}}},
  {{52},{55,59,64},.86,{{1,1,{69,81}},{2,1,{71,83}}}},
  {{45},{57,60,64},1.05,{{0,2,{72,84}},{2,1,{76}}}},
  {{45},{57,61,64},1.,{{0,2,{71,73,79,83}},{2,1,{67,73,79}}}},
  {{38,50},{57,62,66},.91,{{0,2,{71,74,78,83}},{2,1,{69,81}}}},
  {{},{59,62,66},.72,{{1,1,{74,86}},{2,1,{75,87}}}},
  {{54},{57,60,64},1.,{{0,2,{76,88}},{2,1,{69,81}}}},
  {{50},{54,60,62},.85,{{1,1,{71,83}},{2,1,{72,84}}}},
  {{55},{59,62},1.09,{{0,2,{74,86}},{2,1,{67,79}}}},
  {{52},{55,59,64},.90,{{1,1,{71,83}},{2,1,{65,77}}}},
  {{54},{59,62},.92,{{0,1,{66,78}},{1,1,{71,83}},{2,1,{74,86}}}},
  {{54},{58,64,66},.95,{{0,2,{74,86}},{2,1,{73,85}}}},
  {{47},{54,59,62},1.02,{{0,.5,{71,83}},{.5,.5,{74}},{1,.5,{76}},
                         {1.5,.5,{78}},{2,.5,{80}},{2.5,.5,{82}}}},
  {{35,47},{},.89,{{0,.5,{83}},{1,1,{74,86}},{2,1,{75,87}}}}
};

inline std::vector<Note> arrange(){
  std::vector<Note> notes;
  Random rng;
  for(int bar=0;bar<32;++bar){
    int i=bar%16;
    bool repeat=bar>=16;
    Bar b=score[i];
    if(i==2 && repeat){b.bass={47};b.chord={55,62};}
    auto play=[&](double offset,int key,double beats,double gain,double pan,Instrument inst){
      int frame=int(std::round((bar*3*beat+offset)*rate));
      notes.push_back({frame,key,beats*beat,gain*b.gain,pan,inst,rng});
      // The three bowed voices each use four variations. Store their
      // starting state before time-sorting overlapping parts.
      if(inst==Bow)for(int n=0;n<12;++n)rng.next();
    };
    for(int j=0;j<b.bass.size();++j){
      int k=b.bass.keys[j];
      play(.012*j,k,i==15?.65:2.75,.72/std::sqrt(b.bass.size()),-.06,Bass);
      play(.012*j,k,i==15?.36:1.6,.22,-.21,Bow);
    }
    for(int pos=(i==7?0:1);pos<=(i==7?0:2);++pos){
      Chord chord=i==11 && pos==2?Chord{55,59,62}:b.chord;
      for(int j=0;j<chord.size();++j){
        int k=chord.keys[j];
        double t=beat*pos+(pos==1?-.014:.008)+.009*j;
        play(t,k,pos?.68:2.6,pos==1?.41:.33,.35,Harp);
        if(repeat || !pos)play(t,k,pos?.46:2.65,.114,.40,Bow);
      }
    }
    for(auto &p:b.melody){
      for(int j=0;j<p.keys.size();++j){
        int k=p.keys.keys[j];
        bool lead=j+1==p.keys.size();
        double gain=(lead?1:.62)*(p.at==2?.88:1)*(.95+.09*rng.next());
        double t=beat*p.at+j*(i==6?.012:.004);
        play(t,k,p.length*.94,gain*(repeat?.42:.61),-.18,Bell);
        play(t,k,p.length*.90,gain*(repeat?.49:.26),lead?.14:-.38,Bow);
        if(!lead)play(t,k,p.length*.85,gain*.19,-.35,Harp);
      }
    }
  }
  std::stable_sort(notes.begin(),notes.end(),[](auto &a,auto &b){return a.start<b.start;});
  return notes;
}

// One cycle of each periodic waveform, calculated once on the game thread.
struct Waves {
  static constexpr int bits=12, size=1<<bits;
  using Table=std::array<float,size+1>;
  Table sine,strings;
  Waves(){
    for(int i=0;i<=size;++i){
      double a=i*tau/size;
      sine[i]=std::sin(a);
      strings[i]=sine[i]+.34*std::sin(2*a)+.16*std::sin(3*a)+
                 .075*std::sin(4*a)+.06*std::sin(5*a);
    }
  }
  static float sample(const Table& table,uint32_t phase){
    constexpr int shift=32-bits;
    int i=phase>>shift;
    float frac=(phase & ((1u<<shift)-1))*(1.f/(1u<<shift));
    return table[i]+frac*(table[i+1]-table[i]);
  }
};
struct Osc {
  uint32_t phase,step;
  float gain,decay;
  void set(double hz,double amp,double damping=0,double initial=0){
    phase=uint32_t(initial*4294967296./tau);
    step=uint32_t(std::round(hz*4294967296./rate));
    gain=amp;
    decay=std::exp(-damping/rate);
  }
  float next(const Waves::Table& table,int32_t offset=0){
    float value=Waves::sample(table,phase+offset)*gain;
    phase+=step;
    gain*=decay;
    return value;
  }
};

struct Voice {
  Osc partial[8],vibrato[3],swell;
  int age,hold,end,count;
  float left,right,attack,attackRate,release,releaseRate;
  bool bowed;
  void begin(const Note& note){
    double f=440*std::exp2((note.key-69)/12.);
    constexpr double attacks[]={.014,.002,.0038,.055};
    constexpr double releases[]={.15,.25,.45,.13};
    auto inst=note.instrument;
    age=0;
    hold=int(note.duration*rate);
    end=hold+int(6*releases[inst]*rate);
    left=note.gain*std::sqrt(.5-.5*note.pan);
    right=note.gain*std::sqrt(.5+.5*note.pan);
    attack=release=1;
    attackRate=std::exp(-1/(attacks[inst]*rate));
    releaseRate=std::exp(-1/(releases[inst]*rate));
    bowed=inst==Bow;
    count=0;
    auto add=[&](double ratio,double amp,double damping){
      partial[count++].set(f*ratio,amp,damping);
    };
    switch(inst){
      case Bass:
        add(1,1,2.5);add(2,.74,6.5);add(3,.39,9.5);add(4,.19,12.5);
        break;
      case Harp:{
        constexpr double amp[]={1,.46,.28,.14,.09,.07,.04,.02};
        for(int k=1;k<=8;k++)add(k*(1+.000065*k*k),amp[k-1],2.2+k*1.2);
        break;
      }
      case Bell:
        add(1,1,2.7);add(2.003,.20,7);add(3.98,.19,11);add(6.83,.058,17);
        break;
      case Bow:{
        Random rng=note.variation;
        constexpr double tuning[]={.9973,1,1.0023};
        for(int i=0;i<3;++i){
          double depth=.15+.27*rng.next();
          double speed=4.7+rng.next();
          vibrato[i].set(speed,depth*4294967296./tau,0,6*rng.next());
          partial[i].set(f*tuning[i],.46,0,6*rng.next());
        }
        swell.set(3.7/tau,.15);
        break;
      }
    }
  }
  void mix(const Waves& waves,float* l,float* r,int n){
    n=std::min(n,end-age);
    for(int j=0;j<n;++j,++age){
      float x=0;
      if(bowed){
        float ramp=std::min(1.f,age*(4.f/rate));
        for(int i=0;i<3;++i){
          int32_t offset=int32_t(ramp*vibrato[i].next(waves.sine));
          x+=partial[i].next(waves.strings,offset);
        }
        x*=.93f+swell.next(waves.sine);
      }else{
        for(int i=0;i<count;++i)x+=partial[i].next(waves.sine);
      }
      x*=(1-attack)*release;
      attack*=attackRate;
      if(age>=hold)release*=releaseRate;
      l[j]+=x*left;
      r[j]+=x*right;
    }
  }
};

// Early wall reflections and four coupled delay lines per channel.
// Delay state and still-ringing notes survive the bar 32 -> 1 transition.
struct Room {
  float history[4608]={},tail[4][3072]={};
  int pos=0,index[4]={};
  float process(float x,int channel){
    float sum=0;
    for(int d:{1191,2073,3043,4190})
      sum+=history[(pos+4608-d-176*channel)%4608];
    float late=0;
    for(int i=0;i<4;++i)late+=tail[i][index[i]];
    // Orthogonal feedback mix with frequency-independent decay.
    constexpr int delays[]={1301,1699,2137,2797};
    constexpr float feedback[]={.87f,.83f,.79f,.74f};
    for(int i=0;i<4;++i){
      float &v=tail[i][index[i]];
      v=x+(v-.5f*late)*feedback[i];
      if(++index[i]==delays[i]+channel*106)index[i]=0;
    }
    history[pos]=x;
    if(++pos==4608)pos=0;
    return x+.088f*sum+.08f*late;
  }
};

struct Player {
  Waves waves;
  std::vector<Note> notes=arrange();
  std::array<Voice,64> voices{};
  Room room[2];
  int cursor=0,active=0;
  size_t next=0;
  float volume=0;
  void reset(){
    cursor=active=next=0;
    for(auto &r:room)r=Room{};
  }
  // No allocations or file access in Arctic's mixer. Split blocks at exact
  // note boundaries so scheduling is independent of the video frame rate.
  void render(float* left,float* right,int frames){
    while(frames){
      while(next<notes.size() && notes[next].start==cursor){
        if(active<int(voices.size()))voices[active++].begin(notes[next]);
        ++next;
      }
      int boundary=next<notes.size()?notes[next].start:loopFrames;
      int n=std::min(frames,boundary-cursor);
      for(int i=0;i<active;){
        Voice& v=voices[i];
        v.mix(waves,left,right,n);
        if(v.age==v.end)v=voices[--active];
        else ++i;
      }
      // Match the original mix at -26 dBFS RMS before the level fader.
      const float scale=volume*.14193f;
      for(int i=0;i<n;++i){
        left[i]=scale*room[0].process(left[i],0);
        right[i]=scale*room[1].process(right[i],1);
      }
      left+=n;right+=n;frames-=n;cursor+=n;
      if(cursor==loopFrames){cursor=next=0;}
    }
  }
  static void audio(void* self,float* left,float* right,arctic::Si32 frames){
    static_cast<Player*>(self)->render(left,right,frames);
  }
};
} // namespace waltz
