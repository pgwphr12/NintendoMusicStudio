// Read-only probe. Only aggregate metrics are written; music samples are not exported.
#include "core/IMusicBackend.hpp"
#include "channels/ChannelHistory.hpp"
#include "visualizer/Envelope.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iomanip>
using namespace ngmv;
static std::string quote(const std::string&s){std::string v="\"";for(char c:s){if(c=='"'||c=='\\')v+='\\';v+=c;}return v+'"';}
struct Stats{size_t frames=0,jumps=0;double motion=0;std::vector<EnvelopePoint> previous;};
int wmain(int argc,wchar_t**argv){try{
 if(argc!=4)return 2;int seconds=std::stoi(argv[3]);if(seconds<1||seconds>120)return 2;
 auto path=std::filesystem::path(argv[1]);auto backend=makeBackend(readMusicFile(path),path);backend->selectTrack(0);
 auto channels=backend->channels();ChannelHistory history;history.reset(channels.size());std::vector<OtherWaveform> scopes(channels.size());std::vector<Stats> stats(channels.size());AudioBlock block;uint64_t hash=1469598103934665603ull;
 for(int frame=0;frame<seconds*60;++frame){backend->render(800,block);for(auto s:block.mix){for(unsigned char c:std::string(reinterpret_cast<const char*>(&s),sizeof(s))){hash^=c;hash*=1099511628211ull;}}
  history.append(block);auto waves=history.snapshot(uint64_t(frame+1)*800,4096);
  for(size_t c=0;c<waves.size();++c){auto points=scopes[c].render(waves[c],256,2048,1./60);auto& st=stats[c];
   if(!st.previous.empty()){
    auto error=[&](int shift){double sum=0;for(int x=40;x<216;x+=2){double d=points[x].center-st.previous[x+shift].center;sum+=d*d;}return sum/88;};
    double delta=error(0),best=delta;for(int shift=-20;shift<=20;++shift)best=std::min(best,error(shift));
    st.motion+=delta;if(delta>.02&&best<delta*.3&&best<.02)++st.jumps;
   }
   st.previous=std::move(points);++st.frames;
  }
 }
 std::ofstream out(std::filesystem::path(argv[2]),std::ios::binary);out<<std::setprecision(10)<<"{\"seconds\":"<<seconds<<",\"mix_hash\":"<<quote(std::to_string(hash))<<",\"channels\":[";
 for(size_t c=0;c<channels.size();++c){if(c)out<<',';out<<"{\"name\":"<<quote(channels[c].name)<<",\"frames\":"<<stats[c].frames<<",\"phase_jump_candidates\":"<<stats[c].jumps<<",\"mean_frame_delta\":"<<stats[c].motion/std::max(size_t(1),stats[c].frames-1)<<'}';}out<<"]}";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
