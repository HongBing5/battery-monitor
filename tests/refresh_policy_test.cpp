// Portable tests for the launch poll schedule: device events must not eat the startup steps.
#include "../src/refresh_policy.h"

#include <cassert>
#include <cstdio>

int main() {
    using namespace refresh_policy;
    constexpr unsigned long kPoll = 60000;

    // The full schedule runs when nothing else happens.
    {
        Startup s;
        s.Begin();
        for (unsigned long d : kStartupDelaysMs) {
            assert(!s.Done());
            assert(s.DelayAfterPoll(kPoll) == d);
            s.OnWaitFinished(true);
        }
        assert(s.Done());
        assert(s.DelayAfterPoll(kPoll) == kPoll);
        assert(s.DelayAfterPoll(2000) == 2000);  // never longer than the normal interval
    }

    // Boot-time HID arrivals wake the worker early; each step still needs a real timeout to advance.
    {
        Startup s;
        s.Begin();
        assert(s.DelayAfterPoll(kPoll) == kStartupDelaysMs[0]);
        s.OnWaitFinished(false);
        assert(!s.Done());
        assert(s.DelayAfterPoll(kPoll) == kStartupDelaysMs[0]);
        s.OnWaitFinished(false);
        assert(s.DelayAfterPoll(kPoll) == kStartupDelaysMs[0]);
        s.OnWaitFinished(true);  // timeout now advances
        assert(s.DelayAfterPoll(kPoll) == kStartupDelaysMs[1]);
    }

    // A burst of event wakes is bounded: after the cap the step advances anyway.
    {
        Startup s;
        s.Begin();
        for (unsigned i = 0; i < kMaxEventWakesPerStep; i++) s.OnWaitFinished(false);
        assert(s.DelayAfterPoll(kPoll) == kStartupDelaysMs[1]);
    }

    // After the schedule is used up, events do nothing.
    {
        Startup s;
        s.Begin();
        for (unsigned long d : kStartupDelaysMs) {
            s.OnWaitFinished(true);
        }
        assert(s.Done());
        s.OnWaitFinished(true);
        s.OnWaitFinished(false);
        assert(s.Done());
        assert(s.DelayAfterPoll(kPoll) == kPoll);
    }

    // Re-begin restarts cleanly.
    {
        Startup s;
        s.Begin();
        s.OnWaitFinished(true);
        s.Begin();
        assert(!s.Done());
        assert(s.DelayAfterPoll(kPoll) == kStartupDelaysMs[0]);
    }

    std::puts("Refresh policy tests passed (startup schedule, event wakes, bounds)");
}
