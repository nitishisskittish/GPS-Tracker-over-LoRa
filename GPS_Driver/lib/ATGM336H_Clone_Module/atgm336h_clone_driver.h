// ═════════════════════════════════════════════════════════════════════════════
// ATGM336H Clone GPS Driver
// ═════════════════════════════════════════════════════════════════════════════
// Custom GPS driver for ATGM336H clone module (drop-in replacement)
// Supports GPS (US) and BeiDou (China) constellations
// ═════════════════════════════════════════════════════════════════════════════

#pragma once

#include <cstdint>
#include "data_buffer.h"
#include "nmea_line.h"

// ═════════════════════════════════════════════════════════════════════════════
// Function Declarations
// ═════════════════════════════════════════════════════════════════════════════

void initialize_gps(std::uint32_t baud = 9600U);

extern data_buffer<NmeaLine, 16> gps_data;