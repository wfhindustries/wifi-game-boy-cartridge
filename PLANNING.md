# Game Boy Meshtastic LoRa Cartridge — Master Planning Document

**Project Codename:** MeshBoy
**Revision:** 0.1 DRAFT
**Date:** 2026-02-16

---

## 1. Project Overview

MeshBoy is a custom Game Boy cartridge that integrates an ESP32-S3 microcontroller with an SX1262 LoRa radio module to run Meshtastic firmware. The Game Boy serves as a dedicated display and input terminal for the Meshtastic mesh network, communicating with the ESP32 through a memory-mapped interface. The cartridge is designed to fit a standard original Game Boy (DMG) or Game Boy Pocket cartridge slot.

### 1.1 Design Philosophy

Rather than attempting to have the ESP32 emulate the entire cartridge ROM (which fails due to GPIO timing constraints), this design follows the proven hybrid approach pioneered by Sebastian Staacks' WiFi Game Boy Cartridge project. A standard EEPROM holds the Game Boy program, while only two memory addresses are mapped to the ESP32 for bidirectional data exchange. This allows the ESP32 to dedicate nearly all of its processing time to Meshtastic and LoRa mesh duties.

### 1.2 Goals

- Run Meshtastic on an ESP32-S3 within a Game Boy cartridge form factor
- Display incoming mesh messages, node lists, and channel info on the Game Boy's 160×144 screen
- Compose and send messages via the Game Boy's D-pad and buttons using an on-screen keyboard
- Operate as a fully functional Meshtastic node with LoRa mesh networking
- Maintain battery life sufficient for portable field use
- Produce a PCB that can be manufactured and assembled via JLCPCB or similar

### 1.3 Non-Goals (v1.0)

- Bluetooth or WiFi connectivity from the ESP32 to external devices (LoRa only for v1.0)
- GPS integration on the cartridge itself (may be added in v2.0)
- Game Boy Color enhanced features (target DMG compatibility first)
- Playing commercial Game Boy ROMs

---

## 2. System Architecture

### 2.1 Block Diagram

```
┌─────────────────────────────────────────────────────────┐
│                   GAME BOY CARTRIDGE PCB                │
│                                                         │
│  ┌──────────┐    ┌────────────────┐    ┌─────────────┐  │
│  │  32KB     │    │  Address       │    │             │  │
│  │  EEPROM   │◄───│  Decode Logic  │◄───│  Game Boy   │  │
│  │  (AT28C256)│    │  (74HC gates)  │    │  Edge       │  │
│  └──────────┘    └───────┬────────┘    │  Connector  │  │
│                          │             │  (32-pin)   │  │
│                          │ CS + CLK    │             │  │
│                          ▼             └──────┬──────┘  │
│  ┌──────────────────────────────┐             │         │
│  │         ESP32-S3-WROOM-1     │◄────────────┘         │
│  │                              │    Data Bus (D0-D7)   │
│  │  - Meshtastic Firmware       │    via level shifter  │
│  │  - LoRa packet handling      │                       │
│  │  - Message queue/buffer      │    ┌───────────────┐  │
│  │  - GB protocol handler       │    │ SN74LVC245    │  │
│  │                              │◄──►│ Level Shifters │  │
│  └──────────┬───────────────────┘    │ (×1-2)        │  │
│             │ SPI                     └───────────────┘  │
│             ▼                                           │
│  ┌──────────────────────┐     ┌──────────────────────┐  │
│  │  SX1262 LoRa Module  │     │  Power Management    │  │
│  │  (e.g. E22-900M30S   │     │                      │  │
│  │   or EBYTE module)   │     │  LiPo 3.7V 500mAh+  │  │
│  │                      │     │  MCP73831 charger    │  │
│  └──────────┬───────────┘     │  AP2112 3.3V LDO    │  │
│             │                 │  USB-C charge port   │  │
│             ▼                 └──────────────────────┘  │
│  ┌──────────────────────┐                               │
│  │  U.FL / SMA Antenna  │                               │
│  │  Connector           │                               │
│  └──────────────────────┘                               │
│                                                         │
└─────────────────────────────────────────────────────────┘
```

### 2.2 Memory Map (Game Boy Side)

| Address Range     | Device         | Purpose                          |
|-------------------|----------------|----------------------------------|
| 0x0000 – 0x7FFD   | EEPROM (28C256) | Game Boy program ROM (32KB - 2)  |
| 0x7FFE            | ESP32 (read)    | GB reads one byte from ESP32     |
| 0x7FFF            | ESP32 (write)   | GB writes one byte to ESP32      |
| 0x8000 – 0x9FFF   | GB internal     | VRAM                             |
| 0xA000 – 0xBFFF   | Not used        | External RAM (unused in v1.0)    |
| 0xC000 – 0xFFFE   | GB internal     | WRAM, OAM, I/O, HRAM            |

### 2.3 Address Decode Logic

The address decode circuit must detect when the Game Boy accesses 0x7FFE or 0x7FFF and route those accesses to the ESP32 instead of the EEPROM. Both addresses share a common property: A1–A14 are all high, and only A0 differs between read and write.

Required logic:
- 13-input AND on A1–A13 (all high) to detect the 0x7FFx region
- Combined with active-low active ROM chip select (directly active during cartridge access)
- Active-low directly active directly directly directly directly results in directly directly directly...

Simplified approach using a 74HC30 (8-input NAND) plus a 74HC08 (AND gates):
- Gate A14, A13, A12, A11, A10, A9, A8, A7 → 74HC30
- Gate A6, A5, A4, A3, A2, A1 → chain 74HC08 AND gates
- Final AND of both results + active CS → ESP32 chip select
- A0 passed through to ESP32 to distinguish read (0x7FFE) vs. write (0x7FFF)

Alternatively, a single GAL16V8 PLD could handle all decode logic in one chip.

### 2.4 Data Flow: ESP32 ↔ Game Boy

Communication is byte-at-a-time through the two mapped addresses. A simple framing protocol is needed:

```
Game Boy reads 0x7FFE repeatedly to receive data:
  Byte 0: Status/command byte
           0x00 = no data available
           0x01 = message data follows
           0x02 = node list data follows
           0x03 = channel info follows
           0xFF = ESP32 busy
  Byte 1: Payload length (low byte)
  Byte 2: Payload length (high byte)
  Bytes 3–N: Payload data

Game Boy writes to 0x7FFF to send data:
  Byte 0: Command byte
           0x01 = send message (payload follows)
           0x02 = request node list
           0x03 = request channel info
           0x04 = change channel
           0x10 = request status
  Byte 1: Payload length (low byte)
  Byte 2: Payload length (high byte)
  Bytes 3–N: Payload data
```

The ESP32 uses an interrupt triggered by the gated clock/CS signal to wake from its mesh processing loop, exchange one byte, then return to LoRa duties. The Game Boy-side code handles retries and back-off.

---

## 3. Hardware Design

### 3.1 Bill of Materials (Key Components)

| Ref  | Component                    | Package        | Notes                                      |
|------|------------------------------|----------------|--------------------------------------------|
| U1   | ESP32-S3-WROOM-1 (N8R2)     | Module         | 8MB flash, 2MB PSRAM, dual-core 240MHz     |
| U2   | SX1262 LoRa Module          | Module         | EBYTE E22-900M30S or Waveshare SX1262      |
| U3   | AT28C256 EEPROM             | DIP-28 / SOIC-28 | 32KB, holds GB ROM. Socketed for dev.    |
| U4   | SN74LVC245A                 | TSSOP-20       | 8-bit level shifter, 3.3V ↔ 5V, data bus  |
| U5   | SN74LVC245A                 | TSSOP-20       | Level shifter for address decode signals   |
| U6   | 74HC30                      | SOIC-14        | 8-input NAND for address decode            |
| U7   | 74HC08                      | SOIC-14        | Quad 2-input AND for address decode        |
| U8   | AP2112K-3.3                 | SOT-23-5       | 3.3V LDO regulator, 600mA                 |
| U9   | MCP73831                    | SOT-23-5       | LiPo charge controller                    |
| J1   | Game Boy edge connector     | PCB edge       | 32-pin, 2.54mm pitch (directly on PCB edge)|
| J2   | U.FL antenna connector      | SMD            | For external LoRa antenna                 |
| J3   | USB-C connector             | SMD            | Charging and ESP32 programming             |
| BT1  | LiPo battery                | Pouch          | 3.7V, 500–800mAh depending on fit         |

### 3.2 ESP32-S3 Pin Assignment

| ESP32 GPIO | Function             | Direction | Notes                           |
|------------|----------------------|-----------|----------------------------------|
| GPIO1      | GB Data D0           | Bidir     | Via level shifter U4             |
| GPIO2      | GB Data D1           | Bidir     | Via level shifter U4             |
| GPIO3      | GB Data D2           | Bidir     | Via level shifter U4             |
| GPIO4      | GB Data D3           | Bidir     | Via level shifter U4             |
| GPIO5      | GB Data D4           | Bidir     | Via level shifter U4             |
| GPIO6      | GB Data D5           | Bidir     | Via level shifter U4             |
| GPIO7      | GB Data D6           | Bidir     | Via level shifter U4             |
| GPIO8      | GB Data D7           | Bidir     | Via level shifter U4             |
| GPIO9      | GB A0 (R/W select)   | Input     | Distinguishes 0x7FFE vs 0x7FFF  |
| GPIO10     | GB CS (from decode)  | Input     | Active-low, triggers interrupt   |
| GPIO11     | 245 DIR control      | Output    | Sets level shifter direction     |
| GPIO12     | SX1262 NSS           | Output    | LoRa SPI chip select             |
| GPIO13     | SX1262 SCK           | Output    | LoRa SPI clock                   |
| GPIO14     | SX1262 MOSI          | Output    | LoRa SPI data out                |
| GPIO15     | SX1262 MISO          | Input     | LoRa SPI data in                 |
| GPIO16     | SX1262 RESET         | Output    | LoRa module reset                |
| GPIO17     | SX1262 BUSY          | Input     | LoRa module busy signal          |
| GPIO18     | SX1262 DIO1          | Input     | LoRa interrupt                   |
| GPIO19     | USB D-               | Bidir     | Native USB for programming       |
| GPIO20     | USB D+               | Bidir     | Native USB for programming       |
| GPIO21     | Status LED            | Output    | General status indicator         |
| GPIO38     | Battery ADC           | Input     | Battery voltage monitoring       |

### 3.3 Power Budget Estimate

| Subsystem                  | Active Current | Sleep/Idle Current |
|----------------------------|----------------|--------------------|
| ESP32-S3 (WiFi off, CPU)   | ~80mA          | ~5mA (light sleep) |
| SX1262 TX (22dBm)          | ~120mA         | ~1µA (sleep)       |
| SX1262 RX                  | ~5mA           | —                  |
| EEPROM                     | ~15mA          | ~1µA (standby)     |
| Logic ICs                  | ~5mA           | ~1mA               |
| Level shifters             | ~5mA           | ~1mA               |
| **Total (active TX)**      | **~230mA**     | —                  |
| **Total (RX/idle mesh)**   | **~110mA**     | —                  |
| **Total (GB off, mesh RX)**| —              | **~12mA**          |

With a 500mAh LiPo: approximately 4–5 hours active use, longer with duty cycling.

### 3.4 PCB Specifications

- **Dimensions:** ~57mm × 65mm (standard GB cartridge)
- **Layers:** 4-layer (signal / GND / power / signal) recommended for LoRa RF
- **Thickness:** 1.0mm (to fit cartridge slot)
- **Edge connector:** Gold-plated fingers, 32-pin, 2.54mm pitch
- **Antenna:** U.FL connector routed to board edge, keep ground plane clear under antenna trace
- **RF considerations:** 50Ω impedance-matched trace from SX1262 to U.FL, ground plane unbroken under RF section
- **Mounting:** Designed to fit inside standard Game Boy cartridge shell (or 3D-printed enclosure with antenna cutout)

---

## 4. Software Architecture

### 4.1 ESP32-S3 Firmware

The ESP32 runs a modified or stripped-down version of Meshtastic firmware. The dual-core ESP32-S3 is ideal here:

**Core 0 — LoRa Mesh Engine:**
- Standard Meshtastic protocol handling
- LoRa TX/RX via SX1262
- Mesh routing, node discovery, encryption
- Message queue management

**Core 1 — Game Boy Interface Handler:**
- High-priority interrupt service routine on GB CS pin
- Byte exchange with Game Boy via memory-mapped registers
- Message serialization/deserialization for GB protocol
- Buffer management (incoming/outgoing message queues)

The interrupt handler on Core 1 must be tight and fast. When the CS pin goes low:

```c
void IRAM_ATTR gb_cs_interrupt() {
    uint8_t a0 = gpio_get_level(GPIO_GB_A0);
    if (a0 == 0) {
        // 0x7FFE — Game Boy is reading from us
        gpio_set_direction_bulk(DATA_PINS, GPIO_MODE_OUTPUT);
        gpio_set_level_bulk(DATA_PINS, tx_buffer[tx_index++]);
    } else {
        // 0x7FFF — Game Boy is writing to us
        gpio_set_direction_bulk(DATA_PINS, GPIO_MODE_INPUT);
        rx_buffer[rx_index++] = gpio_get_bulk(DATA_PINS);
    }
}
```

#### 4.1.1 Meshtastic Integration Options

Three approaches, in order of preference:

1. **Meshtastic device firmware fork** — Fork the official Meshtastic-device repo, add a new "GameBoy" display driver and input handler. This gives full Meshtastic compatibility and OTA updates. Requires writing a platform HAL for the GB interface.

2. **Meshtastic Python CLI bridge** — Run MicroPython on the ESP32 with the Meshtastic Python library. Simpler development but heavier memory usage and potentially slower.

3. **Custom minimal implementation** — Implement only the core Meshtastic protocol (protobuf messages, LoRa modem config, encryption) without the full firmware stack. Lightest weight but hardest to maintain compatibility.

**Recommendation:** Option 1. Meshtastic already supports ESP32-S3 with SX1262, and the codebase has a well-defined display/input abstraction. Adding a "GB terminal" display driver is the cleanest path.

### 4.2 Game Boy ROM Software

The Game Boy program is written in C using GBDK-2020 (Game Boy Development Kit) and compiled to a standard GB ROM that fits in 32KB. It is flashed onto the AT28C256 EEPROM.

#### 4.2.1 UI Screens

**Screen 1 — Splash / Status**
```
┌────────────────────┐
│    ░█▄█░█▀▀░█▀▀░█░█│
│    ░█░█░█▀▀░▀▀█░█▀█│
│    ░▀░▀░▀▀▀░▀▀▀░▀░▀│
│     ══ MeshBoy ══   │
│                      │
│  Nodes: 7            │
│  Channel: LongFast   │
│  Battery: 78%        │
│  SNR: -12.5 dB       │
│                      │
│  A:Messages B:Nodes  │
│  START:Settings      │
│  SELECT:Channels     │
└────────────────────┘
```

**Screen 2 — Message List**
```
┌────────────────────┐
│ ≡ Messages  CH:Long │
│─────────────────────│
│►KD5ABC    2m ago    │
│ hey anyone on?      │
│─────────────────────│
│ N0CALL    5m ago    │
│ yeah im here        │
│─────────────────────│
│ KD5ABC    5m ago    │
│ testing meshboy     │
│                      │
│ A:Open  B:Back      │
│ START:Compose       │
└────────────────────┘
```

**Screen 3 — Compose Message (On-Screen Keyboard)**
```
┌────────────────────┐
│ To: LongFast        │
│┌──────────────────┐ │
││hello from my      │ │
││gameboy_           │ │
│└──────────────────┘ │
│                      │
│ a b c d e f g h i j │
│ k l m n o p q r s t │
│ u v w x y z . ! ?   │
│ [123] [SPC] [DEL]   │
│                      │
│ A:Select B:Back     │
│ START:Send          │
└────────────────────┘
```

**Screen 4 — Node List**
```
┌────────────────────┐
│ ≡ Nodes (7)         │
│─────────────────────│
│►KD5ABC   SNR:-6    │
│ N0CALL   SNR:-12   │
│ W5XYZ    SNR:-18   │
│ MESHBOY  SNR:--    │
│ VE3ABC   SNR:-22   │
│ K4DEF    SNR:-9    │
│ WB8GHI   SNR:-15   │
│                      │
│ A:Details B:Back    │
│ ▲▼:Scroll           │
└────────────────────┘
```

**Screen 5 — Settings**
```
┌────────────────────┐
│ ≡ Settings          │
│─────────────────────│
│►Region: US915       │
│ TX Power: 22 dBm    │
│ Hop Limit: 3        │
│ Node Name: MESHBOY  │
│ Display:            │
│   Contrast: ████░░  │
│   Backlight: On     │
│ About                │
│                      │
│ A:Edit  B:Back      │
└────────────────────┘
```

#### 4.2.2 Game Boy Software Structure

```
src/
├── main.c              # Entry point, main loop, screen router
├── gb_esp_comm.c       # Byte-level protocol with ESP32 (r/w 0x7FFE/F)
├── gb_esp_comm.h
├── protocol.c          # Message framing, serialization, checksums
├── protocol.h
├── ui/
│   ├── screen_splash.c
│   ├── screen_messages.c
│   ├── screen_compose.c
│   ├── screen_nodes.c
│   ├── screen_settings.c
│   └── keyboard.c      # On-screen keyboard input handler
├── gfx/
│   ├── font.c          # Custom 8×8 font tiles
│   ├── icons.c         # UI icons (antenna, battery, etc.)
│   └── tiles.h
└── util/
    ├── ring_buffer.c   # Circular buffer for incoming data
    └── timer.c         # VBlank timing utilities
```

#### 4.2.3 Development Toolchain

- **GBDK-2020** — C compiler targeting Game Boy Z80
- **rgbds** — Assembler/linker (alternative or supplement)
- **BGB** or **SameBoy** — Emulators for testing (with serial I/O stub)
- **TL866II+** or custom programmer — For flashing AT28C256 EEPROM
- **Hardware testing** — Real DMG with cartridge + logic analyzer on bus

---

## 5. Mechanical Design

### 5.1 Cartridge Shell

Two options:

**Option A — Modified OEM Shell:**
- Harvest a donor cartridge shell
- Dremel out material for antenna connector and USB-C port
- Requires careful internal clearance for LiPo

**Option B — 3D Printed Shell (recommended for dev):**
- Based on existing Game Boy cartridge 3D models (e.g., DomesticHacks model on Thingiverse)
- Modified to include:
  - Antenna connector cutout (top edge)
  - USB-C port cutout (top edge, opposite side)
  - Battery compartment
  - Status LED light pipe
  - Thicker rear shell to accommodate LiPo

### 5.2 Antenna Considerations

The LoRa antenna must protrude from or connect externally to the cartridge. Options:

1. **U.FL to SMA pigtail** — Route a short cable out of the cartridge to a small external antenna. Best performance.
2. **PCB trace antenna** — Meander antenna on the PCB edge. Saves space but significantly worse performance, especially inside a plastic shell near the Game Boy's metal shielding.
3. **Flexible PCB antenna** — Stick-on antenna inside the cartridge shell lid. Moderate performance.

**Recommendation:** U.FL connector on PCB, short pigtail to a small stubby 915MHz antenna mounted on the top of the cartridge shell. This is the approach most Meshtastic devices use and gives acceptable range.

---

## 6. Development Phases

### Phase 1 — Proof of Concept (Breadboard)

**Duration:** 2–3 weeks
**Goal:** Verify ESP32 ↔ Game Boy communication works

- [ ] Wire an ESP32-S3 devkit to a Game Boy cartridge breakout board
- [ ] Implement address decode logic on breadboard with 74HC gates
- [ ] Flash a minimal test ROM onto AT28C256 via programmer
- [ ] Test ROM reads a byte from 0x7FFE and displays it on screen
- [ ] ESP32 responds to CS interrupt and serves a test byte
- [ ] Confirm reliable bidirectional byte transfer
- [ ] Measure timing with logic analyzer, verify no bus conflicts

**Key risk to retire:** Can the ESP32-S3 respond to the interrupt fast enough? The Staacks project proved it works with the ESP8266 (80MHz), so the S3 at 240MHz should be fine, but we need to confirm with LoRa firmware also running.

### Phase 2 — LoRa Integration (Devkit)

**Duration:** 2–3 weeks
**Goal:** Meshtastic running on ESP32, sending data to Game Boy

- [ ] Get Meshtastic firmware building for ESP32-S3 + SX1262
- [ ] Wire SX1262 module to ESP32 devkit via SPI
- [ ] Confirm Meshtastic mesh connectivity with other nodes
- [ ] Implement Game Boy display driver in Meshtastic codebase
- [ ] Serialize incoming messages to the GB framing protocol
- [ ] Test: receive a message on the mesh, see it on GB screen

### Phase 3 — Game Boy UI Development

**Duration:** 3–4 weeks
**Goal:** Full terminal UI on Game Boy

- [ ] Set up GBDK-2020 build environment
- [ ] Implement custom font rendering (8×8 monospace)
- [ ] Build screen framework (splash, messages, compose, nodes, settings)
- [ ] Implement on-screen keyboard with D-pad navigation
- [ ] Build communication protocol layer (framing, checksums, retries)
- [ ] Test all screens in emulator with serial I/O stub
- [ ] Integration test: compose message on GB → send via LoRa → confirm on other node

### Phase 4 — PCB Design (KiCad)

**Duration:** 2–3 weeks
**Goal:** Production-ready cartridge PCB

- [ ] Create KiCad schematic with all subsystems
- [ ] Component selection finalized (JLCPCB parts library preferred)
- [ ] Design 4-layer PCB to Game Boy cartridge dimensions
- [ ] Route RF section with proper impedance matching
- [ ] Add USB-C with ESD protection
- [ ] Add LiPo charging circuit
- [ ] DRC and ERC clean
- [ ] Generate Gerbers, BOM, and pick-and-place files
- [ ] Peer review of design

### Phase 5 — Prototype Build

**Duration:** 2–3 weeks (including PCB fab lead time)
**Goal:** First working cartridge

- [ ] Order PCBs from JLCPCB (or OSH Park for US-based quick turn)
- [ ] Order components (Mouser/DigiKey/LCSC)
- [ ] Assemble first board (reflow oven or hot air)
- [ ] Flash EEPROM with GB ROM
- [ ] Flash ESP32 via USB-C
- [ ] Power-on test: does the Game Boy boot?
- [ ] End-to-end test: full Meshtastic messaging through Game Boy UI
- [ ] 3D print cartridge shell, fit check

### Phase 6 — Testing and Refinement

**Duration:** 2–4 weeks
**Goal:** Field-ready device

- [ ] Range testing (compare to standard Meshtastic T-Beam)
- [ ] Battery life testing under various duty cycles
- [ ] Stress test: continuous mesh traffic for hours
- [ ] Fix bugs in GB UI
- [ ] Optimize power management (sleep modes, duty cycling)
- [ ] Finalize cartridge shell design
- [ ] Write user documentation
- [ ] Publish open-source release (hardware + firmware + GB ROM)

---

## 7. Risk Register

| # | Risk | Impact | Likelihood | Mitigation |
|---|------|--------|------------|------------|
| 1 | ESP32 interrupt latency too high with Meshtastic running | High | Low | Dedicate Core 1 to GB interface with highest priority interrupt. Fallback: use the Staacks "discard first byte, retry" approach. |
| 2 | LoRa antenna performance degraded inside cartridge | Medium | Medium | Use external antenna via U.FL. Keep ground plane intact. Test with VNA. |
| 3 | Power consumption exceeds LiPo capacity for useful runtime | Medium | Medium | Implement aggressive duty cycling. Allow USB-C tethered operation. Consider larger battery with thicker shell. |
| 4 | PCB doesn't fit cartridge slot (thickness/tolerance) | Medium | Low | Order 1.0mm PCB. Test edge connector fit with donor cartridge PCB first. Gold finger plating spec matches GB slot. |
| 5 | EEPROM programming becomes tedious during development | Low | High | Add ISP header for in-circuit EEPROM programming. Alternatively, investigate having ESP32 program the EEPROM via bus takeover. |
| 6 | Meshtastic firmware too large or complex to modify | Medium | Low | Start with Meshtastic device firmware fork. If too complex, fall back to minimal custom LoRa implementation using RadioLib. |
| 7 | Game Boy bus contention between EEPROM and ESP32 | High | Low | Address decode logic must cleanly deselect EEPROM when ESP32 is addressed. Verify with logic analyzer. |
| 8 | USB-C and LiPo charging interferes with GB power rail | Medium | Medium | Isolate power domains. GB 5V powers only the level shifters. ESP32 and LoRa run from LiPo/USB via LDO. |

---

## 8. Reference Projects and Resources

### 8.1 Key Prior Art

| Project | Author | Relevance |
|---------|--------|-----------|
| WiFi Game Boy Cartridge | Sebastian Staacks | Primary inspiration. EEPROM + ESP8266 hybrid design, address decode with discrete logic, open-source hardware and software. |
| WIFI Game Boy Cartridge | davedarko (Hackaday.io) | Early ESP32 attempt, documented the timing challenges of full cartridge emulation. |
| Meshtastic | meshtastic.org | Target firmware platform, ESP32-S3 + SX1262 reference designs. |
| GBDK-2020 | github.com/gbdk-2020 | Game Boy C development kit, active fork with modern tooling. |
| GB-LINK-CABLE | various | Alternative communication path if cartridge approach fails. |

### 8.2 Documentation and Datasheets

- Pan Docs (gbdev.io) — Definitive Game Boy hardware reference
- ESP32-S3 Technical Reference Manual — Espressif
- SX1262 Datasheet — Semtech
- AT28C256 Datasheet — Microchip/Atmel
- SN74LVC245A Datasheet — Texas Instruments
- Meshtastic Protocol Documentation — meshtastic.org/docs
- KiCad Game Boy Cartridge Edge Connector footprint — various community libraries

### 8.3 Tools Required

| Tool | Purpose |
|------|---------|
| KiCad 8.x | Schematic and PCB design |
| GBDK-2020 | Game Boy ROM compilation |
| ESP-IDF or PlatformIO | ESP32 firmware development |
| BGB / SameBoy | Game Boy emulator for testing |
| TL866II+ programmer | EEPROM flashing |
| Logic analyzer (Saleae etc.) | Bus debugging |
| Reflow oven or hot air station | PCB assembly |
| 3D printer | Cartridge shell prototyping |
| VNA (NanoVNA) | Antenna impedance verification |

---

## 9. Future Enhancements (v2.0+)

- **GPS module** — Add a small GPS (e.g., L76K) for position reporting on the mesh
- **Game Boy Color support** — Use the GBC's double-speed CPU and color palette for richer UI
- **Bluetooth** — Enable ESP32 BLE for phone connectivity (Meshtastic app bridge)
- **ESP32 as full cartridge emulator** — With the Staacks EEPROM eliminated, use ESP32 + small FPGA (ICE40) to serve the entire ROM from flash, enabling OTA Game Boy ROM updates
- **Game Boy Printer integration** — Print received messages on a Game Boy Printer via link cable passthrough
- **Encryption key management UI** — Manage Meshtastic channel keys from the Game Boy interface
- **Solar charging** — Small solar cell on the back of the cartridge for extended field use
- **War driving mode** — Log all received mesh traffic with timestamps to ESP32 flash for later analysis

---

## 10. Open Questions

1. **EEPROM vs. flash for GB ROM:** Should we use a parallel NOR flash (SST39SF010) instead of EEPROM for faster programming and larger capacity? 32KB may be tight for a full UI.
2. **Meshtastic fork vs. RadioLib:** Is it worth maintaining a Meshtastic fork, or should we use RadioLib for a lighter custom implementation that's easier to maintain?
3. **Power architecture:** Should the Game Boy's 5V rail power anything, or should we run entirely from the LiPo? Running from LiPo simplifies things but means the cartridge needs to be charged separately.
4. **ESP32-S3 vs. ESP32-C6:** The C6 has 802.15.4 (Thread/Zigbee) which could be interesting for future mesh protocols, but the S3 has more GPIO and is better supported by Meshtastic.
5. **Legal/regulatory:** Does this need FCC certification for the LoRa transmitter? Meshtastic modules are typically pre-certified, but a custom PCB with an SX1262 directly may not be.
6. **Game Boy Pocket vs. DMG:** The Pocket runs on 2× AAA batteries (3V) vs. the DMG's 4× AA (6V). The cartridge edge connector voltage differs. Which do we target first?

---

*This is a living document. Last updated 2026-02-16.*