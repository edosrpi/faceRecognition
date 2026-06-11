# BLE Proximity Authentication for VATS

## What is BLE?

**BLE (Bluetooth Low Energy)** is a wireless communication protocol optimized for short-range, low-power data exchange. It's the same technology used in fitness trackers, smartwatches, key finders (Tile, AirTag), and wireless earbuds.

Key characteristics:
- **Range**: 1–30 meters (depending on power, obstacles)
- **Power**: Micro-amps in sleep, milli-amps during transmission
- **Cost**: $0–3 per device (built into most phones, $3 for standalone beacons)
- **Ubiquity**: Every modern smartphone has BLE built-in

---

## How BLE Proximity Authentication Works in VATS

### The Basic Concept

1. **The owner carries a BLE beacon** — this could be:
   - Their smartphone (which they already carry)
   - A dedicated BLE tag/keychain (like a Tile tracker, $3)
   - A custom BLE fob built into their existing car key

2. **The VATS module constantly scans for the beacon** — when the car is parked and sleeping, the ESP32 is in deep sleep, drawing only 5 µA. It wakes up periodically (e.g., every 500ms) to scan for BLE advertisements.

3. **When the owner approaches the car**:
   - Their phone/beacon broadcasts a BLE advertisement packet
   - The ESP32 detects the beacon's unique MAC address or UUID
   - The signal strength (RSSI) is measured — stronger signal = closer proximity
   - If the beacon is within ~2 meters (driver seat proximity), the system knows the owner is present

4. **Authentication decision**:
   - **Beacon detected + strong signal** → Owner is in the driver's seat → **Proceed to face recognition**
   - **Beacon detected + weak signal** → Owner is near the car but not in the seat → **Require face + voice**
   - **No beacon detected** → Owner's phone/keychain is not present → **Require face + voice + challenge** (or deny access entirely)

---

## Why BLE Fits This Project Perfectly

### 1. **Zero User Friction**
The owner doesn't need to do anything differently. They already carry their phone. They already have their car keys. BLE authentication happens automatically in the background.

**Contrast with face recognition alone**: The owner must sit perfectly still, face the camera, wait for processing. BLE is instant and invisible.

### 2. **Defeats the "Stolen Keys" Attack**
In a relay attack, thieves amplify the key fob signal from inside the owner's house to start the car. But they can't relay the owner's *phone* — the phone is still in the house. BLE proximity to the driver seat is a strong indicator that the legitimate owner is actually present, not just their key fob signal.

### 3. **Works in Complete Darkness**
Face recognition struggles at night without IR illumination (which gives away the camera location). BLE works equally well day or night — it's radio waves, not light.

### 4. **Cannot Be Jammed Selectively**
A thief could jam all BLE frequencies, but this would also jam their own relay attack equipment. And jamming BLE would prevent the car from starting at all, which is actually a *win* for the owner (thief gives up and leaves).

### 5. **Extremely Low Power**
BLE scanning can be done in bursts of ~10ms every 500ms. The ESP32 can deep-sleep between scans. Average current draw: **~50 µA** — a car battery (50 Ah) would last **months** before depletion.

### 6. **No Additional Hardware Cost (if using phone)**
The owner's smartphone is already a BLE beacon. No extra device to carry, no extra cost. The ESP32's built-in BLE receiver costs $0 extra.

### 7. **Distance Estimation via RSSI**
BLE signal strength (RSSI) correlates with distance. By calibrating RSSI thresholds, you can distinguish:
- **RSSI > -50 dBm**: Owner is within 0.5m (sitting in driver seat)
- **RSSI -50 to -70 dBm**: Owner is in the car but not in driver seat (passenger)
- **RSSI < -70 dBm**: Owner is outside the car (walking away)
- **No signal**: Owner is >10m away

This allows for nuanced behavior — e.g., if the beacon moves from driver seat to passenger seat while driving, trigger an alert.

### 8. **Can Be Combined with Other Factors**
BLE is not meant to replace face recognition — it's meant to *augment* it. The multi-factor stack becomes:

```
If BLE beacon present + strong RSSI → require face recognition (1 additional factor)
If BLE beacon present + weak RSSI → require face + voice (2 additional factors)
If no BLE beacon → require face + voice + challenge (3 additional factors)
```

This gives the owner a seamless experience while still maintaining security when the beacon is absent.

---

## CRITICAL: BLE is NEVER the Sole Factor

**You are absolutely correct to question BLE-only authentication.** BLE by itself is **not secure enough** to be the only gate. A determined thief with technical skills could:

1. **Spoof the MAC address** — smartphones can change their BLE MAC address with apps like "BLE Spoof" (Android) or built-in developer options
2. **Capture and replay advertisements** — a $20 ESP32 can record and replay BLE packets
3. **Steal the phone** — if the thief has the owner's phone and keys, BLE authentication passes

**This is why VATS uses a multi-factor stack:**

```
┌─────────────────────────────────────────────────────────────┐
│                    AUTHENTICATION FLOW                       │
├─────────────────────────────────────────────────────────────┤
│                                                              │
│  Step 1: BLE Proximity Check (fast, invisible)              │
│  ┌─────────────────────────────────────────────────────┐    │
│  │  Beacon detected + strong RSSI?                     │    │
│  │  ├─ YES → Proceed to Step 2 (face recognition)      │    │
│  │  └─ NO  → Require FACE + VOICE + CHALLENGE (hard)   │    │
│  └─────────────────────────────────────────────────────┘    │
│                         │                                    │
│                         ▼                                    │
│  Step 2: Face Recognition (biometric)                        │
│  ┌─────────────────────────────────────────────────────┐    │
│  │  Face confidence < 50?                              │    │
│  │  ├─ YES → AUTHORIZED (BLE + Face = 2 factors)       │    │
│  │  ├─ 50-65 → Proceed to Step 3                       │    │
│  │  └─ ≥65  → INTRUDER (face failed)                   │    │
│  └─────────────────────────────────────────────────────┘    │
│                         │                                    │
│                         ▼                                    │
│  Step 3: Voice Passphrase (biometric + knowledge)            │
│  ┌─────────────────────────────────────────────────────┐    │
│  │  "Say your secret passphrase"                       │    │
│  │  ├─ Voiceprint matches + correct phrase?            │    │
│  │  │   ├─ YES → AUTHORIZED (BLE + Face + Voice = 3)   │    │
│  │  │   └─ NO  → INTRUDER                              │    │
│  └─────────────────────────────────────────────────────┘    │
│                                                              │
└─────────────────────────────────────────────────────────────┘
```

**Key principle:** BLE is the **first gate**, not the only gate. Even if a thief spoofs BLE, they still face:
- **Face recognition** (cannot spoof without being the owner)
- **Voice recognition** (cannot spoof without knowing the passphrase and having the owner's voiceprint)
- **Seat pressure monitoring** (cannot spoof without matching the owner's weight distribution)

**Three factors layered is exponentially harder to defeat than one.**

---

## Potential Weaknesses & Mitigations

| Weakness | Assessment | Mitigation |
|----------|------------|------------|
| **BLE MAC address spoofing** | A tech-savvy thief could change their phone's MAC address to match the owner's. | BLE alone is **never** used as the sole authentication factor. The system always requires at least **two factors**: BLE + face OR BLE + voice OR face + voice. Spoofing BLE gets the thief past the first gate, but they still face biometric challenges they cannot defeat. |
| **Thief steals owner's phone along with keys** | Possible but unlikely — most relay attacks don't involve entering the house. Phone is usually on the owner's person. | If phone is stolen, the thief now has BLE access. But they still need to bypass face recognition (which they can't if they're not the owner). BLE is just one factor — **never the only factor**. |
| **BLE replay attack** | Thief could record the beacon's advertisement packets and replay them later. | Use a rotating UUID or challenge-response protocol. The beacon and receiver share a secret key; the beacon signs each advertisement with a timestamp. Replay attacks fail because old timestamps are rejected. |
| **BLE can be jammed** | A jammer broadcasting on 2.4 GHz would prevent BLE communication. | Jamming BLE also prevents the thief's own relay equipment from working. And if BLE is jammed, the system falls back to face + voice authentication (slower, more annoying for the owner, but still functional). |
| **BLE beacon battery dies** | A dedicated BLE tag has a 1–2 year battery. Phone battery is managed by the owner. | System falls back to face + voice. Owner gets a notification (via car display or buzzer pattern) that beacon battery is low. |
| **False positive from stranger's phone** | BLE MAC addresses are unique. The system only recognizes the owner's specific beacon UUID. | Use a custom UUID (not just MAC address) — the beacon broadcasts a specific UUID that only the owner's beacon knows. This is like a password over BLE. |
| **BLE signal blocked by car body** | Metal car body attenuates BLE signals. Phone in a metal briefcase or Faraday pouch would not be detected. | This is actually a feature — if the owner puts their phone in a Faraday pouch, the system knows and requires additional authentication. |

---

## Technical Implementation on ESP32-S3

### BLE Scanning Code (Arduino-style pseudocode)

```cpp
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

// Owner's beacon UUID (or MAC address)
static const char* OWNER_BEACON_UUID = "AA:BB:CC:DD:EE:FF";
static const int PROXIMITY_THRESHOLD = -50; // dBm, adjust per installation

bool isOwnerNearby() {
    BLEScan* pBLEScan = BLEDevice::getScan();
    pBLEScan->setActiveScan(true);
    BLEScanResults foundDevices = pBLEScan->start(2, false); // 2 second scan
    
    for (int i = 0; i < foundDevices.getCount(); i++) {
        BLEAdvertisedDevice device = foundDevices.getDevice(i);
        if (device.getAddress().toString() == OWNER_BEACON_UUID) {
            int rssi = device.getRSSI();
            if (rssi > PROXIMITY_THRESHOLD) {
                return true; // Owner is within ~0.5m
            }
        }
    }
    return false;
}
```

### Power Optimization

```cpp
// Wake up every 500ms to scan for 100ms, then deep sleep
void loop() {
    if (isOwnerNearby()) {
        // Owner detected — wake up fully, prepare for engine start
        wakeSystem();
    }
    
    // Deep sleep for 400ms, ULP coprocessor keeps scanning
    esp_sleep_enable_timer_wakeup(400 * 1000); // 400ms
    esp_deep_sleep_start();
}
```

### RSSI Calibration

The RSSI-to-distance relationship varies by environment (car interior, metal body, human body absorption). Calibrate per installation:

1. Sit in driver seat with phone — note RSSI (e.g., -45 dBm)
2. Sit in passenger seat — note RSSI (e.g., -65 dBm)
3. Stand outside car — note RSSI (e.g., -80 dBm)
4. Set thresholds accordingly:
   - **Driver seat**: RSSI > -55 dBm
   - **Passenger seat**: -55 to -75 dBm
   - **Outside**: < -75 dBm

---

## Cost Breakdown

| Component | Cost | Notes |
|-----------|------|-------|
| ESP32-S3 (built-in BLE) | $5–8 | Already needed for face recognition |
| Owner's smartphone as beacon | $0 | Already owned |
| Dedicated BLE beacon (optional) | $3–5 | Tile, Chipolo, or custom ESP32-based fob |
| **Total incremental cost** | **$0–5** | BLE adds virtually nothing to the BOM |

---

## Why BLE is the Perfect "First Gate"

BLE proximity authentication is:
- **Invisible** to the user (no action required)
- **Instant** (no processing delay)
- **Cheap** (uses existing hardware)
- **Reliable** (works in all lighting, weather, conditions)
- **Hard to spoof** (requires physical proximity of the owner's phone)
- **Power-efficient** (micro-amps of draw)

It's not a complete solution on its own — a thief could steal the owner's phone. But as the **first gate** in a multi-factor system, it's ideal:

1. **Owner approaches car** → BLE beacon detected → system wakes up
2. **Owner sits in driver seat** → BLE signal strong → system requires face recognition (fast path, 1 factor)
3. **Thief approaches car** → No BLE beacon → system requires face + voice + challenge (slow path, 3 factors, likely fails)
4. **Thief tries to jam BLE** → System falls back to face + voice (still secure)

This gives the owner a seamless "just get in and go" experience while maintaining strong security against unauthorized users.

---

## Bottom Line

BLE proximity authentication is the **single highest-impact, lowest-cost, lowest-friction** addition you can make to VATS. It transforms the system from "sit still and look at the camera" to "just get in your car like normal." Combined with face recognition as a mandatory second factor, it creates a robust, user-friendly anti-theft system that's exponentially harder to defeat than any single factor alone.

**Remember: BLE is the first gate, not the only gate. Always combine with at least one biometric factor (face or voice).**