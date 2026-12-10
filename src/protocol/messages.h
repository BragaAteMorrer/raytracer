#pragma once
#include "network/tcp.h"
#include <limits>
#include <stdexcept>
namespace protocol {
using distributed::Json;
using distributed::Tile;
using distributed::Bundle;
using distributed::Assets;
using distributed::Bytes;
inline std::string string(const Json& j,const std::string& field) {
    const auto& v=j.at(field);
    if(!v.is_string()||v.get_ref<const std::string&>().empty()) throw std::invalid_argument(field+": expected nonempty string");
    return v.get<std::string>();
}
inline int integer(const Json& j,const std::string& field,int minimum=0) {
    const auto& v=j.at(field);
    if(!v.is_number_integer()) throw std::invalid_argument(field+": expected integer");
    const double n=v.get<double>();
    if(n<minimum||n>std::numeric_limits<int>::max()) throw std::invalid_argument(field+": invalid value");
    return static_cast<int>(n);
}
inline std::string type(const Json& j){return string(j,"type");}
inline Tile tile(const Json& j){return {integer(j,"x"),integer(j,"y"),integer(j,"width",1),integer(j,"height",1)};}
inline Json sceneMessage(const Bundle& bundle) {
    Json files=Json::array();
    for(const auto& [path,content]:bundle.assets)
        files.push_back({{"path",path},{"bytes",network::base64(Bytes(content.begin(),content.end()))}});
    return {{"type","scene"},{"scene",bundle.scene},{"files",files}};
}
inline Assets sceneAssets(const Json& j) {
    const auto& files=j.at("files");
    if(!files.is_array()) throw std::invalid_argument("files must be array");
    Assets result;
    for(const auto& file:files) {
        const auto path=string(file,"path");
        const auto bytes=network::unbase64(file.at("bytes").get<std::string>());
        if(!result.emplace(path,std::string(bytes.begin(),bytes.end())).second) throw std::invalid_argument("duplicate asset");
    }
    return result;
}
}
