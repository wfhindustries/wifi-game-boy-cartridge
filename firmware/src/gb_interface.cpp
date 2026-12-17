#include "gb_interface.h"
#include <Arduino.h>

namespace GBInterface {

RingBuffer<uint8_t, 512> rx_ring;
volatile uint8_t tx_byte = GB_STATUS_NONE;
volatile bool tx_consumed = false;
volatile uint32_t isr_count = 0;
volatile uint32_t rx_count = 0;
volatile uint32_t tx_count = 0;

static const int data_pins[8] = {
    PIN_GB_D0, PIN_GB_D1, PIN_GB_D2, PIN_GB_D3,
    PIN_GB_D4, PIN_GB_D5, PIN_GB_D6, PIN_GB_D7
};

// --- Fast GPIO helpers (in IRAM for ISR use) ---
// NOTE: Production firmware should use direct register writes
// (GPIO.out_w1ts / GPIO.out_w1tc / GPIO.in) for sub-microsecond timing.
// These pin-by-pin calls are clear but too slow for real Game Boy bus cycles.

static void IRAM_ATTR setDataBusOutput() {
    for (int i = 0; i < 8; i++) {
        gpio_set_direction((gpio_num_t)data_pins[i], GPIO_MODE_OUTPUT);
    }
    gpio_set_level((gpio_num_t)PIN_245_DIR, 1); // ESP32 -> GB
}

static void IRAM_ATTR setDataBusInput() {
    for (int i = 0; i < 8; i++) {
        gpio_set_direction((gpio_num_t)data_pins[i], GPIO_MODE_INPUT);
    }
    gpio_set_level((gpio_num_t)PIN_245_DIR, 0); // GB -> ESP32
}

static void IRAM_ATTR writeDataBus(uint8_t val) {
    for (int i = 0; i < 8; i++) {
        gpio_set_level((gpio_num_t)data_pins[i], (val >> i) & 1);
    }
}

static uint8_t IRAM_ATTR readDataBus() {
    uint8_t val = 0;
    for (int i = 0; i < 8; i++) {
        val |= (gpio_get_level((gpio_num_t)data_pins[i]) << i);
    }
    return val;
}

// --- ISR: fires on falling edge of CS (Game Boy accessing 0x7FFE/F) ---

static void IRAM_ATTR csInterrupt() {
    isr_count++;
    int a0 = gpio_get_level((gpio_num_t)PIN_GB_A0);

    if (a0 == 0) {
        // 0x7FFE: Game Boy is reading from us
        setDataBusOutput();
        writeDataBus(tx_byte);
        tx_consumed = true;
        tx_count++;
    } else {
        // 0x7FFF: Game Boy is writing to us
        setDataBusInput();
        uint8_t byte = readDataBus();
        rx_ring.push(byte);
        rx_count++;
    }
}

// --- Init ---

void begin() {
    // Data bus defaults to input (high-Z)
    for (int i = 0; i < 8; i++) {
        pinMode(data_pins[i], INPUT);
    }

    // Control pins
    pinMode(PIN_GB_A0, INPUT);
    pinMode(PIN_GB_CS, INPUT_PULLUP);
    pinMode(PIN_245_DIR, OUTPUT);
    digitalWrite(PIN_245_DIR, LOW); // Default direction: GB -> ESP32

    // CS interrupt on falling edge
    attachInterrupt(digitalPinToInterrupt(PIN_GB_CS), csInterrupt, FALLING);

    Serial.println("[GB] Interface initialized");
    Serial.printf("[GB] Data bus: GPIO%d-%d  CS: GPIO%d  A0: GPIO%d  DIR: GPIO%d\n",
                  PIN_GB_D0, PIN_GB_D7, PIN_GB_CS, PIN_GB_A0, PIN_245_DIR);
}

// --- Simulation (no real Game Boy in Wokwi) ---

void simulateRead() {
    Serial.printf("[GB-SIM] GB reads <- 0x%02X\n", tx_byte);
    tx_consumed = true;
    tx_count++;
}

void simulateWrite(uint8_t byte) {
    rx_ring.push(byte);
    rx_count++;
    Serial.printf("[GB-SIM] GB writes -> 0x%02X\n", byte);
}

} // namespace GBInterface
