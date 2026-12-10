#include "network/tcp.h"
#include "protocol/messages.h"
#include "report/run_report.h"
#include "scheduler/scheduler.h"
#include <atomic>
#include <algorithm>
#include <csignal>
#include <iostream>
#include <thread>
#include <vector>
#include <memory>
#include <stdexcept>
#include <set>
using namespace distributed;
using namespace std::chrono_literals;
namespace {
std::atomic<bool> stopped{false};
static_assert(std::atomic<bool>::is_always_lock_free);
void stop(int){stopped.store(true);}
void session(network::Socket socket,Scheduler& scheduler,const Json& scene) {
    network::Connection conn(std::move(socket));
    std::string worker;
    std::string reason="disconnect";
    std::optional<Assignment> current;
    std::set<std::string> finished;
    try {
        const auto hello=conn.receive(10s);
        if(!hello) return;
        try {
            if(protocol::type(*hello)!="hello"||protocol::integer(*hello,"version",1)!=1)
                throw std::invalid_argument("invalid hello or unsupported version");
            const auto group=protocol::string(*hello,"group");
            const auto login=protocol::string(*hello,"login");
            worker=scheduler.join(group,login);
        } catch(const std::exception& e) {
            conn.send(Json{{"type","error"},{"reason",e.what()}});return;
        }
        conn.send(Json{{"type","welcome"},{"id",worker}});
        conn.send(scene);
        auto last=Clock::now(); // scene delivery completed; worker can now request work.
        while(!stopped.load()) {
            if(scheduler.complete()) {
                conn.send(Json{{"type","done"}},2s);reason="done";break;
            }
            const auto message=conn.receive(200ms);
            if(!message) {
                if(Clock::now()-last>=15s){reason="timeout";break;}
                continue;
            }
            if(Clock::now()-last>=15s){reason="timeout";break;}
            const auto type=protocol::type(*message);
            if(type=="ready") {
                // Treat retransmitted ready as the outstanding pull request. Never assign twice.
                // It is not proof of progress on a task already in flight.
                if(current) continue;
                last=Clock::now();
                if(scheduler.complete()){conn.send(Json{{"type","done"}});reason="done";break;}
                current=scheduler.assign(worker);
                if(!current){conn.send(Json{{"type","idle"}});continue;}
                const auto& t=current->tile;
                conn.send(Json{{"type","task"},{"id",current->id},{"x",t.x},{"y",t.y},{"width",t.width},{"height",t.height}},5s);
                scheduler.sent(worker,current->index);
            } else if(type=="result"||type=="task-error") {
                const auto id=protocol::string(*message,"id");
                if(finished.contains(id) && (!current||current->id!=id)) continue;
                if(!current||id!=current->id){reason="error";break;}
                if(type=="task-error") {
                    try { protocol::string(*message,"reason"); }
                    catch(const std::exception&) {reason="error";break;}
                    scheduler.fail(worker,current->index);
                    last=Clock::now();
                } else {
                    try {
                        if(protocol::integer(*message,"width",1)!=current->tile.width ||
                           protocol::integer(*message,"height",1)!=current->tile.height)
                            throw std::invalid_argument("result dimensions mismatch");
                        const auto bytes=network::unbase64(protocol::string(*message,"pixels"));
                        scheduler.result(worker,current->index,bytes);
                        last=Clock::now();
                    } catch(const std::exception&) {
                        scheduler.fail(worker,current->index);
                    }
                }
                finished.insert(id);current.reset();
            } else {
                // No unstandardized heartbeat message is sent or accepted.
                reason="error";break;
            }
        }
        if(stopped.load()&&reason!="done") reason="disconnect";
    } catch(const network::ProtocolError& e) {
        reason="error";
        std::cerr<<"protocol: "<<e.what()<<"\n";
    } catch(const std::exception& e) {
        std::cerr<<"connection "<<(worker.empty()?"unidentified":worker)<<": "<<e.what()<<"\n";
    }
    conn.close();
    if(!worker.empty()) scheduler.leave(worker,reason);
}
struct Session {
    std::shared_ptr<std::atomic<bool>> finished;
    std::jthread thread;
};
}
int main(int argc,char** argv) {
    if(argc!=3){std::cerr<<"usage: controller SCENE PORT\n";return 2;}
    std::signal(SIGINT,stop);std::signal(SIGTERM,stop);
    try {
        Bundle bundle;
        int width=0,height=0,port=0;
        Json scene;
        try {
            const std::string portArg=argv[2];size_t parsed=0;
            port=std::stoi(portArg,&parsed);
            if(parsed!=portArg.size()||port<1||port>65535) throw std::invalid_argument("invalid port");
            bundle=readBundle(argv[1]);
            auto validated=loadScene(bundle.scene,bundle.assets);
            width=validated.width;height=validated.height;
            scene=protocol::sceneMessage(bundle);
            network::encodeFrame(scene); // Preflight largest frame before accepting workers.
        } catch(const std::exception& e) {
            std::cout<<"error scene "<<e.what()<<std::endl;return 1;
        }
        auto run=beginRun();
        Scheduler scheduler(width,height,run.start);
        run.loadMs=scheduler.elapsed();
        long long renderMs=0;
        std::vector<Session> sessions;
        try {
            auto listener=network::listenOn(port);
            while(!stopped.load()&&!scheduler.complete()) {
                auto socket=network::acceptOne(listener,100ms);
                if(socket) {
                    auto finished=std::make_shared<std::atomic<bool>>(false);
                    sessions.push_back({finished,std::jthread([s=std::move(*socket),&scheduler,&scene,finished]() mutable {
                        session(std::move(s),scheduler,scene);finished->store(true);
                    })});
                }
                std::erase_if(sessions,[](const Session& s){return s.finished->load();});
            }
            listener.close();
            renderMs=scheduler.elapsed()-run.loadMs;
        } catch(const std::exception& e) {
            stopped.store(true);
            std::cerr<<"controller: "<<e.what()<<std::endl;
            renderMs=scheduler.elapsed()-run.loadMs;
        }
        sessions.clear(); // Join all sessions, including after an accept/listen error.
        const bool saved=finishRun(run,bundle,argv[1],width,height,scheduler,renderMs);
        return saved&&scheduler.complete()?0:1;
    } catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
