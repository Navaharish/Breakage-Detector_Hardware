# Firebase Database Endpoints for Frontend Integration

## Your Firebase Configuration
- **Database URL**: `https://voltage-e3a5b-default-rtdb.asia-southeast1.firebasedatabase.app`
- **API Key**: `AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0`
- **Authentication**: Email/Password or Anonymous

## 1. REST API Endpoints

### Base URL
```
https://voltage-e3a5b-default-rtdb.asia-southeast1.firebasedatabase.app
```

### Authentication
First, get an ID token by authenticating:

#### Option A: Anonymous Authentication
```javascript
const API_KEY = "AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0";
const response = await fetch(`https://identitytoolkit.googleapis.com/v1/accounts:signUp?key=${API_KEY}`, {
  method: 'POST',
  headers: { 'Content-Type': 'application/json' },
  body: JSON.stringify({ returnSecureToken: true })
});
const data = await response.json();
const idToken = data.idToken;
```

#### Option B: Email/Password Authentication
```javascript
const response = await fetch(`https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=${API_KEY}`, {
  method: 'POST',
  headers: { 'Content-Type': 'application/json' },
  body: JSON.stringify({
    email: "navaharishv@gmail.com",
    password: "nava1234",
    returnSecureToken: true
  })
});
const data = await response.json();
const idToken = data.idToken;
```

### Data Endpoints

#### 1. Get Latest Live Data
```http
GET /live.json?auth={ID_TOKEN}
```

#### 2. Get Historical Data
```http
GET /measurements.json?auth={ID_TOKEN}&orderBy="timestamp"&limitToLast=100
```

#### 3. Get Data for Specific Time Range
```http
GET /measurements.json?auth={ID_TOKEN}&orderBy="timestamp"&startAt=1703123456789&endAt=1703123456789
```

#### 4. Get Device Status
```http
GET /devices/device1/status.json?auth={ID_TOKEN}
```

## 2. Real-time WebSocket Connection

### Firebase Realtime Database WebSocket URL
```
wss://voltage-e3a5b-default-rtdb.asia-southeast1.firebasedatabase.app/.ws?v=5&ns=voltage-e3a5b
```

### WebSocket Message Format
```json
{
  "t": "d",
  "d": {
    "r": 1,
    "a": "s",
    "b": {
      "p": "/live",
      "d": {
        "timestamp": "2024-01-15T10:30:00Z",
        "voltage_rms": 15.2,
        "current_rms": 2.1,
        "power_factor": 0.85,
        "active_power": 27.1,
        "device_id": "device1",
        "device_location": "sender"
      }
    }
  }
}
```

## 3. Data Structure

### Live Data Structure
```json
{
  "live": {
    "timestamp": "2024-01-15T10:30:00Z",
    "voltage_rms": 15.2,
    "current_rms": 2.1,
    "power_factor": 0.85,
    "active_power": 27.1,
    "device_id": "device1",
    "device_location": "sender"
  }
}
```

### Historical Data Structure
```json
{
  "measurements": {
    "1703123456789": {
      "timestamp": "2024-01-15T10:30:00Z",
      "voltage_rms": 15.2,
      "current_rms": 2.1,
      "power_factor": 0.85,
      "active_power": 27.1,
      "device_id": "device1",
      "device_location": "sender"
    }
  }
}
```

## 4. Error Handling

### Common HTTP Status Codes
- `200`: Success
- `400`: Bad Request (invalid parameters)
- `401`: Unauthorized (invalid token)
- `403`: Forbidden (insufficient permissions)
- `404`: Not Found
- `500`: Internal Server Error

### Error Response Format
```json
{
  "error": "Permission denied"
}
```

## 5. Rate Limits
- **Read Operations**: 100,000 per day (free tier)
- **Write Operations**: 20,000 per day (free tier)
- **Concurrent Connections**: 100 (free tier)

## 6. Security Rules (Firebase Console)
```json
{
  "rules": {
    ".read": "auth != null",
    ".write": "auth != null",
    "live": {
      ".read": "auth != null",
      ".write": "auth != null"
    },
    "measurements": {
      ".read": "auth != null",
      ".write": "auth != null"
    }
  }
}
```
