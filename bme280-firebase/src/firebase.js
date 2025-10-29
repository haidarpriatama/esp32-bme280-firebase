import { initializeApp } from 'firebase/app';
import { getDatabase } from 'firebase/database';
import { getAnalytics } from 'firebase/analytics';

// Your web app's Firebase configuration
const firebaseConfig = {
  apiKey: "AIzaSyCFVkD0SvlO7q_oGw7g2U9ayCZEFa_ajfc",
  authDomain: "esp32-monitoring-bme280.firebaseapp.com",
  databaseURL: "https://esp32-monitoring-bme280-default-rtdb.asia-southeast1.firebasedatabase.app",
  projectId: "esp32-monitoring-bme280",
  storageBucket: "esp32-monitoring-bme280.appspot.com",
  messagingSenderId: "1086581837257",
  appId: "1:1086581837257:web:788323d04572550d9fec18",
  measurementId: "G-4JM48989PL"
};

// Initialize Firebase
const app = initializeApp(firebaseConfig);

// Initialize Analytics (optional)
const analytics = getAnalytics(app);

// Initialize Realtime Database and get a reference to the service
export const database = getDatabase(app);

console.log("Firebase initialized successfully!");