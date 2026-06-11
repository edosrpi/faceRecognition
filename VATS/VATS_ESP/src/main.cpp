/**
 * VATS_ESP - Camera Test & Basic Face Detection
 * 
 * Simplified version for initial hardware testing.
 * Tests: camera init, frame capture, basic face detection.
 * No WiFi needed for this phase.
 * 
 * Hardware: ESP32-CAM with OV2640 camera
 */

#include "esp_camera.h"
#include <Arduino.h>

// ==================== Camera Configuration (ESP32-CAM) ====================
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

// ==================== Flash LED Pin ====================
#define FLASH_LED_PIN     4   // ESP32-CAM onboard flash LED (GPIO 4)

// ==================== State ====================
bool cameraReady = false;
int frameCount = 0;

// ==================== Camera Initialization ====================
bool initCamera() {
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
    
    // Try different resolutions (start with medium, fall back if needed)
    config.frame_size = FRAMESIZE_QVGA;   // 320x240 - good for testing
    config.jpeg_quality = 12;              // 0-63, lower = better quality
    config.fb_count = 2;

    // Initialize the camera
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Camera init failed with error 0x%x\n", err);
        return false;
    }

    Serial.println("Camera initialized successfully");
    return true;
}

// ==================== Frame Capture & Analysis ====================

void captureAndPrintInfo() {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("ERROR: Failed to capture frame!");
        return;
    }
    
    frameCount++;
    
    Serial.println("================================");
    Serial.printf("Frame #%d captured!\n", frameCount);
    Serial.printf("  Resolution: %dx%d\n", fb->width, fb->height);
    Serial.printf("  Format: %s\n", (fb->format == PIXFORMAT_JPEG) ? "JPEG" : "Other");
    Serial.printf("  Size: %u bytes (%.2f KB)\n", fb->len, fb->len / 1024.0);
    
    // Simple brightness check (look at first few bytes of JPEG)
    if (fb->len > 100) {
        // JPEG brightness approximation using DC coefficients
        // Higher value = brighter image
        uint8_t avgLuma = 0;
        int samples = min(fb->len, (size_t)1024);
        for (int i = 0; i < samples; i++) {
            avgLuma += fb->buf[i];
        }
        avgLuma /= samples;
        
        Serial.printf("  Brightness: %u (0-255)\n", avgLuma);
        if (avgLuma < 50) {
            Serial.println("  WARNING: Image is very dark!");
        } else if (avgLuma > 200) {
            Serial.println("  WARNING: Image is overexposed!");
        } else {
            Serial.println("  Brightness: OK");
        }
    }
    
    // Simple motion detection: check if frame is mostly uniform (e.g., lens cap on)
    // We'll do this by checking variance of samples
    if (fb->len > 500) {
        uint32_t sum = 0, sumSq = 0;
        int step = fb->len / 100;  // Sample 100 points across the image
        int samples = 0;
        
        for (int i = 0; i < fb->len && i < 50000; i += step) {
            sum += fb->buf[i];
            sumSq += fb->buf[i] * fb->buf[i];
            samples++;
        }
        
        if (samples > 0) {
            float mean = (float)sum / samples;
            float variance = (float)sumSq / samples - mean * mean;
            Serial.printf("  Image variance: %.2f\n", variance);
            
            if (variance < 100) {
                Serial.println("  WARNING: Image appears uniform - lens cap might be on!");
            } else {
                Serial.println("  Image variance: OK (scene has detail)");
            }
        }
    }
    
    Serial.println("================================");
    
    // Release the frame buffer
    esp_camera_fb_return(fb);
}

// ==================== Simple Face Detection Placeholder ====================

bool detectFace() {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("ERROR: Cannot capture for face detection");
        return false;
    }
    
    // For now, this is a placeholder that checks if the image has sufficient
    // brightness and variance to potentially contain a face.
    // TODO: Replace with actual ESP-DL face detection
    bool potentialFace = false;
    
    // Basic check: image should have good brightness and variance
    uint32_t sum = 0;
    for (int i = 0; i < min(fb->len, (size_t)500); i++) {
        sum += fb->buf[i];
    }
    float avgBrightness = sum / (float)min(fb->len, (size_t)500);
    
    if (avgBrightness > 40 && avgBrightness < 220) {
        potentialFace = true;
    }
    
    Serial.printf("Face detection: brightness=%.1f, result=%s\n", 
                  avgBrightness, potentialFace ? "POSSIBLE FACE" : "NO FACE");
    
    esp_camera_fb_return(fb);
    return potentialFace;
}

// ==================== Flash LED Control ====================

void flashLED(int duration) {
    pinMode(FLASH_LED_PIN, OUTPUT);
    digitalWrite(FLASH_LED_PIN, HIGH);
    delay(duration);
    digitalWrite(FLASH_LED_PIN, LOW);
}

// ==================== Setup ====================

void setup() {
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    delay(1000);  // Give serial time to connect
    
    Serial.println("\n\n========================================");
    Serial.println("   VATS_ESP - Camera Test");
    Serial.println("========================================");
    
    // Show board info
    Serial.printf("ESP32 Chip Model: %s\n", ESP.getChipModel());
    Serial.printf("Chip Revision: %d\n", ESP.getChipRevision());
    Serial.printf("Free heap: %u bytes\n", ESP.getFreeHeap());
    Serial.printf("PSRAM size: %u bytes\n", ESP.getPsramSize());
    Serial.printf("Flash size: %u bytes\n", ESP.getFlashChipSize());
    
    // Initialize camera
    Serial.println("\nInitializing camera...");
    cameraReady = initCamera();
    
    if (!cameraReady) {
        Serial.println("\n!!! CAMERA INITIALIZATION FAILED !!!");
        Serial.println("Check connections and GPIO pin mappings.");
        return;
    }
    
    // Test flash LED
    Serial.println("\nTesting flash LED...");
    flashLED(100);
    
    // Take initial test capture
    Serial.println("\nTaking initial test capture...");
    captureAndPrintInfo();
    
    Serial.println("\n========================================");
    Serial.println("System Ready!");
    Serial.println("========================================");
    Serial.println("Commands:");
    Serial.println("  c - Capture a frame and show info");
    Serial.println("  f - Test face detection (basic)");
    Serial.println("  l - Toggle flash LED");
    Serial.println("  s - Show system status");
    Serial.println("  continuous - Enter continuous capture mode");
    Serial.println("  stop - Stop continuous capture");
    Serial.println("========================================\n");
}

// ==================== Main Loop ====================

bool continuousMode = false;

void loop() {
    // Handle serial commands
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        cmd.toLowerCase();
        
        if (cmd == "c" || cmd == "capture") {
            captureAndPrintInfo();
            
        } else if (cmd == "f" || cmd == "face") {
            bool result = detectFace();
            Serial.printf("Face detection result: %s\n", result ? "FACE FOUND" : "NO FACE");
            
        } else if (cmd == "l" || cmd == "light") {
            static bool ledState = false;
            ledState = !ledState;
            digitalWrite(FLASH_LED_PIN, ledState ? HIGH : LOW);
            Serial.printf("Flash LED: %s\n", ledState ? "ON" : "OFF");
            
        } else if (cmd == "s" || cmd == "status") {
            Serial.println("\n=== System Status ===");
            Serial.printf("Camera: %s\n", cameraReady ? "Ready" : "Not Ready");
            Serial.printf("Frames captured: %d\n", frameCount);
            Serial.printf("Free heap: %u bytes\n", ESP.getFreeHeap());
            Serial.printf("Free PSRAM: %u bytes\n", ESP.getFreePsram());
            Serial.printf("CPU Freq: %d MHz\n", ESP.getCpuFreqMHz());
            Serial.printf("Uptime: %lu seconds\n", millis() / 1000);
            Serial.printf("Continuous mode: %s\n", continuousMode ? "ON" : "OFF");
            Serial.println("===========================\n");
            
        } else if (cmd == "continuous") {
            continuousMode = true;
            Serial.println("Continuous capture mode ON (1 FPS). Type 'stop' to exit.");
            
        } else if (cmd == "stop") {
            continuousMode = false;
            Serial.println("Continuous capture mode OFF.");
            
        } else if (cmd == "help") {
            Serial.println("Commands:");
            Serial.println("  c - Capture a frame and show info");
            Serial.println("  f - Test face detection (basic)");
            Serial.println("  l - Toggle flash LED");
            Serial.println("  s - Show system status");
            Serial.println("  continuous - Enter continuous capture mode (1 FPS)");
            Serial.println("  stop - Stop continuous capture");
            Serial.println("  help - Show this help");
            
        } else if (cmd.length() > 0) {
            Serial.println("Unknown command. Type 'help' for commands.");
        }
    }
    
    // Continuous capture mode
    if (continuousMode && cameraReady) {
        captureAndPrintInfo();
        delay(1000);  // 1 frame per second
    }
    
    delay(10);
}