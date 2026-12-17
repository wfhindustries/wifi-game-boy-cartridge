#pragma once

#include <cstdint>
#include "config.h"
#include "ring_buffer.h"

// Low-level Game Boy bus interface.
// Handles GPIO configuration, ISR for CS pin, and raw byte exchange.
// The ISR fires on each Game Boy memory access to 0x7FFE or 0x7FFF.

namespace GBInterface {

void begin();

// --- Raw byte buffers (shared between ISR and protocol task) ---

// Bytes received from Game Boy (GB writes to 0x7FFF)
extern RingBuffer<uint8_t, 512> rx_ring;

// Next byte to serve when Game Boy reads 0x7FFE
extern volatile uint8_t tx_byte;

// Set true by ISR/sim after GB reads a byte; protocol task clears it
// after advancing the TX state machine.
extern volatile bool tx_consumed;

// --- Simulation helpers (for Wokwi serial testing) ---
void simulateRead();
void simulateWrite(uint8_t byte);

// --- Stats ---
extern volatile uint32_t isr_count;
extern volatile uint32_t rx_count;
extern volatile uint32_t tx_count;

} // namespace GBInterface
