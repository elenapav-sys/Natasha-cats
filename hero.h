#pragma once
// Sprite registration points in each costume's local texture coordinates.
struct Rig {
  float scale;
  Vec2F root, hair, arm, eyes;
  float floor;
  Vec2F opening;
  float half;
};
const Rig rigs[]={
 {244.f/577,Vec2F(300,332),Vec2F(263,176),Vec2F(337,209),Vec2F(352,101),564,Vec2F(0.f),0},
 {246.f/577,Vec2F(294,339),Vec2F(225,192),Vec2F(273,220),Vec2F(297,101),564,Vec2F(456,184),117},
 {258.f/670,Vec2F(297,410),Vec2F(222,198),Vec2F(269,233),Vec2F(306,116),657,Vec2F(476,196),121},
 {267.f/670,Vec2F(313,438),Vec2F(94,277),Vec2F(484,278),Vec2F(293,214),649,Vec2F(0.f),0}
};
Vec2F turn(Vec2F p,float a){
  return Vec2F(p.x*cosf(a)-p.y*sinf(a),p.x*sinf(a)+p.y*cosf(a));
}
struct Pose {
  int costume=0,dir=1;
  float angle=0,arm=0,hair=0,sink=0,flinch=0;
  Vec2F base;
  bool robot()const{return costume==3;}
  Vec2F local(Vec2F p)const{
    return Vec2F(dir*p.x,p.y)*rigs[costume].scale;
  }
  Vec2F world(Vec2F p)const{
    return base+local(turn(p-rigs[costume].root,angle));
  }
  void update(int level,int facing,int x,const Walk &walk,float hit,int value,std::array<float,4>&rim){
    costume=level==5?1:level-1;
    dir=facing;
    const auto &r=rigs[costume];
    const float lean=walk.lean*dir*(robot()?2:6)*pi/180;
    const float t=.55f-hit;
    flinch=value<0?std::max(0.f,1-t/.36f):0;
    const float impact=hit>0?sinf(std::min(1.f,t/.45f)*2*pi)*expf(-4*t):0;
    sink=(robot()?0:-8)-12*walk.bounce+22*walk.load+impact*(value>0?25:40);
    base=Vec2F(x,631)+local(Vec2F(flinch*13*sinf(65*t),sink+r.root.y-r.floor));
    angle=lean+(robot()?.012f:.022f)*walk.wave-flinch*.06f;
    hair=robot()?.31f*impact+.08f*walk.wave:.115f*walk.wave+.17f*impact;
    arm=robot()?hair:.028f*walk.wave+.13f*impact+.06f*flinch-lean;
    if(r.half){
      Vec2F c=world(r.arm+turn(r.opening-r.arm,arm));
      rim={c.x,c.y,r.half*r.scale*fabsf(cosf(angle+arm)),dir*tanf(angle+arm)};
    }
  }
  void piece(Sprite s, Vec2F pivot, Vec2F pos,float a,float stretch=1,bool shade=false)const{
    const float scale=rigs[costume].scale;
    s.SetPivot(Vec2Si32(int(pivot.x),int(pivot.y)));
    s.Draw(pos.x,pos.y,dir*scale*s.Width(),stretch*scale*s.Height(),dir*a,screen,
      shade?kDrawBlendingModeColorize:kDrawBlendingModeAlphaBlend,kFilterBilinear,
      shade?Rgba(200,200,200):Rgba(255,255,255));
  }
  void leg(int x,const Walk::Foot &foot,bool back)const{
    const auto &r=rigs[costume];
    const Vec2F origin(x,631);
    Vec2F ankle(dir*(foot.x-x)/r.scale,-foot.lift/r.scale-(robot()?68:58));
    Vec2F hip((back?1:-1)*(robot()?81:32),r.root.y-r.floor+sink-(robot()?27:0));
    Vec2F d=ankle-hip;
    float len=std::max(.01f,hypotf(d.x,d.y)),radius=robot()?95:105;
    float bend=sqrtf(std::max(0.f,radius*radius-len*len*.25f));
    Vec2F knee=hip+d*.5f+Vec2F(d.y,-d.x)*(bend/len*(robot()&&!back?-1:1));
    auto segment=[&](Vec2F p, Vec2F q,int lower){
      Vec2F delta=q-p;
      piece(legs[robot()][lower],Vec2F(55,40),origin+local(p),atan2f(-delta.x,delta.y),
            hypotf(delta.x,delta.y)/105,back);
    };
    segment(hip,knee,0);segment(knee,ankle,1);
    piece(knees[robot()?2:costume==2],Vec2F(50,50),origin+local(knee),0,1,back);
    const float shin=atan2f(knee.x-ankle.x,ankle.y-knee.y);
    const float pitch=robot()?foot.pitch:std::clamp(foot.lift/18,0.f,1.f)*std::clamp((shin+foot.pitch)*.5f,-.16f,.65f);
    piece(feet[robot()],Vec2F(80,35),origin+local(ankle),pitch,1,back);
  }
  void drawAt(int x,const Walk &walk)const{
    const auto &r=rigs[costume];
    leg(x,walk.feet[0],true);leg(x,walk.feet[1],false);
    auto &layers=body[costume];
    auto first=[&]{piece(layers[1],r.hair,world(r.hair),angle+hair);};
    if(!robot())first();
    piece(layers[0],r.root,base,angle);
    if(robot())first();
    piece(layers[2],r.arm,world(r.arm),angle+arm);
    if(flinch>.32f)piece(eyes[costume],Vec2F(40,35),world(r.eyes),angle);
  }
};
