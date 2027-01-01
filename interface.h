#pragma once
void opening(){
  title.Draw(screen,0,0,kDrawBlendingModeCopyRgba);
  headline.Draw(screen,80,357+int(3*sinf(2*clockSec)));
  menu.Draw(screen,264,490);
}
Vec2Si32 startPosition(){
  return game.level==NewYear?Vec2Si32(726,570):Vec2Si32(569,496);
}
bool onStartButton(float x,float y){
  const auto p=startPosition();
  const auto &button=startButton[game.level==NewYear][0];
  return x>=p.x && x<p.x+button.Width() && y>=p.y && y<p.y+button.Height();
}
void guide(){
  const bool winter=game.level==NewYear;
  (winter?midnight:briefing).Draw(screen,0,0,kDrawBlendingModeCopyRgba);
  guides[game.level-1].Draw(screen,0,winter?290:0);
  auto pos=startPosition();
  if(game.startRequested)pos.y+=3;
  startButton[winter][game.startRequested || game.age>=BriefingSeconds].Draw(screen,pos);
}
void text(int style,std::string str,int x,int y){
  Sprite &atlas=digits[style];
  int size=atlas.Width()/12,delta=int(size*.57f+.5f);
  x-=(int(str.size())-1)*delta/2;
  for(char c:str){
    if(c!=' '){
      Sprite s;
      int glyph=c=='-'?10:c=='/'?11:c-'0';
      s.Reference(atlas,glyph*size,0,size,atlas.Height());
      s.Draw(screen,x-size/2,y-s.Height()/2);
    }
    x+=delta;
  }
}
void number(int style,int value,int x,int y){text(style,std::to_string(value),x,y);}
void ending(){
  endRoom.Draw(screen,0,0,kDrawBlendingModeCopyRgba);
  ends[holidayOnly].Draw(screen,595,80);
  if(!holidayOnly){
    number(2,game.points-game.penalty,824,272);
    number(3,game.points,960,359);
    number(4,-game.penalty,960,404);
    recordText.Draw(screen,727,451);number(5,record,886,474);
  }
}
// Keep the badge above the curved, moving front lip during a rim catch.
void tip(float age){
  const float t=age/.36f;
  if(t>=1)return;
  auto &r=game.rim;
  const float a=atanf(r[3]),side=game.rimOffset<0?-1:1;
  const float radius=game.rimItem==CandyCane?42:34;
  const float roll=.5f-.5f*cosf(pi*t);
  Vec2F pos=turn(Vec2F(game.rimOffset*r[2]*(1-roll),-radius+sinf(pi*t)*3+(radius+35)*t*t),a);
  int x=int(r[0]+pos.x),y=int(r[1]+pos.y);
  Sprite badge=art[20+game.rimItem+(game.feedback<0?ItemCount:0)];
  badge.SetPivot(Vec2Si32(40,40));
  float size=80*radius/34*(1-.32f*roll);
  static Sprite tile;
  if(!tile.Width())tile.Create(152,152);
  tile.Clear(Rgba(0,0,0,0));
  badge.Draw(76,76,size,size,-side*1.04f*sinf(pi*t*.85f),tile,kDrawBlendingModeCopyRgba,kFilterBilinear);
  for(int i=0;i<152;i++){
    float dx=x+i-76-r[0];
    int cut=int(r[1]+dx*r[3]+6*std::max(0.f,1-dx*dx/(r[2]*r[2])))-y+76;
    for(int j=std::max(0,cut);j<152;j++)tile.RgbaData()[152*j+i].a=0;
  }
  tile.Draw(screen,x-76,y-76);
}
void overlay(){
  auto &v=game;
  if(!v.basket())lines[v.level==4].Draw(screen,int(v.x-v.radius())-8,int(v.catchY())-8);
  if(v.blink>0){
    float a=.55f-v.blink;
    bool tipping=v.rimItem>=0;
    if(tipping)tip(a);
    const Rgba color=v.feedback>0?Rgba(20,96,91):Rgba(216,56,67);
    const Ui8 opacity=Ui8(255*std::min(1.f,v.blink*5));
    for(int i=0;i<10;i++){
      float rad=3+v.blink*3;
      Vec2F p=Vec2F(v.fx,v.fy)+Vec2F(sinf(i*pi/5),cosf(i*pi/5))*(26+a*122);
      Rgba dot=i%2?color:Rgba(255,244,218);dot.a=opacity;
      DrawBlock(screen,p-rad,Vec2F(2*rad),rad,dot);
    }
    labels[v.feedback<0].Draw(screen,int(v.fx)-47,int(v.fy-(tipping?105:32)-95*a)-28,
      kDrawBlendingModeColorize,kFilterNearest,Rgba(255,255,255,opacity));
  }
  hud.Draw(screen,0,649);
  number(0,v.points,163,686);number(0,v.penalty,390,686);number(1,v.level,613,686);
  if(v.done)DrawBlock(screen,Vec2F(652,678),Vec2F(131.f*v.done/v.plan.size(),16),8,Rgba(255,197,73));
  text(1,std::to_string(v.done)+" / "+std::to_string(v.plan.size()),849,686);
  if(v.scene==Paused)pauseCard.Draw(screen,0,0);
}
