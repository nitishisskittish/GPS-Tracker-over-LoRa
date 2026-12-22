#pragma once

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include "nmea_line.h"

// Filters for RMC sentences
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
            if (len < 3 || std::strncmp(&unparsed.text[start + len - 3], "RMC", 3) != 0) // Ensures sentence is of type RMC
            {
                return false;
            }
        }
        else if (field == 2)
        {
            if (len != 1 || unparsed.text[start] != 'A')
            {
                return false; // Ensures data is valid, according to GPS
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

struct GPS_coords
{
    bool valid{false};
    double lat{0.0};
    double lon{0.0};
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

    double raw_lat = std::strtod(lat_buf, nullptr); // Latitude in degree minutes
    double raw_lon = std::strtod(lon_buf, nullptr); // Longitude in degree minutes

    // Converting to degree decimals
    int lat_deg = static_cast<int>(raw_lat / 100.0);
    int lon_deg = static_cast<int>(raw_lon / 100.0);

    double lat_min = raw_lat - (static_cast<double>(lat_deg) * 100.0);
    double lon_min = raw_lon - (static_cast<double>(lon_deg) * 100.0);

    if (lat_min < 0.0 || lat_min >= 60.0 || lon_min < 0.0 || lon_min >= 60.0)
    {
        return coords;
    }

    // Throwing converted degree decimal longitude and latitude into priorly defined GPS_coords coords struct.
    coords.lat = static_cast<double>(lat_deg) + (lat_min / 60.0);
    coords.lon = static_cast<double>(lon_deg) + (lon_min / 60.0);
    if (lat_hemi == 'S')
    {
        coords.lat = -coords.lat;
    }
    if (lon_hemi == 'W')
    {
        coords.lon = -coords.lon;
    }
    coords.valid = true;
    return coords;
}
