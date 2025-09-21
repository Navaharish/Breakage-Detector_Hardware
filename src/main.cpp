#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <ArduinoJson.h>
#include "Config.h"
#ifdef __has_include
#  if __has_include("secrets.h")
#    include "secrets.h"
#  else
#    include "secrets.example.h"
#  endif
#else
#  include "secrets.h"
#endif

// Firebase config
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig fbConfig;

// Offsets computed during calibration
float zmpt_offset_adc = 0.0f;
float sct_offset_adc  = 0.0f;
float zmpt_offset_volts = 0.0f;
float sct_offset_volts = 0.0f;

int ZMPT_CALIBRATION = 650;
int SCT_CALIBRATION = 45;


// Offline queue entry
struct Measurement {
    unsigned long epoch; // seconds
    float voltage_rms;
    float current_rms;
    float power_factor;
    float active_power;
    bool line_ok;
};

class RingBuffer {
public:
    RingBuffer(): head(0), tail(0), size(0) {}
    bool push(const Measurement &m) {
        if (size >= OFFLINE_QUEUE_CAPACITY) return false;
        buffer[head] = m;
        head = (head + 1) % OFFLINE_QUEUE_CAPACITY;
        ++size;
        return true;
    }
    bool pop(Measurement &m) {
        if (size == 0) return false;
        m = buffer[tail];
        tail = (tail + 1) % OFFLINE_QUEUE_CAPACITY;
        --size;
        return true;
    }
    size_t count() const { return size; }
private:
    Measurement buffer[OFFLINE_QUEUE_CAPACITY];
    size_t head;
    size_t tail;
    size_t size;
} queue;

static inline float adcToVolts(int adc) {
    return (static_cast<float>(adc) * ADC_REF_VOLT) / ((1 << NUM_ADC_BITS) - 1);
}

void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.printf("Connecting to WiFi: %s\n", WIFI_SSID);
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
        Serial.print(".");
        delay(250);
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("WiFi connected, IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("WiFi connect timed out");
    }
}

void initTime() {
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
    Serial.println("Syncing time via NTP...");
    for (int i = 0; i < 30; ++i) {
        time_t now = time(nullptr);
        if (now > 1700000000) { // ~2023-11-14
            Serial.println("Time synced");
            return;
        }
        delay(200);
    }
    Serial.println("NTP sync failed (will keep trying in background)");
}

String iso8601(unsigned long epoch) {
    struct tm tm_info;
    time_t t = epoch;
    gmtime_r(&t, &tm_info);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm_info);
    return String(buf);
}

void calibrateOffsets() {
    Serial.println("Calibrating sensor offsets...");
    uint32_t start = millis();
    uint32_t count = 0;
    uint64_t sum_z = 0;
    uint64_t sum_c = 0;
    while (millis() - start < CALIBRATION_MS) {
        int az = analogRead(PIN_ZMPT101B);
        int ac = analogRead(PIN_SCT013);
        sum_z += az;
        sum_c += ac;
        count++;
        delayMicroseconds(200); // ~5k samples/s target
    }
    if (count == 0) count = 1;
    zmpt_offset_adc = static_cast<float>(sum_z) / static_cast<float>(count);
    sct_offset_adc  = static_cast<float>(sum_c) / static_cast<float>(count);
    Serial.printf("Offsets -> ZMPT: %.2f, SCT: %.2f (ADC counts)\n", zmpt_offset_adc, sct_offset_adc);
}

void sampleWindowRMS(float &vrms, float &irms, float &p_active, float &pf) {
    uint32_t start = millis();
    uint32_t n = 0;
    double sum_v2 = 0.0;
    double sum_i2 = 0.0;
    double sum_p  = 0.0;
    while (millis() - start < SAMPLE_WINDOW_MS && n < MAX_SAMPLES) {
        int az = analogRead(PIN_ZMPT101B);
        int ac = analogRead(PIN_SCT013);

        // Corrected offset subtraction
        float vz = adcToVolts(az) - adcToVolts((int)zmpt_offset_adc);
        float vi = adcToVolts(ac) - adcToVolts((int)sct_offset_adc);

        // --- FIX #1: Add proper scaling factors ---
        float v_line = vz * ZMPT_CALIBRATION; // Use calibrated multiplier
        float i_line = vi * SCT_CALIBRATION;  // Use calibrated multiplier

        sum_v2 += (double)v_line * (double)v_line;
        sum_i2 += (double)i_line * (double)i_line;
        sum_p  += (double)v_line * (double)i_line; // instantaneous power
        n++;
    }
    if (n == 0) n = 1;
    vrms = sqrt(sum_v2 / (double)n);
    irms = sqrt(sum_i2 / (double)n);
    p_active = sum_p / (double)n; // average instantaneous power approximates active power
    float apparent = vrms * irms;
    pf = (apparent > 0.001f) ? (p_active / apparent) : 0.0f;
    if (pf > 1.0f) pf = 1.0f;
    if (pf < -1.0f) pf = -1.0f;

    // --- FIX #2: Avoid ghost reading when power is OFF ---
    if (vrms < 1.0f) vrms = 0.0f;   // clamp small noise to 0
    if (irms < 0.05f) irms = 0.0f;  // clamp tiny current noise
}

bool wifiOk() { return WiFi.status() == WL_CONNECTED; }

void initFirebase() {
    fbConfig.api_key = FB_API_KEY;
    fbConfig.database_url = FB_DATABASE_URL;
    Firebase.reconnectWiFi(true);
    
    if (Firebase.signUp(&fbConfig, &auth, "", "")) {
        Serial.println("Firebase anonymous sign-up OK");
    } else {
        Serial.printf("Firebase sign-up failed: %s\n", fbConfig.signer.signupError.message.c_str());
    }
    
    Firebase.begin(&fbConfig, &auth);
    Firebase.setDoubleDigits(5);
}

bool postBatch() {
    if (!wifiOk()) return false;
    if (queue.count() == 0) return true;
    
    StaticJsonDocument<1024> doc;
    JsonArray arr = doc.to<JsonArray>();
    Measurement m;
    uint16_t sent = 0;
    while (sent < FB_BATCH_SIZE && queue.pop(m)) {
        JsonObject o = arr.createNestedObject();
        o["timestamp"] = iso8601(m.epoch);
        o["voltage_rms"] = m.voltage_rms;
        o["current_rms"] = m.current_rms;
        o["power_factor"] = m.power_factor;
        o["active_power"] = m.active_power;
        o["line_ok"] = m.line_ok;
        sent++;
    }
    
    String path = String("/") + FB_COLLECTION; // RTDB path
    FirebaseJson fbJson;
    String jsonStr;
    serializeJson(doc, jsonStr);
    fbJson.setJsonData(jsonStr);
    
    bool ok = Firebase.RTDB.pushJSON(&fbdo, path.c_str(), &fbJson);
    if (!ok) {
        Serial.printf("Firebase pushJSON failed: %s\n", fbdo.errorReason().c_str());
        return false;
    }
    Serial.printf("Uploaded %u records to %s, name: %s\n", sent, path.c_str(), fbdo.pushName().c_str());
    return true;
}

void setup() {
    Serial.begin(115200);
    analogReadResolution(NUM_ADC_BITS);
    analogSetAttenuation(ADC_11db); // expand input range
    pinMode(PIN_ZMPT101B, INPUT);
    pinMode(PIN_SCT013, INPUT);

    connectWiFi();
    initTime();
    calibrateOffsets();
    initFirebase();
}

unsigned long lastPostMs = 0;

void loop() {
    float vrms = 0, irms = 0, pf = 0, p = 0;
    sampleWindowRMS(vrms, irms, p, pf);
    bool line_ok = (vrms >= VOLTAGE_MIN_OK && vrms <= VOLTAGE_MAX_OK);
    unsigned long epoch = time(nullptr);
    Measurement m{epoch, vrms, irms, pf, p, line_ok};
    
    if (!queue.push(m)) {
        Measurement tmp;
        queue.pop(tmp);
        queue.push(m);
    }

    if (millis() - lastPostMs >= FB_POST_PERIOD_MS) {
        if (wifiOk()) {
            if (!postBatch()) {
                Serial.println("Batch post failed; will retry next cycle");
            }
        } else {
            if (WiFi.getAutoReconnect()) {
                // allow background reconnect
            } else {
                connectWiFi();
            }
        }
        lastPostMs = millis();
    }

    Serial.printf("Vrms=%.1fV Irms=%.2fA PF=%.2f P=%.1fW queued=%u\n",
                  vrms, irms, pf, p, (unsigned)queue.count());
}
