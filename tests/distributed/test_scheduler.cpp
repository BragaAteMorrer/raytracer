#include "scheduler/scheduler.h"
#include <stdexcept>
#include <iostream>
using namespace distributed;
void require(bool ok){if(!ok) throw std::runtime_error("scheduler regression");}
int main() {
    Scheduler s(3,2,Clock::now(),2);
    const auto a=s.join("g","a"),b=s.join("g","b");
    const auto first=s.assign(a);
    require(first&&first->tile.width==2&&first->tile.height==2);
    s.sent(a,first->index);s.leave(a,"timeout");
    const auto retry=s.assign(b);
    require(retry&&retry->id==first->id);
    s.sent(b,retry->index);
    s.result(b,retry->index,Bytes(12,127));
    const auto edge=s.assign(b);
    require(edge&&edge->tile.width==1);
    s.sent(b,edge->index);s.result(b,edge->index,Bytes(6,63));s.leave(b,"done");
    require(s.complete());
    const auto image=s.image();
    require(image==Bytes{127,127,127,127,127,127,63,63,63,127,127,127,127,127,127,63,63,63});
    const auto r=s.report();
    require(r["status"]=="partial");
    require(r["totals"]["lost"]==1&&r["totals"]["kept"]==2&&r["totals"]["attempts"]==3);
    require(r["tasks"][0]["attempts"][0]["action"]=="reassigned");
    std::cout<<"Tile prioritization, edge assembly and recovered-run report OK\n";
}
