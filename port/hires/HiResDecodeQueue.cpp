#include "HiResDecodeQueue.h"

#include "../port_log.h"

#include <exception>
#include <system_error>

namespace ssb64::hires {

uint64_t DecodeToken(const HashKey& key) noexcept {
    constexpr uint64_t kNeverZero = 1ull << 63;
    return kNeverZero | ((uint64_t)key.rgba8Crc << 16) | ((uint64_t)key.fmt << 8) | key.siz;
}

DecodeQueue::DecodeQueue(unsigned threadCount, std::function<Decoder()> makeDecoder)
    : mThreadCount(threadCount), mMakeDecoder(std::move(makeDecoder)) {
}

DecodeQueue::~DecodeQueue() {
    Stop();
}

bool DecodeQueue::Request(const HashKey& key) {
    {
        std::lock_guard<std::mutex> lock(mMutex);
        if (!mKnown.insert(key).second) return false;
        mWaiting.push_back(key);
    }
    StartThreads();
    mWake.notify_one();
    return true;
}

std::vector<DecodeQueue::Finished> DecodeQueue::TakeFinished(size_t maxBytes) {
    std::vector<Finished> taken;
    size_t bytes = 0;
    std::lock_guard<std::mutex> lock(mMutex);
    while (!mFinished.empty()) {
        const Texture& next = mFinished.front().second;
        bytes += next ? next->rgba.size() : 0;
        if (!taken.empty() && bytes > maxBytes) break;
        mKnown.erase(mFinished.front().first);
        taken.push_back(std::move(mFinished.front()));
        mFinished.pop_front();
    }
    return taken;
}

void DecodeQueue::Stop() {
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mStopping = true;
    }
    mWake.notify_all();
    for (auto& thread : mThreads) thread.join();
    mThreads.clear();

    std::lock_guard<std::mutex> lock(mMutex);
    mWaiting.clear();
    mFinished.clear();
    mKnown.clear();
    mStopping = false;
}

void DecodeQueue::StartThreads() {
    if (!mThreads.empty()) return;
    try {
        while (mThreads.size() < mThreadCount) mThreads.emplace_back(&DecodeQueue::Run, this);
    } catch (const std::system_error& error) {
        port_log("HiResPack: started %zu of %u decode threads (%s)\n", mThreads.size(), mThreadCount, error.what());
    }
}

void DecodeQueue::Run() {
    const Decoder decode = mMakeDecoder();
    std::unique_lock<std::mutex> lock(mMutex);
    while (true) {
        mWake.wait(lock, [this] { return mStopping || !mWaiting.empty(); });
        if (mStopping) return;
        const HashKey key = mWaiting.front();
        mWaiting.pop_front();
        lock.unlock();

        Texture texture;
        try {
            texture = decode(key);
        } catch (const std::exception& error) {
            port_log("HiResPack: decode of %08X#%X#%X failed (%s)\n", key.rgba8Crc, key.fmt, key.siz, error.what());
        }

        lock.lock();
        mFinished.emplace_back(key, std::move(texture));
    }
}

} // namespace ssb64::hires
