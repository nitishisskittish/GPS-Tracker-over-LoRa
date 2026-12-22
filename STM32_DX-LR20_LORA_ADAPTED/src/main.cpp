// Adapted from NeutralSystem/STM32_DX-LR20_LORA
// https://github.com/NeutralSystem/STM32_DX-LR20_LORA
// Original license: open source, personal and educational use.

#include <Arduino.h>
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

static bool radioSetup()
{
    if (!radio.begin(LORA_FREQ_HZ))
        return false;
    radio.setFrequency(LORA_FREQ_HZ);
    radio.setSpreadingFactor(LORA_SF);
    radio.setBandwidth(SX1262Radio::bwFromKHz(LORA_BW_KHZ));
    radio.setCodingRate(LORA_CR);
    radio.setSyncWord(LORA_SYNCWORD);
    radio.setPreambleLength(LORA_PREAMBLE);
    radio.setCrc(true);
    radio.setHeaderImplicit(false);
    radio.setIqInverted(false);
    radio.setLdroMode(LDRO_AUTO);
    radio.setTxPower(LORA_POWER_DBM);
    return true;
}

void setup()
{
    Serial1.begin(115200);
    radioSetup();
#if role == reciever
    radio.startReceive();
#endif
}
void loop()
{
#if role == transmitter
    Serial1.println("tx");
    const char *msg = "hello world";
    radio.send(reinterpret_cast<const uint8_t *>(msg), strlen(msg));
    delay(5000);
#elif role == reciever
    PacketInfo pkt;
    if (radio.checkForPacket(pkt))
    {
        Serial1.print("[RX @ ");
        Serial1.print(pkt.timestamp);
        Serial1.print("ms] ");
        for (uint8_t i = 0; i < pkt.length; i++)
            Serial1.print((char)pkt.data[i]);
        Serial1.println();
    }
    delay(1);
#endif
}
