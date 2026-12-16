#pragma once
#include <atomic>
#include <memory>
#include <cstdint>
#include <utility>

namespace skellforge {
// Single control publisher/reclaimer, single serialized audio callback.
// T is already prepared, must not allocate/lock in process(), and owns its
// per-instance mutable DSP state. All destruction is on the control thread.
// Contract/latency changes require a stopped host and explicit renegotiation.
// Destroy only after audio has stopped and no other thread uses this object.
template<class T> class PreparedGraphSlot final {
    static_assert(std::atomic<T*>::is_always_lock_free, "RT pointer exchange must be lock-free");
    T* active_{}; // callback-owned after construction
    std::atomic<T*> pending_{nullptr}, retired_{nullptr};
    const std::uint64_t contract_;
    const unsigned latency_;
public:
    explicit PreparedGraphSlot(std::unique_ptr<T> initial, std::uint64_t contract, unsigned latency) noexcept
        : active_(initial.release()),contract_(contract),latency_(latency) {}
    PreparedGraphSlot(const PreparedGraphSlot&)=delete;
    PreparedGraphSlot& operator=(const PreparedGraphSlot&)=delete;
    ~PreparedGraphSlot(){delete pending_.exchange(nullptr);delete retired_.exchange(nullptr);delete active_;}
    // Control thread; failure retains candidate ownership. Metadata must be
    // verified against the actual prepared runtime by the future host adapter.
    bool publish(std::unique_ptr<T>& candidate,std::uint64_t contract,unsigned latency) noexcept {
        if(!candidate || contract!=contract_ || latency!=latency_)return false;
        if(pending_.load(std::memory_order_acquire)!=nullptr)return false;
        // Release ownership before publishing: callback may consume immediately.
        pending_.store(candidate.release(),std::memory_order_release);return true;
    }
    bool reclaim() noexcept {
        auto* p=retired_.exchange(nullptr,std::memory_order_acq_rel);
        if(!p)return false;
        delete p;return true;
    }
    // Callback at block boundary only. A full retirement mailbox delays swaps
    // rather than blocking or deleting on the audio thread.
    T* beginBlock() noexcept {
        if(retired_.load(std::memory_order_acquire)!=nullptr)return active_;
        if(auto* p=pending_.exchange(nullptr,std::memory_order_acq_rel)){
            auto* old=active_;active_=p;
            if(old)retired_.store(old,std::memory_order_release);
        }
        return active_;
    }
};
}
