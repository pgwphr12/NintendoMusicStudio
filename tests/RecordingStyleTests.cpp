#include "ui/RecordingStyle.hpp"
#include <iostream>
#include <stdexcept>
using namespace ngmv;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int wmain(int argc,wchar_t**argv){try{
 if(argc!=2)return 2;auto root=std::filesystem::path(argv[1]);std::filesystem::create_directories(root);
 RecordingStyle defaults;check(!defaults.laneBorders,"Legacy settings must keep borders off");
 check(defaults.marginX==0,"Default outer horizontal margin is not zero");
 for(size_t count:{size_t(1),size_t(8),size_t(9),size_t(32),size_t(64)})for(size_t i=0;i<count;++i){auto a=defaults.cell(i,count);check(a.x>=0&&a.x+a.width<=1920&&a.y>=0&&a.y+a.height<=1080,"Default layout outside canvas");}

 RecordingStyle s;s.laneBorders=true;s.face=L"맑은 고딕";s.fontSize=32;s.bold=false;s.background=RGB(10,30,60);s.laneStyle=1;s.laneBackground=RGB(99,22,11);s.columns=2;s.marginX=20;s.marginY=30;s.gapX=12;s.gapY=10;s.labelPosition=4;s.labelX=-7;s.labelY=9;s.lineWidth=5;s.showNames=false;
 s.channels["channel.a.0"]={L"리드 [A] 🎵",int(RGB(200,30,80)),int(RGB(255,240,100))};s.channels["channel.a.1"]={L"다른 채널",-1,-1};
 auto file=root/L"custom.ini";check(s.save(file),"Save failed");RecordingStyle loaded;loaded.load(file);
 check(loaded.face==s.face&&loaded.channels["channel.a.0"].name==s.channels["channel.a.0"].name,"Unicode did not round trip");
 check(loaded.laneBorders,"Lane border setting lost on restart");
 check(loaded.laneStyle==1&&loaded.laneBackground==s.laneBackground,"Lane style lost");
 check(loaded.background==s.background&&loaded.lineWidth==5&&loaded.fontSize==32&&loaded.labelPosition==4&&!loaded.showNames&&!loaded.bold,"Global style lost");
 check(loaded.channels["channel.a.0"].wave==s.channels["channel.a.0"].wave&&loaded.channel("missing").wave==-1,"Channel colors leaked");
 check(!loaded.colorByPitch("missing"),"Old settings unexpectedly enable pitch colors");
 loaded.channels["channel.a.0"].pitchColor=1;
 check(loaded.colorByPitch("channel.a.0")&&!loaded.colorByPitch("channel.a.1"),"Selected color mode leaked to another channel");
 loaded.colorModeForAll(1);loaded.channels["channel.a.1"].pitchColor=0;
 check(loaded.colorByPitch("missing")&&loaded.colorByPitch("channel.a.0")&&!loaded.colorByPitch("channel.a.1"),"Global mode or fixed-color override failed");
 check(loaded.save(root/L"pitch.ini"),"Pitch settings save failed");RecordingStyle pitch;pitch.load(root/L"pitch.ini");
 check(pitch.pitchColors&&!pitch.colorByPitch("channel.a.1")&&pitch.colorByPitch("missing"),"Pitch mode restart failed");
 check(pitch.channel("channel.a.0").wave==s.channel("channel.a.0").wave&&pitch.channel("channel.a.0").name==s.channel("channel.a.0").name,"Apply all damaged names or fixed colors");
 pitch.colorModeForAll(0);check(!pitch.colorByPitch("channel.a.0")&&!pitch.colorByPitch("missing"),"Disable all left stale overrides");
 for(size_t i=0;i<13;++i){auto c=loaded.cell(i,13);check(c.x>=20&&c.y>=30&&c.x+c.width<=1900&&c.y+c.height<=1050,"Custom layout outside bounds");}
 {std::ofstream out(root/L"bad.ini");out<<"size=9999\nwidth=-2\ncolumns=99\nmarginX=999\nbackground=16777216\nfont=ZZZZ\nname.channel.bad=000a\n";}
 loaded.load(root/L"bad.ini");check(loaded.fontSize==0&&loaded.lineWidth==2&&loaded.columns==0&&loaded.background==-1&&loaded.face==L"Segoe UI"&&loaded.channels.empty(),"Invalid stored values accepted");
 check(RecordingStyle::decode("d83cdfb5",96)==L"🎵","Surrogate pair was lost");
 std::cout<<"PASS default layout, Unicode/emoji/font/color roundtrip, channel isolation, custom bounds and corrupt-input validation\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
