#pragma once

// ADC pins
static const int PIN_ZMPT101B = 35; // GPIO 35 (ADC1_CH7)
static const int PIN_SCT013   = 34; // GPIO 34 (ADC1_CH6)

// ADC characteristics
static const int NUM_ADC_BITS = 12;           // 0..4095
static const float ADC_REF_VOLT = 3.3f;       // ESP32 ADC reference ~3.3V

// Sampling
static const uint32_t SAMPLE_WINDOW_MS = 200; // collect ~10 cycles @50Hz
static const uint32_t CALIBRATION_MS   = 2000; // baseline offset duration
static const uint16_t MAX_SAMPLES      = 12000; // safety cap

// Calibration multipliers (adjust after field calibration)
// Convert sensor ADC volts to real-world RMS values
// ZMPT101B: volts_per_volt = V_mains / V_sensor_rms at known mains
// SCT013 module: amps_per_volt = I_line / V_sensor_rms at known current
// ⚠ Added small offset correction for zero reading
static const float ZMPT_VOLTS_PER_VOLT = 50.0f; // adjust after field calibration
static const float SCT_AMPS_PER_VOLT   = 30.0f; // keep same if SCT013 is fine

// Baseline offsets (for zeroing when power is off)
static float ZMPT_OFFSET = 0.0f;  // calculated during startup calibration
static float SCT_OFFSET  = 0.0f;  // calculated during startup calibration

// Line status thresholds
static const float VOLTAGE_MIN_OK = 0.0f;    // Vrms, allow zero
static const float VOLTAGE_MAX_OK = 270.0f;  // Vrms

// WiFi & NTP
static const char* NTP_SERVER = "pool.ntp.org";
static const long  GMT_OFFSET_SEC = 0;        // adjust for timezone
static const int   DAYLIGHT_OFFSET_SEC = 0;   // adjust if needed

// Firebase
static const char* FB_DATABASE_URL = "https://voltage-e3a5b-default-rtdb.asia-southeast1.firebasedatabase.app"; // Realtime DB URL
static const char* FB_COLLECTION   = "measurements"; // RTDB path or Firestore collection name
static const uint16_t FB_BATCH_SIZE = 10;     // batch payload size
static const uint32_t FB_POST_PERIOD_MS = 1500; // 1.5 seconds

// Queue
static const size_t OFFLINE_QUEUE_CAPACITY = 200; // in-RAM entries
