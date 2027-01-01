#pragma once
Sprite body[4][3],eyes[4],legs[2][2],feet[2],knees[3];
Sprite title,headline,menu,guides[5],startButton[2][2],midnight,briefing,hud,pauseCard;
Sprite endRoom,ends[2],digits[6],recordText,speaker[2],lines[2],labels[2];

Sprite texture(std::string name){
  Sprite source;
  source.Load("data/"+name+".png");
  int width=source.Width(),height=source.Height();
  Check(width>0 && height>0,"Invalid texture: ",name.c_str());
  // The rotated bilinear sampler reads the neighbouring texels at the
  // texture boundary. Keep an empty gutter on all four sides.
  Sprite sprite,storage;
  storage.Create(width+4,height+4);
  storage.Clear();
  sprite.Reference(storage,2,2,width,height);
  for(int y=0;y<height;y++)
    memcpy(sprite.RgbaData()+y*sprite.StridePixels(),
           source.RgbaData()+(height-1-y)*source.StridePixels(),width*sizeof(Rgba));
  return sprite;
}
void loadArt(){
  using std::to_string;
  art[0]=texture("room");art[19]=texture("winter");
  art[18]=texture("shadow");
  for(int i=0;i<16;i++)art[i+(i<8?1:2)]=texture("cat"+to_string(i));
  for(int i=0;i<50;i++)art[20+i]=texture("item"+to_string(i));
  briefing=texture("briefing");title=texture("title");midnight=texture("midnight");endRoom=texture("end");
  menu=texture("menu");headline=texture("headline");hud=texture("hud");
  pauseCard=texture("pause");recordText=texture("record");
  for(int i=0;i<6;i++){
    auto s=to_string(i);
    digits[i]=texture("digits"+s);
    if(i<5)guides[i]=texture("guide"+to_string(i+1));
    if(i<4){
      eyes[i]=texture("eyes"+s);
      for(int j=0;j<3;j++)body[i][j]=texture("rig"+s+"-"+to_string(j));
    }
    if(i<3)knees[i]=texture("knee"+s);
    if(i<2){
      feet[i]=texture("foot"+s);ends[i]=texture("end"+s);
      speaker[i]=texture("sound"+s);labels[i]=texture("score"+s);
      lines[i]=texture(i?"line113":"line69");
      for(int j=0;j<2;j++){
        legs[i][j]=texture("leg"+s+"-"+to_string(j));
        startButton[i][j]=texture(std::string(i?"start228-":"start292-")+to_string(j));
      }
    }
  }
}
