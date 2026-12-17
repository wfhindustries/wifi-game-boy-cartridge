#ifdef USE_MESHCORE

#include "meshcore_bridge.h"
#include "config.h"
#include <SPIFFS.h>
#include <ed_25519.h>  // trigger LDF to compile ed25519 library
#include <helpers/IdentityStore.h>

MeshCoreBridge::MeshCoreBridge(mesh::Radio& radio, mesh::RNG& rng,
                               mesh::RTCClock& rtc, mesh::MeshTables& tables)
    : BaseChatMesh(radio, *new ArduinoMillis(), rng, rtc,
                   *new StaticPoolPacketManager(16), tables)
{
    memset(node_name_, 0, sizeof(node_name_));
}

bool MeshCoreBridge::init(const char* name) {
    strncpy(node_name_, name, sizeof(node_name_) - 1);

    SPIFFS.begin(true);

    // Load or generate node identity
    IdentityStore store(SPIFFS, "/identity");
    if (!store.load("_main", self_id)) {
        self_id = radio_new_identity();
        store.save("_main", self_id);
        Serial.println("[MC] Generated new identity");
    } else {
        Serial.println("[MC] Loaded existing identity");
    }

    // Start radio receive mode
    radio_driver.begin();
    radio_set_params(LORA_FREQ, LORA_BW, LORA_SF, LORA_CR);
    radio_set_tx_power(LORA_TX_POWER);

    // Announce ourselves on the mesh
    mesh::Packet* advert = createSelfAdvert(node_name_);
    if (advert) {
        sendZeroHop(advert, 1200);
    }

    Serial.printf("[MC] MeshCore initialized as '%s'\n", node_name_);
    Serial.printf("[MC] Freq=%.3f BW=%.1f SF=%d CR=%d TX=%ddBm\n",
                  (double)LORA_FREQ, (double)LORA_BW, LORA_SF, LORA_CR, LORA_TX_POWER);
    return true;
}

// =============================================================================
// Game Boy command dispatch
// =============================================================================

void MeshCoreBridge::handleGBCommand(const MeshMessage& cmd) {
    switch (cmd.type) {

    case GB_CMD_SEND_MSG: {
        char text[MAX_TEXT_LEN + 1];
        size_t len = (cmd.length < MAX_TEXT_LEN) ? cmd.length : MAX_TEXT_LEN;
        memcpy(text, cmd.payload, len);
        text[len] = '\0';

        // Broadcast on first channel
        ChannelDetails ch;
        if (getChannel(0, ch)) {
            bool ok = sendGroupMessage(rtc_clock.getCurrentTime(),
                                       ch.channel, node_name_, text, len);
            Serial.printf("[MC] Group send %s: %s\n", ok ? "OK" : "FAIL", text);
        } else {
            Serial.println("[MC] No channel configured");
        }
        break;
    }

    case GB_CMD_REQ_NODES: {
        char buf[MAX_MSG_PAYLOAD];
        int pos = 0;
        ContactInfo ci;
        int n = getNumContacts();
        for (int i = 0; i < n && pos < (int)sizeof(buf) - 40; i++) {
            if (getContactByIdx(i, ci)) {
                int w = snprintf(buf + pos, sizeof(buf) - pos,
                                 "%s,%d\n", ci.name, ci.out_path_len);
                if (w > 0) pos += w;
            }
        }
        MeshMessage resp;
        resp.type = GB_STATUS_NODES;
        resp.length = pos;
        memcpy(resp.payload, buf, pos);
        GBProtocol::sendToGB(resp);
        Serial.printf("[MC] Sent node list (%d contacts)\n", n);
        break;
    }

    case GB_CMD_REQ_CHANNELS: {
        char buf[MAX_MSG_PAYLOAD];
        int pos = 0;
        ChannelDetails ch;
        for (int i = 0; i < MAX_GROUP_CHANNELS && pos < (int)sizeof(buf) - 40; i++) {
            if (getChannel(i, ch) && ch.name[0] != '\0') {
                int w = snprintf(buf + pos, sizeof(buf) - pos,
                                 "%d:%s\n", i, ch.name);
                if (w > 0) pos += w;
            }
        }
        MeshMessage resp;
        resp.type = GB_STATUS_CHANNELS;
        resp.length = pos;
        memcpy(resp.payload, buf, pos);
        GBProtocol::sendToGB(resp);
        break;
    }

    case GB_CMD_REQ_STATUS: {
        char buf[MAX_MSG_PAYLOAD];
        int len = snprintf(buf, sizeof(buf), "N:%d BAT:%dmV",
                           getNumContacts(), board.getBattMilliVolts());
        MeshMessage resp;
        resp.type = GB_STATUS_MSG;
        resp.length = len;
        memcpy(resp.payload, buf, len);
        GBProtocol::sendToGB(resp);
        break;
    }

    default:
        Serial.printf("[MC] Unknown GB command 0x%02X\n", cmd.type);
        break;
    }
}

// =============================================================================
// BaseChatMesh callbacks — mesh events forwarded to the Game Boy
// =============================================================================

void MeshCoreBridge::onDiscoveredContact(ContactInfo& contact, bool is_new,
                                         uint8_t path_len, const uint8_t* path) {
    if (is_new) {
        Serial.printf("[MC] Discovered: %s (hops=%d)\n", contact.name, path_len);
    }
}

ContactInfo* MeshCoreBridge::processAck(const uint8_t* data) {
    // TODO: match ACK to pending outbound message
    return nullptr;
}

void MeshCoreBridge::onContactPathUpdated(const ContactInfo& contact) {
    Serial.printf("[MC] Path updated: %s\n", contact.name);
}

void MeshCoreBridge::onMessageRecv(const ContactInfo& contact, mesh::Packet* pkt,
                                   uint32_t sender_timestamp, const char* text) {
    Serial.printf("[MC] DM from %s: %s\n", contact.name, text);

    char buf[MAX_MSG_PAYLOAD];
    int len = snprintf(buf, sizeof(buf), "%s: %s", contact.name, text);

    MeshMessage msg;
    msg.type = GB_STATUS_MSG;
    msg.length = (len > MAX_MSG_PAYLOAD) ? MAX_MSG_PAYLOAD : len;
    memcpy(msg.payload, buf, msg.length);
    GBProtocol::sendToGB(msg);
}

void MeshCoreBridge::onCommandDataRecv(const ContactInfo& contact, mesh::Packet* pkt,
                                       uint32_t sender_timestamp, const char* text) {
    Serial.printf("[MC] Cmd from %s: %s\n", contact.name, text);
}

void MeshCoreBridge::onSignedMessageRecv(const ContactInfo& contact, mesh::Packet* pkt,
                                         uint32_t sender_timestamp,
                                         const uint8_t* sender_prefix, const char* text) {
    // Display signed messages the same as regular DMs
    onMessageRecv(contact, pkt, sender_timestamp, text);
}

uint32_t MeshCoreBridge::calcFloodTimeoutMillisFor(uint32_t pkt_airtime_millis) const {
    return pkt_airtime_millis * 10;
}

uint32_t MeshCoreBridge::calcDirectTimeoutMillisFor(uint32_t pkt_airtime_millis,
                                                     uint8_t path_len) const {
    return pkt_airtime_millis * 4 * (path_len + 1);
}

void MeshCoreBridge::onSendTimeout() {
    Serial.println("[MC] Send timeout");
}

void MeshCoreBridge::onChannelMessageRecv(const mesh::GroupChannel& channel,
                                          mesh::Packet* pkt,
                                          uint32_t timestamp, const char* text) {
    int idx = findChannelIdx(channel);
    ChannelDetails ch;
    const char* ch_name = "??";
    if (idx >= 0 && getChannel(idx, ch)) {
        ch_name = ch.name;
    }

    Serial.printf("[MC] [%s]: %s\n", ch_name, text);

    MeshMessage msg;
    msg.type = GB_STATUS_MSG;
    int len = snprintf((char*)msg.payload, MAX_MSG_PAYLOAD, "[%s] %s", ch_name, text);
    msg.length = (len > MAX_MSG_PAYLOAD) ? MAX_MSG_PAYLOAD : len;
    GBProtocol::sendToGB(msg);
}

uint8_t MeshCoreBridge::onContactRequest(const ContactInfo& contact,
                                         uint32_t sender_timestamp,
                                         const uint8_t* data, uint8_t len,
                                         uint8_t* reply) {
    return 0; // no reply
}

void MeshCoreBridge::onContactResponse(const ContactInfo& contact,
                                       const uint8_t* data, uint8_t len) {
    Serial.printf("[MC] Response from %s (%d bytes)\n", contact.name, len);
}

// =============================================================================
// SPIFFS-backed blob storage (for contact/channel persistence)
// =============================================================================

int MeshCoreBridge::getBlobByKey(const uint8_t key[], int key_len, uint8_t dest_buf[]) {
    char path[64];
    snprintf(path, sizeof(path), "/mc_%02x%02x",
             key[0], key_len > 1 ? key[1] : 0);
    File f = SPIFFS.open(path, "r");
    if (!f) return 0;
    int len = f.read(dest_buf, MAX_TRANS_UNIT);
    f.close();
    return len;
}

bool MeshCoreBridge::putBlobByKey(const uint8_t key[], int key_len,
                                  const uint8_t src_buf[], int len) {
    char path[64];
    snprintf(path, sizeof(path), "/mc_%02x%02x",
             key[0], key_len > 1 ? key[1] : 0);
    File f = SPIFFS.open(path, "w");
    if (!f) return false;
    f.write(src_buf, len);
    f.close();
    return true;
}

#endif // USE_MESHCORE
