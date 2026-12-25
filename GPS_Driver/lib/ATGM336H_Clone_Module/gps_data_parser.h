// ═════════════════════════════════════════════════════════════════════════════
// GPS Data Parser
// ═════════════════════════════════════════════════════════════════════════════
// NMEA sentence parsing and GPS coordinate extraction

#pragma once

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <cstdint>
#include "nmea_line.h"

// ═════════════════════════════════════════════════════════════════════════════
// RMC Sentence Validation
// ═════════════════════════════════════════════════════════════════════════════
// Filters for RMC sentences - validates position fix type and autonomous flag

inline bool valid_rmc(const NmeaLine &unparsed)
{
    std::size_t i = 0;
    while (i < unparsed.len && unparsed.text[i] != '$')
    {
        ++i;
    }

    if (i >= unparsed.len)
    {
        return false;
    }

    ++i;

    std::size_t field = 0;
    while (i < unparsed.len && unparsed.text[i] != '*')
    {
        std::size_t start = i;
        while (i < unparsed.len && unparsed.text[i] != ',' && unparsed.text[i] != '*')
        {
            ++i;
        }

        std::size_t len = i - start;

        if (field == 0)
        {
            if (len < 3 || std::strncmp(&unparsed.text[start + len - 3], "RMC", 3) != 0)
            {
                return false;
            }
        }
        else if (field == 2)
        {
            if (len != 1 || unparsed.text[start] != 'A')
            {
                return false;
            }
        }
        else if (field == 12)
        {
            return (len == 1 && unparsed.text[start] == 'A'); // Ensures autonomous fix by GPS
        }

        if (i < unparsed.len && unparsed.text[i] == ',')
        {
            ++field;
            ++i;
        }
    }

    return false;
}

// ============================================================================
// Fixed-point GPS coordinates
// ============================================================================

// Scale factor: 1e7 gives ~1 cm precision (dd.ddddddd)
constexpr int32_t GPS_FIXED_SCALE_INT = 10000000;
constexpr int GPS_FRAC_DIGITS = 7;
constexpr std::size_t GPS_TEXT_SIZE = 1 + 3 + 1 + GPS_FRAC_DIGITS + 1; // 13

struct GPS_coords
{
    bool valid{false};
    int32_t lat{0};
    int32_t lon{0};
};

inline GPS_coords parse_rmc_coords(const NmeaLine &line)
{
    GPS_coords coords{};

    std::size_t i = 0;
    while (i < line.len && line.text[i] != '$')
    {
        ++i;
    }
    if (i >= line.len)
    {
        return coords;
    }
    ++i; // skip '$'

    char lat_buf[20]{};
    char lon_buf[20]{};
    char lat_hemi = '\0';
    char lon_hemi = '\0';

    std::size_t field = 0;
    while (i < line.len && line.text[i] != '*' && field <= 6)
    {
        std::size_t start = i;
        while (i < line.len && line.text[i] != ',' && line.text[i] != '*')
        {
            ++i;
        }
        std::size_t flen = i - start;

        if (field == 3) // Latitude in ddmm.mmmm
        {
            std::size_t n = (flen < sizeof(lat_buf) - 1) ? flen : (sizeof(lat_buf) - 1);
            for (std::size_t k = 0; k < n; ++k)
                lat_buf[k] = line.text[start + k];
            lat_buf[n] = '\0';
        }
        if (field == 4) // N or S
        {
            if (flen == 1 && (line.text[start] == 'N' || line.text[start] == 'S'))
            {
                lat_hemi = line.text[start];
            }
        }
        else if (field == 5) // Longitude in dddmm.mmmm
        {
            std::size_t n = (flen < sizeof(lon_buf) - 1) ? flen : (sizeof(lon_buf) - 1);
            for (std::size_t k = 0; k < n; ++k)
                lon_buf[k] = line.text[start + k];
            lon_buf[n] = '\0';
        }
        if (field == 6) // E or W
        {
            if (flen == 1 && (line.text[start] == 'E' || line.text[start] == 'W'))
            {
                lon_hemi = line.text[start];
            }
        }

        if (i < line.len && line.text[i] == ',')
        {
            ++field;
            ++i;
        }
    }

    if (lat_buf[0] == '\0' || lon_buf[0] == '\0')
    {
        return coords;
    }

    // Convert ddmm.mmmm / dddmm.mmmm format into degree decimals, and then into fixed-point degrees.
    double raw_lat = std::strtod(lat_buf, nullptr);
    double raw_lon = std::strtod(lon_buf, nullptr);

    int lat_deg = static_cast<int>(raw_lat / 100.0);
    int lon_deg = static_cast<int>(raw_lon / 100.0);

    double lat_min = raw_lat - (static_cast<double>(lat_deg) * 100.0);
    double lon_min = raw_lon - (static_cast<double>(lon_deg) * 100.0);

    if (lat_min < 0.0 || lat_min >= 60.0 || lon_min < 0.0 || lon_min >= 60.0)
    {
        return coords;
    }

    double lat_dec = static_cast<double>(lat_deg) + (lat_min / 60.0);
    double lon_dec = static_cast<double>(lon_deg) + (lon_min / 60.0);

    if (lat_hemi == 'S')
    {
        lat_dec = -lat_dec;
    }
    if (lon_hemi == 'W')
    {
        lon_dec = -lon_dec;
    }

    // Convert to fixed-point with rounding
    coords.lat = static_cast<int32_t>(lat_dec * static_cast<double>(GPS_FIXED_SCALE_INT) + (lat_dec >= 0.0 ? 0.5 : -0.5));
    coords.lon = static_cast<int32_t>(lon_dec * static_cast<double>(GPS_FIXED_SCALE_INT) + (lon_dec >= 0.0 ? 0.5 : -0.5));
    coords.valid = true;
    return coords;
}

// Format a fixed-point value with GPS_FRAC_DIGITS fractional digits
// Example: -1234567890 -> "-123.4567890"
inline void format_fixed(int32_t value, char *buf, std::size_t buf_size)
{
    if (buf_size == 0)
    {
        return;
    }

    bool neg = value < 0;
    int64_t v = neg ? -static_cast<int64_t>(value) : static_cast<int64_t>(value);

    int32_t whole = static_cast<int32_t>(v / GPS_FIXED_SCALE_INT);
    int32_t frac = static_cast<int32_t>(v % GPS_FIXED_SCALE_INT);

    char frac_buf[GPS_FRAC_DIGITS + 1];
    for (int i = GPS_FRAC_DIGITS - 1; i >= 0; --i)
    {
        frac_buf[i] = static_cast<char>('0' + (frac % 10));
        frac /= 10;
    }
    frac_buf[GPS_FRAC_DIGITS] = '\0';

    if (neg)
    {
        std::snprintf(buf, buf_size, "-%d.%s", whole, frac_buf);
    }
    else
    {
        std::snprintf(buf, buf_size, "%d.%s", whole, frac_buf);
    }
}

// Formats the fixed point data into readable floats in "string" form.
inline bool format_gps(const GPS_coords &coords, char *lat_buf, std::size_t lat_size,
                       char *lon_buf, std::size_t lon_size)
{
    if (!coords.valid)
    {
        return false;
    }
    format_fixed(coords.lat, lat_buf, lat_size);
    format_fixed(coords.lon, lon_buf, lon_size);
    return true;
}