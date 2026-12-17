#include <Arduino.h>
#include "config.h"
#include "gb_interface.h"
#include "gb_protocol.h"

// =============================================================================
// Mesh backend selection (compile-time)
//   USE_MESHCORE  -> real MeshCore on SX1262 (pio run -e esp32s3_meshcore)
//   default       -> StubMeshBridge for Wokwi testing (pio run -e esp32s3)
// =============================================================================

#ifdef USE_MESHCORE
  #include "meshcore_bridge.h"
  static StdRNG fast_rng;
  static SimpleMeshTables tables;
  static MeshCoreBridge meshBridge(radio_driver, fast_rng, rtc_clock, tables);
#else
  #include "mesh_bridge.h"
  static StubMeshBridge meshBridge;
#endif

static TaskHandle_t gbTaskHandle   = nullptr;
static TaskHandle_t meshTaskHandle = nullptr;

// =============================================================================
// FreeRTOS Tasks
// =============================================================================

// Core 1: GB protocol framing (high priority, timing-sensitive)
static void gbProtocolTask(void* param) {
    GBProtocol::task(param);
}

// Core 0: Mesh engine + command dispatch
static void meshTask(void* param) {
    (void)param;

#ifdef USE_MESHCORE
    board.begin();
    if (!radio_init()) {
        Serial.println("[MESH] Radio init FAILED — halting mesh task");
        vTaskDelete(nullptr);
        return;
    }
    fast_rng.begin(radio_get_rng_seed());
    meshBridge.init("MESHBOY");
#else
    meshBridge.begin();
#endif

    MeshMessage cmd;
    while (true) {
        if (xQueueReceive(GBProtocol::to_mesh, &cmd, pdMS_TO_TICKS(10)) == pdTRUE) {
#ifdef USE_MESHCORE
            meshBridge.handleGBCommand(cmd);
#else
            meshBridge.handleCommand(cmd);
#endif
        }
        meshBridge.loop();
#ifdef USE_MESHCORE
        rtc_clock.tick();
#endif
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

// =============================================================================
// Serial command handler (Wokwi / debug)
// =============================================================================

static void printHelp() {
    Serial.println("=== MeshBoy Test Commands ===");
    Serial.println("  help            Show this help");
    Serial.println("  status          Interface & protocol stats");
    Serial.println("  gbr             Simulate GB read from ESP32");
    Serial.println("  gbw <hex>       Simulate GB write byte (e.g. gbw 01)");
    Serial.println("  send <text>     Simulate GB sending a mesh message");
    Serial.println("  nodes           Simulate GB requesting node list");
    Serial.println("  channels        Simulate GB requesting channel info");
    Serial.println("  stat            Simulate GB requesting status");
    Serial.println("  msgrx <text>    Inject a fake incoming mesh message");
    Serial.println("  drain [n]       Simulate n GB reads (default 20)");
}

static void handleSerial(const String& input) {
    if (input.startsWith("help")) {
        printHelp();
    }
    else if (input == "status") {
        Serial.println("--- GB Interface ---");
        Serial.printf("  ISR fires:  %lu\n", GBInterface::isr_count);
        Serial.printf("  TX count:   %lu\n", GBInterface::tx_count);
        Serial.printf("  RX count:   %lu\n", GBInterface::rx_count);
        Serial.printf("  TX byte:    0x%02X\n", GBInterface::tx_byte);
        Serial.printf("  RX pending: %d bytes\n", GBInterface::rx_ring.available());
        GBProtocol::printStatus();
    }
    else if (input == "gbr") {
        GBInterface::simulateRead();
    }
    else if (input.startsWith("gbw ")) {
        uint8_t val = (uint8_t)strtol(input.c_str() + 4, nullptr, 16);
        GBInterface::simulateWrite(val);
    }
    else if (input.startsWith("send ")) {
        // Simulate full framed GB write: CMD + LEN_LO + LEN_HI + payload
        const char* text = input.c_str() + 5;
        uint16_t len = strlen(text);
        GBInterface::simulateWrite(GB_CMD_SEND_MSG);
        GBInterface::simulateWrite(len & 0xFF);
        GBInterface::simulateWrite((len >> 8) & 0xFF);
        for (uint16_t i = 0; i < len; i++) {
            GBInterface::simulateWrite(text[i]);
        }
        Serial.printf("[TEST] Injected GB send: \"%s\" (%d bytes)\n", text, len);
    }
    else if (input == "nodes") {
        GBInterface::simulateWrite(GB_CMD_REQ_NODES);
        GBInterface::simulateWrite(0x00);
        GBInterface::simulateWrite(0x00);
        Serial.println("[TEST] Injected node list request");
    }
    else if (input == "channels") {
        GBInterface::simulateWrite(GB_CMD_REQ_CHANNELS);
        GBInterface::simulateWrite(0x00);
        GBInterface::simulateWrite(0x00);
        Serial.println("[TEST] Injected channel info request");
    }
    else if (input == "stat") {
        GBInterface::simulateWrite(GB_CMD_REQ_STATUS);
        GBInterface::simulateWrite(0x00);
        GBInterface::simulateWrite(0x00);
        Serial.println("[TEST] Injected status request");
    }
    else if (input.startsWith("msgrx ")) {
        const char* text = input.c_str() + 6;
        MeshMessage msg;
        msg.type = GB_STATUS_MSG;
        msg.length = strlen(text);
        if (msg.length > MAX_MSG_PAYLOAD) msg.length = MAX_MSG_PAYLOAD;
        memcpy(msg.payload, text, msg.length);
        GBProtocol::sendToGB(msg);
        Serial.printf("[TEST] Queued incoming mesh msg: \"%s\"\n", text);
    }
    else if (input.startsWith("drain")) {
        int n = 20;
        if (input.length() > 6) n = atoi(input.c_str() + 6);
        if (n < 1) n = 1;
        if (n > 500) n = 500;
        Serial.printf("[TEST] Draining %d reads:\n", n);
        for (int i = 0; i < n; i++) {
            delay(2);
            uint8_t b = GBInterface::tx_byte;
            GBInterface::simulateRead();
            if (b == GB_STATUS_NONE && i > 3) {
                Serial.printf("  ... (idle after %d reads)\n", i);
                break;
            }
        }
    }
    else {
        Serial.printf("Unknown: \"%s\"  (type 'help')\n", input.c_str());
    }
}

// =============================================================================
// Arduino entry points
// =============================================================================

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("=============================");
    Serial.println("  MeshBoy v0.1 :: ESP32-S3");
#ifdef USE_MESHCORE
    Serial.println("  MeshCore LoRa Cartridge");
#else
    Serial.println("  Stub / Wokwi Build");
#endif
    Serial.println("=============================");
    Serial.println();

    pinMode(PIN_STATUS_LED, OUTPUT);
    digitalWrite(PIN_STATUS_LED, LOW);

    GBInterface::begin();
    GBProtocol::begin();

    xTaskCreatePinnedToCore(gbProtocolTask, "gb_proto", 4096, nullptr,
                            GB_TASK_PRIORITY, &gbTaskHandle, GB_CORE);
    xTaskCreatePinnedToCore(meshTask, "mesh", 8192, nullptr,
                            MESH_TASK_PRIORITY, &meshTaskHandle, MESH_CORE);

    Serial.println("[MAIN] All tasks started");
    Serial.println("[MAIN] Type 'help' for test commands");
    Serial.println();

    digitalWrite(PIN_STATUS_LED, HIGH);
}

void loop() {
    if (Serial.available()) {
        String line = Serial.readStringUntil('\n');
        line.trim();
        if (line.length() > 0) {
            handleSerial(line);
        }
    }

    // Heartbeat blink
    static uint32_t last_blink = 0;
    if (millis() - last_blink > 2000) {
        last_blink = millis();
        digitalWrite(PIN_STATUS_LED, !digitalRead(PIN_STATUS_LED));
    }
}
