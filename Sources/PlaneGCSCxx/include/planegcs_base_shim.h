#pragma once
// PLANEGCS-LOCAL: replaces FreeCAD's <Base/Console.h>.
// Re-creates the tiny Base:: surface planegcs uses (Console diagnostic
// logging and TimeElapsed) so the original call sites compile unchanged.
#include <chrono>

namespace Base {

// Solver diagnostic logging. Output routes to a process-global callback;
// the default is a no-op, since planegcs's logging is verbose debug text.
class ConsoleSink {
public:
    void log(const char* fmt, ...);
    void warning(const char* fmt, ...);
};

ConsoleSink& Console();

// Install a callback to receive solver log/warning text, already
// formatted. Pass nullptr to silence (the default). Not thread-safe;
// set once at startup.
using PlaneGcsLogCallback = void (*)(const char* text);
void setPlaneGcsLogCallback(PlaneGcsLogCallback callback);

// Replaces FreeCAD's Base::TimeElapsed (used only under PROFILE_DIAGNOSE).
class TimeElapsed {
public:
    TimeElapsed() : when(std::chrono::steady_clock::now()) {}

    static double diffTimeF(const TimeElapsed& start, const TimeElapsed& end) {
        return std::chrono::duration<double>(end.when - start.when).count();
    }

private:
    std::chrono::steady_clock::time_point when;
};

}  // namespace Base
