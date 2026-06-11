# VATS — Vehicle Anti-Theft System

## Context & Problem Space

### The Evolving Car Theft Landscape

Car theft has evolved significantly over the past two decades. Traditional security systems — immobilizers, GPS trackers, steering wheel locks, alarm sirens — were designed to deter or disable a "dumb" thief: someone who hotwires a car, breaks a steering column, or joyrides. These systems rely on predictable, well-known attack vectors and assume the thief lacks sophisticated tools.

However, a new breed of thief has emerged — the **Smart Thief** — and with them, a new set of challenges that render conventional protections nearly useless.

---

## The Smart Thief Problem

Smart thieves arrive equipped with advanced electronic warfare tools. Their methodology is systematic, silent, and devastatingly effective:

### 1. Signal Jamming
The thief uses a portable jammer that broadcasts noise on common frequencies:
- **GPS / GNSS** (L1: 1575.42 MHz) — Blocks the vehicle's location reporting, preventing tracking services from knowing the car's whereabouts.
- **GSM / LTE** (800–2600 MHz) — Disables cellular communication, cutting off cloud-based tracking apps (e.g., LoJack, AirTag-style trackers, OEM telematics).
- **Key Fob Frequencies** (315/433/868 MHz) — Jams the relay signal between the key fob and the vehicle, or blocks the owner's attempt to lock/unlock.
- **OBD-II / CAN bus** disturbances — In some cases, the jammer targets wireless diagnostic ports to prevent remote engine immobilization commands.

Result: The car simply vanishes from the digital map. No pings, no alerts, no last-known-location. The owner and authorities are blind.

### 2. Bypassing the Immobilizer
Modern cars use an immobilizer system — a transponder chip in the key that must authenticate with the ECU before the engine will start. Smart thieves bypass this with:

- **ECU Cloning / Reprogramming**: Using tools like the Autel IM508, Xhorse VVDI, or similar, the thief connects to the OBD-II port, reads the immobilizer data, and programs a blank key in under 90 seconds. Some tools can even bypass the immobilizer entirely and disable the starter logic.
- **CAN Bus Injection**: The thief physically taps into the CAN bus and injects forged messages that mimic an authenticated start command. This can be done through the headlight wiring, the OBD port, or the tail light harness.
- **Keyless Relay Attacks**: Even without jamming, the thief uses a relay amplifier to capture the key fob's signal from inside the owner's house and relay it to the car, tricking it into thinking the legitimate key is present.

Result: The engine starts. No broken windows. No hotwiring. The car drives away silently.

### 3. The Disassembly Pipeline

Once the car is stolen, the clock starts ticking. The vehicle is typically driven directly to a chop shop or a private garage where:

- **Rapid Teardown**: The car is stripped of VIN plates, the ECU is wiped or replaced, body panels are swapped or sold, and the engine/transmission is pulled.
- **Part Resale**: High-value components (engine, transmission, catalytic converter, airbags, infotainment systems, headlights) are sold individually on online marketplaces with no trace back to the original vehicle.
- **Container Export**: Within 48–72 hours, the vehicle can be inside a shipping container, on a boat to Africa, the Middle East, or Eastern Europe, where VIN checks are non-existent and paperwork is fabricated.

---

## Why Existing Systems Fail

| System | Weakness |
|--------|----------|
| **GPS Tracker** | Easily jammed. Thief can use a $30 jammer purchased online. Trackers are also easy to locate and physically remove. |
| **Immobilizer** | Bypassed via CAN injection or ECU reprogramming in under 2 minutes. Some tools cost less than $500. |
| **Steering Wheel Lock** | The Club-style locks are defeated with a handheld angle grinder in seconds. |
| **Alarm Siren** | Smart thieves jam the frequency or cut the power/speaker wires. Police ignore car alarms. |
| **Kill Switch** | A simple hidden toggle switch can sometimes be found by an experienced thief. Even if not found, they may use a bypass harness. |
| **Cloud-Based Tracking** | Requires cellular or internet connectivity. Both can be jammed. |
| **Owner Notification** | By the time the push notification arrives, the car is already in the chop shop with the tracker disabled. |

The common thread: **all of these systems depend on connectivity, power, or physical integrity — all of which the smart thief can compromise before or during the theft.**

---

## The VATS Approach — Core Philosophy

VATS (Vehicle Anti-Theft System) takes a fundamentally different approach. Instead of relying on:
- Cloud connectivity (can be jammed)
- GPS location (can be jammed)
- Factory immobilizer logic (can be reprogrammed)
- Passive alarms (are ignored)

VATS introduces an **independent, physically embedded, biometric-authenticated kill chain** that:

1. **Does not rely on external connectivity** — The decision to allow the car to operate is made locally, on-device.
2. **Resists jamming** — Uses localized sensing (camera, on-board processing) that cannot be jammed from a distance.
3. **Does not trust the vehicle's existing electronics** — Operates as an independent module that sits between a critical vehicle subsystem and its control signal.
4. **Is physically hidden and tamper-resistant** — The VATS module is embedded deep in the vehicle's wiring, in a non-obvious location, with potting or epoxy to prevent quick removal.
5. **Implements a biometric authentication factor** — Uses the existing camera-based face recognition code as an access gate. Only authorized faces can disarm the system.
6. **Introduces a time-based constraint** — Since the thief has limited time before the car is dismantled, even a few minutes of delay in identifying the correct response can render the theft unprofitable.

### How It Works (High Level)

1. **Engine Start Attempt** — The thief starts the car. The engine cranks and runs briefly (e.g., 3–5 seconds) to confirm the theft is in progress, then cuts out.
2. **VATS Activation** — The system detects the engine start (or a door/hood open event) and activates the camera module.
3. **Authentication Loop** — The face recognition system enters an active scan loop. It continuously captures and evaluates faces in the driver's seat.
4. **Authorized Driver** — If a recognized face is detected (confidence < threshold), the system re-engages the critical subsystem, allows the engine to run normally, and logs the event.
5. **Unauthorized Driver (Intruder)** — If the face is not recognized (confidence ≥ threshold), the system:
   - **Disables a critical subsystem** (e.g., fuel pump, ignition coil, starter relay, ECU power)
   - **Sounds an escalating audio alarm** (distinct intruder tone pattern via the buzzer)
   - **Continues monitoring** — If the intruder leaves and an authorized face appears, the system re-enables the subsystem.
   - **Optional extension**: The system can repeatedly stall the engine at random intervals (e.g., every 30 seconds) while the intruder is present, making the vehicle undrivable.

6. **Fallback / Bypass** — A hidden physical bypass switch (e.g., a sequence of turn signal and wiper positions, or a concealed momentary button) allows the owner to disarm the system if the camera module fails.

---

## Critical Vehicle Subsystems VATS Can Control

| Subsystem | Effect When Disconnected | Difficulty to Bypass |
|-----------|--------------------------|---------------------|
| **Fuel Pump** (relay or 12V line) | Engine cranks but gets no fuel — will not start, or dies after 2 seconds | High — pump is often in the tank, relay is in a fusebox |
| **Ignition Coil Power** | Spark plugs get no power — engine cranks but won't fire | Medium — coils are accessible but multiple |
| **Starter Relay Signal** | Starter motor cannot engage — no crank at all | Low — too obvious |
| **ECU Main Power** | ECU gets no power — car is completely dead | Medium — requires cutting a thick wire, ECU location varies |
| **CAN Bus Isolation** (gateway) | ECU cannot communicate with transmission, BCM, etc. | Very High — requires deep vehicle electronic knowledge |
| **Crankshaft Position Sensor** (simulated open) | ECU sees no crank signal — injects no fuel, fires no spark | Extremely High — sensor is buried in the engine block |

Recommended primary target for VATS: **Fuel Pump Relay Control**

Rationale:
- Essential for engine operation
- Relay can be controlled by a simple GPIO + transistor
- If the car stalls at a traffic light, the thief cannot restart it
- Small wire, easy to intercept, easy to hide
- Even if found, patching it requires power tools and time the thief doesn't have

---

## Threat Model

### Assets Protected
- The vehicle itself (prevention of theft)
- Owner's time and inconvenience
- Insurance costs (theft prevention lowers premiums)
- Personal items inside the vehicle

### Adversary Capabilities
- Has signal jammers (GPS, GSM, key fob)
- Has immobilizer bypass tools (CAN injector, ECU programmer)
- Has physical tools (screwdrivers, pliers, grinders, wire cutters)
- Is willing to spend 2–10 minutes on-site before fleeing
- Has access to a chop shop network
- Is likely wearing a mask, hood, or balaclava

### Adversary Limitations
- Cannot stay at the theft site for more than ~10 minutes without attracting attention
- Cannot dismantle the entire dashboard to find a hidden module
- Is unlikely to have an oscilloscope or logic analyzer in the field
- Is under time pressure — every minute increases risk of being caught
- If the car stalls repeatedly, they will abandon it (it's not worth the hassle)

### Assumptions
- The owner has enrolled their face into the system
- The camera module is hidden (e.g., behind the rearview mirror trim, in the A-pillar, or in the overhead console)
- The VATS module is hidden (e.g., taped to the back of the glovebox, inside the center console, under the carpet)
- The system has its own backup battery (to survive the car battery being disconnected)
- The system logs events to a local SD card (for post-theft forensics, even if cloud is jammed)

---

## Design Constraints

1. **Power** — The system must draw minimal power when the car is off (< 5 mA in sleep mode). It should wake on door/hood opening or ignition-on event.
2. **Boot Time** — The Pi Camera must be ready to authenticate within 5 seconds of the engine start attempt. This may require a low-power standby mode rather than full shutdown.
3. **Reliability** — The system must never false-positive (deny access to the owner). Fail-deadly is unacceptable; the system should default to "allow" if the camera module fails or is disconnected.
4. **Temperature** — The module lives inside a car cabin/dashboard that can reach 80°C in summer. Must use automotive-grade or industrial-rated components.
5. **Vibration** — Must survive constant road vibration. Use potted electronics, locking connectors, and strain-relieved wiring.
6. **Stealth** — No external LEDs, no audible beeps during normal operation. No RF emissions (no Wi-Fi, no Bluetooth during theft mode).
7. **Tamper Response** — If the module detects its enclosure being opened (microswitch or continuity loop), it should permanently disable the vehicle until a master reset code is entered via a hidden sequence.
8. **Fail-Safe** — If the Raspberry Pi crashes or the camera feed is lost, the critical subsystem should be re-enabled (relay defaults to closed/normal). The thief gets away, but the owner doesn't get stranded.

---

## Current System Components

The existing camera_project codebase provides the biometric authentication core:

- `main.py` — Real-time face detection + LBPH recognition using Pi Camera 2 + OpenCV
- **Face Database** — `faces/` directory with `.jpg` files named by person
- **Training** — LBPH recognizer trained on face crops from database images
- **Buzzer Output** — PWM-based audio tones (authorized = pleasant ascending chime, intruder = harsh descending alarm)
- **Keyboard Controls** — Save new faces (`s`), remove faces (`r`), quit (`q`)

These components need to be adapted for the VATS use case (always-on monitoring, GPIO-controlled relay, engine kill logic, sleep/wake management).


---

## Critical Analysis — Feasibility, Risks & Alternatives

### 1. Legal Risks

| Risk | Severity | Mitigation |
|------|----------|------------|
| **Vehicle tampering (liability)** — If the VATS module malfunctions and causes a crash (e.g., fuel pump cuts out at highway speed), the installer could be liable for damages or injury. | **High** | Use a vehicle-speed sensor input to disable the kill logic above 10 km/h. Only engage the kill at standstill + in PARK/NEUTRAL. Design with NC relay so failure == car runs. |
| **Regulatory compliance (ECE/FMVSS)** — Many jurisdictions prohibit disabling safety-critical systems (e.g., FMVSS 114 in the US requires automatic transmission shift interlock). Cutting the fuel pump may not directly violate this, but any non-OEM modification to a vehicle's drivetrain electronics lives in a legal gray area. | **Medium** | The system is an add-on, not a modification to the ECU/PCM. It intercepts a power wire, not a control signal. Position it as a "supplemental aftermarket accessory" rather than a vehicle modification. |
| **Voided warranty** — Intercepting the fuel pump circuit could void the vehicle's powertrain warranty if a dealer can prove the modification caused a failure. | **Low-Medium** | Use a plug-and-play harness rather than cutting factory wires. Easy to remove before dealer visits. |
| **False-positive lockout** — If the system fails and the owner is stranded (especially in a dangerous location or emergency), there could be legal exposure. | **High** | This is unacceptable. Must have: (a) NC relay default, (b) a quick mechanical bypass (hidden switch), (c) the system must STFU and let the car run if any sensor or camera input is lost. |
| **Data privacy (facial biometrics)** — The system stores facial images of the owner (and potentially passengers). If the car is sold or stolen, this data could be extracted. GDPR in Europe and CCPA in California have strict rules about biometric data. | **Medium** | Encrypt the `faces/` directory at rest. Offer a factory reset option that wipes all face data. Never store unencrypted images on removable media without the owner's explicit consent. |

**Verdict on legal risk**: Manageable with careful design. The core risk is physical liability from a malfunction, not the face data itself. Prioritize fail-safe design and a mechanical bypass above all.

---

### 2. Barrier to Entry

| Barrier | Assessment |
|---------|------------|
| **Technical skill required to install** | High — Owner needs to: identify the correct fuel pump wire in their specific vehicle, splice/intercept it, run 12V and GND to the module, find a good hiding spot, route the camera cable to the cabin, and enroll their face. This rules out ~90% of car owners. Solution: target enthusiasts or offer professional installation as part of the product. |
| **Vehicle compatibility** | Every car is different — wire colors, relay locations, voltage levels, and CAN bus topology vary wildly. A universal kit would need extensive documentation per make/model, or a self-learning circuit that detects the fuel pump current draw. |
| **Camera placement** | The camera must have a clear view of the driver's face. This means it should be near the rearview mirror, A-pillar, or steering column. All of these are visible to the thief and can be blocked (e.g., with a hat, sun visor, or piece of tape). |
| **Day/night operation** | Face recognition in a dark car (nighttime theft) requires IR illumination. The Pi NoIR camera + IR LEDs can handle this, but adds cost and a visible IR glow that gives away the camera location. |
| **Environmental stress** | A Raspberry Pi is not automotive-rated. The 85°C interior temperature in a parked car will eventually kill it. The Pi 5 and Pi Zero 2 W both throttle above 70°C. This is a serious reliability issue. |

---

### 3. Financial Feasibility

| Component | Estimated Cost | Notes |
|-----------|---------------|-------|
| Raspberry Pi Zero 2 W | $15 | Low power, but compute-limited for real-time face recognition |
| Raspberry Pi 5 (4GB) | $60 | Overkill for this task, high power draw |
| Camera Module (Pi Cam v3 or OV5647) | $25–35 | Includes IR-cut filter variants |
| IR Illuminator (for night vision) | $5–10 | Small 850nm LED board |
| Relay module + transistor + flyback diode | $3–5 | Simple circuit |
| Backup battery (Li-Po 1000mAh + charge controller) | $10–20 | Survives battery disconnect for ~30 min |
| Step-down regulator (12V → 5V, automotive-rated) | $8–15 | Must survive load dump (40V spikes on 12V line) |
| MicroSD card (industrial, high-endurance) | $10–15 | Automotive temperature range |
| Enclosure + potting compound | $5–10 | Must be vibration-resistant and stealthy |
| **Total BOM (per unit, low volume)** | **~$80–130** | |
| **Total BOM (per unit, 1000+ volume)** | **~$40–60** | |

**Comparison to existing solutions**:
- Professional immobilizer + GPS tracking installation: $500–$1500
- IGLA immobilizer (CAN-based, popular in high-end theft prevention): $700–$1200 installed
- DIY VATS with Pi: ~$100
- High-end aftermarket security (Viper, Compustar): $300–$800 installed

**Verdict**: Financially viable at hobbyist/DIY scale. At commercial scale, a custom PCB with an ESP32-S3 + camera module would bring the BOM below $30.

---

### 4. Is This the Right Problem? — Critical Self-Assessment

Let's be honest about several assumptions:

**Assumption to challenge #1: The smart thief drives the car away.**
In many modern thefts, the car is put on a flatbed tow truck within 60 seconds. The engine never starts. A fuel pump kill switch is useless against a tow truck. VATS only works if the thief actually tries to **operate** the vehicle.

*Mitigation*: Add a tilt/accelerometer sensor. If the system detects the car being lifted/towed (without ignition being on), it triggers the alarm and begins a continuous GPS-less logging sequence to the SD card. But this doesn't prevent the tow — it only documents it.

**Assumption to challenge #2: The thief sits in the driver's seat.**
If the thief is aware of the camera, they will simply:
- Wear a mask, balaclava, or niqab
- Point the sun visor down to block the camera
- Duck below the steering wheel
- Cover the camera with tape or a sticker

Face recognition is trivially defeated by occlusion.

*Mitigation*: This is a fundamental weakness. We need **multi-factor authentication** — see the alternatives section below.

**Assumption to challenge #3: The thief will attempt to start the engine.**
Many modern thefts use CAN injection *while the key is already in ignition range* (relay attack). The car starts and drives away while the owner's key is still hanging by the front door. The thief is in and out in 30 seconds. They never face the camera because the car starts instantly.

*Mitigation*: The system cannot rely on engine-start as the trigger alone. It must also wake on door-open, hood-open, and ignition-on events (wired to the dome light circuit, door switch, or hood pin switch).

**Assumption to challenge #4: A Raspberry Pi can handle the thermal environment.**
The Pi's maximum operating temperature (85°C junction, ~70°C ambient for reliable operation) is below the 80–100°C+ temperatures found inside a parked car in summer. Active cooling is not stealthy. Passive heatsinking may not be enough.

*Mitigation*: This is a strong argument against the Pi and *for* an ESP32-S3, which has a wider temperature range and can run on much less power.

---

### 5. Alternative Hardware: ESP32-S3 for On-Device Face Recognition

The ESP32-S3 is a very strong candidate to replace the Raspberry Pi for VATS. Here's why:

| Factor | Raspberry Pi (Zero 2 W / Pi 5) | ESP32-S3 + Camera |
|--------|--------------------------------|-------------------|
| **Price** | $15–60 | $5–8 (ESP32-S3 module) + $8–12 (camera) = **$13–20 total** |
| **Power draw (active)** | 0.8–3.0W (Pi Zero 2 W), up to 7W (Pi 5) | **0.2–0.4W** (ESP32-S3 with camera active) |
| **Power draw (deep sleep)** | ~0.05W (if optimized) | **~0.0005W** (ULP coprocessor, ~5 µA deep sleep) |
| **Startup to camera ready** | 10–20 seconds | **< 1 second** (SPI camera, instant frame capture) |
| **Operating temperature** | 0–70°C (commercial) | **–40 to 85°C** (industrial rated variants) |
| **Face recognition library** | OpenCV + LBPH (mature, accurate) | **ESP-DL / Espressif's face recognition** (TensorFlow Lite Micro, ESP-SR, runs at 5–10 FPS) |
| **FPGA / hardware acceleration** | None (on Pi) | **Vector extension instructions** on ESP32-S3 — optimized for matrix math |
| **RAM** | 512MB–4GB | **8MB–16MB** (PSRAM) — tight for large face databases, but workable |
| **Storage** | MicroSD (up to 1TB) | **Flash + external QSPI PSRAM** — limited to ~16MB for face DB |
| **GPIO / peripherals** | 26 GPIO pins, no built-in CAN | **45 GPIO, 2x CAN 2.0 (TWAI), touch sensors, ADC, DAC** — perfect for vehicle integration |
| **Tamper detection** | External microswitch | **Built-in touch sensors** — can detect enclosure tampering through capacitive sensing on the enclosure screws (no physical switch needed!) |
| **CAN bus support** | Requires external MCP2515 module (+$5) | **Built-in TWAI controller** — compatible with CAN 2.0 with an external transceiver (SN65HVD230, $2) |
| **Wi-Fi** | Yes (on board) | Yes (on board) — but should be OFF during theft mode for stealth |
| **Passive cooling** | Required in car environment | **Not needed** — S3 runs cool even under load |

**ESP32-S3 Face Recognition Performance**:
- Espressif provides the **ESP-DL** (Deep Learning) library with pre-trained face detection and recognition models
- **Face detection**: ~20–30ms per frame (640x480) — ~30–50 FPS
- **Face recognition**: ~30–50ms per frame — ~20–30 FPS
- **Enrollment**: Can store ~50–100 faces in 8MB PSRAM
- **Model size**: ~400KB for face detection, ~200KB for face recognition model
- **Accuracy**: Comparable to OpenCV's LBPH for frontal faces; worse for profile/angle faces

**Recommendation**: **ESP32-S3 is the superior choice** for VATS over the Raspberry Pi. Lower power (months on a car battery), wider temperature range, instant-on, built-in CAN, touch-based tamper detection, and lower cost. The trade-off is a smaller face database and slightly less mature recognition software, but for a single-owner system with < 10 faces, it's a clear win.

---

### 6. Multi-Factor Authentication — Beyond Face Recognition Alone

As noted above, face recognition alone is too easy to defeat (masks, visors, tape). A robust VATS should layer **multiple independent factors**. Here are alternatives and complements:

#### Factor A: Face Recognition (Primary — "Something you are")
- **Pros**: Passive, fast, familiar UX
- **Cons**: Defeated by masks, occlusion, poor lighting
- **Mitigation**: Combine with other factors below

#### Factor B: Voice Recognition ("Something you are")
- **Microphone**: $1 electret mic module (MAX9814 or simple ADC input)
- **How it works**: ESP32 records 1–2 seconds of speech after face detection. A simple command like the owner's name or a passphrase ("VATS authorize") is matched against a stored MFCC + GMM model.
- **Library**: **ESP-SR** (Espressif Speech Recognition) — supports up to 100 voice commands
- **Pros**: Works in complete darkness. Hard to fake (voiceprint is unique).
- **Cons**: Noisy environment (engine running, music playing). Thief won't say the passphrase.
- **Best use**: Secondary check if face pass is borderline confidence (50–65). Ask the driver to say something to confirm.
- **Hardware cost**: +$1–2

#### Factor C: Bluetooth/Wi-Fi Proximity ("Something you have")
- **How it works**: A Bluetooth LE beacon in the owner's keychain or phone. If the beacon is detected within 2 meters of the driver seat, the system allows the car to start without face auth. If no beacon, fall back to full biometric challenge.
- **Library**: **ESP-BLE-MESH** or simple BLE scanning
- **Pros**: Seamless for the owner — no change in behavior. Works as a hidden authentication layer.
- **Cons**: Thief could steal the keychain along with the car keys (common in relay attacks). BLE can be jammed.
- **Best use**: Gate mechanism — if BLE beacon present + face recognized = full access. If no beacon, require face + voice.
- **Hardware cost**: +$0 (uses built-in BLE on ESP32) for the receiver; +$3 for a BLE beacon (or free if using the owner's phone)

#### Factor D: Driver Weight / Seat Pressure Profile ("Something you are" / "Something you do")
- **Sensor**: 4x Force Sensing Resistors (FSRs) or a pressure mat embedded in the driver seat cushion
- **How it works**: The owner sits in a specific way — weight distribution on the seat. The system learns the owner's unique pressure profile (weight on left buttock vs right, center of mass position, thigh pressure).
- **Library**: Simple ML model (k-NN or SVM) on the ESP32 — 4 analog inputs, runs in < 5ms
- **Pros**: Impossible to observe or copy. Works in any lighting. Works even if the thief wears a mask.
- **Cons**: Different shoes or sitting posture can change the profile. A heavy object placed on the seat could trick it.
- **Best use**: Continuous authentication — even after the car starts, the system monitors the seat pressure and cuts fuel if the profile changes (e.g., thief forces the owner out, slides over).
- **Hardware cost**: +$5–10 for FSRs

#### Factor E: Driving Behavior Biometrics ("Something you do")
- **How it works**: After engine start, the system monitors throttle pedal position, brake application pattern, steering angle, and acceleration G-forces (via an IMU). It builds a behavioral profile of the owner over several drives.
- **Sensor**: MPU6050 / ICM-20948 IMU (accelerometer + gyroscope) + ADC reading of throttle position sensor
- **Library**: Lightweight anomaly detection model (Isolation Forest or threshold-based) on ESP32
- **Pros**: Cannot be bypassed by physical disguise. Thief behaves differently even if they don't realize it.
- **Cons**: Takes time to learn the owner's profile. False positives on the first few drives. Thief might drive smoothly if they're a careful driver.
- **Hardware cost**: +$3–5 for IMU
- **Implementation complexity**: Medium-High

#### Recommended Multi-Factor Stack

For a balance of robustness, cost, and complexity:

```
Primary Gate:
  1. BLE Proximity Check (instant, no user effort)
     - Beacon detected → full access, no further challenge
     - No beacon → proceed to face recognition

Secondary Gate:
  2. Face Recognition (camera, ~3 seconds)
     - High confidence (< 50) → authorize
     - Low confidence (50–65) → trigger voice challenge
     - Below threshold (≥ 65) → intruder protocol

Tertiary Gate (fallback):
  3. Voice Command Passphrase (microphone, ~2 seconds)
     - Only triggered if face recognition is borderline
     - Owner speaks a secret passphrase → verify voiceprint + phrase
     - If passphrase correct → authorize. If not → intruder.

Continuous Monitoring (while driving):
  4. Seat Pressure Profile (FSR matrix, ongoing)
     - If profile changes significantly while driving → flash warning, provide grace period
     - If no correction after 10 seconds → initiate delayed stall (stall at next stop)

Emergency Override:
  5. Hidden Bypass Sequence (no electronics needed)
     - Sequence of physical switches: e.g., turn signals (L-R-L-R) + hazard lights on/off + brake pedal pressed 3 times
     - Works even if the battery is disconnected and reconnected
```

This multi-factor approach means that even if a thief is aware of the camera, they must also:
- Have the owner's BLE beacon (they likely don't)
- Know the passphrase (they can't)
- Replicate the owner's sitting posture (they won't even know about it)
- Not trigger the driving behavior model (difficult to fake)

**One factor is weak. Three factors layered is exponentially harder to defeat.**

---

### 7. Quick Win / Minimum Viable Product Suggestion

Given the analysis above, if you want to get something working on a budget:

1. **Start with the ESP32-S3 + OV2640 camera module** (~$15 total) for the face recognition gate
2. **Add BLE beacon proximity** as the primary "is it the owner?" check (~$0 extra, uses ESP32's built-in BLE)
3. **Control the fuel pump relay** via a GPIO + 2N2222 transistor + automotive relay (~$3)
4. **Use the built-in touch sensors** on the ESP32-S3 for enclosure tamper detection (~$0 extra)
5. **Implement the hidden bypass** via reading the turn signal wires through an optocoupler
6. **Power it** with a simple 12V-to-5V automotive buck converter + small supercapacitor for backup (~$5)

**Total cost: ~$25–35**. No Raspberry Pi needed. No separate camera module needed. No separate BLE module needed. Runs on ESP32-S3 alone.

This is a compelling MVP that can be built and tested on a workbench, then installed in a vehicle for field testing.

---

## Next Steps (To Be Developed — Updated)

1. **Hardware Specification** — Select Pi model (Pi Zero 2 W for low power?), camera module, relay driver circuit, backup battery, enclosure
2. **Power Management** — Design sleep/wake circuit using a MOSFET or a dedicated power management IC. Implement software sleep mode on the Pi.
3. **Relay Integration** — Add GPIO-controlled relay driver (transistor + flyback diode) to switch the fuel pump line.
4. **Authentication Loop Refactor** — Modify main loop for VATS workflow: wake → scan → authenticate → enable/disable → sleep
5. **Tamper Detection** — Add enclosure microswitch input + persistent state (e.g., EEPROM flag) for tamper response
6. **Fallback Bypass** — Design hidden bypass sequence (e.g., turn high beams on/off 5 times + press brake 3 times)
7. **Event Logging** — Log all authentication attempts (timestamp, face match confidence, action taken) to a local SD card in CSV or JSON
8. **Fail-Safe Relay Design** — Use normally-closed (NC) relay so that if power is lost, the fuel pump circuit is completed (car runs normally)
9. **Environmental Hardening** — Conformal coating, potting compound, vibration damping, thermal management
10. **Field Testing** — Test in actual vehicle: wake latency, recognition accuracy in varying light, false positive/negative rates, vibration tolerance, heat soak behavior