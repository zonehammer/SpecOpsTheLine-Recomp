// Sampling profiler (Windows; no-op elsewhere). See profiler.cpp.
#pragma once

namespace sotl::profiler
{
    void Start(double seconds);     // 0 = until Toggle()
    void Toggle();                  // F10
    void StartFromEnv();            // SOTL_PROFILE=<seconds>[,<delay>]
}
