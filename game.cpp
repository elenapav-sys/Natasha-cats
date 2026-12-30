// Arctic software renderer. Source and target pixels both use the browser's
// top-down row order, so coordinates here also count down from the top.
#include "engine/easy_sprite.h"
#include <emscripten/emscripten.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
using namespace arctic;
namespace {
constexpr int W=1080, H=720;
Sprite screen;
std::array<Sprite,96> art;
void draw(int id,int x,int y){art[id].Draw(screen,x,y);}
enum Scene { Title, Briefing, Playing, Paused, Finish };
enum Item { Cup, Yarn, Book, Sock, Clock, Fish, Duck, Apple, Scissors,
 Knife, Cactus, Candle, Matches, Iron, Hammer, Weight, Tank };
bool blocked(int level,int type){
  if(level==4) return type==Tank;
  if(type==Matches||type==Candle) return true;
  if(type==Iron||type==Hammer||type==Weight) return level<3;
  return level==1 && (type==Knife||type==Scissors||type==Cactus);
}
struct Drop { int lane,type; float age; bool missed; };
struct Game {
  int scene=Title,level=0,points=0,penalty=0,cats=0,done=0;
  int face=1,previous=-1,spawned=0,feedback=0;
  float age=0,elapsed=0,x=540,step=0,fx=0,fy=0,blink=0,delay=0;
  std::vector<Drop> drops;
  std::vector<int> plan;
  uint32_t seed=1;
  int pick(int n){ seed=1664525*seed+1013904223; return (seed>>8)%n; }
  void intro(){
    ++level; scene=Briefing; age=elapsed=delay=0;
    cats=std::min(2+level*2,8);
    x=W/2;face=1;step=blink=0;done=spawned=0;previous=-1;
    drops.clear();
    // First throws demonstrate the new rule, then vary the remaining throws.
    if(level==1) plan={Cup,Yarn,Scissors,Duck,Book,Knife,Clock,Sock,Candle,Apple,Matches,Cup,Fish,Book};
    if(level==2) plan={Scissors,Iron,Knife,Cup,Cactus,Weight,Book,Matches,Duck,Hammer,Sock,Clock,Candle,Apple,Iron,Yarn,Knife,Fish};
    if(level==3) plan={Weight,Candle,Iron,Hammer,Scissors,Matches,Duck,Iron,Knife,Candle,Book,Apple,Weight,Matches,Sock,Cactus,Cup,Matches,Fish,Clock};
    if(level==4) plan={Candle,Tank,Weight,Matches,Iron,Tank,Cactus,Clock,Hammer,Tank,Apple,Scissors,Knife,Tank,Cup,Fish,Book,Matches,Tank,Iron,Duck,Yarn};
    for(int i=int(plan.size())-1;i>3;--i)std::swap(plan[i],plan[3+pick(i-2)]);
  }
  void advance(){
    if(scene==Title){intro();return;}
    if(scene==Briefing && age>=2){scene=Playing;age=0;return;}
    if(scene==Paused){scene=Playing;return;}
    if(scene==Finish && age>.5f){auto s=seed;*this=Game{};seed=s;intro();}
  }
  float laneX(int k)const{return 115+850.f*k/(cats-1);}
  float catchY()const{return level==1?411:level==4?402:453;}
  int radius()const{return level==1?69:level==4?113:80;}
  int catSize()const{return cats==4?172:cats==6?149:120;}
  float flight()const{return 1.92f-.17f*level;}
  float interval()const{return 1.52f-.16f*level;}
  float dropY(const Drop& d)const{
    const float q=std::max(0.f,d.age)/flight();
    return 148+(catchY()-148)*(.5f*q+.5f*q*q);
  }
  void tick(float dt,int dir,float target){
    if(scene==Paused)return;
    age+=dt;
    if(scene!=Playing)return;
    elapsed+=dt;
    blink=std::max(0.f,blink-dt);
    float dx=dir?dir*800.f*dt:target<0?0:std::clamp(target-x,-800.f*dt,800.f*dt);
    const float edge=level==4?115.f:82.f;
    x=std::clamp(x+dx,edge,W-edge);
    if(std::abs(dx)>.1f){
      step+=dt*15;
      if(x<270)face=-1;
      if(x>810)face=1;
    }else step=0;
    delay-=dt;
    if(delay<=0 && spawned<int(plan.size())){
      int k;
      do{k=pick(cats);}while(k==previous || (previous!=-1 &&
        std::abs(laneX(k)-laneX(previous))>interval()*720));
      previous=k;
      drops.push_back({k,plan[spawned++],-.36f,false});
      delay+=interval();
    }
    for(auto &d:drops){
      d.age+=dt;
      if(d.missed||d.age<flight())continue;
      ++done;
      if(std::abs(x-laneX(d.lane))<=radius()){
        const bool bad=blocked(level,d.type);
        if(bad)penalty+=10;else points+=10;
        feedback=bad?-10:10;blink=.55f;fx=laneX(d.lane);fy=catchY();
        d.age=100;
      }else d.missed=true;
    }
    drops.erase(std::remove_if(drops.begin(),drops.end(),[&](Drop d){return dropY(d)>684;}),drops.end());
    if(spawned==int(plan.size())&&drops.empty()&&blink<=0){
      if(level<4)intro();else{scene=Finish;age=0;}
    }
  }
  void render(){
    art[0].Draw(screen,0,0,kDrawBlendingModeCopyRgba);
    int s=catSize();
    for(int i=0;i<cats;i++){
      float lift=0;
      for(auto d:drops) if(d.lane==i&&d.age<.23f)
        lift=12*std::sin((d.age+.36f)*5.32f);
      auto &cat=art[i+1];
      cat.Draw(screen,Vec2Si32(int(laneX(i))-s/2,145-s*9/10-int(lift+2*std::sin(elapsed*3+i))),
        Vec2Si32(s,s),kDrawBlendingModeAlphaBlend,kFilterBilinear);
    }
    const int hero=9+2*(level-1)+(face<0);
    const int left=int(x)-art[hero].Width()/2-face*(level==1?75:level==4?0:60);
    draw(18,left+art[hero].Width()/2-90,623);
    draw(hero,left,636-art[hero].Height()-int(7*std::abs(std::sin(step)))+int(6*blink));
    for(auto d:drops){
      const int id=20+d.type+(blocked(level,d.type)?17:0);
      const int cx=int(laneX(d.lane)),cy=int(dropY(d));
      if(d.age<0){
        int w=52+int(28*(1+d.age/.36f));
        art[id].Draw(screen,Vec2Si32(cx-w/2,cy-w/2),Vec2Si32(w,w),kDrawBlendingModeAlphaBlend,kFilterBilinear);
      }else draw(id,cx-40,cy-40);
    }
    // Arctic blends RGB over the background but leaves the source alpha.
    // Our finished frame is opaque when presented on the browser canvas.
    auto* px=screen.RgbaData();
    for(int i=0;i<W*H;++i)px[i].a=255;
  }
} game;
}
#define API EMSCRIPTEN_KEEPALIVE
extern "C" {
API uint8_t* image(int id,int w,int h){
  auto &s=id<0?screen:art[id];
  s.Create(w,h);
  return s.RawData();
}
API void startSeed(int seed){game.seed=seed;}
API int forbidden(int l,int id){return blocked(l,id);}
API void advance(){game.advance();}
API void pauseGame(){if(game.scene==Playing)game.scene=Paused;}
API float* frame(float dt,int dir,float target){
  game.tick(std::clamp(dt,0.f,.1f),dir,target);
  if(game.scene==Playing||game.scene==Paused)game.render();
  static float data[16];
  data[0]=game.scene;data[1]=game.level;data[2]=game.age;
  data[3]=game.points;data[4]=game.penalty;data[5]=game.done;data[6]=game.plan.size();
  data[7]=game.blink;data[8]=game.feedback;data[9]=game.fx;data[10]=game.fy;
  data[11]=game.x;data[12]=game.catchY();data[13]=game.radius();data[14]=game.elapsed;
  return data;
}
}

