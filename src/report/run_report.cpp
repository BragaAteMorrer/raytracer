#include "report/run_report.h"
#include <openssl/sha.h>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace distributed {
namespace {
std::string sha256(const std::string& content) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(content.data()),content.size(),hash);
    std::ostringstream text;text<<std::hex<<std::setfill('0');
    for(auto byte:hash) text<<std::setw(2)<<static_cast<unsigned>(byte);
    return text.str();
}
std::string timeString(const std::tm& time,const char* format) {
    std::ostringstream out;out<<std::put_time(&time,format);return out.str();
}
}
RunReport beginRun() {
    const auto start=Clock::now();
    const auto wall=std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm utc{};gmtime_r(&wall,&utc);
    const auto key=timeString(utc,"%Y%m%dT%H%M%SZ");
    const auto started=timeString(utc,"%Y-%m-%dT%H:%M:%SZ");
    std::filesystem::create_directories("runs");
    auto folder=std::filesystem::path("runs")/key;
    for(int i=2;!std::filesystem::create_directory(folder);++i)
        folder=std::filesystem::path("runs")/(key+"-"+std::to_string(i));
    return {folder,started,start,0};
}
bool finishRun(const RunReport& run,const Bundle& bundle,const std::filesystem::path& scenePath,
               int width,int height,const Scheduler& scheduler,long long renderMs) {
    auto report=scheduler.report();
    long long saveMs=0;
    bool saved=true;
    if(scheduler.complete()) {
        const auto start=Clock::now();
        try {
            writeRgbPng(run.folder/"image.png.tmp",scheduler.image(),width,height);
            std::filesystem::rename(run.folder/"image.png.tmp",run.folder/"image.png");
        } catch(const std::exception& e) {
            saved=false;
            report["status"]="failed";
            std::error_code ec;
            std::filesystem::remove(run.folder/"image.png.tmp",ec);
            std::cerr<<"error image "<<e.what()<<std::endl;
        }
        saveMs=std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count();
    }
    Json files=Json::array();
    for(const auto& [name,data]:bundle.assets) files.push_back({{"path",name},{"sha256",sha256(data)}});
    report["schema_version"]="1.0";
    report["started_at"]=run.startedAt;
    report["load_ms"]=run.loadMs;
    report["render_ms"]=renderMs;
    report["save_ms"]=saveMs;
    report["duration_ms"]=run.loadMs+renderMs+saveMs;
    report["scene"]={{"file",scenePath.generic_string()},{"sha256",sha256(bundle.raw)},{"width",width},{"height",height},{"files",files}};
#ifdef NDEBUG
    report["build"]="release";
#else
    report["build"]="debug";
#endif
    const auto tmp=run.folder/"report.json.tmp";
    try {
        std::ofstream out(tmp,std::ios::binary);
        out<<report.dump(2)<<"\n";
        out.close();
        if(!out) throw std::runtime_error("cannot write report");
        std::filesystem::rename(tmp,run.folder/"report.json");
    } catch(const std::exception& e) {
        std::error_code ec;
        std::filesystem::remove(tmp,ec);
        std::cerr<<"error report "<<e.what()<<std::endl;
        // Best effort: preserve the execution record on stdout if disk output fails.
        std::cout<<report.dump()<<std::endl;
        saved=false;
    }
    std::cout<<"summary status="<<report["status"].get<std::string>()
             <<" duration_ms="<<report["duration_ms"]<<" load_ms="<<run.loadMs
             <<" render_ms="<<renderMs<<" save_ms="<<saveMs<<"\n";
    const auto& totals=report["totals"];
    std::cout<<"summary workers="<<totals["workers"]<<" tasks="<<totals["tasks"]
             <<" kept="<<totals["kept"]<<" lost="<<totals["lost"]
             <<" ignored_late="<<totals["ignored_late"]<<" failed="<<totals["failed"]<<"\n"
             <<"summary folder="<<run.folder.generic_string()<<std::endl;
    return saved;
}
}
