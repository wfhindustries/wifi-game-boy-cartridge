#pragma once

#include <cstdint>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "config.h"

// Framed message exchanged between GB protocol layer and mesh bridge.
// Wire format (both directions):
//   Byte 0:    command/status type
//   Byte 1:    payload length (low)
//   Byte 2:    payload length (high)
//   Byte 3..N: payload data
struct MeshMessage {
    uint8_t  type;
    uint16_t length;
    uint8_t  payload[MAX_MSG_PAYLOAD];
};

namespace GBProtocol {

void begin();

// FreeRTOS task entry point (runs on GB_CORE)
void task(void* param);

// Inter-core queues
extern QueueHandle_t to_mesh;    // Commands assembled from GB -> mesh task
extern QueueHandle_t from_mesh;  // Responses from mesh -> GB

// Queue a message for transmission to the Game Boy
bool sendToGB(const MeshMessage& msg);

void printStatus();

} // namespace GBProtocol
