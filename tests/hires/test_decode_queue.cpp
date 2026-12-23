#include "hires/HiResDecodeQueue.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <stdexcept>
#include <thread>
#include <vector>

using ssb64::hires::DecodedTexture;
using ssb64::hires::DecodeQueue;
using ssb64::hires::DecodeToken;
using ssb64::hires::HashKey;

extern "C" void port_log(const char*, ...) {
}

namespace {

constexpr size_t kTextureBytes = 100;
constexpr auto kTimeout = std::chrono::seconds(5);

int sFailures = 0;

/**
 * Records one check.
 * @param isOk Result of the check.
 * @param name What was checked.
 */
void check(bool isOk, const char* name) {
    if (!isOk) {
        sFailures++;
    }
    std::printf("%s: %s\n", isOk ? "ok" : "FAILED", name);
}

/**
 * Builds a texture key.
 * @param crc Texture hash.
 * @return The key.
 */
HashKey keyOf(uint32_t crc) {
    return HashKey{ crc, 0, 2 };
}

/**
 * Fake decoder result.
 * @return A texture of kTextureBytes bytes.
 */
DecodeQueue::Texture fakeTexture() {
    auto texture = std::make_shared<DecodedTexture>();
    texture->rgba.resize(kTextureBytes);
    return texture;
}

/**
 * Takes textures until a number of them arrived or the timeout passed.
 * @param queue Queue to drain.
 * @param count Textures to wait for.
 * @return The textures taken.
 */
std::vector<DecodeQueue::Finished> waitFor(DecodeQueue& queue, size_t count) {
    std::vector<DecodeQueue::Finished> all;
    const auto deadline = std::chrono::steady_clock::now() + kTimeout;
    while (all.size() < count && std::chrono::steady_clock::now() < deadline) {
        for (auto& finished : queue.TakeFinished(SIZE_MAX)) all.push_back(std::move(finished));
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return all;
}

void testSlowDecodeDoesNotBlockCaller() {
    std::promise<void> release;
    auto released = release.get_future().share();
    std::atomic<int> decodes{ 0 };
    DecodeQueue queue(1, [&] {
        return [&, released](const HashKey&) {
            released.wait();
            decodes++;
            return fakeTexture();
        };
    });

    check(queue.Request(keyOf(1)), "a new texture is queued while the decoder is held");
    check(!queue.Request(keyOf(1)), "a texture being decoded is not queued twice");
    check(queue.TakeFinished(SIZE_MAX).empty(), "an unfinished texture is not released");
    release.set_value();
    const auto finished = waitFor(queue, 1);
    check(finished.size() == 1 && finished[0].first == keyOf(1) && finished[0].second != nullptr,
          "the texture arrives after the decode");
    check(decodes == 1, "the texture was decoded once");
    check(queue.Request(keyOf(1)), "a released texture can be requested again");
}

void testReleaseIsLimitedPerCall() {
    DecodeQueue queue(1, [] { return [](const HashKey&) { return fakeTexture(); }; });
    for (uint32_t crc = 1; crc <= 3; crc++) queue.Request(keyOf(crc));
    std::vector<size_t> batches;
    size_t total = 0;
    const auto deadline = std::chrono::steady_clock::now() + kTimeout;
    while (total < 3 && std::chrono::steady_clock::now() < deadline) {
        const size_t taken = queue.TakeFinished(kTextureBytes / 2).size();
        if (taken > 0) batches.push_back(taken);
        total += taken;
    }
    check(batches == std::vector<size_t>{ 1, 1, 1 }, "a texture over the limit is released alone");
}

void testFailureIsReported() {
    DecodeQueue queue(1, [] {
        return [](const HashKey& key) -> DecodeQueue::Texture {
            if (key.rgba8Crc == 1) throw std::runtime_error("broken");
            return nullptr;
        };
    });
    queue.Request(keyOf(1));
    queue.Request(keyOf(2));
    const auto finished = waitFor(queue, 2);
    check(finished.size() == 2 && !finished[0].second && !finished[1].second,
          "a throwing and a failing decode both report no texture");
}

void testStopForgetsAndRestarts() {
    DecodeQueue queue(2, [] { return [](const HashKey&) { return fakeTexture(); }; });
    for (uint32_t crc = 1; crc <= 50; crc++) queue.Request(keyOf(crc));
    queue.Stop();
    check(queue.TakeFinished(SIZE_MAX).empty(), "stop forgets every texture");
    check(queue.Request(keyOf(1)), "a request after stop is accepted");
    check(waitFor(queue, 1).size() == 1, "the queue works again after stop");
}

void testTokens() {
    check(DecodeToken(HashKey{ 0, 0, 0 }) != 0, "a token is never 0");
    check(DecodeToken(HashKey{ 1, 0, 2 }) != DecodeToken(HashKey{ 1, 2, 0 }), "the format is part of the token");
}

} // namespace

int main() {
    testSlowDecodeDoesNotBlockCaller();
    testReleaseIsLimitedPerCall();
    testFailureIsReported();
    testStopForgetsAndRestarts();
    testTokens();
    std::printf("%d failed\n", sFailures);
    return sFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
