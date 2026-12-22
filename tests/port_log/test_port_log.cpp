#include "port_log.h"
#include "port_log_writer.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

namespace {

constexpr int kThreads = 4;
constexpr int kLinesPerThread = 2000;
constexpr auto kStall = std::chrono::milliseconds(400);
constexpr auto kMaxCallTime = std::chrono::milliseconds(100);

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
 * Reads a whole file.
 * @param path File to read.
 * @return Its contents.
 */
std::string readFile(const std::string& path) {
    std::string text;
    FILE* file = std::fopen(path.c_str(), "rb");
    if (file == nullptr) {
        return text;
    }
    char chunk[4096];
    size_t size = 0;
    while ((size = std::fread(chunk, 1, sizeof(chunk), file)) > 0) {
        text.append(chunk, size);
    }
    std::fclose(file);
    return text;
}

/**
 * Closing the log keeps every line, including one longer than the stack buffer, and a second session truncates.
 * @param path Log file to use.
 */
void testCloseKeepsEveryLine(const std::string& path) {
    const std::string longLine(5000, 'x');
    port_log_init(path.c_str());
    port_log("first %d\n", 1);
    port_log("%s\n", longLine.c_str());
    port_log("last\n");
    port_log_close();
    port_log("after close\n");
    check(readFile(path) == "first 1\n" + longLine + "\nlast\n", "close writes every line in order");

    port_log_init(path.c_str());
    port_log("second session\n");
    port_log_close();
    check(readFile(path) == "second session\n", "a new session truncates the file");
}

/**
 * A requested flush reaches the file while the log stays open.
 * @param path Log file to use.
 */
void testFlushReachesFile(const std::string& path) {
    port_log_init(path.c_str());
    port_log("flushed\n");
    port_log_flush();
    std::string text;
    for (int attempt = 0; attempt < 100 && text.empty(); attempt++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        text = readFile(path);
    }
    port_log_close();
    check(text == "flushed\n", "flush reaches the file before close");
}

/**
 * Lines of several threads are neither lost nor mixed.
 * @param path Log file to use.
 */
void testThreadsKeepWholeLines(const std::string& path) {
    port_log_init(path.c_str());
    std::vector<std::thread> threads;
    for (int id = 0; id < kThreads; id++) {
        threads.emplace_back([id] {
            for (int line = 0; line < kLinesPerThread; line++) {
                port_log("t%d-%04d\n", id, line);
            }
        });
    }
    for (std::thread& thread : threads) {
        thread.join();
    }
    port_log_close();
    const std::string text = readFile(path);
    constexpr size_t kLineSize = sizeof("t0-0000\n") - 1;
    bool areLinesWhole = text.size() == kLineSize * kThreads * kLinesPerThread;
    for (size_t at = 0; areLinesWhole && at < text.size(); at += kLineSize) {
        areLinesWhole = text[at] == 't' && text[at + kLineSize - 1] == '\n';
    }
    check(areLinesWhole, "lines of several threads stay whole");
}

/** Logging and flushing return at once while a write to the file is stalled (issue #26). */
void testStalledDiskDoesNotBlock() {
    int ends[2];
    if (pipe(ends) != 0) {
        check(false, "pipe for the stalled file");
        return;
    }
    FILE* file = fdopen(ends[1], "w");
    const std::string block(200 * 1024, 'y');
    size_t received = 0;
    std::thread slowDisk([&received, readEnd = ends[0]] {
        std::this_thread::sleep_for(kStall);
        char chunk[4096];
        ssize_t size = 0;
        while ((size = read(readEnd, chunk, sizeof(chunk))) > 0) {
            received += static_cast<size_t>(size);
        }
    });
    port_log_writer_start(file);
    port_log_writer_append(block.data(), block.size());
    port_log_writer_request_flush();
    std::this_thread::sleep_for(kStall / 4);
    const auto start = std::chrono::steady_clock::now();
    port_log_writer_append("tail", 4);
    port_log_writer_request_flush();
    const auto elapsed = std::chrono::steady_clock::now() - start;
    check(elapsed < kMaxCallTime, "a stalled write does not hold the caller");
    check(port_log_writer_stop() == 1, "stop waits for the stalled write");
    std::fclose(file);
    slowDisk.join();
    close(ends[0]);
    check(received == block.size() + 4, "the stalled text arrives complete");
}

} // namespace

int main() {
    char path[] = "/tmp/port_log_test_XXXXXX";
    const int descriptor = mkstemp(path);
    if (descriptor < 0) {
        std::perror("mkstemp");
        return EXIT_FAILURE;
    }
    close(descriptor);
    testCloseKeepsEveryLine(path);
    testFlushReachesFile(path);
    testThreadsKeepWholeLines(path);
    testStalledDiskDoesNotBlock();
    std::remove(path);
    std::printf("%d failed\n", sFailures);
    return sFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
