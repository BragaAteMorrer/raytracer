#include "distributed/protocol.h"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <sstream>
#include <vector>

namespace {

template <class... Handlers>
struct Overloaded : Handlers... {
    using Handlers::operator()...;
};

std::vector<std::string_view> split(std::string_view line) {
    std::vector<std::string_view> fields;
    std::size_t start = 0;
    while (start <= line.size()) {
        const std::size_t end = std::min(line.find(' ', start), line.size());
        fields.push_back(line.substr(start, end - start));
        start = end + 1;
    }
    return fields;
}

template <class Number>
Number parse(std::string_view field, int base, const char* what) {
    Number value{};
    const auto [end, error] =
        std::from_chars(field.data(), field.data() + field.size(), value, base);
    if (field.empty() || error != std::errc() || end != field.data() + field.size()) {
        throw ProtocolError(std::string(what) + ": '" + std::string(field) + "'");
    }
    return value;
}

int number(std::string_view field) { return parse<int>(field, 10, "Not a number"); }

std::uint32_t hexNumber(std::string_view field) {
    return parse<std::uint32_t>(field, 16, "Not a hexadecimal checksum");
}

// A single token: no spaces, no line breaks, not empty.
const std::string& word(const std::string& text, const char* what) {
    if (text.empty() || text.find_first_of(" \r\n") != std::string::npos) {
        throw std::invalid_argument(std::string(what) + " must be one word");
    }
    return text;
}

void expectFields(const std::vector<std::string_view>& fields, std::size_t count) {
    if (fields.size() != count) {
        throw ProtocolError("Wrong number of fields in " + std::string(fields.front()));
    }
}

HelloMessage decodeHello(const std::vector<std::string_view>& fields) {
    expectFields(fields, 3);
    if (fields[1] != protocolVersion) {
        throw ProtocolError("Unsupported protocol version " + std::string(fields[1]));
    }
    if (fields[2].empty()) {
        throw ProtocolError("A worker needs a name");
    }
    return HelloMessage{std::string(fields[2])};
}

JobMessage decodeJob(const std::vector<std::string_view>& fields) {
    expectFields(fields, 9);
    JobMessage job{number(fields[1]), std::string(fields[2]), number(fields[3]),
                   number(fields[4]),  number(fields[5]),      number(fields[6]),
                   number(fields[7]),  number(fields[8])};
    if (job.scene.empty() || job.imageWidth < 1 || job.imageHeight < 1 || job.x < 0 ||
        job.y < 0 || job.width < 1 || job.height < 1 || job.x + job.width > job.imageWidth ||
        job.y + job.height > job.imageHeight) {
        throw ProtocolError("A job must be a non-empty part of its image");
    }
    return job;
}

ResultMessage decodeResult(const std::vector<std::string_view>& fields) {
    expectFields(fields, 5);
    ResultMessage result{number(fields[1]), number(fields[2]), number(fields[3]),
                         hexNumber(fields[4]), {}};
    if (result.width < 1 || result.height < 1 ||
        static_cast<long long>(result.width) * result.height > maxTilePixels) {
        throw ProtocolError("A result's size is out of range");
    }
    return result;
}

FailMessage decodeFail(std::string_view line, const std::vector<std::string_view>& fields) {
    if (fields.size() < 2) {
        throw ProtocolError("FAIL needs a job id");
    }
    const std::size_t reasonStart = line.find(' ', line.find(' ') + 1);
    return FailMessage{number(fields[1]), reasonStart == std::string_view::npos
                                              ? std::string()
                                              : std::string(line.substr(reasonStart + 1))};
}

} // namespace

std::string encode(const Message& message) {
    std::ostringstream out;
    std::visit(
        Overloaded{
            [&](const HelloMessage& hello) {
                out << "HELLO " << protocolVersion << ' ' << word(hello.name, "A worker's name")
                    << '\n';
            },
            [&](const JobMessage& job) {
                out << "JOB " << job.id << ' ' << word(job.scene, "A scene's name") << ' '
                    << job.imageWidth << ' ' << job.imageHeight << ' ' << job.x << ' ' << job.y
                    << ' ' << job.width << ' ' << job.height << '\n';
            },
            [&](const ResultMessage& result) {
                char hex[9];
                std::snprintf(hex, sizeof hex, "%08x", static_cast<unsigned>(result.checksum));
                out << "RESULT " << result.id << ' ' << result.width << ' ' << result.height
                    << ' ' << hex << '\n';
                out.write(reinterpret_cast<const char*>(result.pixels.data()),
                          static_cast<std::streamsize>(result.pixels.size()));
            },
            [&](const FailMessage& fail) {
                std::string reason = fail.reason;
                std::replace(reason.begin(), reason.end(), '\n', ' ');
                std::replace(reason.begin(), reason.end(), '\r', ' ');
                out << "FAIL " << fail.id << ' ' << reason << '\n';
            },
        },
        message);
    return out.str();
}

Message decodeLine(std::string_view line) {
    const std::vector<std::string_view> fields = split(line);
    const std::string_view kind = fields.front();
    if (kind == "HELLO") {
        return decodeHello(fields);
    }
    if (kind == "JOB") {
        return decodeJob(fields);
    }
    if (kind == "RESULT") {
        return decodeResult(fields);
    }
    if (kind == "FAIL") {
        return decodeFail(line, fields);
    }
    throw ProtocolError("Unknown message '" + std::string(kind.substr(0, 32)) + "'");
}
