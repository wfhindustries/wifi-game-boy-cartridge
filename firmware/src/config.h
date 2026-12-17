#pragma once

// =============================================================================
// MeshBoy ESP32-S3 Pin Configuration
// Matches PLANNING.md Section 3.2
// =============================================================================

// --- Game Boy Data Bus (D0-D7) via SN74LVC245A level shifter ---
#define PIN_GB_D0           1
#define PIN_GB_D1           2
#define PIN_GB_D2           3
#define PIN_GB_D3           4
#define PIN_GB_D4           5
#define PIN_GB_D5           6
#define PIN_GB_D6           7
#define PIN_GB_D7           8

// --- Game Boy Control ---
#define PIN_GB_A0           9   // R/W select: LOW=read(0x7FFE), HIGH=write(0x7FFF)
#define PIN_GB_CS          10   // Chip select from address decode (active-low)
#define PIN_245_DIR        11   // SN74LVC245A direction: LOW=GB->ESP, HIGH=ESP->GB

// --- SX1262 LoRa Module (SPI) ---
#define PIN_LORA_NSS       12
#define PIN_LORA_SCK       13
#define PIN_LORA_MOSI      14
#define PIN_LORA_MISO      15
#define PIN_LORA_RST       16
#define PIN_LORA_BUSY      17
#define PIN_LORA_DIO1      18

// --- Misc ---
#define PIN_STATUS_LED     21
#define PIN_BATTERY_ADC    38

// =============================================================================
// GB Protocol Command Bytes (GB -> ESP32, written to 0x7FFF)
// =============================================================================
#define GB_CMD_SEND_MSG     0x01    // Send message to mesh (payload follows)
#define GB_CMD_REQ_NODES    0x02    // Request node list
#define GB_CMD_REQ_CHANNELS 0x03    // Request channel info
#define GB_CMD_CHANGE_CH    0x04    // Change active channel
#define GB_CMD_REQ_STATUS   0x10    // Request device status

// =============================================================================
// GB Protocol Status Bytes (ESP32 -> GB, read from 0x7FFE)
// =============================================================================
#define GB_STATUS_NONE      0x00    // No data available
#define GB_STATUS_MSG       0x01    // Incoming message data follows
#define GB_STATUS_NODES     0x02    // Node list data follows
#define GB_STATUS_CHANNELS  0x03    // Channel info follows
#define GB_STATUS_BUSY      0xFF    // ESP32 busy, retry later

// =============================================================================
// FreeRTOS / System Config
// =============================================================================
#define MESH_CORE           0       // Core 0: LoRa mesh engine
#define GB_CORE             1       // Core 1: Game Boy interface

#define GB_TASK_PRIORITY    5       // Higher priority for bus timing
#define MESH_TASK_PRIORITY  3

#define MSG_QUEUE_SIZE     16
#define MAX_MSG_PAYLOAD   200       // Max payload bytes per framed message
