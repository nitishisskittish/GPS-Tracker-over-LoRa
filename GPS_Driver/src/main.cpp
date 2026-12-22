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
      Serial1.print("Latitude: ");
      Serial1.println(coords.lat, 6);
      Serial1.print("Longitude: ");
      Serial1.println(coords.lon, 6);
      Serial1.print("Google Maps: https://www.google.com/maps/search/?api=1&query=");
      Serial1.print(coords.lat, 6);
      Serial1.print("%2C");
      Serial1.println(coords.lon, 6);
    }
  }
}