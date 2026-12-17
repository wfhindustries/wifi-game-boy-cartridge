#include "mesh_bridge.h"
#include <Arduino.h>
#include <cstring>

// =============================================================================
// StubMeshBridge -- fake mesh for Wokwi / bench testing
// Replace this class with a real Meshtastic or MeshCore bridge.
// =============================================================================

bool StubMeshBridge::begin() {
    Serial.println("[MESH] Stub mesh bridge initialized");
    Serial.println("[MESH] Replace with Meshtastic/MeshCore integration");
    return true;
}

void StubMeshBridge::loop() {
    // Periodic heartbeat so we know the mesh task is alive
    if (millis() - last_beacon_ms_ > 30000) {
        last_beacon_ms_ = millis();
        Serial.println("[MESH] heartbeat (stub)");
    }
}

void StubMeshBridge::handleCommand(const MeshMessage& cmd) {
    switch (cmd.type) {

    case GB_CMD_SEND_MSG: {
        // Echo the message back as if we received it from the mesh
        Serial.printf("[MESH] TX message (%d bytes): ", cmd.length);
        Serial.write(cmd.payload, cmd.length);
        Serial.println();

        MeshMessage echo;
        echo.type = GB_STATUS_MSG;
        const char prefix[] = "ECHO:";
        size_t plen = sizeof(prefix) - 1;
        memcpy(echo.payload, prefix, plen);
        size_t clen = cmd.length;
        if (clen > MAX_MSG_PAYLOAD - plen) clen = MAX_MSG_PAYLOAD - plen;
        memcpy(echo.payload + plen, cmd.payload, clen);
        echo.length = plen + clen;
        GBProtocol::sendToGB(echo);
        break;
    }

    case GB_CMD_REQ_NODES: {
        Serial.println("[MESH] Node list requested");
        MeshMessage resp;
        resp.type = GB_STATUS_NODES;
        const char nodes[] = "MESHBOY,-,1\nKD5ABC,-6,1\nN0CALL,-12,1";
        resp.length = sizeof(nodes) - 1;
        memcpy(resp.payload, nodes, resp.length);
        GBProtocol::sendToGB(resp);
        break;
    }

    case GB_CMD_REQ_CHANNELS: {
        Serial.println("[MESH] Channel info requested");
        MeshMessage resp;
        resp.type = GB_STATUS_CHANNELS;
        const char ch[] = "0:LongFast\n1:MedSlow\n2:Private";
        resp.length = sizeof(ch) - 1;
        memcpy(resp.payload, ch, resp.length);
        GBProtocol::sendToGB(resp);
        break;
    }

    case GB_CMD_REQ_STATUS: {
        Serial.println("[MESH] Status requested");
        MeshMessage resp;
        resp.type = GB_STATUS_MSG; // reuse msg type for status text
        const char st[] = "N:3 CH:LongFast BAT:78% SNR:-12";
        resp.length = sizeof(st) - 1;
        memcpy(resp.payload, st, resp.length);
        GBProtocol::sendToGB(resp);
        break;
    }

    default:
        Serial.printf("[MESH] Unknown command 0x%02X\n", cmd.type);
        break;
    }
}
