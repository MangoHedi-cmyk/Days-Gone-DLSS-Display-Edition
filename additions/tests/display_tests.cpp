// Test every option and round-trip the render-thread handoff without the game.
#include "native_display.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

namespace days_gone_dlss::upscaler {
Settings mocked{};
Settings currentSettings() { return mocked; }
void applySettings(const Settings& s) { mocked = s; }
void log(std::string_view) {}
}

int main()
{
    using namespace dg::native_display::detail;
    Settings s;
    for (int i = 1; i <= 6; ++i) {
        change(s, Generation, i);
        assert(s.quality == Quality::Dlaa && describe(s)[Generation] == i && describe(s)[Latency] == 1);
        change(s, Latency, 0);
        assert(describe(s)[Latency] == 1);
        change(s, Generation, 0);
        assert(describe(s)[Latency] == 0);
    }
    change(s, Latency, 2);
    change(s, Generation, 4);
    change(s, Mode, 0);
    assert(describe(s)[Generation] == 0 && describe(s)[Latency] == 2);
    for (int row = 0; row < Count; ++row) {
        for (int i = 0; i < lengths[row]; ++i) {
            change(s, Generation, 0);
            change(s, row, i);
            assert(describe(s)[row] == i);
            wchar_t buf[32]{};
            assert(value_text(row, i, buf)[0]);
        }
        const auto before = describe(s);
        change(s, row, -1);
        change(s, row, lengths[row]);
        assert(describe(s) == before);
    }
    pending[Generation] = 5;
    dirty = true;
    dg::native_display::sync();
    assert(!dirty && describe(mocked)[Generation] == 5);
}
