#pragma once
// Days Gone, Steam 19221447, x64 only.
// The PC Display page is DisplayOptionsPanel_C (UOptionList), inside the
// OptionsMenuWidget_C switcher. It implements Tick. Pause and title widgets
// do not, so use Slate paint as the general menu visibility signal. Never
// persist transient UObject pointers on the render thread.
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace dg::display_tab {
using DisplayCallback = void (*)(void *panel);
namespace detail {
using Tick = void (*)(void *, const void *geometry, float delta);
using Paint = int (*)(const void *, const void *, const void *, const void *,
                      void *, int, const void *, bool);
using FName = std::uint64_t;
using NameCtor = FName *(*)(FName *, const wchar_t *, int find_mode, bool split);

constexpr std::uintptr_t option_tick_slot = 0x40BA0C0; // UOptionList + 0x360
constexpr std::uintptr_t paint_slot       = 0x4279C38; // SObjectWidget + 0x1F0
constexpr std::uintptr_t slate_paint      = 0x2289060;
constexpr std::uintptr_t native_tick      = 0x2280650; // UUserWidget
constexpr std::uintptr_t fname_ctor       = 0x19F9550;
inline std::atomic<ULONGLONG> last_panel{}, last_options{}, last_menu{};
inline std::atomic<DisplayCallback> callback{};
inline std::atomic<bool> enabled{};

inline std::uintptr_t base() noexcept {
    static const auto b = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    return b;
}
inline bool compatible(std::uintptr_t b) noexcept {
    if (!b) return false;
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(b);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0x40 || dos->e_lfanew > 0xF00)
        return false;
    const auto *pe = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(b + dos->e_lfanew);
    if (pe->Signature != IMAGE_NT_SIGNATURE ||
        pe->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        pe->FileHeader.TimeDateStamp != 0x68754D46 ||
        pe->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        pe->OptionalHeader.SizeOfImage != 0x93F0000 ||
        pe->OptionalHeader.CheckSum != 0x04DD0012) return false;
    // Verify the exact vtable assignments, OnPaint prologue and UObject
    // access, the tick implementation and wide FName constructor.
    constexpr unsigned char panel[]{0x48,0x8D,0x05,0x6B,0x42,0xCD,0x02,0x48,0x89,0x03};
    constexpr unsigned char slate[]{0x48,0x8D,0x05,0x3D,0xBA,0x01,0x02,0x48,0x89,0x01};
    constexpr unsigned char paint[]{0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x6C,0x24,0x18,0x56,0x57,0x41,0x54};
    constexpr unsigned char field[]{0x48,0x8B,0x87,0xD8,0x03,0x00,0x00,0x48,0x85,0xC0};
    constexpr unsigned char tick []{0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x70,0x0F,0x29,0x74,0x24,0x60};
    constexpr unsigned char name []{0x40,0x53,0x48,0x83,0xEC,0x30,0x48,0x8B,0xD9,0x48,0x85,0xD2,0x74,0x21};
    return !std::memcmp(reinterpret_cast<void *>(b + 0x13E5AEE), panel, sizeof panel) &&
           !std::memcmp(reinterpret_cast<void *>(b + 0x225E004), slate, sizeof slate) &&
           !std::memcmp(reinterpret_cast<void *>(b + slate_paint), paint, sizeof paint) &&
           !std::memcmp(reinterpret_cast<void *>(b + 0x22890BC), field, sizeof field) &&
           !std::memcmp(reinterpret_cast<void *>(b + native_tick), tick, sizeof tick) &&
           !std::memcmp(reinterpret_cast<void *>(b + fname_ctor), name, sizeof name) &&
           *reinterpret_cast<const std::uintptr_t *>(b + option_tick_slot) == b + native_tick &&
           *reinterpret_cast<const std::uintptr_t *>(b + paint_slot) == b + slate_paint;
}

template<class Fn>
inline bool exchange(std::uintptr_t slot, Fn expected, Fn replacement) noexcept {
    auto **address = reinterpret_cast<void **>(slot);
    DWORD old{}, ignored{};
    if (!VirtualProtect(address, sizeof(*address), PAGE_READWRITE, &old)) return false;
    const auto previous = InterlockedCompareExchangePointer(address,
        reinterpret_cast<void *>(replacement), reinterpret_cast<void *>(expected));
    VirtualProtect(address, sizeof(*address), old, &ignored);
    return previous == reinterpret_cast<void *>(expected);
}
inline FName class_name(const void *object) noexcept {
    const unsigned char *type = nullptr;
    std::memcpy(&type, static_cast<const unsigned char *>(object) + 0x10, sizeof type);
    FName result{};
    if (type) std::memcpy(&result, type + 0x18, sizeof result);
    return result;
}
inline FName intern(const wchar_t *name) {
    FName result{};
    reinterpret_cast<NameCtor>(base() + fname_ctor)(&result, name, 1, true);
    return result;
}
inline void on_panel(void *self, const void *geometry, float delta) {
    reinterpret_cast<Tick>(base() + native_tick)(self, geometry, delta);
    if (!enabled.load()) return;
    // Resolve only after UE has created the name table on the game thread.
    static const FName display = intern(L"DisplayOptionsPanel_C");
    if (display && class_name(self) == display) {
        last_panel.store(GetTickCount64());
        if (auto notify = callback.load()) notify(self);
    }
}
inline void observe(FName id) {
    if (!id) return;
    static const FName options = intern(L"OptionsMenuWidget_C"),
        monitor = intern(L"UI_OptionsMenu_Display_C"),
        first_boot = intern(L"UI_FirstBootDisplaySettings_C"),
        pause = intern(L"OptionsTopMenuWidget_C"),
        main_menu = intern(L"UI_MainMenuWidget_C"),
        title = intern(L"UI_TitleScreenWidget_C");
    if (id == options || id == monitor || id == first_boot)
        last_options.store(GetTickCount64());
    else if (id == pause || id == main_menu || id == title)
        last_menu.store(GetTickCount64());
}
inline int on_paint(const void *self, const void *args, const void *geometry,
                    const void *clip, void *elements, int layer, const void *style, bool parent_enabled) {
    const int result = reinterpret_cast<Paint>(base() + slate_paint)(
        self, args, geometry, clip, elements, layer, style, parent_enabled);
    if (enabled.load()) {
        const void *widget{};
        std::memcpy(&widget, static_cast<const unsigned char *>(self) + 0x3D8, sizeof widget);
        if (widget) observe(class_name(widget));
    }
    return result;
}
inline bool recent(const std::atomic<ULONGLONG> &clock, ULONGLONG grace_ms) noexcept {
    auto stamp = clock.load();
    return stamp && GetTickCount64() - stamp <= grace_ms;
}
} // namespace detail

// Call once from the add-on lifecycle, before any user interaction. Unsupported
// builds and pre-hooked slots are left untouched. Callback runs on the game
// thread and may only use the panel synchronously during this call.
inline bool install(DisplayCallback handler = nullptr) noexcept {
    using namespace detail;
    if (enabled.load()) return true;
    const auto b = base();
    if (!compatible(b)) return false;
    auto original = reinterpret_cast<Tick>(b + native_tick);
    if (!exchange(b + option_tick_slot, original, on_panel)) return false;
    if (!exchange(b + paint_slot, reinterpret_cast<Paint>(b + slate_paint), on_paint)) {
        exchange(b + option_tick_slot, on_panel, original);
        return false;
    }
    callback.store(handler);
    enabled.store(true);
    return true;
}
inline void uninstall() noexcept {
    using namespace detail;
    if (!enabled.exchange(false)) return;
    callback.store(nullptr);
    const auto b = base();
    auto original = reinterpret_cast<Tick>(b + native_tick);
    exchange(b + option_tick_slot, on_panel, original);
    exchange(b + paint_slot, on_paint, reinterpret_cast<Paint>(b + slate_paint));
    last_panel.store(0);
    last_options.store(0);
    last_menu.store(0);
}
inline bool visible() noexcept {
    return detail::enabled.load() && detail::recent(detail::last_panel, 140);
}
inline bool options_visible() noexcept {
    return visible() || (detail::enabled.load() && detail::recent(detail::last_options, 350));
}
inline bool menu_visible() noexcept {
    return options_visible() || (detail::enabled.load() && detail::recent(detail::last_menu, 350));
}
} // namespace dg::display_tab
