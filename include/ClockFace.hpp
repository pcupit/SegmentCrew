#pragma once
#include "Segments.hpp"
#include <time.h>

namespace scene {
// First Sunday in October at 02:00 standard until first Sunday in April at 03:00 daylight.
constexpr char sydney[] = "AEST-10AEDT,M10.1.0/2,M4.1.0/3";
// Override with a POSIX TZ string, e.g. '- DCLOCK_TS="ART3"'
#ifndef CLOCK_TZ
#define CLOCK_TZ sydney
#endif
constexpr const char *zone = CLOCK_TZ;
struct Reading {
    Face face;
    bool dots;
};
inline Reading reading(const tm &local) {
    return {format(local.tm_hour, local.tm_min), local.tm_sec % 2 == 0};
}
}
