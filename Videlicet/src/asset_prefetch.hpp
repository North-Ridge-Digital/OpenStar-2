#pragma once
#include "videlicet/render.hpp"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

namespace videlicet::viz {
// Decodes one scene's pool images and fonts on a worker thread while the engine
// keeps running fields (the engine's BACKGROUND loader likewise loads outside
// the field loop). The worker touches only file bytes and the decode functions:
// no GL, no scene or runtime state, so nothing here can change what a frame
// draws, only when the decode work happens. The render thread takes the result
// once, just before the scene's first frame.
//
// The worker owns its inputs and result through shared state, so destroying the
// handle (a scene closed mid-decode) never waits for it: it flags cancellation,
// detaches, and the worker stops at the next asset boundary and drops the state.
class AssetPrefetch {
public:
    AssetPrefetch(render::AssetRefs refs,std::filesystem::path pool):state_(std::make_shared<State>()) {
        state_->refs=std::move(refs);
        state_->pool=std::move(pool);
        std::thread([state=state_] {
            const auto start=std::chrono::steady_clock::now();
            render::PrefetchedAssets decoded;
            try {decoded=render::prefetch_assets(state->refs,state->pool,&state->cancel);} catch(...) {}
            {
                std::lock_guard lock(state->mutex);
                state->result=std::move(decoded);
                state->decode_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
                state->done=true;
            }
            state->finished.notify_all();
        }).detach();
    }
    ~AssetPrefetch() {state_->cancel=true;}
    AssetPrefetch(const AssetPrefetch&)=delete;
    AssetPrefetch& operator=(const AssetPrefetch&)=delete;
    bool ready() const {std::lock_guard lock(state_->mutex);return state_->done;}
    void wait() const {std::unique_lock lock(state_->mutex);state_->finished.wait(lock,[&]{return state_->done;});}
    double decode_ms() const {std::lock_guard lock(state_->mutex);return state_->decode_ms;}
    // Waits for the worker, then moves the decoded assets out (empty afterwards).
    render::PrefetchedAssets take() {
        std::unique_lock lock(state_->mutex);
        state_->finished.wait(lock,[&]{return state_->done;});
        return std::exchange(state_->result,render::PrefetchedAssets{});
    }
private:
    struct State {
        render::AssetRefs refs;
        std::filesystem::path pool;
        mutable std::mutex mutex;
        mutable std::condition_variable finished;
        bool done=false;
        double decode_ms=0;
        render::PrefetchedAssets result;
        std::atomic<bool> cancel{false};
    };
    std::shared_ptr<State> state_;
};
}
