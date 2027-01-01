#pragma once
enum class Cue { Catch, Error, Miss };
Sound cues[3];
bool muted=false;

// Arctic invokes AudioStream on the mixer thread. Only the mixer owns the
// playback cursors and synth state. The game publishes levels atomically.
struct Music {
  Sound background;
  const Si16 *samples=nullptr;
  int length=0,cursor=0;
  waltz::Player winter;
  std::atomic<bool> paused{false};
  std::atomic<float> gain[2]={{0.f},{0.f}};
  AudioStream stream;
  void play(float* left,float* right,int frames){
    if(paused.load())return;
    float roomGain=gain[0].load()/32767.f;
    float winterGain=gain[1].load();
    if(winterGain>0){
      winter.volume=winterGain;
      winter.render(left,right,frames);
    }
    if(roomGain>0){
      for(int i=0;i<frames;++i){
        left[i]+=samples[2*cursor]*roomGain;
        right[i]+=samples[2*cursor+1]*roomGain;
        if(++cursor==length)cursor=0;
      }
    }
  }
  static void audio(void *context,float* l,float* r,Si32 frames){
    static_cast<Music*>(context)->play(l,r,frames);
  }
  void update(int desired,float dt){
    for(int i=0;i<2;i++){
      const float peak=i?.30f:.38f;
      float current=gain[i].load();
      if(desired==i){
        if(!current){
          // The previous fade has ended. Stop synchronizes with Arctic's
          // callback before resetting either playback cursor.
          stream.Stop();
          if(i==0)cursor=0;
          else winter.reset();
          Check(stream.Start(audio,this),"Cannot start music");
        }
        gain[i].store(std::min(peak,current+dt*peak/.12f));
      }else if(current>0){
        gain[i].store(std::max(0.f,current-dt*peak/(desired<0?.14f:.38f)));
      }
    }
    if(desired<0 && gain[0].load()==0 && gain[1].load()==0)stream.Stop();
  }
} music;
void pauseSound(bool pause){
  music.paused.store(pause);
  SetMasterVolume(muted||pause?0:1);
}
void loadSounds(){
  const char *names[]={"data/catch.wav","data/error.wav","data/miss.wav","data/music.ogg"};
  for(int i=0;i<4;i++){
    Sound &s=i<3?cues[i]:music.background;
    s.Load(names[i]);
    Check(s.DurationSamples()>0,"Missing audio: ",names[i]);
  }
  music.samples=music.background.RawData();
  music.length=music.background.DurationSamples();
  muted=readSetting("natashaMuted")!=0;
  pauseSound(false);
}
void toggleSound(){
  muted=!muted;
  pauseSound(music.paused.load());
  saveSetting("natashaMuted",muted);
}
void playCue(Cue cue){if(!muted)cues[int(cue)].Play();}
