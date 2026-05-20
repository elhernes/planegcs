// PLANEGCS-LOCAL: implementation of the Base:: logging shim.
#include "planegcs_base_shim.h"

#include <cstdarg>
#include <cstdio>
#include <vector>

namespace Base {

namespace {

PlaneGcsLogCallback g_callback = nullptr;

void emit(const char* fmt, va_list args) {
    if (g_callback == nullptr) {
        return;
    }
    va_list copy;
    va_copy(copy, args);
    const int n = std::vsnprintf(nullptr, 0, fmt, copy);
    va_end(copy);
    if (n < 0) {
        return;
    }
    std::vector<char> buffer(static_cast<std::size_t>(n) + 1);
    std::vsnprintf(buffer.data(), buffer.size(), fmt, args);
    g_callback(buffer.data());
}

}  // namespace

void ConsoleSink::log(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    emit(fmt, args);
    va_end(args);
}

void ConsoleSink::warning(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    emit(fmt, args);
    va_end(args);
}

ConsoleSink& Console() {
    static ConsoleSink instance;
    return instance;
}

void setPlaneGcsLogCallback(PlaneGcsLogCallback callback) {
    g_callback = callback;
}

}  // namespace Base
