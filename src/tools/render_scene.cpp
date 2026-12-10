#include "distributed/scene.h"
#include <iostream>
using namespace distributed;
int main(int argc,char** argv){
    if(argc!=3){std::cerr<<"usage: rfc_render SCENE OUTPUT.png\n";return 2;}
    try{
        const auto bundle=readBundle(argv[1]);
        const auto scene=loadScene(bundle.scene,bundle.assets);
        const auto image=renderTile(scene,{0,0,scene.width,scene.height});
        writeRgbPng(argv[2],image,scene.width,scene.height);
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
