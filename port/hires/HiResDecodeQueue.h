#pragma once

#include "HiResPack.h"

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ssb64::hires {

/**
 * Identifies a pending texture in the renderer's cache.
 * @param key Texture identity.
 * @return A value unique to the key and never 0.
 */
uint64_t DecodeToken(const HashKey& key) noexcept;

/**
 * Decodes pack textures on background threads, so a frame that needs one never waits for it (issue #26).
 * Request and TakeFinished belong to the game/render thread. The threads start on the first request.
 */
class DecodeQueue {
public:
    using Texture = std::shared_ptr<const DecodedTexture>;
    using Decoder = std::function<Texture(const HashKey&)>;
    using Finished = std::pair<HashKey, Texture>;

    /**
     * @param threadCount Number of decode threads.
     * @param makeDecoder Called once on each thread, so a decoder can own state that is not thread-safe.
     */
    DecodeQueue(unsigned threadCount, std::function<Decoder()> makeDecoder);
    ~DecodeQueue();
    DecodeQueue(const DecodeQueue&) = delete;
    DecodeQueue& operator=(const DecodeQueue&) = delete;

    /**
     * Queues a texture unless it is already queued, being decoded or waiting in TakeFinished.
     * @param key Texture to decode.
     * @return True when the texture was added.
     */
    bool Request(const HashKey& key);

    /**
     * Takes finished textures in completion order.
     * @param maxBytes Decoded bytes to release; the first texture is released even when it is larger.
     * @return The textures, null for one that failed to decode.
     */
    std::vector<Finished> TakeFinished(size_t maxBytes);

    /** Ends the threads after the decodes in progress and forgets every request. A later Request starts again. */
    void Stop();

private:
    void StartThreads();
    void Run();

    const unsigned mThreadCount;
    const std::function<Decoder()> mMakeDecoder;
    std::mutex mMutex;
    std::condition_variable mWake;
    std::deque<HashKey> mWaiting;
    std::deque<Finished> mFinished;
    std::unordered_set<HashKey, HashKeyHasher> mKnown;
    std::vector<std::thread> mThreads;
    bool mStopping = false;
};

} // namespace ssb64::hires
