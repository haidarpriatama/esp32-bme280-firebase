#include <WiFi.h>
#include <FirebaseESP32.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

// Provide the token generation process info
#include <addons/TokenHelper.h>
// Provide the RTDB payload printing info
#include <addons/RTDBHelper.h>

// WiFi credentials
#define WIFI_SSID "VTC3.atas_2.4GHz"
#define WIFI_PASSWORD "p3rseverance"

// Firebase project credentials
#define DATABASE_URL "https://esp32-monitoring-bme280-default-rtdb.asia-southeast1.firebasedatabase.app"
#define API_KEY "AIzaSyCFVkD0SvlO7q_oGw7g2U9ayCZEFa_ajfc"

// Firebase objects
FirebaseData firebaseData;
FirebaseAuth auth;
FirebaseConfig config;

// BME280 sensor
Adafruit_BME280 bme;

// Timing
unsigned long sendDataPrevMillis = 0;
const long sendDataInterval = 5000; // 5 detik

bool signupOK = false;

void setup() {
  Serial.begin(115200);
  Serial.println();
  
  // Initialize BME280
  Serial.println("Initializing BME280...");
  if (!bme.begin(0x76)) {  // Coba 0x76, jika tidak bisa ganti ke 0x77
    Serial.println("Could not find BME280 sensor!");
    Serial.println("Check wiring or try address 0x77");
    while (1) delay(10);
  }
  Serial.println("BME280 initialized successfully!");

  // Connect to WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.println("Connected to WiFi!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Configure Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // Sign up (anonymous)
  Serial.println("Connecting to Firebase...");
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase authentication OK");
    signupOK = true;
  } else {
    Serial.printf("Firebase signup error: %s\n", config.signer.signupError.message.c_str());
  }

  // Assign the callback function for token generation
  config.token_status_callback = tokenStatusCallback;

  // Initialize Firebase
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  Serial.println("Setup complete!");
  Serial.println("-------------------");
}

void loop() {
  if (Firebase.ready() && signupOK && (millis() - sendDataPrevMillis > sendDataInterval || sendDataPrevMillis == 0)) {
    sendDataPrevMillis = millis();

    // Read sensor data
    float temperature = bme.readTemperature();
    float humidity = bme.readHumidity();
    float pressure = bme.readPressure() / 100.0F;
    float altitude = bme.readAltitude(1013.25);

    Serial.println("Reading sensor data...");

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
    Serial.println("-------------------");
  }
}