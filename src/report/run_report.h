#pragma once
#include <chrono>
#include <filesystem>
#include <string>
#include "distributed/scene.h"
#include "scheduler/scheduler.h"
namespace distributed {
struct RunReport {
    std::filesystem::path folder;
    std::string startedAt;
    Clock::time_point start;
    long long loadMs=0;
};
RunReport beginRun();
void finishRun(const RunReport& run,const Bundle& bundle,const std::filesystem::path& scenePath,
               int width,int height,const Scheduler& scheduler,long long renderMs);
}
