#include "gb_protocol.h"
#include "gb_interface.h"
#include <Arduino.h>

namespace GBProtocol {

QueueHandle_t to_mesh   = nullptr;
QueueHandle_t from_mesh = nullptr;

// =============================================================================
// TX state machine (ESP32 -> Game Boy, read from 0x7FFE)
//
// Flow: IDLE -> STATUS -> LEN_LO -> LEN_HI -> PAYLOAD... -> IDLE
// Each transition happens when the Game Boy reads a byte (tx_consumed fires).
// =============================================================================
enum class TxState { IDLE, STATUS, LEN_LO, LEN_HI, PAYLOAD };

static TxState     tx_state = TxState::IDLE;
static MeshMessage tx_msg;
static uint16_t    tx_idx = 0;

static void advanceTx() {
    switch (tx_state) {
    case TxState::IDLE:
        // Check for queued message
        if (xQueueReceive(from_mesh, &tx_msg, 0) == pdTRUE) {
            GBInterface::tx_byte = tx_msg.type;
            tx_state = TxState::STATUS;
        } else {
            GBInterface::tx_byte = GB_STATUS_NONE;
        }
        break;

    case TxState::STATUS:
        GBInterface::tx_byte = tx_msg.length & 0xFF;
        tx_state = TxState::LEN_LO;
        break;

    case TxState::LEN_LO:
        GBInterface::tx_byte = (tx_msg.length >> 8) & 0xFF;
        tx_state = TxState::LEN_HI;
        break;

    case TxState::LEN_HI:
        if (tx_msg.length > 0) {
            tx_idx = 0;
            GBInterface::tx_byte = tx_msg.payload[0];
            tx_state = TxState::PAYLOAD;
        } else {
            GBInterface::tx_byte = GB_STATUS_NONE;
            tx_state = TxState::IDLE;
        }
        break;

    case TxState::PAYLOAD:
        tx_idx++;
        if (tx_idx < tx_msg.length) {
            GBInterface::tx_byte = tx_msg.payload[tx_idx];
        } else {
            GBInterface::tx_byte = GB_STATUS_NONE;
            tx_state = TxState::IDLE;
            Serial.printf("[PROTO] TX complete (%d bytes)\n", tx_msg.length);
        }
        break;
    }
}

// =============================================================================
// RX state machine (Game Boy -> ESP32, written to 0x7FFF)
//
// Flow: CMD -> LEN_LO -> LEN_HI -> PAYLOAD... -> dispatch -> CMD
// =============================================================================
enum class RxState { CMD, LEN_LO, LEN_HI, PAYLOAD };

static RxState     rx_state = RxState::CMD;
static MeshMessage rx_msg;
static uint16_t    rx_idx = 0;

static void processRxByte(uint8_t byte) {
    switch (rx_state) {
    case RxState::CMD:
        rx_msg.type = byte;
        rx_state = RxState::LEN_LO;
        break;

    case RxState::LEN_LO:
        rx_msg.length = byte;
        rx_state = RxState::LEN_HI;
        break;

    case RxState::LEN_HI:
        rx_msg.length |= ((uint16_t)byte << 8);
        if (rx_msg.length > MAX_MSG_PAYLOAD) {
            Serial.printf("[PROTO] RX length %d exceeds max, clamping\n", rx_msg.length);
            rx_msg.length = MAX_MSG_PAYLOAD;
        }
        rx_idx = 0;
        if (rx_msg.length == 0) {
            xQueueSend(to_mesh, &rx_msg, 0);
            Serial.printf("[PROTO] RX cmd=0x%02X (no payload)\n", rx_msg.type);
            rx_state = RxState::CMD;
        } else {
            rx_state = RxState::PAYLOAD;
        }
        break;

    case RxState::PAYLOAD:
        rx_msg.payload[rx_idx++] = byte;
        if (rx_idx >= rx_msg.length) {
            xQueueSend(to_mesh, &rx_msg, 0);
            Serial.printf("[PROTO] RX cmd=0x%02X (%d bytes)\n", rx_msg.type, rx_msg.length);
            rx_state = RxState::CMD;
        }
        break;
    }
}

// =============================================================================
// Protocol task (pinned to GB_CORE)
// =============================================================================

void task(void* param) {
    (void)param;
    TickType_t last_wake = xTaskGetTickCount();

    while (true) {
        // Drain any bytes received from Game Boy
        uint8_t byte;
        while (GBInterface::rx_ring.pop(byte)) {
            processRxByte(byte);
        }

        // Advance TX when Game Boy has consumed the current byte
        if (GBInterface::tx_consumed) {
            GBInterface::tx_consumed = false;
            advanceTx();
        }

        // If idle and nothing consumed yet, still check for new outgoing msgs
        if (tx_state == TxState::IDLE && !GBInterface::tx_consumed) {
            MeshMessage msg;
            if (xQueuePeek(from_mesh, &msg, 0) == pdTRUE) {
                // Don't dequeue yet -- advanceTx() does that on next consume
                // Just pre-load the status byte so the GB sees it immediately
                GBInterface::tx_byte = msg.type;
            }
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1));
    }
}

// =============================================================================
// Public API
// =============================================================================

void begin() {
    to_mesh   = xQueueCreate(MSG_QUEUE_SIZE, sizeof(MeshMessage));
    from_mesh = xQueueCreate(MSG_QUEUE_SIZE, sizeof(MeshMessage));
    Serial.println("[PROTO] Protocol layer initialized");
}

bool sendToGB(const MeshMessage& msg) {
    if (!from_mesh) return false;
    return xQueueSend(from_mesh, &msg, pdMS_TO_TICKS(100)) == pdTRUE;
}

void printStatus() {
    const char* tx_state_names[] = {"IDLE", "STATUS", "LEN_LO", "LEN_HI", "PAYLOAD"};
    const char* rx_state_names[] = {"CMD", "LEN_LO", "LEN_HI", "PAYLOAD"};
    Serial.printf("[PROTO] TX state: %s  RX state: %s\n",
                  tx_state_names[(int)tx_state],
                  rx_state_names[(int)rx_state]);
    Serial.printf("[PROTO] to_mesh queue: %d/%d  from_mesh queue: %d/%d\n",
                  uxQueueMessagesWaiting(to_mesh), MSG_QUEUE_SIZE,
                  uxQueueMessagesWaiting(from_mesh), MSG_QUEUE_SIZE);
}

} // namespace GBProtocol
