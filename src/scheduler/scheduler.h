#pragma once
#include <chrono>
#include <deque>
#include <map>
#include <mutex>
#include <optional>
#include "distributed/scene.h"

namespace distributed {
using Clock=std::chrono::steady_clock;
struct Assignment { std::size_t index; std::string id; Tile tile; };
class Scheduler {
public:
    Scheduler(int width,int height,Clock::time_point started,int tileSize=64);
    std::string join(const std::string& group,const std::string& login);
    std::optional<Assignment> assign(const std::string& worker);
    void sent(const std::string& worker,std::size_t index);
    void result(const std::string& worker,std::size_t index,const Bytes& pixels);
    void fail(const std::string& worker,std::size_t index);
    void leave(const std::string& worker,const std::string& reason);
    bool complete() const;
    Bytes image() const;
    Json report() const;
    long long elapsed() const;
private:
    struct Attempt {std::string worker;long long sent,ended;std::string outcome;};
    struct Job {Tile tile;std::string id;std::vector<Attempt> attempts;bool kept=false;};
    struct Worker {std::string group,login;long long joined,left=-1;std::string reason;std::size_t kept=0;std::optional<std::size_t> current;};
    void lose(Worker& worker,std::size_t index,const std::string& outcome);
    int _width,_height;
    Clock::time_point _started;
    mutable std::mutex _mutex;
    std::vector<Job> _jobs;
    std::deque<std::size_t> _pending;
    std::map<std::string,Worker> _workers;
    Bytes _image;
    std::size_t _kept=0;
};
}
