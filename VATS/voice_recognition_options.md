# Voice Recognition on ESP32 — Options Analysis

## Goal
Implement voice recognition **entirely on the ESP32** (no Raspberry Pi in the final system). The ESP32 must:
1. Capture audio via I2S microphone (INMP441)
2. Extract voice features
3. Compare against enrolled voiceprint
4. Make an authorize/reject decision

---

## Option 1: MFCC + GMM (Gaussian Mixture Model) — Recommended

### How It Works
1. **Capture** 1–2 seconds of audio at 16 kHz
2. **Extract MFCCs** (Mel-frequency cepstral coefficients) — 13 coefficients per frame
3. **Compare** against a pre-trained GMM model stored in ESP32 flash
4. **Decision** based on log-likelihood score

### Why This is the Best Option for ESP32
- **Low memory**: GMM model is tiny (~8 Gaussians × 39 dimensions × 4 bytes = ~1.2 KB)
- **Fast**: MFCC extraction + GMM scoring takes ~100ms on ESP32
- **Well-understood**: Classic signal processing, no black-box ML
- **Train on Pi, deploy on ESP32**: Train the GMM on your Raspberry Pi using Python/scikit-learn, then export the model parameters (means, covariances, weights) as a C array and flash it to the ESP32
- **No TensorFlow dependency**: Pure C++ math, no heavy ML framework needed

### Memory Requirements
| Component | Size |
|-----------|------|
| Audio buffer (2 sec @ 16 kHz, 16-bit) | 64 KB |
| MFCC features (per frame) | ~1 KB |
| GMM model (8 components) | ~1.2 KB |
| Code + stack | ~50 KB |
| **Total** | **~120 KB** |

The ESP32 has 520 KB SRAM + 4 MB PSRAM (on ESP32-CAM), so this fits comfortably.

### Implementation Steps
1. **Record voice samples on phone** → transfer to Pi
2. **Train GMM on Pi** using Python (librosa + scikit-learn)
3. **Export model parameters** as C header file (means, covariances, weights)
4. **Implement MFCC extractor in C++** for ESP32 (fixed-point or float)
5. **Implement GMM scorer in C++** — compute log-likelihood of test features given the model
6. **Threshold tuning** — determine the score threshold that separates owner from non-owner

### Pros
- ✅ Very low memory footprint
- ✅ Fast inference (~100ms)
- ✅ No external ML framework needed
- ✅ Train on Pi, deploy on ESP32
- ✅ Well-documented, classic approach

### Cons
- ⚠️ MFCC extraction on ESP32 requires FFT implementation (kissfft or similar)
- ⚠️ GMM assumes Gaussian distribution of features (may not capture all voice characteristics)
- ⚠️ Sensitive to background noise (needs noise-robust preprocessing)

---

## Option 2: TensorFlow Lite Micro (Neural Network)

### How It Works
1. Train a small neural network (e.g., 2-layer MLP or 1D CNN) on the Pi using TensorFlow/Keras
2. Convert to TensorFlow Lite format
3. Quantize to int8 for ESP32 compatibility
4. Deploy on ESP32 using TensorFlow Lite Micro

### Memory Requirements
| Component | Size |
|-----------|------|
| TFLite Micro runtime | ~40 KB |
| Model (small CNN) | ~50–100 KB |
| Audio buffer + features | ~64 KB |
| **Total** | **~150–200 KB** |

### Pros
- ✅ More accurate than GMM (learns non-linear patterns)
- ✅ Can learn noise-robust features
- ✅ Official TensorFlow support for ESP32

### Cons
- ⚠️ Large memory footprint (may not fit on ESP32-CAM with face recognition)
- ⚠️ Slower inference (~500ms–1s)
- ⚠️ Complex build process (TFLite Micro + custom operators)
- ⚠️ ESP32-CAM only has 4MB flash — TFLite + face recognition + BLE may exceed capacity

---

## Option 3: DTW (Dynamic Time Warping) — Simplest

### How It Works
1. Record a reference utterance (the passphrase) from the owner
2. Store the MFCC sequence as the reference template
3. For authentication, compute DTW distance between test MFCC sequence and reference
4. If distance < threshold → authorize

### Memory Requirements
| Component | Size |
|-----------|------|
| Reference MFCC sequence (2 sec) | ~4 KB |
| Test MFCC sequence | ~4 KB |
| DTW cost matrix | ~16 KB |
| **Total** | **~25 KB** |

### Pros
- ✅ Extremely low memory
- ✅ No training needed — just record once
- ✅ Simple C++ implementation
- ✅ Handles variable speaking speed

### Cons
- ⚠️ Slower than GMM (O(n²) computation)
- ⚠️ Less accurate than GMM or neural networks
- ⚠️ Sensitive to noise and pitch variation

---

## Option 4: PCM Energy + Zero-Crossing Rate (Ultra-Simple)

### How It Works
1. Compute simple features: energy, zero-crossing rate, spectral centroid
2. Compare against enrolled thresholds
3. Very basic "is this voice-like?" check

### Pros
- ✅ Minimal memory (< 1 KB)
- ✅ Extremely fast (< 10ms)
- ✅ Trivial to implement

### Cons
- ❌ Very low accuracy — easily fooled by any voice-like sound
- ❌ Not suitable as a primary authentication factor
- ❌ More of a voice activity detector than a recognizer

---

## Recommendation: MFCC + GMM

For VATS, **Option 1 (MFCC + GMM)** is the best balance of accuracy, speed, and resource usage:

| Criterion | GMM | TFLite Micro | DTW | Simple Features |
|-----------|-----|--------------|-----|-----------------|
| **Accuracy** | Good | Best | Fair | Poor |
| **Memory** | ~120 KB | ~200 KB | ~25 KB | < 1 KB |
| **Speed** | ~100ms | ~500ms | ~300ms | < 10ms |
| **Complexity** | Medium | High | Low | Trivial |
| **ESP32-CAM fit** | ✅ Yes | ⚠️ Tight | ✅ Yes | ✅ Yes |
| **Train on Pi, deploy on ESP** | ✅ Yes | ✅ Yes | ✅ Yes | ✅ Yes |

### Implementation Plan

1. **On Raspberry Pi (training):**
   ```python
   # Train GMM on Pi, export as C header
   import numpy as np
   import librosa
   from sklearn.mixture import GaussianMixture
   
   # Load and process audio files
   # Extract MFCCs
   # Train GMM
   # Export means, covariances, weights as C arrays
   ```

2. **On ESP32 (inference):**
   ```cpp
   // Capture audio via I2S
   // Extract MFCCs (using fixed-point FFT)
   // Score against GMM model
   // Compare to threshold
   ```

3. **Model storage:**
   - Store GMM parameters in ESP32's NVS (Non-Volatile Storage) or as a C array in flash
   - Model size: ~1.2 KB per person
   - Can store multiple enrolled voices (owner + family members)

---

## Voice Recognition Workflow (End-to-End)

```
┌─────────────────────────────────────────────────────────────────┐
│                        TRAINING (on Pi)                          │
├─────────────────────────────────────────────────────────────────┤
│  1. Record 10–20 samples of owner saying passphrase             │
│  2. Extract MFCCs from each sample                               │
│  3. Train GMM (8 components) on MFCC features                    │
│  4. Export model: means, covariances, weights → voice_model.h    │
│  5. Copy voice_model.h to ESP32 project                          │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                    DEPLOYMENT (on ESP32)                         │
├─────────────────────────────────────────────────────────────────┤
│  1. Include voice_model.h (GMM parameters)                       │
│  2. Capture 2 seconds of audio via I2S microphone                │
│  3. Extract MFCCs from audio buffer                              │
│  4. Compute log-likelihood: score = GMM.score(MFCCs)             │
│  5. If score > threshold → VOICE AUTHORIZED                      │
│     Else → VOICE NOT VERIFIED                                    │
└─────────────────────────────────────────────────────────────────┘
```

---

## Next Steps

1. **Order INMP441 microphone** from AliExpress
2. **Record voice samples** on your phone (10–20 recordings of your passphrase)
3. **I'll create the Python training script** for your Pi
4. **I'll create the ESP32 MFCC + GMM inference code**
5. **Test and tune** the threshold for your voice

Would you like me to create the complete voice recognition code (both Pi training script and ESP32 inference code)?