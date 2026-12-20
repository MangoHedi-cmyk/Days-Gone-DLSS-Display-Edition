#pragma once
// The standalone test has no ReShade host. Only its log destination changes.
#include <cstdio>
namespace reshade::log {
enum class level { info, warning, error, debug };
inline void message(level, const char* text) { std::puts(text); std::fflush(stdout); }
}
