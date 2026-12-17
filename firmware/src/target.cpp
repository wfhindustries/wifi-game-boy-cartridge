#ifdef USE_MESHCORE

#include <Arduino.h>
#include "target.h"

MeshBoyBoard board;

static SPIClass lora_spi;
RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY, lora_spi);
WRAPPER_CLASS radio_driver(radio, board);

ESP32RTCClock rtc_clock;

bool radio_init() {
    rtc_clock.begin();
    lora_spi.begin(P_LORA_SCLK, P_LORA_MISO, P_LORA_MOSI);
    return radio.std_init(&lora_spi);
}

uint32_t radio_get_rng_seed() {
    return radio.random(0x7FFFFFFF);
}

void radio_set_params(float freq, float bw, uint8_t sf, uint8_t cr) {
    radio.setFrequency(freq);
    radio.setSpreadingFactor(sf);
    radio.setBandwidth(bw);
    radio.setCodingRate(cr);
}

void radio_set_tx_power(int8_t dbm) {
    radio.setOutputPower(dbm);
}

mesh::LocalIdentity radio_new_identity() {
    RadioNoiseListener rng(radio);
    return mesh::LocalIdentity(&rng);
}

#endif // USE_MESHCORE
