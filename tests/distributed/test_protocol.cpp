#include "network/tcp.h"
#include <stdexcept>
#include <iostream>
using namespace network;
void require(bool ok){if(!ok) throw std::runtime_error("protocol regression");}
template<class F> void rejects(F f){bool bad=false;try{f();}catch(const std::exception&){bad=true;}require(bad);}
int main(){
    const Json hello={{"type","hello"},{"group","example"},{"login","alice"},{"version",1}};
    const auto bytes=encodeFrame(hello);
    FrameReader r;
    for(size_t i=0;i<bytes.size()-1;++i){r.append(&bytes[i],1);require(!r.pop());}
    r.append(&bytes.back(),1);require(r.pop()==hello);
    r.append(bytes.data(),bytes.size());r.append(bytes.data(),bytes.size());
    require(r.pop()==hello);require(r.pop()==hello);require(!r.pop());
    rejects([]{FrameReader x;unsigned char z[4]={0,0,0,0};x.append(z,4);x.pop();});
    rejects([]{FrameReader x;unsigned char z[4]={4,0,0,1};x.append(z,4);x.pop();});
    rejects([]{encodeFrame(Json{{"hello",1}});});
    const Bytes data{0,1,2,127,254,255,42};
    require(unbase64(base64(data))==data);
    require(base64(Bytes{97,98,99})=="YWJj");
    require(unbase64("YQ==")==Bytes{97});
    rejects([]{unbase64("AB==");});rejects([]{unbase64("a===");});
    std::cout<<"Framing, fragmentation, coalescing, length and base64 OK\n";
}
