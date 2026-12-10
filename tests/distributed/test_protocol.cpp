#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <string>

#include "distributed/protocol.h"

namespace {
std::vector<Message> readAll(const std::string& bytes, std::size_t chunk) {
    MessageReader reader;
    std::vector<Message> messages;
    for (std::size_t i = 0; i < bytes.size(); i += chunk) {
        reader.feed(bytes.substr(i, chunk));
        while (auto message = reader.next()) {
            messages.push_back(std::move(*message));
        }
    }
    return messages;
}

Image smallTile() {
    Image tile(3, 2);
    tile.setPixel(0, 0, Colour(1, 0, 0));
    tile.setPixel(1, 0, Colour(0, 1, 0));
    tile.setPixel(2, 0, Colour(0, 0, 1));
    tile.setPixel(0, 1, Colour(0.5, 0.25, 2));    // clamped to 1
    tile.setPixel(1, 1, Colour(-1, 0.1, 0.9));    // clamped to 0
    tile.setPixel(2, 1, Colour(10.0 / 255, 1, 1)); // contains '\n' as a byte
    return tile;
}
}

TEST_CASE("Every message reads back as it was written, however the bytes are cut") {
    const std::string bytes = encode(HelloMessage{"alice-1"}) +
                              encode(JobMessage{7, "demo", 1920, 1080, 64, 128, 64, 32}) +
                              encode(makeResult(7, smallTile())) +
                              encode(FailMessage{8, "unknown scene\nfoo"});

    for (const std::size_t chunk : {std::size_t{1}, std::size_t{5}, bytes.size()}) {
        CAPTURE(chunk);
        const std::vector<Message> messages = readAll(bytes, chunk);
        REQUIRE(messages.size() == 4);

        REQUIRE(std::get<HelloMessage>(messages[0]).name == "alice-1");

        const auto& job = std::get<JobMessage>(messages[1]);
        REQUIRE(job.id == 7);
        REQUIRE(job.scene == "demo");
        REQUIRE(job.imageWidth == 1920);
        REQUIRE(job.imageHeight == 1080);
        REQUIRE(job.x == 64);
        REQUIRE(job.y == 128);
        REQUIRE(job.width == 64);
        REQUIRE(job.height == 32);

        const auto& result = std::get<ResultMessage>(messages[2]);
        REQUIRE(result.id == 7);
        REQUIRE(result.width == 3);
        REQUIRE(result.height == 2);
        REQUIRE(intact(result));
        REQUIRE(result.pixels == toRgb8(smallTile()));

        const auto& fail = std::get<FailMessage>(messages[3]);
        REQUIRE(fail.id == 8);
        REQUIRE(fail.reason == "unknown scene foo");
    }
}

TEST_CASE("Pixels are quantised like the PNG saver and come back as byte / 255") {
    const std::vector<unsigned char> bytes = toRgb8(smallTile());
    REQUIRE(bytes == std::vector<unsigned char>{255, 0, 0, 0, 255, 0, 0, 0, 255,
                                                128, 64, 255, 0, 26, 230, 10, 255, 255});
    const Image back = fromRgb8(bytes, 3, 2);
    REQUIRE(back.pixel(0, 1).r() == 128 / 255.0);
    REQUIRE(toRgb8(back) == bytes);
    REQUIRE_THROWS_AS(fromRgb8(bytes, 2, 2), std::invalid_argument);
    REQUIRE_THROWS_AS(toByte(std::nan("")), std::invalid_argument);
}

TEST_CASE("A damaged result is not intact") {
    ResultMessage result = makeResult(1, smallTile());
    REQUIRE(intact(result));

    ResultMessage flipped = result;
    flipped.pixels[4] ^= 1;
    REQUIRE_FALSE(intact(flipped));

    ResultMessage shortened = result;
    shortened.pixels.pop_back();
    REQUIRE_FALSE(intact(shortened));

    ResultMessage resized = result;
    resized.width = 2;
    REQUIRE_FALSE(intact(resized));
}

TEST_CASE("A result's pixels are awaited until they have all arrived") {
    const std::string bytes = encode(makeResult(3, smallTile()));
    MessageReader reader;
    reader.feed(bytes.substr(0, bytes.size() - 1));
    REQUIRE_FALSE(reader.next().has_value());
    reader.feed(bytes.substr(bytes.size() - 1));
    REQUIRE(std::get<ResultMessage>(*reader.next()).id == 3);
    REQUIRE_FALSE(reader.next().has_value());
}

TEST_CASE("Malformed input is a protocol error") {
    const auto fails = [](const std::string& bytes) {
        MessageReader reader;
        reader.feed(bytes);
        REQUIRE_THROWS_AS(reader.next(), ProtocolError);
    };
    fails("GET / HTTP/1.1\r\n");
    fails("HELLO rt0 bob\n");
    fails("HELLO rt1\n");
    fails("JOB 1 demo 10 10 5 5 6 1\n");   // outside the image
    fails("JOB x demo 10 10 0 0 1 1\n");
    fails("JOB 1 demo 10 10 0 0 1\n");
    fails("RESULT 1 0 1 00000000\n");
    fails("RESULT 1 5000 5000 00000000\n");
    fails("RESULT 1 1 1 zz\n");
    fails(std::string(MessageReader::maxLineLength + 1, 'A'));
}

TEST_CASE("Names that would break a line cannot be sent") {
    REQUIRE_THROWS_AS(encode(HelloMessage{"two words"}), std::invalid_argument);
    REQUIRE_THROWS_AS(encode(HelloMessage{""}), std::invalid_argument);
    REQUIRE_THROWS_AS(encode(JobMessage{1, "a\nb", 1, 1, 0, 0, 1, 1}), std::invalid_argument);
}
