#pragma once
// Startup poll schedule. At sign-in a USB receiver can enumerate before its wireless link is ready,
// and many drivers leave a device that does not answer out of the results entirely. The app therefore
// polls a few extra times after launch. Device events (HID arrivals) may ask for an early refresh;
// those early wakes must NOT consume the startup schedule, or the extra checks get used up before the
// receiver is ready and the device stays invisible until the next regular poll.
//
// Plain C++ so it can be unit-tested without Windows.
#include <algorithm>
#include <cstddef>
#include <iterator>

namespace refresh_policy {

// Extra polls after launch, in addition to the immediate one.
constexpr unsigned long kStartupDelaysMs[] = { 3000, 7000, 15000 };
// Cap on event-driven early wakes within one step, so a stream of device events cannot spin forever.
constexpr unsigned kMaxEventWakesPerStep = 4;

class Startup {
public:
    void Begin() {
        step_ = 0;
        eventWakes_ = 0;
    }

    bool Done() const { return step_ >= std::size(kStartupDelaysMs); }

    // Delay before the next poll. Never longer than the normal interval.
    unsigned long DelayAfterPoll(unsigned long pollIntervalMs) const {
        if (Done()) return pollIntervalMs;
        return std::min(kStartupDelaysMs[step_], pollIntervalMs);
    }

    // Called when the current wait ends. A timeout advances one step; an early wake from a device
    // event advances only after several of them, so the schedule survives boot-time arrivals.
    void OnWaitFinished(bool timedOut) {
        if (Done()) return;
        if (timedOut || ++eventWakes_ >= kMaxEventWakesPerStep) {
            ++step_;
            eventWakes_ = 0;
        }
    }

private:
    std::size_t step_ = 0;
    unsigned eventWakes_ = 0;
};

}  // namespace refresh_policy
