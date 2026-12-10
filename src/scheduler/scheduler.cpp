#include "scheduler/scheduler.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace distributed {
namespace {
std::string id(const char* prefix,std::size_t n) {
    std::ostringstream s;s<<prefix<<std::setw(4)<<std::setfill('0')<<n;return s.str();
}
std::size_t bytes(int width,int height) {
    if(width<1||height<1||static_cast<std::size_t>(width)>std::numeric_limits<std::size_t>::max()/height/3)
        throw std::invalid_argument("image dimensions exceed address space");
    return static_cast<std::size_t>(width)*height*3;
}
}
Scheduler::Scheduler(int w,int h,Clock::time_point started,int size)
    :_width(w),_height(h),_started(started),_image(bytes(w,h),0) {
    if(size<1||size>64) throw std::invalid_argument("tile size must be in 1..64");
    for(int y=0;y<h;) {
        const int th=std::min(size,h-y);
        for(int x=0;x<w;) {
            const int tw=std::min(size,w-x);
            _pending.push_back(_jobs.size());
            _jobs.push_back(Job{{x,y,tw,th},id("t-",_jobs.size()+1),{},false});
            x+=tw;
        }
        y+=th;
    }
}
long long Scheduler::elapsed() const {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-_started).count();
}
std::string Scheduler::join(const std::string& group,const std::string& login) {
    std::scoped_lock lock(_mutex);
    const auto name=id("w-",_workers.size()+1);
    _workers.emplace(name,Worker{group,login,elapsed(),-1,"",0,{}});
    std::cout<<"join "<<name<<" "<<group<<" "<<login<<std::endl;
    return name;
}
std::optional<Assignment> Scheduler::assign(const std::string& worker) {
    std::scoped_lock lock(_mutex);
    auto& w=_workers.at(worker);
    if(w.current || w.left>=0) throw std::logic_error("worker already busy or gone");
    if(_pending.empty()) return {};
    const auto index=_pending.front();_pending.pop_front();
    auto& job=_jobs[index];
    w.current=index;
    job.attempts.push_back({worker,elapsed(),-1,""});
    return Assignment{index,job.id,job.tile};
}
void Scheduler::sent(const std::string& worker,std::size_t index) {
    std::scoped_lock lock(_mutex);
    if(_workers.at(worker).current!=index) throw std::logic_error("unexpected sent tile");
    _jobs.at(index).attempts.back().sent=elapsed();
}
void Scheduler::result(const std::string& worker,std::size_t index,const Bytes& pixels) {
    std::scoped_lock lock(_mutex);
    auto& w=_workers.at(worker);
    auto& job=_jobs.at(index);
    if(w.current!=index || job.attempts.back().worker!=worker)
        throw std::logic_error("result not assigned to worker");
    const auto& t=job.tile;
    if(pixels.size()!=bytes(t.width,t.height)) throw std::invalid_argument("wrong result byte count");
    auto& a=job.attempts.back();
    a.ended=elapsed();
    if(job.kept) a.outcome="ignored_late";
    else {
        for(int y=0;y<t.height;++y) {
            const auto from=static_cast<std::size_t>(y)*t.width*3;
            const auto to=(static_cast<std::size_t>(t.y+y)*_width+t.x)*3;
            std::copy_n(pixels.begin()+from,static_cast<std::size_t>(t.width)*3,_image.begin()+to);
        }
        job.kept=true;a.outcome="kept";++_kept;++w.kept;
        std::cout<<"progress "<<_kept<<"/"<<_jobs.size()<<std::endl;
    }
    w.current.reset();
}
void Scheduler::lose(Worker& w,std::size_t index,const std::string& outcome) {
    if(w.current!=index) return;
    auto& job=_jobs.at(index);
    auto& a=job.attempts.back();a.ended=elapsed();a.outcome=outcome;
    if(!job.kept) _pending.push_front(index);
    w.current.reset();
}
void Scheduler::fail(const std::string& worker,std::size_t index) {
    std::scoped_lock lock(_mutex);lose(_workers.at(worker),index,"failed");
}
void Scheduler::leave(const std::string& worker,const std::string& reason) {
    std::scoped_lock lock(_mutex);
    auto& w=_workers.at(worker);
    if(w.left>=0) return;
    if(w.current) lose(w,*w.current,"lost");
    w.left=elapsed();w.reason=reason;
    std::cout<<"left "<<worker<<" "<<reason<<std::endl;
}
bool Scheduler::complete() const {
    std::scoped_lock lock(_mutex);return _kept==_jobs.size();
}
Bytes Scheduler::image() const {
    std::scoped_lock lock(_mutex);return _image;
}
Json Scheduler::report() const {
    std::scoped_lock lock(_mutex);
    Json workers=Json::array(),tasks=Json::array();
    Json totals={{"workers",_workers.size()},{"tasks",_jobs.size()},{"attempts",0},{"kept",0},{"lost",0},{"ignored_late",0},{"failed",0}};
    for(const auto& [id,w]:_workers)
        workers.push_back({{"id",id},{"group",w.group},{"login",w.login},{"joined_ms",w.joined},
          {"left_ms",w.left},{"left_reason",w.reason},{"kept_count",w.kept}});
    for(const auto& job:_jobs) {
        Json attempts=Json::array();
        for(size_t i=0;i<job.attempts.size();++i) {
            const auto& a=job.attempts[i];
            const auto outcome=a.outcome.empty()?"lost":a.outcome;
            const auto action=outcome=="kept"?"used":outcome=="ignored_late"?"ignored":
                i+1<job.attempts.size()?"reassigned":"aborted";
            attempts.push_back({{"worker_id",a.worker},{"sent_ms",a.sent},{"ended_ms",std::max(a.sent,a.ended)},{"outcome",outcome},{"action",action}});
            totals["attempts"]=totals["attempts"].get<size_t>()+1;
            totals[outcome]=totals[outcome].get<size_t>()+1;
        }
        tasks.push_back({{"id",job.id},{"x",job.tile.x},{"y",job.tile.y},{"width",job.tile.width},{"height",job.tile.height},{"attempts",attempts}});
    }
    const std::string status=_kept!=_jobs.size()?"failed":
        totals["attempts"]==totals["kept"]?"success":"partial";
    return {{"status",status},{"workers",workers},{"tasks",tasks},{"totals",totals}};
}
}
