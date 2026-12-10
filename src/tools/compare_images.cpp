#include "lodepng.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
namespace {
struct Picture{unsigned width=0,height=0;std::vector<unsigned char> bytes;};
Picture read(const char* path){
    Picture p;
    const auto rc=lodepng::decode(p.bytes,p.width,p.height,path,LCT_RGB,8);
    if(rc)throw std::runtime_error(std::string(path)+": "+lodepng_error_text(rc));
    return p;
}
using RGB=std::array<unsigned char,3>;
struct Count{size_t expected=0,equal=0;};
double share(size_t count,size_t total){return 100.0*count/total;}
}
int main(int argc,char** argv){
    if(argc<3||argc>4||(argc==4&&std::string(argv[3])!="--exact")){
        std::cerr<<"usage: rfc_compare expected.png actual.png [--exact]\n";return 2;
    }
    try{
        const auto expected=read(argv[1]),actual=read(argv[2]);
        if(expected.width!=actual.width||expected.height!=actual.height){
            std::cout<<"size mismatch "<<expected.width<<"x"<<expected.height<<" "<<actual.width<<"x"<<actual.height<<"\n";return 1;
        }
        const unsigned w=expected.width,h=expected.height;
        std::cout<<"size "<<w<<"x"<<h<<"\n";
        size_t differ=0,mismatch=0;int maxDiff=0;
        std::map<RGB,Count> counts;
        const unsigned nx=(w+31)/32,ny=(h+31)/32;
        std::vector<size_t> cells(static_cast<size_t>(nx)*ny,0);
        for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
            const auto i=(static_cast<size_t>(y)*w+x)*3;
            const RGB c{expected.bytes[i],expected.bytes[i+1],expected.bytes[i+2]};
            auto& count=counts[c];++count.expected;
            int delta=0;
            for(int k=0;k<3;++k)delta=std::max(delta,std::abs(int(expected.bytes[i+k])-int(actual.bytes[i+k])));
            if(delta==0)++count.equal;else ++differ;
            if(delta>1){++mismatch;++cells[(y/32)*nx+x/32];}
            maxDiff=std::max(maxDiff,delta);
        }
        std::vector<std::pair<RGB,Count>> ranked(counts.begin(),counts.end());
        std::sort(ranked.begin(),ranked.end(),[](auto& a,auto& b){return a.second.expected>b.second.expected;});
        for(size_t i=0;i<std::min<size_t>(3,ranked.size());++i){
            const auto& [rgb,c]=ranked[i];
            std::cout<<"colour "<<int(rgb[0])<<","<<int(rgb[1])<<","<<int(rgb[2])
                     <<" expected "<<c.expected<<" equal "<<c.equal<<"\n";
        }
        double worst=0;unsigned wx=0,wy=0;
        for(unsigned y=0;y<ny;++y)for(unsigned x=0;x<nx;++x){
            const auto area=std::min(32u,w-32*x)*std::min(32u,h-32*y);
            const auto p=share(cells[y*nx+x],area);
            if(p>worst){worst=p;wx=x;wy=y;}
        }
        const auto total=static_cast<size_t>(w)*h;
        std::cout<<std::fixed<<std::setprecision(3)
                 <<"differ "<<differ<<" "<<share(differ,total)<<"%\n"
                 <<"mismatch "<<mismatch<<" "<<share(mismatch,total)<<"%\n"
                 <<"max channel difference "<<maxDiff<<"\n"
                 <<"worst cell "<<wx<<","<<wy<<" "<<worst<<"%\n";
        if(argc==4){std::cout<<(differ?"FAIL":"PASS")<<" exact\n";return differ?1:0;}
        std::cout<<"METRICS ONLY: RFC 07 non-exact thresholds are not finalized\n";return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 2;}
}
