## ESP32 ZMPT101B + SCT013 -> Firebase (PlatformIO, Cursor)

### Prerequisites (Windows / Cursor)
- Install Python 3.11+
- In PowerShell: `python -m pip install -U platformio --user`
- USB driver for your ESP32 board (CP210x/CH340 as applicable)

### Workspace structure
- `platformio.ini`: ESP32 board + libs
- `src/main.cpp`: Firmware
- `include/Config.h`: Pins, calibration, Firebase paths
- `include/secrets.example.h`: Copy to `include/secrets.h` and fill credentials
- `scripts/windows/*.ps1`: Build, Upload, Monitor helpers

### Configure secrets
1) Copy template:
```powershell
Copy-Item include\secrets.example.h include\secrets.h
```
2) Edit `include/secrets.h` with WiFi SSID/PASS, Firebase API key and credentials.
3) Edit `include/Config.h` and set `FB_DATABASE_URL` to your RTDB URL and adjust calibration constants.

### Firebase setup (Realtime Database)
- Create Firebase project in the console.
- Enable Realtime Database, set rules to auth-only.
- Create Web API key (Project settings -> General -> Web API key) and put into `FB_API_KEY`.
- Option A: Email/password auth for a service user; enable in Authentication and create a user; place in `FB_USER_EMAIL`/`FB_USER_PASSWORD`.
- Option B: Use custom token; set `auth.token.uid` logic accordingly (not covered here).
- Get your database URL like `https://YOUR-PROJECT-ID.firebaseio.com` and set `FB_DATABASE_URL` in `Config.h`.
- Data path used: `/<FB_COLLECTION>` where each push is a JSON array of measurement objects.

### Build, Upload, Monitor (PowerShell)
From the project root:
```powershell
# Build
scripts\windows\build.ps1

# Upload (auto environment)
scripts\windows\upload.ps1

# Upload to a specific COM port (e.g., COM5)
scripts\windows\upload.ps1 -Port COM5

# Serial monitor
scripts\windows\monitor.ps1 -Port COM5
```

### What the firmware does
- Connects to WiFi with auto-reconnect
- NTP time sync for timestamps (ISO 8601 UTC)
- Calibrates sensor zero-offset at boot (2s)
- Samples ADCs, computes Vrms/Irms/Active Power/Power Factor
- Buffers measurements in RAM
- Every ~1.5s, pushes a batch (up to 10 entries) to Firebase RTDB under `/<FB_COLLECTION>`
- Retries on failure; queue prevents data loss during short outages

### Tuning calibration
- Update `ZMPT_VOLTS_PER_VOLT` and `SCT_AMPS_PER_VOLT` after measuring known mains and current.
- Adjust `SAMPLE_WINDOW_MS` to integrate over whole cycles (e.g., 200ms for 50Hz).

### Notes
- ADC linearity on ESP32 can vary; you may use `analogSetPinAttenuation()` per pin.
- For production, consider external ADC and proper isolation.
- If you prefer Firestore, swap RTDB calls for Firestore REST or library equivalents.

### Quick run in Cursor/PowerShell
```powershell
# From project root
scripts\windows\build.ps1
scripts\windows\upload.ps1 -Port COM5   # change COM port as needed
scripts\windows\monitor.ps1 -Port COM5
```

### Firebase Realtime Database schema (suggested)
Root keys:
- `/devices/{device_id}/status`: presence and metadata
- `/devices/{device_id}/measurements`: historical arrays pushed periodically (or per-sample nodes if you prefer)
- `/live/{device_id}`: latest measurement for fast dashboard reads

Example (truncated):
```json
{
  "devices": {
    "esp32-device-1": {
      "status": {
        "online": true,
        "last_seen": "2025-09-18T10:00:00Z",
        "ip": "192.168.1.50",
        "location": "sender"
      },
      "measurements": {
        "-NvAbCdEf": [
          {
            "timestamp": "2025-09-18T10:00:00Z",
            "voltage_rms": 228.1,
            "current_rms": 2.31,
            "power_factor": 0.95,
            "active_power": 500.2,
            "line_ok": true,
            "device_id": "esp32-device-1",
            "device_location": "sender"
          }
        ]
      }
    }
  },
  "live": {
    "esp32-device-1": {
      "timestamp": "2025-09-18T10:00:01Z",
      "voltage_rms": 228.2,
      "current_rms": 2.30,
      "power_factor": 0.94,
      "active_power": 498.0,
      "line_ok": true,
      "device_id": "esp32-device-1",
      "device_location": "sender"
    }
  }
}
```

### Firebase Rules (secure, device-scoped writes)
Adjust `auth.uid`/custom claims to your auth model. Example rule that permits writes only to the device’s own node (if you use custom tokens with `uid == device_id`).
```json
{
  "rules": {
    "devices": {
      "$deviceId": {
        ".read": true,
        ".write": "auth != null && auth.uid === $deviceId"
      }
    },
    "live": {
      "$deviceId": {
        ".read": true,
        ".write": "auth != null && auth.uid === $deviceId"
      }
    }
  }
}
```

For email/password auth, create one service account and restrict writes to specific paths or use custom claims to list allowed device IDs.
