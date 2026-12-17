#pragma once
#ifdef USE_MESHCORE

#include <Mesh.h>
#include <helpers/BaseChatMesh.h>
#include <helpers/ArduinoHelpers.h>
#include <helpers/StaticPoolPacketManager.h>
#include <helpers/SimpleMeshTables.h>
#include "gb_protocol.h"
#include "target.h"

// Bridges MeshCore's BaseChatMesh to the Game Boy protocol layer.
// Incoming mesh messages are queued to the GB via GBProtocol::sendToGB().
// GB commands are dispatched to MeshCore's send/request APIs.
class MeshCoreBridge : public BaseChatMesh {
public:
    MeshCoreBridge(mesh::Radio& radio, mesh::RNG& rng,
                   mesh::RTCClock& rtc, mesh::MeshTables& tables);

    // Initialize filesystem, identity, and radio. Call after radio_init().
    bool init(const char* node_name);

    // Dispatch a command that arrived from the Game Boy.
    void handleGBCommand(const MeshMessage& cmd);

protected:
    // --- BaseChatMesh pure virtual implementations ---
    void onDiscoveredContact(ContactInfo& contact, bool is_new,
                             uint8_t path_len, const uint8_t* path) override;
    ContactInfo* processAck(const uint8_t* data) override;
    void onContactPathUpdated(const ContactInfo& contact) override;
    void onMessageRecv(const ContactInfo& contact, mesh::Packet* pkt,
                       uint32_t sender_timestamp, const char* text) override;
    void onCommandDataRecv(const ContactInfo& contact, mesh::Packet* pkt,
                           uint32_t sender_timestamp, const char* text) override;
    void onSignedMessageRecv(const ContactInfo& contact, mesh::Packet* pkt,
                             uint32_t sender_timestamp,
                             const uint8_t* sender_prefix, const char* text) override;
    uint32_t calcFloodTimeoutMillisFor(uint32_t pkt_airtime_millis) const override;
    uint32_t calcDirectTimeoutMillisFor(uint32_t pkt_airtime_millis,
                                        uint8_t path_len) const override;
    void onSendTimeout() override;
    void onChannelMessageRecv(const mesh::GroupChannel& channel, mesh::Packet* pkt,
                              uint32_t timestamp, const char* text) override;
    uint8_t onContactRequest(const ContactInfo& contact, uint32_t sender_timestamp,
                             const uint8_t* data, uint8_t len, uint8_t* reply) override;
    void onContactResponse(const ContactInfo& contact,
                           const uint8_t* data, uint8_t len) override;

    // --- Storage (SPIFFS-backed) ---
    int  getBlobByKey(const uint8_t key[], int key_len, uint8_t dest_buf[]) override;
    bool putBlobByKey(const uint8_t key[], int key_len, const uint8_t src_buf[], int len) override;

private:
    char node_name_[32];
};

#endif // USE_MESHCORE
