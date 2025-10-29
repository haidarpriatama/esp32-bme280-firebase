import React, { useState, useEffect } from 'react';
import { database } from './firebase';
import { ref, onValue } from 'firebase/database';
import './App.css';

function App() {
  const [sensorData, setSensorData] = useState({
    temperature: 0,
    humidity: 0,
    pressure: 0,
    altitude: 0,
    timestamp: 0,
    status: 'Disconnected',
    device: 'N/A'
  });
  const [connected, setConnected] = useState(false);
  const [lastUpdate, setLastUpdate] = useState('00:00:00');

  useEffect(() => {
    // Reference to sensor data in Firebase
    const sensorRef = ref(database, 'sensor');

    // Listen for real-time updates
    const unsubscribe = onValue(sensorRef, (snapshot) => {
      const data = snapshot.val();
      if (data) {
        setSensorData(data);
        setConnected(data.status === 'Connected');
        
        // Update last update time
        const now = new Date();
        setLastUpdate(now.toLocaleTimeString('en-US', { hour12: false }));
        
        console.log('Data received:', data);
      }
    }, (error) => {
      console.error('Firebase error:', error);
      setConnected(false);
    });

    // Cleanup subscription
    return () => unsubscribe();
  }, []);

  return (
    <div className="app">
      <div className="container">
        {/* Header */}
        <div className="header">
          <h1>ESP32 Sensor Monitor</h1>
          <p className="subtitle">Real-time environmental monitoring via Firebase</p>
        </div>

        {/* System Info Card */}
        <div className="info-card">
          <h2>System Info</h2>
          <div className="info-grid">
            <div className="info-row">
              <span className="info-label">Database:</span>
              <span className="info-value">Firebase RTDB</span>
            </div>
            <div className="info-row">
              <span className="info-label">Last Update:</span>
              <span className="info-value">{lastUpdate}</span>
            </div>
            <div className="info-row">
              <span className="info-label">Status:</span>
              <span className="info-value">
                <span className={`status-dot ${connected ? 'connected' : 'disconnected'}`}></span>
                {connected ? 'Connected' : 'Disconnected'}
              </span>
            </div>
            <div className="info-row">
              <span className="info-label">Device:</span>
              <span className="info-value">{sensorData.device || 'N/A'}</span>
            </div>
          </div>
        </div>

        {/* Sensor Cards */}
        <div className="sensor-grid">
          <div className="sensor-card">
            <div className="sensor-icon">
              <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
                <path d="M14 14.76V3.5a2.5 2.5 0 0 0-5 0v11.26a4.5 4.5 0 1 0 5 0z"/>
              </svg>
            </div>
            <div className="sensor-label">Temperature</div>
            <div className="sensor-value">{Number(sensorData.temperature || 0).toFixed(1)} °C</div>
          </div>

          <div className="sensor-card">
            <div className="sensor-icon">
              <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
                <path d="M12 2.69l5.66 5.66a8 8 0 1 1-11.31 0z"/>
              </svg>
            </div>
            <div className="sensor-label">Humidity</div>
            <div className="sensor-value">{Number(sensorData.humidity || 0).toFixed(1)} %</div>
          </div>

          <div className="sensor-card">
            <div className="sensor-icon">
              <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
                <circle cx="12" cy="12" r="10"/>
                <path d="M12 6v6l4 2"/>
              </svg>
            </div>
            <div className="sensor-label">Pressure</div>
            <div className="sensor-value">{Number(sensorData.pressure || 0).toFixed(1)} hPa</div>
          </div>

          <div className="sensor-card">
            <div className="sensor-icon">
              <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
                <path d="M3 18h18M5 18v-4l4-4 4 4 4-4v4"/>
              </svg>
            </div>
            <div className="sensor-label">Altitude</div>
            <div className="sensor-value">{Number(sensorData.altitude || 0).toFixed(1)} m</div>
          </div>
        </div>

        {/* Footer */}
        <div className="footer">
          Made by Haidar Priatama
        </div>
      </div>
    </div>
  );
}

export default App;