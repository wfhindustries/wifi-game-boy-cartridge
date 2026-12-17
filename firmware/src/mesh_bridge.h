#pragma once

#include "gb_protocol.h"

// Abstract mesh network interface.
// Swap in a Meshtastic or MeshCore implementation by subclassing this.
class MeshBridge {
public:
    virtual ~MeshBridge() = default;

    virtual bool begin() = 0;

    // Called repeatedly from the mesh task on MESH_CORE
    virtual void loop() = 0;

    // Handle a command that arrived from the Game Boy
    virtual void handleCommand(const MeshMessage& cmd) = 0;
};

// Stub implementation for Wokwi testing without real LoRa hardware.
// Echoes sent messages back, returns fake node lists, etc.
class StubMeshBridge : public MeshBridge {
public:
    bool begin() override;
    void loop() override;
    void handleCommand(const MeshMessage& cmd) override;

private:
    uint32_t last_beacon_ms_ = 0;
};
