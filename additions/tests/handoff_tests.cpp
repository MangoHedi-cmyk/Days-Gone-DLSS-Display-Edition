#include "handoff.hpp"
#include <cstdio>

using namespace days_gone_dlss::handoff;
int main()
{
    unsigned failed{};
    const auto check = [&](bool ok, const char* name) {
        if (!ok) { ++failed; std::fprintf(stderr, "%s\n", name); }
    };
    for (const auto multiplier : {1u, 2u})
    {
        Cadence clock;
        const auto period = 6370 * multiplier;
        Time now = 15'000'000'000;
        for (unsigned i = 0; i != Cadence::History; ++i)
            check(!clock.submit(now += period, 3500, multiplier), "waited during warm-up");
        const auto target = clock.submit(now += period, 3500, multiplier);
        check(target > now + 3000 && target <= now + 3500, "missing steady deadline");
        const auto initialLead = target - now;
        for (unsigned i = 0; i != 2000; ++i)
        {
            const auto deadline = clock.submit(now += period, i % 17 ? 3500 : 5100, multiplier);
            check(deadline - now == initialLead, "cumulative clock drift");
            check(deadline <= now + Cadence::MaxAhead, "deadline out of bounds");
        }
        check(!clock.submit(now += period + 1350, 3500, multiplier), "waited on a late submission");
        check(!clock.submit(now += 50000, 3500, multiplier), "waited on a hitch");
        check(!clock.submit(now += period, 3500, multiplier), "carried stale history across hitch");
        for (unsigned i = 0; i != 35; ++i) clock.submit(now += period, 3500, multiplier);
        check(!clock.submit(now += period, 3500, 0), "unqualified frame waited");
        check(!clock.submit(now += period, 3500, multiplier), "menu kept stale history");
        for (unsigned i = 0; i != 35; ++i) clock.submit(now += period, 3500, multiplier);
        check(!clock.submit(now += period, 3500, 3 - multiplier), "mode change kept stale history");
        for (unsigned i = 0; i != 35; ++i) clock.submit(now += period, 3500, multiplier);
        check(!clock.submit(now += period, -1, multiplier), "worker delay did not reset the clock");
        check(!clock.submit(now += period, 3500, multiplier), "worker reset kept stale history");
        for (unsigned i = 0; i != 35; ++i) clock.submit(now += period, 3500, multiplier);
        clock.reset();
        check(!clock.submit(now += period, 3500, multiplier), "resize kept stale history");
    }
    const auto inactive = [&](unsigned multiplier, Time period, Time variation, Time lag) {
        Cadence clock;
        Time now{};
        for (unsigned i = 0; i != 120; ++i)
            if (clock.submit(now += period + (i % 2 ? variation : -variation), lag, multiplier)) return false;
        return true;
    };
    check(inactive(1, 10000, 0, 2600), "active at 100 FPS");
    check(inactive(2, 22000, 0, 2600), "active below 100 FPS with FG");
    check(inactive(3, 17000, 0, 2600), "unsupported multiplier");
    check(inactive(2, 12740, 1000, 2600), "active during unstable submission");
    check(inactive(1, 6370, 0, 7000), "growing GPU backlog");
    check(inactive(1, 6370, 0, 100), "waited without headroom");
    return failed ? 1 : 0;
}
