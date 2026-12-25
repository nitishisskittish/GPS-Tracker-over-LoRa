// ═════════════════════════════════════════════════════════════════════════════
// Checksum Validation
// ═════════════════════════════════════════════════════════════════════════════
// NMEA sentence checksum validation using XOR algorithm

#pragma once
#include <cstddef>
#include <cstdint>

#include "nmea_line.h"

// ═════════════════════════════════════════════════════════════════════════════
// Helper Functions
// ═════════════════════════════════════════════════════════════════════════════

inline int hex_char_to_int(char c)
{
    // Convert hex character (0-9, A-F, a-f) to integer value
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return -1;
}

// ============================================================================
// Checksum Function
// ============================================================================

inline bool check_sum(const NmeaLine &unparsed)
{
    // Checking for valid string (i.e. no partial strings with no $ or *)
    std::size_t start = 0;
    while (start < unparsed.len && unparsed.text[start] != '$')
        start++;

    if (start >= unparsed.len)
        return false;

    start += 1;

    std::size_t end = start;
    while (end < unparsed.len && unparsed.text[end] != '*')
        end++;

    if (end >= unparsed.len || end + 2 >= unparsed.len)
        return false;

    // Getting the hex at the end of the string
    int high = hex_char_to_int(unparsed.text[end + 1]);
    int low = hex_char_to_int(unparsed.text[end + 2]);

    // Ensures both characters are valid hex (catches invalid characters like 'Z' in 6Z)
    if (high < 0 || low < 0)
        return false;

    uint8_t expected = static_cast<uint8_t>((high << 4) | low);

    // Calculates hex of string between $ and *
    uint8_t calculated = 0;
    for (std::size_t i = start; i < end; ++i)
    {
        calculated ^= static_cast<uint8_t>(unparsed.text[i]);
    }

    return calculated == expected;
}
