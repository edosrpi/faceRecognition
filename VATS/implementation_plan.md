# VATS Implementation Plan — ESP32-CAM Based

## Your Available Hardware

| Component | Model | Status |
|-----------|-------|--------|
| **Microcontroller** | Multiple ESP32 Dev Boards (ESP32-WROOM-32) | ✅ Available |
| **Camera Module** | ESP32-CAM MB + ESP32-CAM with OV2640 camera | ✅ Available |
| **Development Host** | Raspberry Pi 4 (Debian Trixie 32-bit) | ✅ Available |
| **IDE** | PlatformIO (VS Code) | ✅ Available |
| **Reference Config** | `/home/edosos/watering-system/waterPumpTransmitter/platformio.ini` | ✅ Available |
| **Existing Code** | `main.py` (Raspberry Pi face recognition) | ✅ Available for reference |

### Missing Components (to purchase from AliExpress)

| Component | Recommendation | Est. Cost | AliExpress Search Term |
|-----------|---------------|-----------|----------------------|
| **Microphone** | INMP441 I2S MEMS microphone | $2–3 | "INMP441 I2S microphone" |
| **Alternative Mic** | MAX9814 auto-gain electret amplifier | $3–4 | "MAX9814 electret microphone" |
| **Relay Module** | 5V 10A relay module (opto-isolated) | $2–3 | "5V relay module optocoupler" |
| **Buck Converter** | LM2596 or MP1584 12V→5V step-down | $1–2 | "LM2596 DC-DC buck converter" |
| **Transistor** | 2N2222 or BC547 NPN transistors (pack of 50) | $2 | "2N2222 transistor" |
| **Jumper Wires** | Dupont wires (M-F, F-F) | $2 | "Dupont jumper wires" |
| **Total** | | **~$12–16** | |

**Note:** The INMP441 is preferred because it uses I2S (digital) interface, which is cleaner and has better noise immunity than analog mics. The ESP32 has hardware I2S peripherals, making integration straightforward.

---

## Phase 1: BLE Proximity Authentication (No Mic Required)

This phase can be tested immediately with your existing hardware.

### PlatformIO Project Setup

Create a new PlatformIO project for the ESP32-CAM:

```ini
; platformio.ini
[env:esp32cam]
platform = espressif32 @ 6.8.1  ; Latest stable for ESP32-CAM
board = esp32cam
framework = arduino
monitor_speed = 115200
upload_speed = 921600
board_build.f_flash = 80000000L
board_build.flash_mode = dio
board_build.partitions = default_8MB.csv

lib_deps =
    espressif/esp-dl @ ^1.0.0      ; Face detection/recognition (if using ESP-SR)
    ph3nt0m/EspClass @ ^1.0.0       ; BLE utilities (optional)

upload_port = /dev/ttyUSB0
monitor_port = /dev/ttyUSB0
```

### BLE Scanning Code (Test Immediately)

```cpp
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

// ===== CONFIGURATION =====
// Replace with your phone's BLE MAC address (found in phone settings or via BLE scanner app)
static const char* OWNER_PHONE_MAC = "AA:BB:CC:DD:EE:FF";
static const int PROXIMITY_THRESHOLD_RSSI = -55;  // dBm, calibrate per installation

// BLE scan duration (seconds)
static const uint8_t SCAN_DURATION = 2;

// ===== STATE =====
bool ownerNearby = false;
int lastRSSI = 0;

class MyAdvertisedCallbacks: public BLEAdvertisedDeviceCallbacks {
    void onResult(BLEAdvertisedDevice advertisedDevice) {
        if (advertisedDevice.haveAddress()) {
            std::string addr = advertisedDevice.getAddress().toString();
            if (addr == OWNER_PHONE_MAC) {
                int rssi = advertisedDevice.getRSSI();
                Serial.printf("Owner phone detected! RSSI: %d\n", rssi);
                if (rssi > PROXIMITY_THRESHOLD_RSSI) {
                    ownerNearby = true;
                    lastRSSI = rssi;
                }
            }
        }
    }
};

void setup() {
    Serial.begin(115200);
    Serial.println("\n=== VATS BLE Scanner ===");
    
    // Find your phone's MAC address by running this once without filtering
    Serial.println("Scanning for BLE devices...");
    
    BLEDevice::init("VATS_Scanner");
    BLEScan* pBLEScan = BLEDevice::getScan();
    pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedCallbacks());
    pBLEScan->setActiveScan(true);
    pBLEScan->setInterval(100);
    pBLEScan->setWindow(99);
    
    Serial.printf("BLE Scanner ready. Waiting for owner phone (%s)...\n", OWNER_PHONE_MAC);
}

void loop() {
    ownerNearby = false;
    
    BLEScanResults foundDevices = BLEDevice::getScan()->start(SCAN_DURATION, false);
    
    if (ownerNearby) {
        Serial.printf("✓ OWNER DETECTED (RSSI: %d) - Grant access\n", lastRSSI);
        // TODO: Here you would trigger face recognition or unlock the car
    } else {
        Serial.println("✗ No owner phone detected - Require full authentication");
        // TODO: Here you would require face + voice authentication
    }
    
    delay(3000);  // Scan every 3 seconds
}
```

### How to Find Your Phone's BLE MAC Address

1. Install a BLE scanner app on your phone (e.g., "nRF Connect" or "BLE Scanner")
2. Run the above code with `OWNER_PHONE_MAC` commented out
3. The serial monitor will list all BLE devices — find your phone by name
4. Copy the MAC address and update `OWNER_PHONE_MAC`

---

## Phase 2: Face Recognition on ESP32-CAM

### Using ESP-DL (Espressif Deep Learning) Library

The ESP32-CAM with OV2640 can run face detection and recognition using Espressif's ESP-DL library. Here's the approach:

```cpp
#include <Arduino.h>
#include "esp_camera.h"
#include "fd_forward.h"   // Face detection
#include "fr_forward.h"   // Face recognition

// ===== CAMERA CONFIG (ESP32-CAM) =====
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// ===== FACE RECOGNITION CONFIG =====
#define FACE_ID_SAVE_PATH "/sdcard/face_id"  // If using SD card
#define DETECTION_THRESHOLD 0.7f
#define RECOGNITION_THRESHOLD 0.5f

// ===== STATE =====
bool faceDetected = false;
float recognitionScore = 0.0f;
int enrolledFaceId = -1;

// Face detection/recognition structures
static mtmn_config_t mtmn_config = {0};
static dl::FaceDetection1Net fd;
static dl::FaceRecognition fr;

void setupCamera() {
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sscb_sda = SIOD_GPIO_NUM;
    config.pin_sscb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;
    config.frame_size = FRAMESIZE_CIF;  // 352x288 (good balance of speed/quality)
    config.jpeg_quality = 12;
    config.fb_count = 2;

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Camera init failed: 0x%x\n", err);
        return;
    }
}

void setupFaceRecognition() {
    // Initialize face detection model
    fd.setQuantize(true);
    fd.init(FaceDetection1Net::QUANTIZED);
    
    // Initialize face recognition model
    fr.init(dl::FaceRecognition::NET_QUANTIZED);
    
    // Configure MTMN (Multi-task Cascading Convolutional Networks)
    mtmn_config.min_face_size = 20;
    mtmn_config.pyramid_scale_factor = 0.707;
    mtmn_config.score_thresholds[0] = 0.8f;
    mtmn_config.score_thresholds[1] = 0.8f;
    mtmn_config.score_thresholds[2] = 0.7f;
}

bool detectAndRecognizeFace() {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("Camera capture failed");
        return false;
    }
    
    // Convert JPEG to RGB888
    uint8_t* img_buf = NULL;
    size_t img_len = 0;
    esp_err_t ret = frame2jpg(fb, 80, &img_buf, &img_len);
    
    if (!ret) {
        esp_camera_fb_return(fb);
        return false;
    }
    
    // Load image for processing
    image rgb_image = {0};
    ret = jpg2rgb(img_buf, img_len, &rgb_image, JPG_SCALE_NONE);
    free(img_buf);
    
    if (ret != ESP_OK) {
        esp_camera_fb_return(fb);
        return false;
    }
    
    // Face detection
    std::vector<dl::detect::bbox_t> boxes;
    fd.detect(rgb_image, mtmn_config, boxes);
    
    if (boxes.empty()) {
        Serial.println("No face detected");
        image_free(&rgb_image);
        esp_camera_fb_return(fb);
        return false;
    }
    
    Serial.printf("Face detected! %d face(s)\n", boxes.size());
    
    // Face recognition (compare with enrolled face)
    dl::FaceRecognition::FaceFeature feature;
    fr.forward(rgb_image, boxes[0], feature);
    
    // Compare with enrolled face feature (stored in flash/SD)
    // This is a simplified example — you'd store enrolled features in NVS or SD card
    float similarity = fr.compare(feature, enrolledFeature);
    
    if (similarity > RECOGNITION_THRESHOLD) {
        Serial.printf("Face recognized! Similarity: %.2f\n", similarity);
        faceDetected = true;
        recognitionScore = similarity;
    } else {
        Serial.printf("Face NOT recognized. Similarity: %.2f (threshold: %.2f)\n", 
                      similarity, RECOGNITION_THRESHOLD);
        faceDetected = false;
    }
    
    image_free(&rgb_image);
    esp_camera_fb_return(fb);
    return true;
}

void enrollNewFace(const char* name) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return;
    
    // ... (similar to detectAndRecognizeFace, but save the feature vector)
    // Save the feature vector to NVS or SD card with the person's name
    
    Serial.printf("Enrolled new face: %s\n", name);
}
```

### PlatformIO Library Dependencies for Face Recognition

```ini
lib_deps =
    espressif/esp-dl @ ^1.0.0      ; Face detection/recognition
    espressif/esp32-camera @ ^2.0.0 ; Camera driver
```

**Note:** The ESP-DL library is quite large (~400KB) and the ESP32-CAM only has 4MB flash. You may need to use custom partitions or reduce other code. Alternatively, use a lighter approach with just face detection (no recognition) and combine with BLE for the full authentication.

---

## Phase 3: Voice Recognition (Requires Microphone)

### Recommended Microphone: INMP441 I2S MEMS

The INMP441 is an excellent choice for ESP32:
- **Interface**: I2S (digital) — no noise, clean signal
- **Frequency response**: 100 Hz – 10 kHz (good for voice)
- **Sensitivity**: -26 dBFS (loud enough)
- **Size**: 3.76 × 3.0 × 0.88 mm (tiny)
- **Cost**: ~$2 on AliExpress

**Wiring to ESP32-CAM:**
```
INMP441    ESP32-CAM
-------    ---------
VDD        3.3V
GND        GND
WS         GPIO 25 (I2S LRC)
SCK        GPIO 26 (I2S BCLK)
SD         GPIO 35 (I2S DATA)
L/R        GND (left channel)
```

### Voice Recognition Approach

Since you want to test the algorithm before the mic arrives, here's the plan:

1. **Record audio on your phone** — Use a voice recording app to capture the passphrase
2. **Transfer audio to Pi** — Copy the WAV file to your Raspberry Pi
3. **Extract MFCC features** — Use Python on the Pi to extract Mel-frequency cepstral coefficients (MFCCs) from the recording
4. **Train a simple model** — Use a Gaussian Mixture Model (GMM) or a simple neural network to recognize the owner's voice
5. **Port to ESP32** — Convert the model to TensorFlow Lite Micro format and deploy on ESP32

### Python Code for Voice Feature Extraction (Test on Pi)

```python
# voice_train.py — Run on Raspberry Pi
import numpy as np
import librosa
from sklearn.mixture import GaussianMixture
import pickle

# Load audio file (recorded on phone)
audio_file = "owner_passphrase.wav"
y, sr = librosa.load(audio_file, sr=16000)

# Extract MFCC features
mfccs = librosa.feature.mfcc(y=y, sr=sr, n_mfcc=13, n_fft=512, hop_length=256)
mfccs_delta = librosa.feature.delta(mfccs)
mfccs_delta2 = librosa.feature.delta(mfccs, order=2)

# Combine features
features = np.vstack([mfccs, mfccs_delta, mfccs_delta2]).T

# Train GMM (Gaussian Mixture Model)
gmm = GaussianMixture(n_components=8, covariance_type='diag', random_state=42)
gmm.fit(features)

# Save model
with open('owner_voice_model.pkl', 'wb') as f:
    pickle.dump(gmm, f)

print("Voice model trained and saved!")

# To verify: score a new recording
test_file = "test_passphrase.wav"
y_test, _ = librosa.load(test_file, sr=16000)
mfccs_test = librosa.feature.mfcc(y=y_test, sr=16000, n_mfcc=13)
features_test = np.vstack([mfccs_test, 
                           librosa.feature.delta(mfccs_test),
                           librosa.feature.delta(mfccs_test, order=2)]).T

score = gmm.score(features_test)
print(f"Voice match score: {score:.2f} (higher = better match)")
```

### ESP32 Voice Recognition (TensorFlow Lite Micro)

Once you have the model trained, convert it to TFLite Micro format and deploy:

```cpp
#include <driver/i2s.h>
#include "tensorflow/lite/micro/kernels/micro_ops.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"

// I2S configuration for INMP441
#define I2S_WS 25
#define I2S_SD 35
#define I2S_SCK 26
#define I2S_PORT I2S_NUM_0

void setupI2S() {
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = 16000,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = 1024,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };
    
    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_SCK,
        .ws_io_num = I2S_WS,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = I2S_SD
    };
    
    i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_PORT, &pin_config);
}

bool captureAudio(int16_t* buffer, size_t samples) {
    size_t bytes_read;
    esp_err_t ret = i2s_read(I2S_PORT, buffer, samples * sizeof(int16_t), &bytes_read, portMAX_DELAY);
    return (ret == ESP_OK && bytes_read == samples * sizeof(int16_t));
}
```

---

## Phase 4: Full Integration — BLE + Face + Voice

### Authentication Flow

```cpp
void authenticationLoop() {
    // Step 1: BLE proximity check
    if (checkBLEProximity()) {
        Serial.println("BLE: Owner nearby — fast path");
        
        // Step 2: Face recognition (quick check)
        if (recognizeFace()) {
            Serial.println("AUTHORIZED: BLE + Face");
            grantAccess();
            return;
        }
        
        // Step 3: If face is borderline, require voice
        Serial.println("Face borderline — requesting voice");
        if (verifyVoice()) {
            Serial.println("AUTHORIZED: BLE + Face + Voice");
            grantAccess();
            return;
        }
    } else {
        Serial.println("BLE: No owner nearby — full authentication required");
        
        // Step 2: Face recognition (mandatory)
        if (!recognizeFace()) {
            Serial.println("INTRUDER: Face not recognized");
            triggerIntruderAlert();
            return;
        }
        
        // Step 3: Voice verification (mandatory)
        if (!verifyVoice()) {
            Serial.println("INTRUDER: Voice not verified");
            triggerIntruderAlert();
            return;
        }
        
        Serial.println("AUTHORIZED: Face + Voice (no BLE)");
        grantAccess();
    }
}
```

---

## Recommended Purchase List (AliExpress)

| Item | Search Term | Qty | Unit Price | Total |
|------|-------------|-----|------------|-------|
| INMP441 I2S Mic | "INMP441 I2S microphone module" | 2 | $2.50 | $5.00 |
| 5V Relay Module | "5V relay module optocoupler isolated" | 2 | $2.00 | $4.00 |
| LM2596 Buck | "LM2596 DC-DC buck 12V to 5V" | 2 | $1.50 | $3.00 |
| 2N2222 Transistors | "2N2222 NPN transistor TO-92" | 1 pack (50) | $2.00 | $2.00 |
| Dupont Wires | "Dupont jumper wire 20cm M-F" | 1 pack | $2.00 | $2.00 |
| **Total** | | | | **~$16** |

---

## Next Steps

1. **Test BLE scanning** — Upload the BLE code above to your ESP32-CAM and verify it detects your phone
2. **Calibrate RSSI** — Sit in the driver seat with your phone and note the RSSI value
3. **Test face detection** — Upload the ESP-DL face detection code and verify it can detect faces
4. **Order microphone** — Get the INMP441 from AliExpress
5. **Record voice samples** — Use your phone to record the passphrase (10–20 samples)
6. **Train voice model** — Run the Python script on your Pi to train the GMM
7. **Integrate everything** — Combine BLE + face + voice into the full authentication flow

Would you like me to create the complete PlatformIO project structure with all the code files ready to upload?