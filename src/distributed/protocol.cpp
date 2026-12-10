#include "distributed/protocol.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace {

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

int number(std::string_view field) {
    int value = 0;
    const auto [end, error] = std::from_chars(field.data(), field.data() + field.size(), value);
    if (field.empty() || error != std::errc() || end != field.data() + field.size()) {
        throw ProtocolError("Not a number: '" + std::string(field) + "'");
    }
    return value;
}

std::uint32_t hexNumber(std::string_view field) {
    std::uint32_t value = 0;
    const auto [end, error] =
        std::from_chars(field.data(), field.data() + field.size(), value, 16);
    if (field.empty() || error != std::errc() || end != field.data() + field.size()) {
        throw ProtocolError("Not a hexadecimal checksum: '" + std::string(field) + "'");
    }
    return value;
}

// A single token: no spaces, no line breaks, not empty.
std::string word(std::string_view text, std::string_view what) {
    if (text.empty() || text.find_first_of(" \r\n") != std::string_view::npos) {
        throw std::invalid_argument(std::string(what) + " must be one word");
    }
    return std::string(text);
}

void expectFields(const std::vector<std::string_view>& fields, std::size_t count) {
    if (fields.size() != count) {
        throw ProtocolError("Wrong number of fields in " + std::string(fields.front()));
    }
}

Message parseLine(std::string_view line) {
    const std::vector<std::string_view> fields = split(line);
    const std::string_view kind = fields.front();
    if (kind == "HELLO") {
        expectFields(fields, 3);
        if (fields[1] != protocolVersion) {
            throw ProtocolError("Unsupported protocol version " + std::string(fields[1]));
        }
        if (fields[2].empty()) {
            throw ProtocolError("A worker needs a name");
        }
        return HelloMessage{std::string(fields[2])};
    }
    if (kind == "JOB") {
        expectFields(fields, 9);
        JobMessage job{number(fields[1]), std::string(fields[2]), number(fields[3]),
                       number(fields[4]),  number(fields[5]),      number(fields[6]),
                       number(fields[7]),  number(fields[8])};
        if (job.scene.empty() || job.imageWidth < 1 || job.imageHeight < 1 || job.x < 0 ||
            job.y < 0 || job.width < 1 || job.height < 1 ||
            job.x + job.width > job.imageWidth || job.y + job.height > job.imageHeight) {
            throw ProtocolError("A job must be a non-empty part of its image");
        }
        return job;
    }
    if (kind == "RESULT") {
        expectFields(fields, 5);
        ResultMessage result{number(fields[1]), number(fields[2]), number(fields[3]),
                             hexNumber(fields[4]), {}};
        if (result.width < 1 || result.height < 1 ||
            static_cast<long long>(result.width) * result.height > MessageReader::maxTilePixels) {
            throw ProtocolError("A result's size is out of range");
        }
        return result;
    }
    if (kind == "FAIL") {
        if (fields.size() < 2) {
            throw ProtocolError("FAIL needs a job id");
        }
        const int id = number(fields[1]);
        const std::size_t reasonStart = line.find(' ', line.find(' ') + 1);
        return FailMessage{id, reasonStart == std::string_view::npos
                                   ? std::string()
                                   : std::string(line.substr(reasonStart + 1))};
    }
    throw ProtocolError("Unknown message '" + std::string(kind.substr(0, 32)) + "'");
}

} // namespace

std::string encode(const Message& message) {
    std::ostringstream out;
    if (const auto* hello = std::get_if<HelloMessage>(&message)) {
        out << "HELLO " << protocolVersion << ' ' << word(hello->name, "A worker's name") << '\n';
    } else if (const auto* job = std::get_if<JobMessage>(&message)) {
        out << "JOB " << job->id << ' ' << word(job->scene, "A scene's name") << ' '
            << job->imageWidth << ' ' << job->imageHeight << ' ' << job->x << ' ' << job->y
            << ' ' << job->width << ' ' << job->height << '\n';
    } else if (const auto* result = std::get_if<ResultMessage>(&message)) {
        char hex[9];
        std::snprintf(hex, sizeof hex, "%08x", static_cast<unsigned>(result->checksum));
        out << "RESULT " << result->id << ' ' << result->width << ' ' << result->height << ' '
            << hex << '\n';
        out.write(reinterpret_cast<const char*>(result->pixels.data()),
                  static_cast<std::streamsize>(result->pixels.size()));
    } else {
        const auto& fail = std::get<FailMessage>(message);
        std::string reason = fail.reason;
        std::replace(reason.begin(), reason.end(), '\n', ' ');
        std::replace(reason.begin(), reason.end(), '\r', ' ');
        out << "FAIL " << fail.id << ' ' << reason << '\n';
    }
    return out.str();
}

std::uint32_t checksum(const std::vector<unsigned char>& bytes) {
    std::uint32_t hash = 2166136261u;
    for (const unsigned char byte : bytes) {
        hash = (hash ^ byte) * 16777619u;
    }
    return hash;
}

ResultMessage makeResult(int id, const Image& tile) {
    std::vector<unsigned char> pixels = toRgb8(tile);
    const std::uint32_t sum = checksum(pixels);
    return ResultMessage{id, tile.width(), tile.height(), sum, std::move(pixels)};
}

bool intact(const ResultMessage& result) {
    return result.width > 0 && result.height > 0 &&
           result.pixels.size() == static_cast<std::size_t>(result.width) * result.height * 3 &&
           checksum(result.pixels) == result.checksum;
}

unsigned char toByte(double channel) {
    if (!std::isfinite(channel)) {
        throw std::invalid_argument("Non-finite RGB channel");
    }
    return static_cast<unsigned char>(std::lround(255 * std::clamp(channel, 0.0, 1.0)));
}

std::vector<unsigned char> toRgb8(const Image& image) {
    std::vector<unsigned char> bytes;
    bytes.reserve(static_cast<std::size_t>(image.width()) * image.height() * 3);
    for (int row = 0; row < image.height(); ++row) {
        for (int column = 0; column < image.width(); ++column) {
            const Colour colour = image.pixel(column, row);
            bytes.push_back(toByte(colour.r()));
            bytes.push_back(toByte(colour.g()));
            bytes.push_back(toByte(colour.b()));
        }
    }
    return bytes;
}

Image fromRgb8(const std::vector<unsigned char>& pixels, int width, int height) {
    if (width < 1 || height < 1 ||
        pixels.size() != static_cast<std::size_t>(width) * height * 3) {
        throw std::invalid_argument("The pixels do not fill the image");
    }
    Image image(width, height);
    std::size_t i = 0;
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column, i += 3) {
            image.setPixel(column, row,
                           Colour(pixels[i] / 255.0, pixels[i + 1] / 255.0, pixels[i + 2] / 255.0));
        }
    }
    return image;
}

void MessageReader::feed(const char* data, std::size_t size) {
    // Drop what has been consumed before growing the buffer.
    if (_start > 0) {
        _buffer.erase(0, _start);
        _start = 0;
    }
    _buffer.append(data, size);
}

std::optional<Message> MessageReader::next() {
    if (_pendingResult) {
        const std::size_t needed =
            static_cast<std::size_t>(_pendingResult->width) * _pendingResult->height * 3;
        if (_buffer.size() - _start < needed) {
            return std::nullopt;
        }
        _pendingResult->pixels.assign(_buffer.begin() + static_cast<std::ptrdiff_t>(_start),
                                      _buffer.begin() + static_cast<std::ptrdiff_t>(_start + needed));
        _start += needed;
        Message message = std::move(*_pendingResult);
        _pendingResult.reset();
        return message;
    }
    const std::size_t end = _buffer.find('\n', _start);
    if (end == std::string::npos) {
        if (_buffer.size() - _start > maxLineLength) {
            throw ProtocolError("Line too long");
        }
        return std::nullopt;
    }
    if (end - _start > maxLineLength) {
        throw ProtocolError("Line too long");
    }
    std::string_view line(_buffer.data() + _start, end - _start);
    if (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1);
    }
    Message message = parseLine(line);
    _start = end + 1;
    if (auto* result = std::get_if<ResultMessage>(&message)) {
        _pendingResult = std::move(*result);
        return next();
    }
    return message;
}
