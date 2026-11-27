# RFID Access Dashboard (Arduino & MFRC522 Web Serial)

A clean, minimal, and modern RFID Access Control Dashboard ready to connect with an **Arduino Uno/Nano** and an **MFRC522 (13.56 MHz RFID/NFC)** reader directly via the **Web Serial API** in the browser.

---

## ✨ Features

1. **Top Bar**:
   - Clean title with glowing status indicators.
   - **Connect Arduino** button with live Web Serial connection management and green/red status indicator (`● Connected` / `● Not Connected`).
   - **Dark / Light Mode** switch with smooth transitions and persistent state.
   - **Audio Feedback** toggle (synthesized high-pitch grant chime, denial buzz, and relay latch sound using Web Audio API).
   - **Arduino Setup** modal with complete wiring schematic and copyable Arduino C++ sketch.

2. **Top Status Cards (Live View)**:
   - **Last Scanned Card**: Displays the scanned UID (e.g., `A4 7B 19 0C`), cardholder name, clearance level, and scan time with a 1-click copy button.
   - **Access Status**: Large, prominent status badge displaying `ACCESS GRANTED` (emerald green) or `ACCESS DENIED` (crimson red) with contextual explanations.
   - **Door Lock Control**: Real-time indication of lock relay state (`Locked` vs `Unlocked`), with simple manual **Lock** and **Unlock** buttons that transmit commands directly to the Arduino over USB.
   - **Test Scan & Simulation**: Fast test buttons allowing full dashboard evaluation and relay animation testing even when the Arduino is unplugged.

3. **Users & Add New Card**:
   - **Authorized Users Ledger**: Clean, searchable list showing Card ID, Cardholder Name, Access Level (`Full Access`, `Guest`, `Staff`, `Admin`), and a Remove button.
   - **Add User Form**: Inputs for Name, Card ID, Access Level, and Department with a **"Use Last Scanned Card"** button to auto-fill the UID from the last card tapped on the reader.
   - **Interactive Tap Test**: 1-click "Tap" button on each user row to simulate scanning that specific card.
   - Persistent storage via `localStorage`.

4. **Activity History**:
   - Live stream of all scans with Timestamp, Card ID, Name, and Status (`Allowed` or `Blocked`).
   - Quick filters: **All**, **Allowed**, and **Blocked** with instant item counts.
   - Single-click **Clear** button and **CSV Audit Export**.

5. **Serial Telemetry Terminal**:
   - Collapsible live serial monitor showing incoming (`< UID:A4 7B 19 0C`) and outgoing (`> UNLOCK`) traffic.
   - Manual command input field for hardware testing and diagnosis.

---

## 🔌 Hardware Wiring Guide (Arduino Uno / Nano + MFRC522)

Connect the **MFRC522 RFID Module** to your Arduino as follows:

| MFRC522 Pin | Arduino Uno / Nano Pin | Description / Caution |
| :--- | :--- | :--- |
| **VCC** | **3.3V** | ⚠️ **DO NOT connect to 5V!** 5V can destroy the RC522 chip. |
| **RST** | **D9** | Reset |
| **GND** | **GND** | Ground |
| **MISO** | **D12** | SPI Master In Slave Out |
| **MOSI** | **D11** | SPI Master Out Slave In |
| **SCK** | **D13** | SPI Serial Clock |
| **SDA (SS)** | **D10** | SPI Slave Select |

### Optional Actuator & Indicator Pins:
| Component | Arduino Pin | Description |
| :--- | :--- | :--- |
| **Relay / Lock** | **D7** | Active-low relay module controlling electronic door strike |
| **Green LED** | **D4** | Access Granted indicator (via 220Ω resistor) |
| **Red LED** | **D5** | Access Denied indicator (via 220Ω resistor) |
| **Buzzer** | **D6** | Piezo buzzer for audio beeps |

---

## ⚡ USB Serial Communication Protocol (9600 Baud)

The dashboard and Arduino communicate over USB Serial using simple text strings:

### Arduino to Dashboard:
- `UID:A4 7B 19 0C` — Emitted when a physical card touches the reader coil.
- `STATUS:LOCKED` — Sent when the lock relay is secured.
- `STATUS:UNLOCKED` — Sent when the lock relay is energized.
- `SYSTEM:READY` — Startup handshake message.

### Dashboard to Arduino:
- `UNLOCK\n` — Triggers pulse-unlock (5 seconds) and sounds the granted chime.
- `LOCK\n` — Secures the door lock relay immediately.
- `DENIED\n` — Triggers triple red flash and denial buzz tone on the Arduino.
- `PING\n` — Heartbeat verification query (replies with `PONG`).

---

## 🚀 How to Run

### Option 1: Run with Node.js Server (Recommended for Web Serial)
Web Serial API requires `localhost` or `https://` in Chromium browsers (Chrome, Edge, Opera, Brave).

```bash
# Navigate to the project directory
cd "C:\Users\Aliad\.gemini\antigravity\scratch\rfid-access-manager"

# Start the local server
npm start
```
Open **[http://localhost:3000](http://localhost:3000)** in Google Chrome or Microsoft Edge.

### Option 2: Open `index.html` Directly
You can also double-click `index.html` to open it directly in your browser. All UI, dark/light modes, user registration, local storage persistence, and simulation test scanning work out of the box.

---

## 📁 Project Structure

```
rfid-access-manager/
├── index.html                           # Modern, responsive SPA dashboard
├── server.js                            # Lightweight Node.js local server
├── package.json                         # Project metadata and start scripts
├── README.md                            # Complete documentation & wiring guide
└── arduino/
    └── rfid_mfrc522_dashboard.ino       # Ready-to-flash Arduino firmware sketch
```
