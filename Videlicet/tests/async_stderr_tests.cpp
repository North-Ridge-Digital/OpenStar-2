#include "../src/async_stderr.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <vector>
using namespace videlicet::viz;
void check(bool value, const char* message) {if(!value) throw std::runtime_error(message);}

int main() {try {
    const auto cerr_buffer = std::cerr.rdbuf();
    std::mutex mutex;
    std::string collected;
    std::size_t batches = 0;
    // A stalled sink (a redirected or console stderr that blocks): writes must not wait for it. The sink is held shut until every
    // writer has finished, so the check is about progress, not about a wall-clock bound that machine load could break.
    std::atomic<bool> released{false};
    std::atomic<int> finished{0};
    {
        AsyncStderr sink([&](std::string_view text) {
            while(!released.load()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
            std::lock_guard<std::mutex> lock(mutex);
            collected.append(text);
            ++batches;
        });
        check(std::cerr.rdbuf() != cerr_buffer, "cerr was not redirected");
        // Several writers, each a numbered sequence of whole lines built from many `<<`.
        std::vector<std::thread> writers;
        for(int w = 0; w < 3; ++w)
            writers.emplace_back([w, &finished] {
                // One `<<` per line: concurrent writers may interleave between `<<`s (as with any
                // stream), but a single insertion is atomic.
                for(int i = 0; i < 400; ++i) std::cerr << ("[w" + std::to_string(w) + "] line " + std::to_string(i) + " end\n");
                ++finished;
            });
        // Watchdog only: if writes waited for the sink they would never finish while it is shut (a minute is not a timing bound).
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        while(finished.load() < 3 && std::chrono::steady_clock::now() < deadline) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        const bool writers_done = finished.load() == 3;
        released = true;
        for(auto& writer : writers) writer.join();
        check(writers_done, "writes waited for the stalled sink");
    } // destruction writes what is left
    check(std::cerr.rdbuf() == cerr_buffer, "cerr was not restored");

    // Every line arrives, complete (no interleaving inside a line), in each writer's order.
    std::istringstream in(collected);
    std::string line;
    int next[3] = {0, 0, 0};
    std::size_t lines = 0;
    while(std::getline(in, line)) {
        ++lines;
        int w = -1, i = -1;
        check(std::sscanf(line.c_str(), "[w%d] line %d end", &w, &i) == 2 && w >= 0 && w < 3, "a line was split or corrupted");
        check(i == next[w], "a writer's lines arrived out of order");
        ++next[w];
    }
    check(lines == 1200, "lines were lost at destruction");
    check(batches >= 1, "nothing was written");

    // Text still pending when the object is destroyed is written, not dropped.
    std::string tail;
    {
        AsyncStderr sink([&](std::string_view text) {tail.append(text);});
        std::cerr << "last words" << std::endl;
    }
    check(tail == "last words\n", "destruction dropped pending text");
    std::cout << "AsyncStderr tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr << "AsyncStderr test failure: " << error.what() << "\n";
    return 1;
}}
