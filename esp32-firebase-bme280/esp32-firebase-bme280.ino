#include <WiFi.h>
#include <FirebaseESP32.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <Preferences.h>

// Provide the token generation process info
#include <addons/TokenHelper.h>
// Provide the RTDB payload printing info
#include <addons/RTDBHelper.h>

// Default WiFi credentials (akan digunakan jika tidak ada input baru)
#define DEFAULT_WIFI_SSID "VTC3.atas_2.4GHz"
#define DEFAULT_WIFI_PASSWORD "p3rseverance"

// Firebase project credentials
#define DATABASE_URL "https://esp32-monitoring-bme280-default-rtdb.asia-southeast1.firebasedatabase.app"
#define API_KEY "AIzaSyCFVkD0SvlO7q_oGw7g2U9ayCZEFa_ajfc"

// Firebase objects
FirebaseData firebaseData;
FirebaseAuth auth;
FirebaseConfig config;

// BME280 sensor
Adafruit_BME280 bme;

// Preferences untuk menyimpan WiFi credentials
Preferences preferences;

// WiFi credentials variables
String wifi_ssid = "";
String wifi_password = "";

// Timing
unsigned long sendDataPrevMillis = 0;
const long sendDataInterval = 5000; // 5 detik

bool signupOK = false;

// Function declarations
void loadWiFiCredentials();
void saveWiFiCredentials(String ssid, String password);
bool connectToWiFi(String ssid, String password, int timeout);
void inputWiFiCredentials();

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("=== ESP32 BME280 Firebase Monitor ===");
  
  // Initialize BME280
  Serial.println("\n[1/4] Initializing BME280...");
  if (!bme.begin(0x76)) {  // Coba 0x76, jika tidak bisa ganti ke 0x77
    Serial.println("❌ Could not find BME280 sensor!");
    Serial.println("Check wiring or try address 0x77");
    while (1) delay(10);
  }
  Serial.println("✓ BME280 initialized successfully!");

  // Load saved WiFi credentials
  Serial.println("\n[2/4] Loading WiFi credentials...");
  loadWiFiCredentials();

  // Connect to WiFi
  Serial.println("\n[3/4] Connecting to WiFi...");
  bool connected = false;
  
  // Coba koneksi dengan credentials yang tersimpan atau default
  if (wifi_ssid.length() > 0) {
    Serial.println("Trying saved credentials...");
    Serial.print("SSID: ");
    Serial.println(wifi_ssid);
    connected = connectToWiFi(wifi_ssid, wifi_password, 20);
  }
  
  // Jika gagal, coba default credentials
  if (!connected) {
    Serial.println("\nTrying default credentials...");
    Serial.print("SSID: ");
    Serial.println(DEFAULT_WIFI_SSID);
    connected = connectToWiFi(DEFAULT_WIFI_SSID, DEFAULT_WIFI_PASSWORD, 20);
    
    if (connected) {
      // Simpan default credentials jika berhasil
      saveWiFiCredentials(DEFAULT_WIFI_SSID, DEFAULT_WIFI_PASSWORD);
    }
  }
  
  // Jika masih gagal, minta input manual
  while (!connected) {
    Serial.println("\n❌ WiFi connection failed!");
    Serial.println("\n=== Manual WiFi Setup ===");
    inputWiFiCredentials();
    
    Serial.println("\nConnecting with new credentials...");
    connected = connectToWiFi(wifi_ssid, wifi_password, 30);
    
    if (connected) {
      saveWiFiCredentials(wifi_ssid, wifi_password);
    } else {
      Serial.println("\nConnection failed. Try again? (y/n)");
      while (!Serial.available()) delay(100);
      char retry = Serial.read();
      while (Serial.available()) Serial.read(); // Clear buffer
      
      if (retry != 'y' && retry != 'Y') {
        Serial.println("Restarting ESP32...");
        delay(2000);
        ESP.restart();
      }
    }
  }
  
  Serial.println("\n✓ Connected to WiFi!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.print("Signal Strength: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");

  // Configure Firebase
  Serial.println("\n[4/4] Connecting to Firebase...");
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // Sign up (anonymous)
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("✓ Firebase authentication OK");
    signupOK = true;
  } else {
    Serial.printf("❌ Firebase signup error: %s\n", config.signer.signupError.message.c_str());
  }

  // Assign the callback function for token generation
  config.token_status_callback = tokenStatusCallback;

  // Initialize Firebase
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  Serial.println("\n=== Setup Complete! ===");
  Serial.println("Sending data every 5 seconds...\n");
}

void loop() {
  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠ WiFi disconnected! Reconnecting...");
    WiFi.reconnect();
    delay(5000);
    return;
  }

  if (Firebase.ready() && signupOK && (millis() - sendDataPrevMillis > sendDataInterval || sendDataPrevMillis == 0)) {
    sendDataPrevMillis = millis();

    // Read sensor data
    float temperature = bme.readTemperature();
    float humidity = bme.readHumidity();
    float pressure = bme.readPressure() / 100.0F;
    float altitude = bme.readAltitude(1013.25);

    Serial.println("📊 Reading sensor data...");

    // Send temperature to Firebase
    if (Firebase.setFloat(firebaseData, "/sensor/temperature", temperature)) {
      Serial.print("✓ Temperature: ");
      Serial.print(temperature);
      Serial.println(" °C");
    } else {
      Serial.println("✗ Failed to send temperature");
      Serial.println("Reason: " + firebaseData.errorReason());
    }

    // Send humidity to Firebase
    if (Firebase.setFloat(firebaseData, "/sensor/humidity", humidity)) {
      Serial.print("✓ Humidity: ");
      Serial.print(humidity);
      Serial.println(" %");
    } else {
      Serial.println("✗ Failed to send humidity");
      Serial.println("Reason: " + firebaseData.errorReason());
    }

    // Send pressure to Firebase
    if (Firebase.setFloat(firebaseData, "/sensor/pressure", pressure)) {
      Serial.print("✓ Pressure: ");
      Serial.print(pressure);
      Serial.println(" hPa");
    } else {
      Serial.println("✗ Failed to send pressure");
      Serial.println("Reason: " + firebaseData.errorReason());
    }

    // Send altitude to Firebase
    if (Firebase.setFloat(firebaseData, "/sensor/altitude", altitude)) {
      Serial.print("✓ Altitude: ");
      Serial.print(altitude);
      Serial.println(" m");
    } else {
      Serial.println("✗ Failed to send altitude");
      Serial.println("Reason: " + firebaseData.errorReason());
    }

    // Update timestamp
    Firebase.setInt(firebaseData, "/sensor/timestamp", millis());

    // Update status
    Firebase.setString(firebaseData, "/sensor/status", "Connected");
    Firebase.setString(firebaseData, "/sensor/device", "ESP32");

    Serial.println("✓ All data sent successfully!");
    Serial.println("-------------------\n");
  }
}

// Load WiFi credentials from Preferences
void loadWiFiCredentials() {
  preferences.begin("wifi", false);
  wifi_ssid = preferences.getString("ssid", "");
  wifi_password = preferences.getString("password", "");
  preferences.end();
  
  if (wifi_ssid.length() > 0) {
    Serial.println("✓ Found saved WiFi credentials");
  } else {
    Serial.println("ℹ No saved WiFi credentials found");
  }
}

// Save WiFi credentials to Preferences
void saveWiFiCredentials(String ssid, String password) {
  preferences.begin("wifi", false);
  preferences.putString("ssid", ssid);
  preferences.putString("password", password);
  preferences.end();
  Serial.println("✓ WiFi credentials saved!");
}

// Connect to WiFi with timeout
bool connectToWiFi(String ssid, String password, int timeout) {
  WiFi.disconnect(true);   // Tambahkan baris ini
  delay(1000);             // kasih waktu sebentar
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
  
  Serial.print("Connecting");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < timeout) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();
  
  return (WiFi.status() == WL_CONNECTED);
}

// Input WiFi credentials via Serial
void inputWiFiCredentials() {
  Serial.println("\nEnter WiFi SSID:");
  Serial.print("> ");
  
  // Wait for SSID input
  while (!Serial.available()) {
    delay(100);
  }
  wifi_ssid = Serial.readStringUntil('\n');
  wifi_ssid.trim();
  Serial.println(wifi_ssid);
  
  // Clear remaining buffer
  while (Serial.available()) {
    Serial.read();
  }
  
  Serial.println("\nEnter WiFi Password:");
  Serial.print("> ");
  
  // Wait for password input
  while (!Serial.available()) {
    delay(100);
  }
  wifi_password = Serial.readStringUntil('\n');
  wifi_password.trim();
  Serial.println("********"); // Hide password display
  
  // Clear remaining buffer
  while (Serial.available()) {
    Serial.read();
  }
  
  Serial.println("\nCredentials received:");
  Serial.print("SSID: ");
  Serial.println(wifi_ssid);
  Serial.print("Password: ");
  for (int i = 0; i < wifi_password.length(); i++) {
    Serial.print("*");
  }
  Serial.println();
}