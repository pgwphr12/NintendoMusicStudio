#include "visualizer/Envelope.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace ngmv;
static void check(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
static double distance(const std::vector<EnvelopePoint>& a,const std::vector<EnvelopePoint>& b){double sum=0;for(size_t i=0;i<a.size();++i)sum+=std::pow(a[i].center-b[i].center,2);return sum/a.size();}
int main(){try{
 OtherWaveform other;std::vector<EnvelopePoint> previous,oldPrevious;double motion=0,oldMotion=0;float peak=0;
 for(int frame=0;frame<180;++frame){std::vector<float>s(4096);for(size_t i=0;i<s.size();++i)s[i]=float(.7*std::sin((i+frame*.73)*6.283185307179586/97.3));const auto original=s;
  auto points=other.render(s,600,1200,1./60);auto old=legacyEnvelope(s,600,1200);for(auto& p:old)p.center*=.65f/.7f;
  check(s==original,"source audio modified");for(auto p:points){check(std::isfinite(p.center)&&p.minimum<=p.maximum,"invalid envelope");peak=std::max(peak,std::abs(p.center));}
  if(frame>10){motion+=distance(points,previous);oldMotion+=distance(old,oldPrevious);}previous=points;oldPrevious=old;
 }
 std::cout<<"steady_note_motion other="<<motion<<" legacy="<<oldMotion<<" peak="<<peak<<"\n";
 check(motion<oldMotion*.5,"steady note phase jitter not reduced");check(peak>.55f,"waveform collapsed");
 auto silent=other.render(std::vector<float>(4096,0),300,2048,1./60);for(auto p:silent)check(p.center==0&&p.maximum==0&&p.minimum==0,"silence retained old signal");
 for(size_t n:{size_t(0),size_t(1),size_t(8),size_t(4096)}){auto p=other.render(std::vector<float>(n,.2f),256,2048,1./144);check(p.size()==256,"wrong output width");}
 OtherWaveform low,high;std::vector<float>s(4096);for(size_t i=0;i<s.size();++i)s[i]=float(.5*std::sin(i*.11));
 low.render(s,300,1200,1./60);high.render(s,300,1200,1./144);for(auto&v:s)v*=.5f;
 std::vector<EnvelopePoint>a,b;for(int i=0;i<60;++i)a=low.render(s,300,1200,1./60);for(int i=0;i<144;++i)b=high.render(s,300,1200,1./144);
 check(distance(a,b)<.0001,"gain easing depends on monitor refresh");
 {OtherWaveform central;std::vector<float> square(2048);for(size_t i=0;i<square.size();++i)square[i]=(i%64<32)?-.7f:.7f;
  auto points=central.render(square,512,512,1./60);const size_t anchor=512/2-512/32;
  float rise=0;for(size_t i=anchor-2;i<=anchor+3;++i)rise=std::max(rise,points[i+1].center-points[i].center);
  check(rise>.5f,"central legacy rising-edge alignment missing or rounded");
  size_t middle=0;for(size_t i=anchor-4;i<anchor+5;++i)if(std::abs(points[i].center)<.5f)++middle;
  check(middle<=2,"square edges temporally blurred like standard mode");
 }
 std::cout<<"PASS: steady phase, amplitude, silence, bounds, audio immutability, refresh pacing, central legacy alignment and rigid edges\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
