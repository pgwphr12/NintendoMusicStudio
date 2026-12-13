#pragma once
#include "ChannelLayout.hpp"
#include <windows.h>
#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

namespace ngmv {
// Presentation only; never passed to a decoder, mixer or channel mute/volume setting.
struct RecordingStyle {
    struct Channel { std::wstring name; int wave=-1,label=-1,pitchColor=-1; };
    std::map<std::string,Channel> channels;
    std::wstring face=L"Segoe UI";
    int fontSize=0,lineWidth=2,columns=0,marginX=0,marginY=16,gapX=32,gapY=8;
    int labelPosition=0,labelX=0,labelY=0,background=-1,laneStyle=2,laneBackground=-1;
    bool bold=true,showNames=true,edgeToEdge=true,pitchColors=false,laneBorders=false;
    bool colorByPitch(const std::string& key)const{const int mode=channel(key).pitchColor;return mode<0?pitchColors:mode==1;}
    void colorModeForAll(int mode){pitchColors=mode==1;for(auto& item:channels)item.second.pitchColor=-1;}
    static std::filesystem::path path(std::filesystem::path settings){settings+=L".recording";return settings;}
    const Channel& channel(const std::string& key)const{static const Channel empty;auto i=channels.find(key);return i==channels.end()?empty:i->second;}
    ChannelCell cell(size_t index,size_t count)const{
        size_t cols=columns?size_t(columns):count>48?4:count>32?3:count>8?2:1;
        cols=std::max(size_t(1),std::min(cols,std::max(size_t(1),count)));
        const size_t rows=std::max(size_t(1),(count+cols-1)/cols);
        const int stepX=(1920-2*marginX+(cols>1?gapX:0))/int(cols),stepY=(1080-2*marginY)/int(rows);
        return {marginX+int(index/rows)*stepX,marginY+int(index%rows)*stepY,
                std::max(8,stepX-(cols>1?gapX:0)),std::max(8,stepY),cols>1,stepY<70};
    }
    static std::string encode(const std::wstring& value){
        static const char hex[]="0123456789abcdef";std::string out;
        for(wchar_t c:value)for(int shift:{12,8,4,0})out+=hex[(unsigned(c)>>shift)&15];return out;
    }
    static std::wstring decode(const std::string& value,size_t limit){
        if(value.size()%4||value.size()>limit*4)return {};
        std::wstring out;for(size_t i=0;i<value.size();i+=4){unsigned n=0;auto r=std::from_chars(value.data()+i,value.data()+i+4,n,16);if(r.ec!=std::errc{}||r.ptr!=value.data()+i+4||n<32||n==127)return {};out+=wchar_t(n);}return out;
    }
    void load(const std::filesystem::path& file){
        *this={};std::error_code ec;auto size=std::filesystem::file_size(file,ec);if(ec||size>262144)return;
        std::ifstream in(file);std::string line;size_t count=0;
        while(count++<4096&&std::getline(in,line)){
            if(!line.empty()&&line.back()=='\r')line.pop_back();auto eq=line.find('=');if(eq==std::string::npos||eq>512)continue;
            auto k=line.substr(0,eq),v=line.substr(eq+1);if(k=="font"){auto f=decode(v,31);if(!f.empty())face=f;continue;}
            if(k.rfind("name.",0)==0){auto n=decode(v,96);if(!n.empty()&&channels.size()<256)channels[k.substr(5)].name=n;continue;}
            int value=0;auto parsed=std::from_chars(v.data(),v.data()+v.size(),value);if(parsed.ec!=std::errc{}||parsed.ptr!=v.data()+v.size())continue;
            auto set=[&](const char* name,int& field,int lo,int hi){if(k==name&&value>=lo&&value<=hi)field=value;};
            set("size",fontSize,0,72);set("width",lineWidth,1,8);set("columns",columns,0,4);
            set("marginX",marginX,0,200);set("marginY",marginY,0,200);set("gapX",gapX,0,120);set("gapY",gapY,0,60);
            set("position",labelPosition,0,5);set("labelX",labelX,-200,200);set("labelY",labelY,-200,200);set("background",background,-1,0xffffff);set("laneStyle",laneStyle,0,2);set("laneBackground",laneBackground,-1,0xffffff);
            if(k=="edgeToEdge"&&(value==0||value==1))edgeToEdge=value!=0;
            if(k=="laneBorders"&&(value==0||value==1))laneBorders=value!=0;
            if(k=="pitchColors"&&(value==0||value==1))pitchColors=value!=0;
            if(k.rfind("pitch.",0)==0&&value>=-1&&value<=1&&channels.size()<256)channels[k.substr(6)].pitchColor=value;
            if(k=="bold"&&(value==0||value==1))bold=value!=0;if(k=="names"&&(value==0||value==1))showNames=value!=0;
            if(value>=-1&&value<=0xffffff&&channels.size()<256){if(k.rfind("wave.",0)==0)channels[k.substr(5)].wave=value;if(k.rfind("label.",0)==0)channels[k.substr(6)].label=value;}
        }
    }
    bool save(const std::filesystem::path& file)const{
        std::ostringstream s;s<<"version=1\nfont="<<encode(face)<<"\nsize="<<fontSize<<"\nwidth="<<lineWidth<<"\ncolumns="<<columns<<"\nmarginX="<<marginX<<"\nmarginY="<<marginY<<"\ngapX="<<gapX<<"\ngapY="<<gapY<<"\nposition="<<labelPosition<<"\nlabelX="<<labelX<<"\nlabelY="<<labelY<<"\nbackground="<<background<<"\nlaneStyle="<<laneStyle<<"\nlaneBackground="<<laneBackground<<"\nedgeToEdge="<<edgeToEdge<<"\nbold="<<bold<<"\nnames="<<showNames<<'\n';
        s<<"laneBorders="<<laneBorders<<'\n';
        s<<"pitchColors="<<pitchColors<<'\n';
        for(const auto& entry:channels){const auto& k=entry.first;const auto& v=entry.second;if(!v.name.empty())s<<"name."<<k<<'='<<encode(v.name)<<'\n';if(v.wave>=0)s<<"wave."<<k<<'='<<v.wave<<'\n';if(v.label>=0)s<<"label."<<k<<'='<<v.label<<'\n';if(v.pitchColor>=0)s<<"pitch."<<k<<'='<<v.pitchColor<<'\n';}
        if(s.str().size()>262144)return false;std::error_code ec;std::filesystem::create_directories(file.parent_path(),ec);if(ec)return false;
        auto temp=file;temp+=L".tmp."+std::to_wstring(GetCurrentProcessId());std::ofstream out(temp,std::ios::binary);out<<s.str();out.flush();bool ok=bool(out);out.close();
        if(ok&&MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;std::filesystem::remove(temp,ec);return false;
    }
};
}
