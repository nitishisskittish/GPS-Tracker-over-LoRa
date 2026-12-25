// ═════════════════════════════════════════════════════════════════════════════
// LoRa GPS Transceiver - Build Configuration
// ═════════════════════════════════════════════════════════════════════════════
// Dual-mode LoRa GPS transceiver application
// Role selection: transmitter (1) or receiver (2)

#include <Arduino.h>
#include "check_sum.h"
#include "gps_data_parser.h"
#include "atgm336h_clone_driver.h"
#include "sx1262_driver.h"

#define transmitter 1
#define reciever 2

static SX1262Radio radio;

static const uint32_t LORA_FREQ_HZ = 913125000UL;
static const uint8_t LORA_SF = 9;
static const float LORA_BW_KHZ = 250.0f;
static const uint8_t LORA_CR = 5;
static const uint8_t LORA_SYNCWORD = 0x2B;
static const uint16_t LORA_PREAMBLE = 16;
static const int8_t LORA_POWER_DBM = 14;

void setup()
{
    Serial1.begin(115200);
    initialize_gps();
    radio.initialize_radio(LORA_FREQ_HZ, LORA_SF, LORA_BW_KHZ, LORA_CR, LORA_SYNCWORD, LORA_PREAMBLE, LORA_POWER_DBM);
#if role == reciever
    radio.startReceive();
#endif
}

void loop()
{
#if role == transmitter
    static NmeaLine received_sentence;

    if (gps_data.pop(received_sentence))
    {
        if (!check_sum(received_sentence))
            return;

        if (!valid_rmc(received_sentence))
            return;

        radio.send(reinterpret_cast<const uint8_t *>(received_sentence.text),
                   received_sentence.len);
    }
#elif role == reciever
    PacketInfo pkt;
    if (radio.checkForPacket(pkt))
    {
        NmeaLine received_sentence;
        std::size_t n = (pkt.length < sizeof(received_sentence.text)) ? pkt.length : sizeof(received_sentence.text) - 1;
        for (std::size_t i = 0; i < n; ++i)
            received_sentence.text[i] = static_cast<char>(pkt.data[i]);
        received_sentence.text[n] = '\0';
        received_sentence.len = n;

        if (check_sum(received_sentence) && valid_rmc(received_sentence))
        {
            GPS_coords coords = parse_rmc_coords(received_sentence);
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
    delay(1);
#endif
}