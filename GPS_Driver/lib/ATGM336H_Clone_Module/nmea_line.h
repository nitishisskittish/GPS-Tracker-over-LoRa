// ═════════════════════════════════════════════════════════════════════════════
// NMEA Line Structure
// ═════════════════════════════════════════════════════════════════════════════
// Custom structure to store constructed sentences from the GPS data stream.
// Strings took up too much space and only provided the benefit of being "size variable", but the size of constructed sentences are pretty much fixed and generally small.

#pragma once
#include <cstddef>

// ═════════════════════════════════════════════════════════════════════════════
// NmeaLine Structure Definition
// ═════════════════════════════════════════════════════════════════════════════

struct NmeaLine
{
    char text[84]{};
    std::size_t len{0};
};
