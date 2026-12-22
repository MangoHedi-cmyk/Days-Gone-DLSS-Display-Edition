#pragma once
// Days Gone 1.13 (Steam 19221447). Append instances of the game's own
// OptionStepper_C and OptionSlider_C to DisplayOptionsPanel_C. All UMG calls run on the game
// thread in NativeTick. The render thread only dequeues plain settings.
#include "display_tab.hpp"
#include "upscaler.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <mutex>

namespace dg::native_display {
namespace detail {
namespace slui = days_gone_dlss::upscaler;
using namespace slui;
using dg::display_tab::detail::base;
using dg::display_tab::detail::class_name;
#if defined(DG_DISPLAY_FIXTURE)
std::uintptr_t intern(const wchar_t*);
#else
using dg::display_tab::detail::intern;
#endif

enum Row : int { Mode, Generation, Latency, Model, Sharpness, Scale, Bias, Pacing, Count };
inline constexpr int stock = 9;
inline constexpr int lengths[Count]{7, 7, 3, 5, 101, 68, 61, static_cast<int>(std::size(pacingRates))};
inline constexpr Preset models[]{Preset::Default, Preset::J, Preset::K, Preset::L, Preset::M};
using Values = std::array<int, Count>;
inline constexpr const wchar_t* names[Count]{
    L"NVIDIA DLSS", L"FRAME GENERATION", L"NVIDIA REFLEX", L"DLSS PRESET",
    L"DLSS SHARPNESS", L"CUSTOM SCALE", L"TEXTURE BIAS", L"REFLEX FPS LIMIT"
};
inline constexpr const wchar_t* help[Count]{
    L"DLAA uses the native resolution. DLSS replaces anti-aliasing and overrides Render Scale. Off restores game AA and 1x. NVIDIA options save automatically.",
    L"1x turns generation off. Higher modes enable Reflex and require DLAA or DLSS. Restart when enabling generation for the first time. F7 shows runtime status.",
    L"Reduces input delay. Boost keeps GPU clocks high. Generation requires On or Boost. Returning to 1x restores your saved choice.",
    L"Default lets DLSS choose the model. Select a letter to request a specific model.",
    L"Drag to set sharpening after DLAA or DLSS, or adjust with left and right. 0% turns sharpening off.",
    L"Render resolution as a percentage of the display resolution. Used only with DLSS set to Custom.",
    L"Adjusts texture detail relative to the DLSS render scale. Negative values increase detail. The default is 0.",
    L"Optional frame pacing through Reflex. Requires On or On + Boost. Leave this off if another limiter is active."
};
inline const wchar_t* value_text(int row, int i, wchar_t (&number)[32]) noexcept {
    static constexpr const wchar_t* quality[]{L"OFF", L"DLAA", L"QUALITY", L"BALANCED", L"PERFORMANCE", L"ULTRA PERFORMANCE", L"CUSTOM"};
    static constexpr const wchar_t* fg[]{L"1x (OFF)", L"2x", L"3x", L"4x", L"5x", L"6x", L"DYNAMIC"};
    static constexpr const wchar_t* reflex[]{L"OFF", L"ON", L"ON + BOOST"};
    static constexpr const wchar_t* preset[]{L"DEFAULT", L"J", L"K", L"L", L"M"};
    switch (row) {
    case Mode: return quality[i];
    case Generation: return fg[i];
    case Latency: return reflex[i];
    case Model: return preset[i];
    case Pacing:
        if (!i) return L"OFF";
        swprintf_s(number, L"%d FPS", pacingRates[i]);
        break;
    case Bias: swprintf_s(number, L"%+.2f", (i - 40) / 20.0); break;
    default: swprintf_s(number, L"%d%%", i + (row == Scale ? 33 : 0)); break;
    }
    return number;
}

inline Values describe(const Settings& s) noexcept {
    int preset = 0;
    for (int i = 0; i < lengths[Model]; ++i) if (s.preset == models[i]) preset = i;
    return {
        s.upscaler == Upscaler::Dlss ? static_cast<int>(s.quality) : 0,
        usesDlssG(s.frameGeneration) ? static_cast<int>(s.frameGeneration) : 0,
        static_cast<int>(effectiveReflex(s.reflex, s.frameGeneration)), preset,
        std::clamp(static_cast<int>(std::lround(s.sharpness * 100)), 0, 100),
        std::clamp(static_cast<int>(std::lround(s.customScale * 100)) - 33, 0, 67),
        std::clamp(static_cast<int>(std::lround(s.mipBiasOffset * 20)) + 40, 0, 60),
        paceIndex(s.pacingFps)
    };
}
inline void change(Settings& s, int row, int value) noexcept {
    if (row < 0 || row >= Count || value < 0 || value >= lengths[row]) return;
    switch (row) {
    case Mode:
        s.upscaler = Upscaler::Dlss;
        s.quality = static_cast<Quality>(value);
        if (!value) s.frameGeneration = FrameGeneration::Off;
        break;
    case Generation:
        s.frameGeneration = static_cast<FrameGeneration>(value);
        if (value) {
            s.upscaler = Upscaler::Dlss;
            if (s.quality == Quality::Off) s.quality = Quality::Dlaa;
        }
        break;
    case Latency:
        if (value || !usesDlssG(s.frameGeneration)) s.reflex = static_cast<Reflex>(value);
        break;
    case Model: s.preset = models[value]; break;
    case Sharpness: s.sharpness = static_cast<float>(value) / 100; break;
    case Scale: s.customScale = static_cast<float>(value + 33) / 100; break;
    case Bias: s.mipBiasOffset = static_cast<float>(value - 40) / 20; break;
    case Pacing: s.pacingFps = pacingRates[value]; break;
    }
}

using Address = std::uintptr_t;
#if defined(DG_DISPLAY_FIXTURE)
Address mock(Address);
template<class T> inline T fn(Address offset) { return reinterpret_cast<T>(mock(offset)); }
#else
template<class T> inline T fn(Address offset) noexcept { return reinterpret_cast<T>(base() + offset); }
#endif
template<class T> inline T& at(void* p, Address offset) noexcept {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(p) + offset);
}
inline bool valid_code() noexcept {
    // Additional checks after display_tab has verified the PE, vtables and FName constructor.
    struct Check { Address rva; unsigned char bytes[8]; };
    constexpr Check checks[]{
        {0x2277380,{0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8D}}, // GetOwningPlayer
        {0x226AA20,{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C}}, // UWidgetBlueprintLibrary::Create
        {0x22602C0,{0x40,0x56,0x57,0x48,0x83,0xEC,0x58,0x48}}, // AddChild
        {0x22A0950,{0x48,0x63,0x81,0x20,0x01,0x00,0x00,0x4C}}, // RemoveChild
        {0x07E6B00,{0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x6C}}, // RetroactivelyHookWidgets
        {0x07E8BD0,{0xF3,0x0F,0x10,0x81,0x00,0x03,0x00,0x00}}, // SetValueRange
        {0x07E7C10,{0x66,0x0F,0x6E,0xCA,0x0F,0x5B,0xC9,0xE9}}, // SetIntValue
        {0x07DEEB0,{0xF3,0x0F,0x10,0x89,0x0C,0x03,0x00,0x00}}, // GetIntValue
        {0x2935EB0,{0x40,0x53,0x48,0x83,0xEC,0x30,0x48,0x8B}}, // Conv_StringToText
        {0x1981720,{0x48,0x3B,0xCA,0x74,0x22,0x48,0x8B,0x02}}, // move FText
        {0x051AAD0,{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C}}, // copy TArray<FText>
        {0x19740C0,{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x74}}, // FMemory::Realloc
        {0x0434C00,{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x74}}  // destroy TArray<FText>
    };
    for (const auto& c : checks)
        if (std::memcmp(fn<const void*>(c.rva), c.bytes, sizeof c.bytes)) return false;
    return true;
}
template<class T> struct Array { T* data; int size, capacity; };
struct FText { Address data, controller, flags; };
static_assert(sizeof(FText) == 24 && sizeof(Array<FText>) == 16);

inline void make_text(FText& dst, const wchar_t* source) {
    const auto length = static_cast<int>(std::wcslen(source)) + 1;
    const Array<const wchar_t> input{source, length, length};
    fn<FText* (*)(FText*, const Array<const wchar_t>*)>(0x2935EB0)(&dst, &input);
}
// The game allocates, copies and destroys all text storage, including the
// original default label and description that move into the last two cells.
inline bool configure(void* widget, int row, int first, int value, bool initial) {
    const int count = lengths[row] - first;
    const int cells = count + (initial ? 2 : 0);
    auto* data = fn<FText* (*)(void*, size_t, unsigned)>(0x19740C0)(nullptr, sizeof(FText) * cells, 0);
    if (!data) return false;
    for (int i = 0; i < count; ++i) {
        wchar_t number[32]{};
        make_text(data[i], value_text(row, i + first, number));
    }
    if (initial) {
        make_text(data[count], names[row]);
        make_text(data[count + 1], help[row]);
        const auto move = fn<FText* (*)(FText*, FText*)>(0x1981720);
        move(&at<FText>(widget, 0x280), data + count);
        move(&at<FText>(widget, 0x298), data + count + 1);
    }
    Array<FText> texts{data, count, cells};
    fn<Array<FText>* (*)(Array<FText>*, const Array<FText>*)>(0x51AAD0)(&at<Array<FText>>(widget, 0x2D0), &texts);
    texts.size = cells;
    fn<void (*)(Array<FText>*)>(0x434C00)(&texts);
    // Initial value is assigned before delegates are connected to avoid playing
    // change sounds or dispatching fake input while opening the panel.
    if (initial) at<float>(widget, 0x30C) = static_cast<float>(value);
    fn<void (*)(void*, float, float, float)>(0x7E8BD0)(widget, static_cast<float>(first),
        static_cast<float>(lengths[row] - 1), 1.0f);
    return at<int>(widget, 0x2D8) == count && at<int>(widget, 0x308) == count;
}
using Controls = std::array<void*, Count>;
// Both game blueprints derive from OptionValueControl. Use a class from the
// live panel for the slider to inherit mouse capture and gamepad handling.
// Never modify a stock control or retain a UClass across menu lifetimes.
struct ControlTypes {
    void* stepper;
    void* slider;
    void* forRow(int row) const noexcept {
        return row == Sharpness ? slider : stepper;
    }
};
inline void* findSlider(const Array<void*>& rows) {
    static const auto slider = intern(L"OptionSlider_C");
    if (!slider || !rows.data || rows.size < stock) return nullptr;
    for (int i = 1; i < stock - 1; ++i) {
        auto* entry = rows.data[i];
        if (entry && class_name(entry) == slider) return at<void*>(entry, 0x10);
    }
    return nullptr;
}
inline bool append(void* panel, void* box, ControlTypes types, const Values& values, Controls& widgets) {
    const auto owner = fn<void* (*)(void*)>(0x2277380)(panel);
    for (int i = 0; i < Count; ++i) {
        void* type = types.forRow(i);
        void* w = fn<void* (*)(void*, void*, void*)>(0x226AA20)(panel, type, owner);
        if (!w || at<void*>(w, 0x10) != type || at<void*>(w, 0x30)) return false;
        if (!configure(w, i, i == Latency && values[Generation] ? 1 : 0, values[i], true)) return false;
        widgets[i] = w;
    }
    // Add all children successfully before binding any navigation delegates.
    // On failure remove only the new children, leaving every original slot intact.
    for (int i = 0; i < Count; ++i) {
        if (!fn<void* (*)(void*, void*)>(0x22602C0)(box, widgets[i])) {
            for (int j = i; j > 0; --j) fn<bool (*)(void*, void*)>(0x22A0950)(box, widgets[j - 1]);
            return false;
        }
    }
    for (auto* w : widgets) fn<void (*)(void*, void*)>(0x7E6B00)(panel, w);
    return true;
}

inline std::atomic<ULONGLONG> last_live{};
inline std::mutex pending_lock;
inline std::atomic<bool> dirty{};
inline Values pending = [] { Values initial{}; initial.fill(-1); return initial; }();

inline bool run(void* panel) {
#if defined(DG_DISPLAY_FIXTURE)
    constexpr bool supported = true;
#else
    static const auto supported = valid_code();
#endif
    static bool stopped{};
    if (!supported || stopped || !panel) return false;
    auto* box = at<void*>(panel, 0x248);
    auto& rows = at<Array<void*>>(panel, 0x250);
    static int previousSize = -1;
    if (previousSize != rows.size)
    {
        previousSize = rows.size;
        log("Display entries on tick: " + std::to_string(rows.size) + ", slots: " + std::to_string(box ? at<int>(box, 0x120) : -1));
    }
    if (!box || !rows.data || rows.size < stock || rows.size > rows.capacity) return false;
    if ((rows.size != stock && rows.size != stock + Count) || rows.size != at<int>(box, 0x120)) return false;
    static const auto stepper = intern(L"OptionStepper_C");
    static const auto scroll = intern(L"ScrollBox");
    static const auto button = intern(L"OptionButton_C");
    static const auto window_mode = intern(L"WindowMode");
    auto* sample = rows.data[0];
    if (!sample || !rows.data[stock - 1] || class_name(box) != scroll || class_name(sample) != stepper
        || class_name(rows.data[stock - 1]) != button || at<Address>(sample, 0x18) != window_mode
        || at<Address>(at<void*>(sample, 0), 0x470) != base() + 0x7DEAD0) {
        stopped = true;
        log("Display list layout differs from Steam 19221447. Leaving native controls untouched.");
        return false;
    }
    const ControlTypes types{at<void*>(sample, 0x10), findSlider(rows)};
    if (!types.slider) {
        stopped = true;
        log("No native OptionSlider in this Display layout. Use the F7 controls.");
        return false;
    }
    // These are numeric identities only. Read live pointers from the panel on every tick.
    static Address previous{};
    static Values last{};
    Controls widgets{};
    if (rows.size == stock) {
        last = describe(currentSettings());
        if (!append(panel, box, types, last, widgets)) {
            stopped = true;
            log("Could not append the NVIDIA Display rows. Use F7.");
            return false;
        }
        previous = reinterpret_cast<Address>(widgets.front());
        log("Appended NVIDIA controls to Display with a native 0-100% sharpness slider.");
    }
    if (rows.size != stock + Count || !rows.data) return false;
    Values seen{};
    for (int i = 0; i < Count; ++i) {
        auto* w = rows.data[stock + i];
        if (!w || at<void*>(w, 0x10) != types.forRow(i)) return false;
        const int n = at<int>(w, 0x2D8);
        if (n != lengths[i] && !(i == Latency && n == 2)) return false;
        widgets[i] = w;
        seen[i] = fn<int (*)(void*)>(0x7DEEB0)(w);
        if (seen[i] < 0 || seen[i] >= lengths[i]) return false;
    }
    if (previous != reinterpret_cast<Address>(widgets.front())) {
        previous = reinterpret_cast<Address>(widgets.front());
        last = seen;
    }
    Values wanted{};
    {
        std::lock_guard lock(pending_lock);
        for (int i = 0; i < Count; ++i) {
            if (seen[i] == last[i]) continue;
            pending[i] = seen[i];
            dirty.store(true);
        }
        last = seen;
        if (dirty.load()) return true;
        wanted = describe(currentSettings());
    }
    // While generation runs, remove Off from the Reflex choices without
    // overwriting the user's saved 1x preference.
    const int first = wanted[Generation] ? 1 : 0;
    if (at<int>(widgets[Latency], 0x2D8) != lengths[Latency] - first
        && !configure(widgets[Latency], Latency, first, wanted[Latency], false)) return false;
    for (int i = 0; i < Count; ++i)
        if (wanted[i] != last[i]) fn<void (*)(void*, int)>(0x7E7C10)(widgets[i], wanted[i]);
    last = wanted;
    return true;
}
} // namespace detail

// Game thread. Called after the original NativeTick for the Display panel.
inline void tick(void* panel) noexcept {
    try { if (detail::run(panel)) detail::last_live.store(GetTickCount64()); }
    catch (...) { detail::last_live.store(0); }
}
inline bool active() noexcept { return display_tab::detail::recent(detail::last_live, 140); }

// Render thread. Call once per frame before selecting the Streamline options.
inline void sync() {
    using namespace detail;
    if (!dirty.load()) return;
    std::lock_guard lock(pending_lock);
    auto s = currentSettings();
    const bool sharpeningOnly = pending[Sharpness] >= 0 &&
        std::count_if(pending.begin(), pending.end(), [](int n) { return n >= 0; }) == 1;
    for (int i = 0; i < Count; ++i) {
        if (pending[i] >= 0) change(s, i, pending[i]);
        pending[i] = -1;
    }
    applySettings(s);
    dirty.store(false);
    if (!sharpeningOnly) log("Updated NVIDIA settings from Display.");
}
} // namespace dg::native_display
