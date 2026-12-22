#include "port_log_writer.h"

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>

namespace {

constexpr auto kWriteInterval = std::chrono::seconds(1);
constexpr auto kStopTimeout = std::chrono::seconds(5);
constexpr size_t kWriteThreshold = 256 * 1024;

struct WriterState {
    std::mutex mutex;
    std::condition_variable wake;
    std::condition_variable finished;
    std::string pending;
    std::thread::id threadId;
    bool running = false;
    bool accepting = false;
    bool flushRequested = false;
    bool stopRequested = false;
};

/**
 * Returns the writer state. It is never destroyed, because threads can still log while the process exits.
 * @return The shared state.
 */
WriterState& writerState() {
    static WriterState* const state = new WriterState();
    return *state;
}

/**
 * Writes one batch to the file and pushes it out of the stdio buffer.
 * @param file Log file.
 * @param batch Text to write.
 */
void writeBatch(FILE* file, const std::string& batch) {
    if (batch.empty()) {
        return;
    }
    fwrite(batch.data(), 1, batch.size(), file);
    fflush(file);
}

/**
 * Thread body: writes the queued text on request, on the interval, or when the queue is large.
 * @param file Log file.
 */
void runWriter(FILE* file) {
    WriterState& state = writerState();
    std::string batch;
    std::unique_lock<std::mutex> lock(state.mutex);
    while (true) {
        state.wake.wait_for(lock, kWriteInterval, [&state] { return state.flushRequested || state.stopRequested; });
        state.flushRequested = false;
        const bool isLastBatch = state.stopRequested;
        batch.clear();
        batch.swap(state.pending);
        lock.unlock();
        writeBatch(file, batch);
        lock.lock();
        if (isLastBatch) {
            break;
        }
    }
    state.running = false;
    state.finished.notify_all();
}

} // namespace

extern "C" int port_log_writer_start(FILE* file) {
    WriterState& state = writerState();
    std::lock_guard<std::mutex> lock(state.mutex);
    if (file == nullptr || state.running) {
        return 0;
    }
    state.flushRequested = false;
    state.stopRequested = false;
    try {
        std::thread writer(runWriter, file);
        state.threadId = writer.get_id();
        writer.detach();
    } catch (const std::system_error&) {
        return 0;
    }
    state.running = true;
    state.accepting = true;
    static const int exitHook = std::atexit([] { port_log_writer_stop(); });
    (void)exitHook;
    return 1;
}

extern "C" int port_log_writer_append(const char* text, size_t size) {
    WriterState& state = writerState();
    std::lock_guard<std::mutex> lock(state.mutex);
    if (!state.accepting) {
        return 0;
    }
    state.pending.append(text, size);
    if (state.pending.size() >= kWriteThreshold && !state.flushRequested) {
        state.flushRequested = true;
        state.wake.notify_one();
    }
    return 1;
}

extern "C" void port_log_writer_request_flush(void) {
    WriterState& state = writerState();
    std::lock_guard<std::mutex> lock(state.mutex);
    state.flushRequested = true;
    state.wake.notify_one();
}

extern "C" int port_log_writer_stop(void) {
    WriterState& state = writerState();
    std::unique_lock<std::mutex> lock(state.mutex);
    state.accepting = false;
    if (!state.running) {
        return 1;
    }
    if (state.threadId == std::this_thread::get_id()) {
        return 0;
    }
    state.stopRequested = true;
    state.wake.notify_one();
    return state.finished.wait_for(lock, kStopTimeout, [&state] { return !state.running; }) ? 1 : 0;
}
