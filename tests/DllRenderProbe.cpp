// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/IMusicBackend.hpp"
#include <fstream>
#include <iostream>
int wmain(int argc,wchar_t**argv){try{if(argc!=3)return 2;auto input=std::filesystem::path(argv[1]);auto backend=ngmv::makeBackend(ngmv::readMusicFile(input),input);backend->selectTrack(0);std::ofstream file(std::filesystem::path(argv[2]),std::ios::binary);if(!file)return 3;ngmv::AudioBlock block;for(int i=0;i<96;i++){backend->render(1000,block);if(block.mix.size()!=1000)return 4;file.write(reinterpret_cast<const char*>(block.mix.data()),block.mix.size()*sizeof(ngmv::Stereo));}if(!file)return 5;std::cout<<"channels="<<backend->channels().size()<<" frames=96000\n";return 0;}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
