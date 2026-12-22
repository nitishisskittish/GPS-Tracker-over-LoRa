#pragma once

#include <cstdint>
#include "data_buffer.h"
#include "nmea_line.h"

void initialize_gps(std::uint32_t baud = 9600U);

extern data_buffer<NmeaLine, 16> gps_data;