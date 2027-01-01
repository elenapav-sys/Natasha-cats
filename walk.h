#pragma once
#include <algorithm>
#include <cmath>

// All foot contacts are stored in room pixels, independently of the sprite.
struct Walk {
  // Pitch is local to the leg. The knees and slippers share the same facing.
  struct Foot { float x=0, lift=0, pitch=0; };
  Foot feet[2], start;
  int support=0, direction=0;
  double rest=0;
  float phase=0, lean=0, load=0, wave=0, bounce=0, weight=0, length=0;
  bool preparing=false, walking=false;
  float stride=112, spread=43;
  static float smooth(float t){
    t=std::clamp(t,0.f,1.f);
    return t*t*(3-2*t);
  }
  void reset(float hip,bool robot){
    *this=Walk{};
    if(robot){stride=118;spread=49;}
    feet[0].x=hip+spread;
    feet[1].x=hip-spread;
  }
  void begin(int dir,float hip){
    preparing=direction!=dir || rest>.500001;
    direction=dir;
    walking=true;
    rest=0;
    phase=0;
    // If both feet are on the floor, transfer weight onto the leading one.
    // A reversal in mid-air must finish with the same support foot.
    if(feet[1-support].lift==0)
      support=dir*(feet[0].x-feet[1].x)>0?0:1;
    start=feet[1-support];
    // In a mid-step turn the old stance ankle can already be behind us.
    // Land the next foot sooner instead of overextending the support leg.
    const float ahead=dir*(feet[support].x-hip);
    length=std::clamp(ahead+stride*(preparing?.27f:.50f),
                      .32f*stride,stride*(preparing?.60f:1.f));
  }
  void halt(float dt,float hip){
    if(walking){
      walking=false;
      preparing=false;
      start=feet[1-support];
    }
    rest+=dt;
    const float t=smooth(float(rest)/.115f);
    Foot& foot=feet[1-support];
    if(start.lift>0){
      const float target=hip+(feet[support].x>hip?-spread:spread);
      foot.x=start.x+(target-start.x)*t;
      foot.lift=start.lift*(1-t)+12*t*(1-t)*4;
      foot.pitch=start.pitch*(1-t);
    }
    const float fade=std::max(0.f,1-dt*20);
    lean*=fade;wave*=fade;bounce*=fade;load*=fade;weight*=fade;
    if(t==1)lean=wave=bounce=load=weight=0;
  }
  void move(float dt,float dx,float hip,bool robot){
    phase+=std::abs(dx)/length;
    const float t=std::min(1.f,phase);
    const float arc=4*t*(1-t);
    const float windup=preparing?std::sin(3.141593f*std::min(1.f,t/.42f)):0;
    const float travel=smooth(preparing?(t-.16f)/.84f:t);
    const float landing=hip+direction*((preparing?.38f:.50f)*stride+(1-phase)*length);
    Foot& free=feet[1-support];
    free.x=start.x+(landing-start.x)*travel-direction*windup*9;
    free.lift=start.lift*(1-travel)+arc*(robot?20:30)*(preparing?.68f:1.f);
    const float amplitude=robot?direction*.10f:.43f;
    free.pitch=(1-travel)*start.pitch+amplitude*arc*(1-1.35f*t);
    lean+=std::clamp(direction-lean,-dt*11,dt*11);
    load=windup;
    weight=preparing?direction*(7*arc-5*windup):0;
    wave=(support==0?1.f:-1.f)*arc;
    bounce=arc;
    if(phase>=1){
      // Split at touchdown even when this frame spans two steps.
      free.x=landing;free.lift=free.pitch=0;
      support=1-support;
      start=feet[1-support];
      const float excess=(phase-1)*length;
      length=stride*(preparing?.88f:1.f);
      preparing=false;
      phase=0;
      if(excess>.0001f)move(0,direction*excess,hip,robot);
    }
  }
};
