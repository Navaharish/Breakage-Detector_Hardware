# Complete API Endpoints for Frontend Integration

## Quick Start URLs

### 1. Direct Firebase REST API Endpoints

#### Get Live Data
```http
GET https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/live.json?auth={ID_TOKEN}
```

#### Get Historical Data (Last 100 readings)
```http
GET https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/measurements.json?auth={ID_TOKEN}&orderBy="timestamp"&limitToLast=100
```

#### Get Device Status
```http
GET https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/devices/device1/status.json?auth={ID_TOKEN}
```

### 2. Authentication Endpoints

#### Get ID Token (Email/Password)
```http
POST https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0
Content-Type: application/json

{
  "email": "navaharishv@gmail.com",
  "password": "nava1234",
  "returnSecureToken": true
}
```

#### Get ID Token (Anonymous)
```http
POST https://identitytoolkit.googleapis.com/v1/accounts:signUp?key=AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0
Content-Type: application/json

{
  "returnSecureToken": true
}
```

## 3. Complete cURL Examples

### Get Live Data
```bash
# First, get authentication token
TOKEN=$(curl -s -X POST \
  "https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0" \
  -H "Content-Type: application/json" \
  -d '{
    "email": "navaharishv@gmail.com",
    "password": "nava1234",
    "returnSecureToken": true
  }' | jq -r '.idToken')

# Then get live data
curl -s "https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/live.json?auth=$TOKEN"
```

### Get Historical Data
```bash
curl -s "https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/measurements.json?auth=$TOKEN&orderBy=timestamp&limitToLast=50"
```

## 4. JavaScript Fetch Examples

### Simple Live Data Fetch
```javascript
async function getLiveData() {
  // Get token
  const tokenResponse = await fetch('https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({
      email: "navaharishv@gmail.com",
      password: "nava1234",
      returnSecureToken: true
    })
  });
  
  const tokenData = await tokenResponse.json();
  const idToken = tokenData.idToken;
  
  // Get live data
  const dataResponse = await fetch(`https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/live.json?auth=${idToken}`);
  const liveData = await dataResponse.json();
  
  return liveData;
}

// Usage
getLiveData().then(data => {
  console.log('Live Data:', data);
  // Update your UI here
});
```

### Real-time WebSocket Connection
```javascript
function connectRealtime() {
  const ws = new WebSocket('wss://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/.ws?v=5&ns=voltage-e3a5b&auth=YOUR_ID_TOKEN');
  
  ws.onopen = () => {
    console.log('Connected to Firebase Realtime Database');
    
    // Subscribe to live data changes
    ws.send(JSON.stringify({
      "t": "d",
      "d": {
        "r": 1,
        "a": "s",
        "b": {
          "p": "/live"
        }
      }
    }));
  };
  
  ws.onmessage = (event) => {
    const message = JSON.parse(event.data);
    if (message.d && message.d.b && message.d.b.d) {
      const liveData = message.d.b.d;
      console.log('Real-time update:', liveData);
      // Update your UI with liveData
    }
  };
  
  return ws;
}
```

## 5. Python Examples

### Using requests library
```python
import requests
import json

# Get authentication token
auth_url = "https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0"
auth_data = {
    "email": "navaharishv@gmail.com",
    "password": "nava1234",
    "returnSecureToken": True
}

auth_response = requests.post(auth_url, json=auth_data)
id_token = auth_response.json()['idToken']

# Get live data
live_url = f"https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/live.json?auth={id_token}"
live_response = requests.get(live_url)
live_data = live_response.json()

print("Live Data:", live_data)
```

### Using Firebase Admin SDK
```python
import firebase_admin
from firebase_admin import credentials, db

# Initialize Firebase Admin SDK
cred = credentials.Certificate("path/to/serviceAccountKey.json")
firebase_admin.initialize_app(cred, {
    'databaseURL': 'https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com'
})

# Get live data
ref = db.reference('/live')
live_data = ref.get()
print("Live Data:", live_data)
```

## 6. React Hook Example

```javascript
import { useState, useEffect } from 'react';

function useFirebaseData() {
  const [data, setData] = useState(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);

  useEffect(() => {
    let ws;
    
    const connect = async () => {
      try {
        // Authenticate
        const authResponse = await fetch('https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({
            email: "navaharishv@gmail.com",
            password: "nava1234",
            returnSecureToken: true
          })
        });
        
        const authData = await authResponse.json();
        const idToken = authData.idToken;
        
        // Get initial data
        const dataResponse = await fetch(`https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/live.json?auth=${idToken}`);
        const initialData = await dataResponse.json();
        setData(initialData);
        setLoading(false);
        
        // Set up real-time connection
        ws = new WebSocket(`wss://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/.ws?v=5&ns=voltage-e3a5b&auth=${idToken}`);
        
        ws.onmessage = (event) => {
          const message = JSON.parse(event.data);
          if (message.d && message.d.b && message.d.b.d) {
            setData(message.d.b.d);
          }
        };
        
      } catch (err) {
        setError(err.message);
        setLoading(false);
      }
    };
    
    connect();
    
    return () => {
      if (ws) ws.close();
    };
  }, []);
  
  return { data, loading, error };
}

// Usage in component
function Dashboard() {
  const { data, loading, error } = useFirebaseData();
  
  if (loading) return <div>Loading...</div>;
  if (error) return <div>Error: {error}</div>;
  if (!data) return <div>No data</div>;
  
  return (
    <div>
      <h2>Voltage: {data.voltage_rms}V</h2>
      <h2>Current: {data.current_rms}A</h2>
      <h2>Power: {data.active_power}W</h2>
    </div>
  );
}
```

## 7. Data Format Examples

### Live Data Response
```json
{
  "timestamp": "2024-01-15T10:30:00Z",
  "voltage_rms": 15.2,
  "current_rms": 2.1,
  "power_factor": 0.85,
  "active_power": 27.1,
  "device_id": "device1",
  "device_location": "sender",
  "queued": 5
}
```

### Historical Data Response
```json
{
  "1703123456789": {
    "timestamp": "2024-01-15T10:30:00Z",
    "voltage_rms": 15.2,
    "current_rms": 2.1,
    "power_factor": 0.85,
    "active_power": 27.1,
    "device_id": "device1",
    "device_location": "sender"
  },
  "1703123456790": {
    "timestamp": "2024-01-15T10:30:01Z",
    "voltage_rms": 15.1,
    "current_rms": 2.0,
    "power_factor": 0.84,
    "active_power": 26.8,
    "device_id": "device1",
    "device_location": "sender"
  }
}
```

## 8. Error Handling

### Common Error Responses
```json
{
  "error": "Permission denied"
}
```

```json
{
  "error": "Invalid authentication credentials"
}
```

### JavaScript Error Handling
```javascript
async function fetchDataWithErrorHandling() {
  try {
    const response = await fetch(url);
    
    if (!response.ok) {
      throw new Error(`HTTP error! status: ${response.status}`);
    }
    
    const data = await response.json();
    
    if (data.error) {
      throw new Error(data.error);
    }
    
    return data;
  } catch (error) {
    console.error('Fetch error:', error);
    // Handle error appropriately
    return null;
  }
}
```

## 9. Testing Your Endpoints

### Test with Postman
1. **Authentication Request:**
   - Method: POST
   - URL: `https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0`
   - Body (JSON):
     ```json
     {
       "email": "navaharishv@gmail.com",
       "password": "nava1234",
       "returnSecureToken": true
     }
     ```

2. **Get Live Data:**
   - Method: GET
   - URL: `https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/live.json?auth={ID_TOKEN_FROM_STEP_1}`

### Test with Browser Console
```javascript
// Paste this in browser console to test
(async () => {
  try {
    const authResponse = await fetch('https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        email: "navaharishv@gmail.com",
        password: "nava1234",
        returnSecureToken: true
      })
    });
    
    const authData = await authResponse.json();
    console.log('Auth Token:', authData.idToken);
    
    const dataResponse = await fetch(`https://voltage-e3a5b-default-rtdb.asia-southeast1.firebaseio.com/live.json?auth=${authData.idToken}`);
    const liveData = await dataResponse.json();
    console.log('Live Data:', liveData);
  } catch (error) {
    console.error('Error:', error);
  }
})();
```

