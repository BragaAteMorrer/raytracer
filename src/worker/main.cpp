#include "network/tcp.h"
#include "protocol/messages.h"
#include "distributed/scene.h"
#include <future>
#include <iostream>
#include <thread>
#include <stdexcept>
using namespace distributed;
using namespace std::chrono_literals;
namespace {
Json waitMessage(network::Connection& conn) {
    for(;;) if(auto j=conn.receive(1s)) return *j;
}
void checkError(const Json& j) {
    if(protocol::type(j)=="error") throw std::runtime_error(protocol::string(j,"reason"));
}
void serve(network::Connection& conn,const std::string& group,const std::string& login) {
    conn.send(Json{{"type","hello"},{"version",1},{"group",group},{"login",login}});
    auto welcome=waitMessage(conn);checkError(welcome);
    if(protocol::type(welcome)!="welcome") throw std::runtime_error("expected welcome");
    protocol::string(welcome,"id");
    const auto message=waitMessage(conn);checkError(message);
    if(protocol::type(message)=="done") return;
    if(protocol::type(message)!="scene") throw std::runtime_error("expected scene");
    const auto scene=loadScene(message.at("scene"),protocol::sceneAssets(message));
    for(;;) {
        conn.send(Json{{"type","ready"}});
        auto response=conn.receive(1s);
        if(!response) continue;
        checkError(*response);
        const auto type=protocol::type(*response);
        if(type=="done") return;
        if(type=="idle"){std::this_thread::sleep_for(200ms);continue;}
        if(type!="task") throw std::runtime_error("expected task/idle/done");
        const auto id=protocol::string(*response,"id");
        Tile tile{0,0,0,0};
        try {
            tile=protocol::tile(*response);
        } catch(const std::exception& e) {
            conn.send(Json{{"type","task-error"},{"id",id},{"reason",e.what()}});continue;
        }
        auto future=std::async(std::launch::async,[&scene,tile]{return renderTile(scene,tile);});
        while(future.wait_for(0ms)!=std::future_status::ready) {
            if(auto unexpected=conn.receive(50ms)) {
                checkError(*unexpected);
                const auto next=protocol::type(*unexpected);
                if(next=="done") return;
                if(next=="task") conn.send(Json{{"type","task-error"},{"id",protocol::string(*unexpected,"id")},{"reason","busy"}});
                else if(next!="idle") throw std::runtime_error("unexpected message while rendering");
            }
        }
        Bytes pixels;
        try {pixels=future.get();}
        catch(const std::exception& e){conn.send(Json{{"type","task-error"},{"id",id},{"reason",e.what()}});continue;}
        conn.send(Json{{"type","result"},{"id",id},{"width",tile.width},{"height",tile.height},{"pixels",network::base64(pixels)}});
    }
}
}
int main(int argc,char** argv) {
    if(argc!=4||std::string(argv[2]).empty()||std::string(argv[3]).empty()){
        std::cerr<<"usage: worker CONTROLLER GROUP LOGIN\n";return 2;
    }
    for(;;) {
        try {
            network::Connection conn(network::connectTo(argv[1]));
            serve(conn,argv[2],argv[3]);
        } catch(const std::exception& e){std::cerr<<"worker: "<<e.what()<<std::endl;}
        std::this_thread::sleep_for(1s);
    }
}
