#include "visualizer/CorrscopeColor.hpp"
#include "visualizer/Corrscope.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <chrono>
#include <limits>
using namespace ngmv;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char**argv){try{
 if(argc==2){std::ifstream in(argv[1]);double hz;while(in>>hz){auto c=corrscopePitchColor(hz,0xffffff);std::cout<<(c&255)<<','<<((c>>8)&255)<<','<<((c>>16)&255)<<'\n';}return 0;}
 const uint32_t fixed=0x785634;
 for(double hz:{0.,-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})check(corrscopePitchColor(hz,fixed)==fixed,"Invalid pitch changed fixed color");
 check(corrscopePitchColor(440,fixed)==corrscopePitchColor(880,fixed),"Octave does not wrap");
 check(corrscopePitchColor(440,fixed)!=corrscopePitchColor(493.883,fixed),"Different notes have the same color");
 std::vector<float> tone(6000);for(size_t i=0;i<tone.size();++i)tone[i]=float(.2*std::sin(i*2*3.141592653589793*440/48000));
 auto original=tone;
 for(bool render:{false,true}){
  CorrscopeWorker worker;worker.submit({tone,std::vector<float>(6000)},{1024,1024},3,0,render);
  for(int i=0;i<500&&!worker.completed();++i)std::this_thread::sleep_for(std::chrono::milliseconds(2));
  auto f=worker.frame();check(f.frequencies.size()==2,"Worker failed to publish frequencies");
  check(std::abs(f.frequencies[0]-440)<5&&f.frequencies[1]==0,"Tone/silence pitch mismatch");
  check(render?!f.waves[0].empty():f.waves[0].empty(),"Color-only mode computed/changed waveform");
  check(tone==original,"Color analysis modified audio input");
  worker.reset();check(worker.frame().frequencies.empty()&&worker.frame().waves.empty(),"Old track color survives reset");
  worker.submit({tone,tone},{1024,1024},2,0,render);
  for(int i=0;i<500&&!worker.completed();++i)std::this_thread::sleep_for(std::chrono::milliseconds(2));
  f=worker.frame();check(f.frequencies.size()==2&&f.frequencies[0]==0&&f.frequencies[1]>0,"Unselected channel analyzed");
 }
 std::cout<<"PASS Corrscope color wrap/fallback, bounded worker, tone/silence, selection, reset and unmodified input\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
