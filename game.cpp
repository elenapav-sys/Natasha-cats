// Arctic software renderer. Textures and the screen use top-down rows.
#include "engine/easy.h"
#include "engine/arctic_platform.h"
#include "engine/arctic_platform_sound.h"
#include <atomic>
#include "walk.h"
#include "waltz.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>
using namespace arctic;
namespace {
constexpr float pi=3.14159265f;
constexpr int W=1080,H=720;
constexpr int PortraitH=900;
Sprite screen;
bool portrait=false;
void fitScreen(){
  const auto size=WindowSize();
  bool narrow=size.y*3>size.x*2;
  if(screen.Width() && narrow==portrait)return;
  portrait=narrow;
  ResizeScreen(W,portrait?PortraitH:H);
  screen=GetEngine()->GetBackbuffer();
}
void arrows(){
  DrawBlock(screen,Vec2F(0,H),Vec2F(W,PortraitH-H),0,Rgba(31,36,44));
  for(int side:{-1,1}){
    float x=W/2+side*255;
    DrawBlock(screen,Vec2F(x-232,747),Vec2F(464,125),35,Rgba(255,232,189));
    DrawArrow(screen,Vec2F(x-side*52,810),Vec2F(x+side*52,810),15,62,38,Rgba(57,48,67));
  }
}
std::array<Sprite,70> art;
#include "resources.h"
std::string saveDir;
int readSetting(const char *name){
  if(saveDir.empty())return 0;
  auto bytes=ReadFile((saveDir+"/"+name).c_str(),true);
  int value=0;
  if(bytes.size()==sizeof(value))memcpy(&value,bytes.data(),sizeof(value));
  return value;
}
void saveSetting(const char *name,int value){
  if(!saveDir.empty())WriteFile((saveDir+"/"+name).c_str(),
    reinterpret_cast<const Ui8*>(&value),sizeof(value));
}
#include "sound.h"
#include "hero.h"
void draw(int id,int x,int y){art[id].Draw(screen,x,y);}
enum Scene { Title, Briefing, Playing, Paused, Finish };
enum Item { Cup, Yarn, Book, Sock, Clock, Fish, Duck, Apple, Scissors,
 Knife, Cactus, Candle, Matches, Iron, Hammer, Weight, Tank,
 Bauble, Sparkler, CandyCane, Cake, Mandarin, Wreath, Bell, Gift, ItemCount };
constexpr int NewYear=5;
constexpr float BriefingSeconds=2.f;
static_assert(20+2*ItemCount<=art.size());
bool blocked(int level,int type){
  if(level==NewYear)return type==Candle||type==Sparkler;
  if(level==4) return type==Tank;
  if(type==Matches||type==Candle) return true;
  if(type==Iron||type==Hammer||type==Weight) return level<3;
  return level==1 && (type==Knife||type==Scissors||type==Cactus);
}
struct Drop { int lane,type; float age; bool missed; };
struct Game {
  int scene=Title,level=0,points=0,penalty=0,cats=0,done=0;
  bool startRequested=false;
  int face=1,previous=-1,spawned=0,feedback=0;
  Walk walk;
  float bodyOffset=0;
  // Rim centre, projected half-width and slope, from the actual arm pose.
  std::array<float,4> rim{};
  int rimItem=-1;
  float rimOffset=0;
  float age=0,elapsed=0,x=540,fx=0,fy=0,blink=0,delay=0;
  std::vector<Drop> drops;
  std::vector<int> plan;

  int pick(int n){ return Random32(0,n-1); }
  void intro(){
    ++level; scene=Briefing; age=elapsed=delay=0;
    startRequested=false;
    cats=std::min(2+level*2,8);
    x=W/2;face=1;bodyOffset=reach();blink=0;done=spawned=0;previous=-1;
    walk.reset(x-bodyOffset,level==4);
    rimItem=-1;rimOffset=0;rim={};
    drops.clear();
    // First throws demonstrate the new rule, then vary the remaining throws.
    if(level==1) plan={Cup,Yarn,Scissors,Duck,Book,Knife,Clock,Sock,Candle,Apple,Matches,Cup,Fish,Book};
    if(level==2) plan={Scissors,Iron,Knife,Cup,Cactus,Weight,Book,Matches,Duck,Hammer,Sock,Clock,Candle,Apple,Iron,Yarn,Knife,Fish};
    if(level==3) plan={Weight,Candle,Iron,Hammer,Scissors,Matches,Duck,Iron,Knife,Candle,Book,Apple,Weight,Matches,Sock,Cactus,Cup,Matches,Fish,Clock};
    if(level==4) plan={Candle,Tank,Weight,Matches,Iron,Tank,Cactus,Clock,Hammer,Tank,Apple,Scissors,Knife,Tank,Cup,Fish,Book,Matches,Tank,Iron,Duck,Yarn};
    if(level==NewYear) plan={
      Bauble,Candle,Sparkler,CandyCane,Cake,Mandarin,Wreath,Bell,Gift,
      Gift,CandyCane,Candle,Bell,Cake,Bauble,Sparkler,Wreath,Mandarin,
      CandyCane,Bell,Cake,Candle,Gift,Sparkler,Bauble,Mandarin,Wreath};
    for(int i=int(plan.size())-1;i>3;--i)std::swap(plan[i],plan[3+pick(i-2)]);
  }
  void advance(){
    if(scene==Title){intro();return;}
    if(scene==Briefing){
      startRequested=age<BriefingSeconds;
      if(!startRequested){scene=Playing;age=0;}
      return;
    }
    if(scene==Paused){scene=Playing;return;}
    if(scene==Finish && age>.5f){*this=Game{};}
  }
  float laneX(int k)const{return 115+850.f*k/(cats-1);}
  float reach()const{return level==1?86:level==4?0:69;}
  bool basket()const{return level==2||level==3||level==NewYear;}
  float catchY()const{return basket()?rim[1]:(level==1?411:402);}
  float radius()const{return basket()?rim[2]:(level==1?69:113);}
  int catSize()const{return cats==4?172:cats==6?149:120;}
  float flight()const{return level==NewYear?1.34f:1.92f-.17f*level;}
  float interval()const{return level==NewYear?.83f:1.52f-.16f*level;}
  float dropY(const Drop& d)const{
    const float q=std::max(0.f,d.age)/flight();
    // The flight path must stay independent of the basket's movement.
    const float endY=basket()?453:catchY();
    return 148+(endY-148)*(.5f*q+.5f*q*q);
  }
  int hipX()const{return int(std::round(x-bodyOffset+walk.weight));}
  Pose pose;
  void updatePose(){
    pose.update(level,level==4||bodyOffset>=0?1:-1,hipX(),walk,blink,feedback,rim);
  }
  void tick(float dt,int dir,float target){
    if(scene==Paused)return;
    age+=dt;
    if(scene==Briefing && startRequested && age>=BriefingSeconds)advance();
    if(scene!=Playing)return;
    elapsed+=dt;
    blink=std::max(0.f,blink-dt);
    const bool robot=level==4;
    const float edge=level==4?115.f:82.f;
    const float goal=dir?(dir>0?W-edge:edge):target<0?x:std::clamp(target,edge,W-edge);
    // A tap aims the centre of the opening. A short move can stop in the
    // middle of a keyboard turn, where bodyOffset is only part of the reach.
    const bool aiming=basket()&&!dir&&target>=0;
    if(aiming){
      const float hip=x-bodyOffset;
      if(std::abs(goal-hip)>10)face=goal>hip?1:-1;
      else face=bodyOffset<0?-1:1;
      bodyOffset=face*reach();
      x=hip+bodyOffset;
    }
    const int direction=(goal>x)-(goal<x);
    if(direction){
      if(!walk.walking||direction!=walk.direction)walk.begin(direction,x-bodyOffset);
      // Small integration steps keep anticipation and landings consistent at low FPS.
      const int n=std::max(1,int(std::ceil(dt*240)));
      const float h=dt/n;
      for(int i=0;i<n&&x!=goal;i++){
        const float hip=x-bodyOffset;
        // During a turn the hands cross the body faster than the hips travel.
        // Don't slow the catch point twice for the same weight transfer.
        const bool turning=direction*bodyOffset<0;
        const float limit=h*(walk.preparing&&!turning?300+500*Walk::smooth(walk.phase):800);
        const float dx=std::clamp(goal-x,-limit,limit);
        x+=dx;
        if(!aiming){
          face=direction;
          const float turn=std::abs(dx)*.64f;
          bodyOffset+=std::clamp(face*reach()-bodyOffset,-turn,turn);
        }
        walk.move(h,x-bodyOffset-hip,x-bodyOffset,robot);
      }
    }else walk.halt(dt,x-bodyOffset);
    updatePose();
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
      const float size=d.type==CandyCane?42.f:34.f;
      const float before=dropY(d);
      d.age+=dt;
      if(d.missed){
        // Sound the impact once, when the bottom of the item reaches the floor.
        if(before+size<631 && dropY(d)+size>=631)playCue(Cue::Miss);
        continue;
      }
      const float offset=laneX(d.lane)-(basket()?rim[0]:x);
      const float line=catchY()+rim[3]*std::clamp(offset,-radius(),radius());
      if(basket()?dropY(d)+size<line:d.age<flight())continue;
      ++done;
      if(std::abs(offset)<=radius()){
        const bool bad=blocked(level,d.type);
        if(bad)penalty+=10;else points+=10;
        playCue(bad?Cue::Error:Cue::Catch);
        feedback=bad?-10:10;blink=.55f;fx=laneX(d.lane);fy=line;
        // Centre catches stay instant. Only the two outer quarters tip in.
        rimOffset=offset/radius();
        rimItem=basket()&&std::abs(rimOffset)>=.5f?d.type:-1;
        d.age=100;
      }else d.missed=true;
    }
    drops.erase(std::remove_if(drops.begin(),drops.end(),[&](Drop d){return dropY(d)>684;}),drops.end());
    if(spawned==int(plan.size())&&drops.empty()&&blink<=0){
      if(level<NewYear)intro();else{scene=Finish;age=0;}
    }
  }
  void render(){
    const bool winter=level==NewYear;
    art[winter?19:0].Draw(screen,0,0,kDrawBlendingModeCopyRgba);
    int s=catSize();
    for(int i=0;i<cats;i++){
      float lift=0;
      for(auto d:drops) if(d.lane==i&&d.age<.23f)
        lift=12*std::sin((d.age+.36f)*5.32f);
      auto &cat=art[i+(winter?10:1)];
      cat.Draw(screen,Vec2Si32(int(laneX(i))-s/2,145-s*9/10-int(lift+2*std::sin(elapsed*3+i))),
        Vec2Si32(s,s),kDrawBlendingModeAlphaBlend,kFilterBilinear);
    }
    const int hip=hipX();
    draw(18,hip-90,623);
    pose.drawAt(hip,walk);
    for(auto d:drops){
      const int id=20+d.type+(blocked(level,d.type)?ItemCount:0);
      const int cx=int(laneX(d.lane)),cy=int(dropY(d));
      if(d.age<0){
        int w=52+int(28*(1+d.age/.36f));
        art[id].Draw(screen,Vec2Si32(cx-w/2,cy-w/2),Vec2Si32(w,w),kDrawBlendingModeAlphaBlend,kFilterBilinear);
      }else if(d.type==CandyCane){
        art[id].Draw(screen,Vec2Si32(cx-49,cy-49),Vec2Si32(98,98),kDrawBlendingModeAlphaBlend,kFilterBilinear);
      }else draw(id,cx-40,cy-40);
    }
  }
} game;
bool holidayOnly=false;
int record=0;
float clockSec=0;
#include "interface.h"
float target=-1;
bool aiming=false;
int speakerX(){return game.scene==Paused||game.scene==Playing?953:1033;}
void resetInput(){
  for(auto k:{kKeyLeft,kKeyA,kKeyRight,kKeyD})SetKey(k,false);
  target=-1;aiming=false;
}
void act(bool menuOnly=false,bool shortcut=false){
  resetInput();
  if(game.scene==Playing){game.scene=Paused;pauseSound(true);return;}
  pauseSound(false);
  if(game.scene==Finish){
    if(game.age<=.5f)return;
    game.advance();
    if(menuOnly){holidayOnly=false;return;}
    shortcut=holidayOnly;
  }
  if(game.scene==Title){
    holidayOnly=shortcut;
    if(shortcut)game.level=NewYear-1;
  }
  game.advance();
}
void frame(float dt){
  const int scene=game.scene;
  int dir=(IsKeyDown(kKeyRight)||IsKeyDown(kKeyD))-(IsKeyDown(kKeyLeft)||IsKeyDown(kKeyA));
  clockSec+=dt;
  game.tick(dt,dir,target);
  if(game.scene!=scene){
    resetInput();
    if(game.scene==Finish&&!holidayOnly){
      record=std::max(record,game.points-game.penalty);
      saveSetting("natashaScore",record);
    }
  }
  if(game.scene!=Paused)music.update(game.scene==Title||game.scene==Finish?-1:int(game.level==5),dt);
  switch(game.scene){
    case Title:opening();break;
    case Briefing:guide();break;
    case Finish:ending();break;
    default:game.render();overlay();
  }
  speaker[muted].Draw(screen,speakerX()-36,656);
  // The room is opaque. Sprite blending can leave coverage in the alpha
  // channel, so flatten that channel before Arctic composes the backbuffer.
  if(portrait)arrows();
  for(int y=0;y<screen.Height();++y){
    auto *row=screen.RgbaData()+y*screen.StridePixels();
    for(int x=0;x<W;++x)row[x].a=255;
  }
  ShowFrame();
}
void press(float x,float y){
    if(y>=H){
      if(game.scene!=Playing || y<747 || y>872 || std::abs(x-W/2)<23 || std::abs(x-W/2)>487)return;
      // A tap moves one lane even on devices that send down/up together.
      int side=x<W/2?-1:1;
      float from=target<0?game.x:target;
      int lane=side<0?0:game.cats-1;
      for(int k=0;k<game.cats;k++){
        if(side*(game.laneX(k)-from)>2 && side*(game.laneX(k)-game.laneX(lane))<0)lane=k;
      }
      target=game.laneX(lane);
      return;
    }
    if(fabsf(x-speakerX())<40&&y>649){toggleSound();return;}
    if(game.scene==Title&&x>=347&&x<=733&&y>=649&&y<=707){act(false,true);return;}
    // During the reading delay, only the actual Start button can queue a launch.
    if(game.scene==Briefing && game.age<BriefingSeconds && !onStartButton(x,y))return;
    if(game.scene==Finish&&x>=690&&x<=960&&y>=580&&y<=631){act(true);return;}
    if(game.scene!=Playing||(x>=994&&y>643)){act();return;}
    aiming=true;target=x;
}
void controls(){
  if(IsKeyDownward(kKeyM))toggleSound();
  if(IsKeyDownward(kKey5)&&game.scene==Title)act(false,true);
  else if(IsKeyDownward(kKeyEscape)&&game.scene==Finish)act(true);
  else if(IsKeyDownward(kKeySpace)||IsKeyDownward(kKeyEnter)||
      ((IsKeyDownward(kKeyP)||IsKeyDownward(kKeyEscape))&&
      (game.scene==Playing||game.scene==Paused)))act();
  if(IsKeyDownward(kKeyLeft)||IsKeyDownward(kKeyRight)||
     IsKeyDownward(kKeyA)||IsKeyDownward(kKeyD))target=-1;
  // Preserve the press location even if both edges arrive in one frame.
  for(int i=0;i<InputMessageCount();++i){
    const auto &event=GetInputMessage(i);
    if(event.kind!=InputMessage::kMouse)continue;
    Vec2Si32 pos=ToTopLeft(event.mouse.backbuffer_pos);
    if(event.keyboard.key==kKeyMouseLeft){
      if(event.keyboard.key_state==1)press(pos.x,pos.y);
      else aiming=false;
    }else if(aiming && IsKeyDown(kKeyMouseLeft))target=pos.x;
  }
}
} // namespace

void EasyMain(){
  SetWindowTitle("Наташа, вставай!");
  SetInverseY(true);
  fitScreen();
  saveDir=GetApplicationDataDirectory("Natasha");
  record=std::max(0,readSetting("natashaScore"));
  loadArt();loadSounds();
  double last=Time();
  while(!IsMainWindowCloseRequested()){
    const double now=Time();
    controls();
    fitScreen();
    if(now-last>.75 && game.scene==Playing)act();
    frame(float(std::clamp(now-last,.0001,.1)));
    last=now;
  }
}
