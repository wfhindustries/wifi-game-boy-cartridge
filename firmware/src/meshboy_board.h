#pragma once
#ifdef USE_MESHCORE

#include <helpers/ESP32Board.h>

// MeshBoy board definition.
// Battery ADC and TX LED are configured via build flags:
//   -DPIN_VBAT_READ=38   (ESP32Board reads battery from this pin)
//   -DP_LORA_TX_LED=21   (ESP32Board toggles status LED on TX)
class MeshBoyBoard : public ESP32Board {
public:
    const char* getManufacturerName() const override { return "MeshBoy"; }
};

#endif
