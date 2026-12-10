#include "network/tcp.h"
#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <netdb.h>
#include <poll.h>
#include <stdexcept>
#include <sys/socket.h>
#include <unistd.h>
#include <algorithm>
#include <utility>
#include <memory>

namespace network {
namespace {
using Clock=std::chrono::steady_clock;
[[noreturn]] void error(const std::string& message){throw std::runtime_error(message);}
void nonblocking(int fd) {
    const int flags=fcntl(fd,F_GETFL,0);
    if(flags<0 || fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0) error("fcntl failed");
}
bool waitFd(int fd,short events,Clock::time_point deadline) {
    for(;;) {
        const auto remaining=std::chrono::ceil<Milliseconds>(deadline-Clock::now()).count();
        pollfd p{fd,events,0};
        const int timeout=static_cast<int>(std::clamp<long long>(remaining,0,std::numeric_limits<int>::max()));
        const int n=poll(&p,1,timeout);
        if(n>0) {
            if(p.revents&POLLNVAL) error("invalid socket");
            return true;
        }
        if(n==0) return false;
        if(errno!=EINTR) error("poll: "+std::string(strerror(errno)));
        if(Clock::now()>=deadline) return false;
    }
}
std::pair<std::string,std::string> splitAddress(const std::string& address) {
    const auto colon=address.rfind(':');
    if(colon==std::string::npos || colon==0 || colon+1>=address.size()) error("CONTROLLER must be host:port");
    auto host=address.substr(0,colon);auto port=address.substr(colon+1);
    if(host.front()=='[' && host.back()==']') host=host.substr(1,host.size()-2);
    if(port.find_first_not_of("0123456789")!=std::string::npos || std::stoul(port)==0 || std::stoul(port)>65535) error("invalid port");
    return {host,port};
}
constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
int decode(char c) {
    if(c>='A'&&c<='Z') return c-'A';
    if(c>='a'&&c<='z') return c-'a'+26;
    if(c>='0'&&c<='9') return c-'0'+52;
    if(c=='+') return 62;
    if(c=='/') return 63;
    return -1;
}
}
Socket::~Socket(){close();}
Socket::Socket(Socket&& o) noexcept:_fd(std::exchange(o._fd,-1)){}
Socket& Socket::operator=(Socket&& o) noexcept {
    if(this!=&o){close();_fd=std::exchange(o._fd,-1);}return *this;
}
void Socket::close() noexcept {if(_fd>=0){::close(_fd);_fd=-1;}}
Socket connectTo(const std::string& address) {
    const auto [host,port]=splitAddress(address);
    addrinfo hints{};hints.ai_socktype=SOCK_STREAM;hints.ai_family=AF_UNSPEC;
    addrinfo* list=nullptr;
    const int rc=getaddrinfo(host.c_str(),port.c_str(),&hints,&list);
    if(rc) error(gai_strerror(rc));
    std::unique_ptr<addrinfo,decltype(&freeaddrinfo)> guard(list,freeaddrinfo);
    for(auto* a=list;a;a=a->ai_next) {
        Socket s(::socket(a->ai_family,a->ai_socktype,a->ai_protocol));
        if(s.fd()<0) continue;
        nonblocking(s.fd());
        if(::connect(s.fd(),a->ai_addr,a->ai_addrlen)==0) return s;
        if(errno!=EINPROGRESS) continue;
        if(!waitFd(s.fd(),POLLOUT,Clock::now()+Milliseconds(1000))) continue;
        int e=0;socklen_t len=sizeof(e);
        if(getsockopt(s.fd(),SOL_SOCKET,SO_ERROR,&e,&len)==0 && e==0) return s;
    }
    error("unable to connect to controller");
}
Socket listenOn(int port) {
    if(port<1||port>65535) error("invalid listen port");
    Socket s(::socket(AF_INET,SOCK_STREAM,0));
    if(s.fd()<0) error("socket failed");
    int yes=1;setsockopt(s.fd(),SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(static_cast<uint16_t>(port));a.sin_addr.s_addr=htonl(INADDR_ANY);
    if(::bind(s.fd(),reinterpret_cast<sockaddr*>(&a),sizeof(a))<0 || ::listen(s.fd(),128)<0)
        error("listen: "+std::string(strerror(errno)));
    nonblocking(s.fd());return s;
}
std::optional<Socket> acceptOne(const Socket& listener,Milliseconds timeout) {
    if(!waitFd(listener.fd(),POLLIN,Clock::now()+timeout)) return {};
    Socket s(::accept(listener.fd(),nullptr,nullptr));
    if(s.fd()<0) {
        if(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR) return {};
        error("accept failed");
    }
    nonblocking(s.fd());return s;
}
Bytes encodeFrame(const Json& message) {
    if(!message.is_object() || !message.contains("type") || !message.at("type").is_string()) error("protocol message must be typed object");
    const auto data=message.dump();
    if(data.empty()||data.size()>maxFrame) error("message length outside 1..64 MiB");
    const auto n=static_cast<uint32_t>(data.size());
    Bytes bytes{static_cast<unsigned char>(n>>24),static_cast<unsigned char>(n>>16),static_cast<unsigned char>(n>>8),static_cast<unsigned char>(n)};
    bytes.insert(bytes.end(),data.begin(),data.end());
    return bytes;
}
void FrameReader::append(const unsigned char* data,std::size_t size) {
    if(_offset) {_bytes.erase(_bytes.begin(),_bytes.begin()+static_cast<std::ptrdiff_t>(_offset));_offset=0;}
    if(size>maxFrame+4+65536 || _bytes.size()>maxFrame+4+65536-size) throw ProtocolError("frame buffer overflow");
    _bytes.insert(_bytes.end(),data,data+size);
}
std::optional<Json> FrameReader::pop() {
    const auto available=_bytes.size()-_offset;
    if(available<4) return {};
    const auto* p=_bytes.data()+_offset;
    const auto n=(uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|uint32_t(p[3]);
    if(n==0||n>maxFrame) throw ProtocolError("invalid frame length");
    if(available<4+static_cast<std::size_t>(n)) return {};
    const std::string body(reinterpret_cast<const char*>(p+4),n);
    Json j;
    try { j=distributed::parseJson(body); }
    catch(const std::exception& e){throw ProtocolError(e.what());}
    if(!j.is_object()||!j.contains("type")||!j.at("type").is_string()) throw ProtocolError("invalid message object");
    _offset+=4+n;
    if(_offset==_bytes.size()){_bytes.clear();_offset=0;}
    return j;
}
void Connection::send(const Json& message,Milliseconds timeout) {
    const auto bytes=encodeFrame(message);
    const auto deadline=Clock::now()+timeout;
    size_t sent=0;
    while(sent<bytes.size()) {
        if(!waitFd(_socket.fd(),POLLOUT,deadline) || Clock::now()>deadline) error("send timeout");
        const auto n=::send(_socket.fd(),bytes.data()+sent,bytes.size()-sent,MSG_NOSIGNAL);
        if(n>0){sent+=static_cast<size_t>(n);continue;}
        if(n<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK)) continue;
        error("send failed");
    }
}
std::optional<Json> Connection::receive(Milliseconds timeout) {
    if(auto j=_reader.pop()) return j;
    const auto deadline=Clock::now()+timeout;
    unsigned char buffer[16384];
    while(waitFd(_socket.fd(),POLLIN,deadline)) {
        const auto n=::recv(_socket.fd(),buffer,sizeof(buffer),0);
        if(n==0) error("connection closed");
        if(n<0) {
            if(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK) {
                if(Clock::now()>=deadline) return {};
                continue;
            }
            error("receive failed");
        }
        _reader.append(buffer,static_cast<std::size_t>(n));
        if(auto j=_reader.pop()) return j;
        if(Clock::now()>=deadline) return {};
    }
    return {};
}
std::string base64(const Bytes& data) {
    std::string out;out.reserve((data.size()+2)/3*4);
    for(size_t i=0;i<data.size();i+=3) {
        const unsigned a=data[i],b=i+1<data.size()?data[i+1]:0,c=i+2<data.size()?data[i+2]:0;
        out+=alphabet[a>>2];out+=alphabet[((a&3)<<4)|(b>>4)];
        out+=i+1<data.size()?alphabet[((b&15)<<2)|(c>>6)]:'=';
        out+=i+2<data.size()?alphabet[c&63]:'=';
    }
    return out;
}
Bytes unbase64(const std::string& s) {
    if(s.size()%4) error("invalid base64 length");
    Bytes out;out.reserve(s.size()/4*3);
    for(size_t i=0;i<s.size();i+=4) {
        const int a=decode(s[i]),b=decode(s[i+1]),c=s[i+2]=='='?-2:decode(s[i+2]),d=s[i+3]=='='?-2:decode(s[i+3]);
        if(a<0||b<0||c==-1||d==-1||(c==-2&&d!=-2)||((c==-2||d==-2)&&i+4!=s.size())) error("invalid base64");
        if((c==-2&&(b&15))||(d==-2&&c>=0&&(c&3))) error("noncanonical base64 padding");
        out.push_back(static_cast<unsigned char>((a<<2)|(b>>4)));
        if(c>=0) out.push_back(static_cast<unsigned char>((b<<4)|(c>>2)));
        if(d>=0) out.push_back(static_cast<unsigned char>((c<<6)|d));
    }
    return out;
}
}
