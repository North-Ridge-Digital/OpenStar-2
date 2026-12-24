#pragma once
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <functional>
#include <iostream>
#include <mutex>
#include <streambuf>
#include <string>
#include <string_view>
#include <thread>

namespace videlicet::viz {
// stderr for live output. Writing a diagnostic line to a redirected stderr (or a
// console) from the field thread cost ~0.5 ms per `<<` here, so a frame that logs
// a warning or a profile line pushed the next field late (docs/LIVE_PLAYBACK_PROFILE.md).
// While installed, everything written to std::cerr goes into memory and a worker
// thread writes it out, in order, a few milliseconds later. The destructor writes
// what is left and restores std::cerr.
class AsyncStderr : public std::streambuf {
public:
    using Sink=std::function<void(std::string_view)>;
    explicit AsyncStderr(Sink sink=[](std::string_view text) {std::fwrite(text.data(),1,text.size(),stderr);std::fflush(stderr);})
        : sink_(std::move(sink)), previous_(std::cerr.rdbuf(this)), worker_([this] {run();}) {}
    ~AsyncStderr() override {
        {std::lock_guard<std::mutex> lock(mutex_);done_=true;}
        wake_.notify_one();
        worker_.join();
        std::cerr.rdbuf(previous_);
    }
    AsyncStderr(const AsyncStderr&)=delete;
    AsyncStderr& operator=(const AsyncStderr&)=delete;
protected:
    std::streamsize xsputn(const char* text,std::streamsize size) override {
        std::lock_guard<std::mutex> lock(mutex_);
        pending_.append(text,static_cast<std::size_t>(size));
        return size;
    }
    int_type overflow(int_type c) override {
        if(c!=traits_type::eof()) {std::lock_guard<std::mutex> lock(mutex_);pending_.push_back(static_cast<char>(c));}
        return traits_type::not_eof(c);
    }
    int sync() override {return 0;} // cerr is unitbuf; the worker writes
private:
    void run() {
        std::unique_lock<std::mutex> lock(mutex_);
        for(;;) {
            wake_.wait_for(lock,std::chrono::milliseconds(5),[this]{return done_;});
            if(!pending_.empty()) {
                std::string batch;
                batch.swap(pending_);
                lock.unlock();
                sink_(batch);
                lock.lock();
            }
            if(done_ && pending_.empty()) return;
        }
    }
    Sink sink_;
    std::streambuf* previous_;
    std::mutex mutex_;
    std::condition_variable wake_;
    std::string pending_;
    bool done_=false;
    std::thread worker_;
};
}
