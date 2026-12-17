#pragma once
#ifdef USE_MESHCORE

// MeshCore target interface for the MeshBoy cartridge.
// Pin assignments come from build flags (see platformio.ini [env:esp32s3_meshcore]).

#include <RadioLib.h>
#include <helpers/radiolib/RadioLibWrappers.h>
#include <helpers/ESP32Board.h>
#include <helpers/radiolib/CustomSX1262Wrapper.h>
#include <helpers/ArduinoHelpers.h>
#include "meshboy_board.h"

extern MeshBoyBoard board;
extern WRAPPER_CLASS radio_driver;
extern ESP32RTCClock rtc_clock;

bool radio_init();
uint32_t radio_get_rng_seed();
void radio_set_params(float freq, float bw, uint8_t sf, uint8_t cr);
void radio_set_tx_power(int8_t dbm);
mesh::LocalIdentity radio_new_identity();

#endif // USE_MESHCORE
