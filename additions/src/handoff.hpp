#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>

namespace days_gone_dlss::handoff
{
using Time = std::int64_t; // QPC microseconds

// Learn the usual time between submitting a copy and that copy actually finishing.
// The copies and the samples are upstream of our wait. A hold cannot train itself
// to grow. Never add a running offset to the presentation clock.
class Cadence
{
public:
    static constexpr Time MaxHold = 2200;
    static constexpr Time MaxAhead = 5500;
    static constexpr unsigned History = 25;

    void reset() noexcept { count = cursor = mode = 0; }

    // previousCopy is the duration of the preceding, unheld copy path. A zero
    // multiplier means a pause, cut, unsupported mode, resize or missing scene.
    // Zero return means no wait. Otherwise the result is an absolute deadline.
    Time submit(Time now, Time previousCopy, unsigned multiplier) noexcept
    {
        const Time delta = now - last;
        last = now;
        if (multiplier != mode || (multiplier != 1 && multiplier != 2)
            || delta < 2500 * multiplier || delta > 12500 * multiplier || previousCopy < 0)
        {
            reset();
            mode = multiplier;
            return 0;
        }
        periods[cursor] = delta;
        costs[cursor] = previousCopy;
        cursor = (cursor + 1) % History;
        if (count < History && ++count < History) return 0;

        auto ordered = periods;
        std::sort(ordered.begin(), ordered.end());
        const Time period = ordered[History / 2];
        // Require an established, fairly even source above 100 displayed FPS.
        // A single streaming hitch must not become the next frame's deadline.
        if (period >= 10000 * multiplier || ordered[21] - ordered[3] > 1100
            || std::abs(delta - period) > 1100) return 0;
        auto ready = costs;
        std::sort(ready.begin(), ready.end());
        const Time typical = ready[20];
        // Leave the common case some headroom. Avoid a new queue when GPU bound.
        if (typical < 400 || typical >= period - 300 || typical > MaxAhead + 500) return 0;
        const Time ahead = std::min(MaxAhead, typical - 160);
        return now + ahead;
    }

private:
    std::array<Time, History> periods{}, costs{};
    Time last{};
    unsigned count{}, cursor{}, mode{};
};
}
