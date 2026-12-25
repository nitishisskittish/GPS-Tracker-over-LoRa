// ═════════════════════════════════════════════════════════════════════════════
// GPS Driver Main Application
// ═════════════════════════════════════════════════════════════════════════════
// Reads GPS data and outputs formatted latitude/longitude coordinates and a Google Maps link

#include <Arduino.h>
#include "check_sum.h"
#include "gps_data_parser.h"
#include "atgm336h_clone_driver.h"

void setup()
{
    Serial1.begin(115200);
    initialize_gps();
}

void loop()
{
    static NmeaLine received_sentence;

    GPS_coords coords;
    if (gps_data.pop(received_sentence))
    {
        if (!check_sum(received_sentence))
            return;

        if (!valid_rmc(received_sentence))
            return;

        coords = parse_rmc_coords(received_sentence);
        if (coords.valid)
        {
            char lat_str[GPS_TEXT_SIZE];
            char lon_str[GPS_TEXT_SIZE];

            if (format_gps(coords, lat_str, sizeof(lat_str), lon_str, sizeof(lon_str)))
            {
                Serial1.print("Latitude: ");
                Serial1.println(lat_str);
                Serial1.print("Longitude: ");
                Serial1.println(lon_str);
                Serial1.print("Google Maps: https://www.google.com/maps/search/?api=1&query=");
                Serial1.print(lat_str);
                Serial1.print("%2C");
                Serial1.println(lon_str);
            }
        }
    }
}