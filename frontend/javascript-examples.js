// Firebase Frontend Integration Examples
// Replace with your actual Firebase configuration

const FIREBASE_CONFIG = {
    apiKey: "AIzaSyCjywPVHEoVVbdIZXpYFjIAZH2LLasM8R0",
    authDomain: "voltage-e3a5b.firebaseapp.com",
    databaseURL: "https://voltage-e3a5b-default-rtdb.asia-southeast1.firebasedatabase.app",
    projectId: "voltage-e3a5b",
    storageBucket: "voltage-e3a5b.appspot.com",
    messagingSenderId: "your-sender-id",
    appId: "your-app-id"
};

// ========================================
// 1. VANILLA JAVASCRIPT IMPLEMENTATION
// ========================================

class FirebaseDataFetcher {
    constructor() {
        this.idToken = null;
        this.apiKey = FIREBASE_CONFIG.apiKey;
        this.databaseURL = FIREBASE_CONFIG.databaseURL;
    }

    // Authenticate with Firebase
    async authenticate() {
        try {
            const response = await fetch(`https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=${this.apiKey}`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({
                    email: "navaharishv@gmail.com",
                    password: "nava1234",
                    returnSecureToken: true
                })
            });

            const data = await response.json();
            this.idToken = data.idToken;
            console.log('Authentication successful');
            return true;
        } catch (error) {
            console.error('Authentication failed:', error);
            return false;
        }
    }

    // Get latest live data
    async getLiveData() {
        if (!this.idToken) {
            await this.authenticate();
        }

        try {
            const response = await fetch(`${this.databaseURL}/live.json?auth=${this.idToken}`);
            const data = await response.json();
            return data;
        } catch (error) {
            console.error('Error fetching live data:', error);
            return null;
        }
    }

    // Get historical data
    async getHistoricalData(limit = 100) {
        if (!this.idToken) {
            await this.authenticate();
        }

        try {
            const response = await fetch(`${this.databaseURL}/measurements.json?auth=${this.idToken}&orderBy="timestamp"&limitToLast=${limit}`);
            const data = await response.json();
            return data;
        } catch (error) {
            console.error('Error fetching historical data:', error);
            return null;
        }
    }

    // Get data for specific time range
    async getDataByTimeRange(startTime, endTime) {
        if (!this.idToken) {
            await this.authenticate();
        }

        try {
            const response = await fetch(`${this.databaseURL}/measurements.json?auth=${this.idToken}&orderBy="timestamp"&startAt=${startTime}&endAt=${endTime}`);
            const data = await response.json();
            return data;
        } catch (error) {
            console.error('Error fetching time range data:', error);
            return null;
        }
    }

    // Real-time data listener using WebSocket
    setupRealtimeListener(callback) {
        const ws = new WebSocket(`wss://voltage-e3a5b-default-rtdb.asia-southeast1.firebasedatabase.app/.ws?v=5&ns=voltage-e3a5b&auth=${this.idToken}`);

        ws.onopen = () => {
            console.log('WebSocket connected');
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
                callback(message.d.b.d);
            }
        };

        ws.onerror = (error) => {
            console.error('WebSocket error:', error);
        };

        ws.onclose = () => {
            console.log('WebSocket disconnected');
        };

        return ws;
    }
}

// ========================================
// 2. USAGE EXAMPLES
// ========================================

// Initialize the data fetcher
const dataFetcher = new FirebaseDataFetcher();

// Example 1: Get live data
async function fetchLiveData() {
    const liveData = await dataFetcher.getLiveData();
    if (liveData) {
        console.log('Live Data:', liveData);
        updateDashboard(liveData);
    }
}

// Example 2: Get historical data
async function fetchHistoricalData() {
    const historicalData = await dataFetcher.getHistoricalData(50);
    if (historicalData) {
        console.log('Historical Data:', historicalData);
        updateChart(historicalData);
    }
}

// Example 3: Real-time updates
function setupRealtimeUpdates() {
    dataFetcher.setupRealtimeListener((data) => {
        console.log('Real-time update:', data);
        updateDashboard(data);
    });
}

// Example 4: Update dashboard UI
function updateDashboard(data) {
    document.getElementById('voltage').textContent = `${data.voltage_rms.toFixed(1)}V`;
    document.getElementById('current').textContent = `${data.current_rms.toFixed(2)}A`;
    document.getElementById('power').textContent = `${data.active_power.toFixed(1)}W`;
    document.getElementById('power-factor').textContent = data.power_factor.toFixed(2);
    document.getElementById('timestamp').textContent = new Date(data.timestamp).toLocaleString();
}

// Example 5: Update chart with historical data
function updateChart(data) {
    const timestamps = Object.keys(data).sort();
    const voltageData = timestamps.map(ts => data[ts].voltage_rms);
    const currentData = timestamps.map(ts => data[ts].current_rms);

    // Use your preferred charting library (Chart.js, D3.js, etc.)
    // Example with Chart.js:
    /*
    const ctx = document.getElementById('chart').getContext('2d');
    new Chart(ctx, {
      type: 'line',
      data: {
        labels: timestamps.map(ts => new Date(parseInt(ts)).toLocaleTimeString()),
        datasets: [{
          label: 'Voltage (V)',
          data: voltageData,
          borderColor: 'rgb(75, 192, 192)',
          tension: 0.1
        }, {
          label: 'Current (A)',
          data: currentData,
          borderColor: 'rgb(255, 99, 132)',
          tension: 0.1
        }]
      }
    });
    */
}

// ========================================
// 3. REACT COMPONENT EXAMPLE
// ========================================

// React Hook for Firebase data
function useFirebaseData() {
    const [liveData, setLiveData] = useState(null);
    const [historicalData, setHistoricalData] = useState(null);
    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);

    useEffect(() => {
        const dataFetcher = new FirebaseDataFetcher();

        const fetchData = async () => {
            try {
                setLoading(true);
                const [live, historical] = await Promise.all([
                    dataFetcher.getLiveData(),
                    dataFetcher.getHistoricalData(100)
                ]);

                setLiveData(live);
                setHistoricalData(historical);
                setError(null);
            } catch (err) {
                setError(err.message);
            } finally {
                setLoading(false);
            }
        };

        fetchData();

        // Set up real-time updates
        const ws = dataFetcher.setupRealtimeListener((data) => {
            setLiveData(data);
        });

        return () => {
            ws.close();
        };
    }, []);

    return { liveData, historicalData, loading, error };
}

// React Component
function PowerMonitoringDashboard() {
    const { liveData, historicalData, loading, error } = useFirebaseData();

    if (loading) return <div>Loading...</div>;
    if (error) return <div>Error: {error}</div>;
    if (!liveData) return <div>No data available</div>;

    return (
        <div className="dashboard">
            <h1>Power Line Monitoring</h1>

            <div className="live-data">
                <h2>Live Data</h2>
                <div className="metrics">
                    <div className="metric">
                        <label>Voltage:</label>
                        <span>{liveData.voltage_rms.toFixed(1)}V</span>
                    </div>
                    <div className="metric">
                        <label>Current:</label>
                        <span>{liveData.current_rms.toFixed(2)}A</span>
                    </div>
                    <div className="metric">
                        <label>Power:</label>
                        <span>{liveData.active_power.toFixed(1)}W</span>
                    </div>
                    <div className="metric">
                        <label>Power Factor:</label>
                        <span>{liveData.power_factor.toFixed(2)}</span>
                    </div>
                </div>
                <p>Last Updated: {new Date(liveData.timestamp).toLocaleString()}</p>
            </div>

            <div className="historical-data">
                <h2>Historical Data</h2>
                {/* Render your chart component here */}
                <div id="chart"></div>
            </div>
        </div>
    );
}

// ========================================
// 4. NODE.JS BACKEND API EXAMPLE
// ========================================

const express = require('express');
const cors = require('cors');
const app = express();

app.use(cors());
app.use(express.json());

// Proxy endpoint for live data
app.get('/api/live', async (req, res) => {
    try {
        const response = await fetch(`${FIREBASE_CONFIG.databaseURL}/live.json?auth=${process.env.FIREBASE_ID_TOKEN}`);
        const data = await response.json();
        res.json(data);
    } catch (error) {
        res.status(500).json({ error: 'Failed to fetch live data' });
    }
});

// Proxy endpoint for historical data
app.get('/api/historical', async (req, res) => {
    try {
        const limit = req.query.limit || 100;
        const response = await fetch(`${FIREBASE_CONFIG.databaseURL}/measurements.json?auth=${process.env.FIREBASE_ID_TOKEN}&orderBy="timestamp"&limitToLast=${limit}`);
        const data = await response.json();
        res.json(data);
    } catch (error) {
        res.status(500).json({ error: 'Failed to fetch historical data' });
    }
});

app.listen(3000, () => {
    console.log('API server running on port 3000');
});

// ========================================
// 5. INITIALIZATION
// ========================================

// Initialize when page loads
document.addEventListener('DOMContentLoaded', () => {
    // Fetch initial data
    fetchLiveData();
    fetchHistoricalData();

    // Set up real-time updates
    setupRealtimeUpdates();

    // Set up periodic refresh (fallback)
    setInterval(fetchLiveData, 5000); // Every 5 seconds
});
