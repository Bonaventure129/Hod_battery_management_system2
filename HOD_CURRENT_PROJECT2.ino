// =================================================================
// Included Libraries
// =================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <FS.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <TinyGPS++.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "esp_adc_cal.h"
#include "time.h"
#include "conradweb.h"

// --- Standard Libraries ---
#include <ESPmDNS.h>         // For .local domain
#include <PubSubClient.h>    // For ESP32-side MQTT


// =================================================================
// Configuration
// =================================================================
const char* AP_SSID = "ESP32-Monitor-AP";
const char* AP_PASS = "bonaventure";

const char* NTP_SERVER = "pool.ntp.org";
const long GMT_OFFSET_SEC = 3600;
const int DAYLIGHT_OFFSET_SEC = 0;

// --- 24V (8S) LiFePO4 Cutoff Threshold ---
const float VOLTAGE_CUTOFF_THRESHOLD = 28.8; // 28.8V (8 * 3.6V)

// --- INA226 Manual Configuration (from your code) ---
const uint8_t INA226_I2C_ADDRESS = 0x44;
const uint8_t INA_CONFIG_REG = 0x00;
const uint8_t INA_VOLTAGE_REG = 0x02;
const float INA_VOLTAGE_LSB = 0.00125; // 1.25mV per bit


// =================================================================
// Hardware Pin Definitions
// =================================================================
// #define VOLTAGE2_PIN 32 // COMMENTED OUT
#define CURRENT1_PIN 35
// #define CURRENT2_PIN 34 // COMMENTED OUT
#define WIFI_LED_PIN 15
#define ONE_WIRE_BUS 4
#define GPS_RX_PIN 16
#define GPS_TX_PIN 17
#define RELAY_PIN 23

// =================================================================
// Global Variables & Objects
// =================================================================
WebServer server(80);
DNSServer dnsServer;
WiFiClient espClient;
PubSubClient client(espClient); 

LiquidCrystal_I2C lcd(0x27, 20, 4);

// --- INA226 Software Averaging Filter (from your code) ---
const int NUM_READINGS = 10;      // Number of readings to average for stability
float readings[NUM_READINGS];     // Array to store the last N readings
int readIndex = 0;                // The index of the current reading
float total = 0;                  // The running total of readings
float averageVoltage = 0;         // The final averaged voltage

// --- ACS712 Auto-Calibration ---
float zeroCurrentVoltage_mv = 2500.0; // Default, will be auto-calibrated

// --- System State Variables ---
bool isAuthenticated = false;
bool relayState = false;
float latitude = 5.383739, longitude = 6.998678;
unsigned long reconnectStartTime = 0;

// --- Configuration Variables (loaded from LittleFS) ---
String webPassword = "admin";
String wifiMode = "sta";
String wifi_ssid = "";
String wifi_pass = "";

// --- MQTT Config (Pre-filled with public HiveMQ broker) ---
String mqttBroker = "broker.hivemq.com";
String mqttPort = "9001";     // WebSocket port for webpage
String mqttStdPort = "1883"; // Standard port for ESP32
String mqttUser = "";
String mqttPass = "";
String mqttDevice = "esp32-monitor"; // !! CHANGE THIS in settings for privacy !!


// --- Hardware and Timing ---
HardwareSerial neogps(2);
TinyGPSPlus gps;
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensors(&oneWire);
esp_adc_cal_characteristics_t *adc_chars;
unsigned long lastLogTime = 0;
unsigned long lastLcdSwitchTime = 0;
int displayState = 0;
const unsigned long lcdSwitchInterval = 5000;

// --- MQTT Timing ---
unsigned long lastMqttPublish = 0;
const unsigned long mqttInterval = 30000; // Publish from ESP32 every 30s

// =================================================================
// === 24V / 8S LiFePO4 BATTERY PERCENTAGE CALIBRATION ===
// =================================================================
const int VOLTAGE_TABLE_POINTS_8S = 10;
const float voltage_table_8s[VOLTAGE_TABLE_POINTS_8S] = {
  20.0, 24.0, 25.2, 25.6, 25.8, 26.0, 26.4, 26.8, 27.6, 29.2
};
const float percent_table_8s[VOLTAGE_TABLE_POINTS_8S] = {
  0.0, 5.0, 10.0, 20.0, 40.0, 70.0, 90.0, 99.0, 100.0, 100.0
};

float getBatteryPercentage(float voltage) {
  if (voltage <= voltage_table_8s[0]) return 0.0;
  if (voltage >= voltage_table_8s[VOLTAGE_TABLE_POINTS_8S - 1]) return 100.0;
  for (int i = 1; i < VOLTAGE_TABLE_POINTS_8S; i++) {
    if (voltage <= voltage_table_8s[i]) {
      float V_low = voltage_table_8s[i - 1];
      float V_high = voltage_table_8s[i];
      float P_low = percent_table_8s[i - 1];
      float P_high = percent_table_8s[i];
      return P_low + (voltage - V_low) * (P_high - P_low) / (V_high - V_low);
    }
  }
  return 100.0; 
}

// =================================================================
// Function Prototypes
// =================================================================
void callback(char* topic, byte* payload, unsigned int length); 
void handleData(), handleLogin(), handleDoLogin(), handleLogout(), handleRoot(), handleSaveSettings(), handleSaveMQTT(), handleNotFound(), handleRelay();
void setupAPMode(), loadConfig(), saveConfig(), readGPS(), saveLastGPS(), loadLastGPS(), updateLCD();
void connectMQTT(); 
void publishToMQTT(); 
void updateUptime(char* buffer, size_t bufferSize);
void logSensorData();
bool connectToWiFi();
float readCurrent(uint8_t pin);
float readVoltage_INA(); 
void setup_INA226(uint8_t address);
void calibrateCurrentSensor(); // NEW function

// =================================================================
// SETUP
// =================================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n\n===================================");
  Serial.println("Booting ESP32 Monitor...");

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  if (!LittleFS.begin(true)) { Serial.println("FATAL: LittleFS Mount Failed."); while (true); }
  loadConfig();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("ESP32 Monitor");
  lcd.setCursor(0,1);
  lcd.print("System Booting...");
  delay(2000);

  // --- Initialize INA226 Manually ---
  Wire.begin(); // Uses default I2C pins (SDA=21, SCL=22)
  setup_INA226(INA226_I2C_ADDRESS);
  Serial.println("INA226 sensor configured at 0x" + String(INA226_I2C_ADDRESS, HEX));
  lcd.setCursor(0,2);
  lcd.print("INA226 Configured");
  
  // --- Initialize INA226 software filter ---
  for (int i = 0; i < NUM_READINGS; i++) {
    readings[i] = 0;
  }
  
  neogps.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  tempSensors.begin();
  
  // --- Calibrate ADC ---
  adc_chars = (esp_adc_cal_characteristics_t*)calloc(1, sizeof(esp_adc_cal_characteristics_t));
  esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_11, ADC_WIDTH_BIT_12, 1100, adc_chars);
  
  // --- NEW: Calibrate Current Sensor ---
  calibrateCurrentSensor(); // Calibrates the zero-point

  // --- Setup ESP32 MQTT Client ---
  client.setBufferSize(1024);
  client.setServer(mqttBroker.c_str(), mqttStdPort.toInt());
  client.setCallback(callback);
  
  if (wifiMode == "sta") {
    if (connectToWiFi()) {
      Serial.println("-> System is in STA Mode.");
      configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
    } else {
      Serial.println("-> STA connection failed during setup. Switching to AP mode.");
      setupAPMode();
    }
  } else {
    Serial.println("-> System is in AP Mode.");
    setupAPMode();
  }
  
  server.on("/", HTTP_GET, handleRoot);
  server.on("/data", HTTP_GET, handleData);
  server.on("/login", HTTP_GET, handleLogin);
  server.on("/login", HTTP_POST, handleDoLogin);
  server.on("/logout", HTTP_GET, handleLogout);
  server.on("/save-settings", HTTP_POST, handleSaveSettings);
  server.on("/save-mqtt", HTTP_POST, handleSaveMQTT); 
  server.on("/relay", HTTP_GET, handleRelay);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("Web Server started.");
  Serial.println("===================================");
}

// =================================================================
// MAIN LOOP
// =================================================================
void loop() {
  if (wifiMode == "sta" && WiFi.getMode() == WIFI_STA) {
    if (WiFi.status() != WL_CONNECTED) {
      if (reconnectStartTime == 0) {
        Serial.println("WiFi connection lost. Attempting to reconnect for 3 seconds...");
        reconnectStartTime = millis();
        WiFi.reconnect();
      }
      if (millis() - reconnectStartTime > 3000) {
        Serial.println("Reconnect failed. Switching to AP mode.");
        MDNS.end(); // Stop mDNS before switching
        setupAPMode();
        reconnectStartTime = 0;
      }
    } else {
      if (reconnectStartTime != 0) {
        Serial.println("WiFi reconnected successfully!");
        reconnectStartTime = 0;
      }
    }
  }

  if (WiFi.isConnected() && mqttBroker.length() > 0) {
    if(!client.connected()){
      connectMQTT(); 
    }
    client.loop(); 

    if (millis() - lastMqttPublish > mqttInterval) {
        publishToMQTT();
        lastMqttPublish = millis();
    }
  }
  
  if (WiFi.getMode() == WIFI_AP) {
    dnsServer.processNextRequest();
  }
  
  server.handleClient();
  updateLCD();
  
  if (readVoltage_INA() >= VOLTAGE_CUTOFF_THRESHOLD && relayState) {
    relayState = false; 
    digitalWrite(RELAY_PIN, LOW); 
    Serial.println("High voltage threshold reached. Relay automatically turned OFF.");

    if (client.connected()) {
      String topic = mqttDevice + "/relay";
      client.publish(topic.c_str(), "0");
    }
  }

  if (millis() - lastLogTime > 10000) {
    logSensorData();
    lastLogTime = millis();
  }
  
  delay(10);
}

// =================================================================
// MQTT Callback Function
// =================================================================
void callback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (int i = 0; i < length; i++) { message += (char)payload[i]; }
  Serial.printf("ESP32 MQTT Message arrived. Topic: %s. Payload: %s\n", topic, message.c_str());

  String relayTopic = mqttDevice + "/relay/set";
  if (String(topic) == relayTopic) {
    bool newState = (message == "1" || message == "on" || message == "true");
    if (newState != relayState) {
      relayState = newState;
      digitalWrite(RELAY_PIN, relayState);
      Serial.println("-> Relay toggled via MQTT to: " + String(relayState ? "ON" : "OFF"));
      
      String pubTopic = mqttDevice + "/relay";
      client.publish(pubTopic.c_str(), relayState ? "1" : "0", true); // Publish retained
    }
  }
}

// =================================================================
// Web Server Handlers
// =================================================================
void handleData() {
  StaticJsonDocument<1024> doc;
  
  tempSensors.requestTemperatures();
  readGPS();

  float v1 = readVoltage_INA();
  float c1 = readCurrent(CURRENT1_PIN);
  float p1 = v1 * c1;
  float soc1 = getBatteryPercentage(v1);

  doc["temp"] = tempSensors.getTempCByIndex(0);
  doc["v1"] = v1;
  doc["c1"] = c1;
  doc["p1"] = p1;
  doc["soc1"] = soc1;
  
  doc["relay"] = relayState;
  doc["lat"] = latitude;
  doc["lng"] = longitude;
  
  char timeBuffer[32];
  struct tm timeinfo; 
  
  if (wifiMode == "sta" && getLocalTime(&timeinfo, 1000)) {
    strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", &timeinfo);
    doc["timeLabel"] = "Last Update";
    doc["timeValue"] = timeBuffer;
    doc["mapWidget"] = "<iframe src='https://maps.google.com/maps?q=" + String(latitude, 6) + "," + String(longitude, 6) + "&z=15&output=embed'></iframe>";
  } else {
    updateUptime(timeBuffer, sizeof(timeBuffer));
    doc["timeLabel"] = "Device Uptime";
    doc["timeValue"] = timeBuffer;
    doc["mapWidget"] = "<div style='padding: 2rem; text-align: center;'><p>Connect to Wi-Fi to see live map.</p><a href='https://maps.google.com/maps?q=" + String(latitude, 6) + "," + String(longitude, 6) + "' target='_blank' class='button'>View Last Known Location</a></div>";
  }
  
  String json;
  serializeJson(doc, json);
  server.send(200, "application/json", json);
}

void handleRoot() {
  if (!isAuthenticated) { server.sendHeader("Location", "/login", true); server.send(302, "text/plain", ""); return; }
  String page = index_html;
  
  page.replace("##WIFI_SSID##", wifi_ssid);
  page.replace("##WIFI_PASS##", wifi_pass);
  page.replace("##WIFI_MODE_STA##", (wifiMode == "sta") ? "selected" : "");
  page.replace("##WIFI_MODE_AP##", (wifiMode == "ap") ? "selected" : "");
  
  page.replace("##MQTT_BROKER##", mqttBroker);
  page.replace("##MQTT_PORT##", mqttPort); 
  page.replace("##MQTT_STD_PORT##", mqttStdPort); 
  page.replace("##MQTT_USER##", mqttUser);
  page.replace("##MQTT_PASS##", mqttPass);
  page.replace("##MQTT_DEVICE##", mqttDevice);
  
  server.send(200, "text/html", page);
}

void handleLogin() {
  String page = login_html;
  page.replace("##ERROR_MSG##", "");
  server.send(200, "text/html", page);
}

void handleDoLogin() {
  if (server.hasArg("password") && server.arg("password") == webPassword) {
    isAuthenticated = true;
    Serial.println("Login successful.");
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", "");
  } else {
    String page = login_html;
    Serial.println("Login failed.");
    page.replace("##ERROR_MSG##", "Invalid Password!");
    server.send(200, "text/html", page);
  }
}

void handleLogout() {
  isAuthenticated = false;
  Serial.println("User logged out.");
  server.sendHeader("Location", "/login", true);
  server.send(302, "text/plain", "");
}

void handleSaveMQTT() {
  if (!isAuthenticated) { server.send(401, "text/plain", "Unauthorized"); return; }
  Serial.println("Saving MQTT configuration...");

  if (server.hasArg("mqtt_broker")) mqttBroker = server.arg("mqtt_broker");
  if (server.hasArg("mqtt_port")) mqttPort = server.arg("mqtt_port");
  if (server.hasArg("mqtt_std_port")) mqttStdPort = server.arg("mqtt_std_port"); 
  if (server.hasArg("mqtt_user")) mqttUser = server.arg("mqtt_user");
  if (server.hasArg("mqtt_pass")) mqttPass = server.arg("mqtt_pass");
  if (server.hasArg("mqtt_device")) mqttDevice = server.arg("mqtt_device");
  
  saveConfig();

  client.setServer(mqttBroker.c_str(), mqttStdPort.toInt());
  if (client.connected()) {
    client.disconnect();
    Serial.println("MQTT client disconnected to apply new settings on next cycle.");
  }
  
  server.sendHeader("Location", "/#MQTT", true);
  server.send(302, "text/plain", "Redirecting");
}

void handleSaveSettings() {
  if (!isAuthenticated) { server.send(401, "text/plain", "Unauthorized"); return; }
  
  Serial.println("Saving Network & Security configuration...");
  if (server.hasArg("wifi_mode")) wifiMode = server.arg("wifi_mode");
  if (server.hasArg("ssid")) wifi_ssid = server.arg("ssid");
  if (server.hasArg("new_pass") && server.arg("new_pass").length() > 0) webPassword = server.arg("new_pass");
  if (server.hasArg("pass")) wifi_pass = server.arg("pass");
  
  saveConfig();
  
  String response_html = "<html><head><meta http-equiv='refresh' content='4;url=/' /></head><body style='font-family: Poppins, sans-serif; text-align: center; margin-top: 50px;'><h1>Settings Saved!</h1><p>The device will now restart.</p></body></html>";
  server.send(200, "text/html", response_html);
  delay(1000);
  ESP.restart();
}

void handleRelay() {
  if (!isAuthenticated) { server.send(401, "text/plain", "Unauthorized"); return; }
  relayState = !relayState;
  digitalWrite(RELAY_PIN, relayState);
  Serial.println("Relay toggled via web to: " + String(relayState ? "ON" : "OFF"));
  
  if (client.connected()) {
    String topic = mqttDevice + "/relay";
    client.publish(topic.c_str(), relayState ? "1" : "0", true); 
  }

  server.sendHeader("Location", "/", true); server.send(302, "text/plain", "");
}

void handleNotFound(){
  if (WiFi.getMode() == WIFI_AP) {
    Serial.println("Captive Portal: Redirecting client to login page.");
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/login", true);
    server.send(302, "text/plain", "");
    return;
  }
  server.send(404, "text/plain", "404: Not Found");
}

// =================================================================
// System, Sensor, and Helper Functions
// =================================================================
void setupAPMode() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  dnsServer.start(53, "*", WiFi.softAPIP());
  Serial.println("AP Mode Initialized. SSID: " + String(AP_SSID) + ", IP: " + WiFi.softAPIP().toString());
  
  if (MDNS.begin("esp32-monitor")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS responder started: http://esp32-monitor.local");
  }
}

bool connectToWiFi() {
  if (wifi_ssid.length() == 0) {
    Serial.println("No SSID configured, cannot connect in STA mode.");
    return false;
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifi_ssid.c_str(), wifi_pass.c_str());
  Serial.print("Connecting to " + wifi_ssid);
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 20000) {
    Serial.print("."); delay(500);
  }
  if (WiFi.status() == WL_CONNECTED) { 
    Serial.println("\n-> Connected! IP: " + WiFi.localIP().toString()); 
    if (MDNS.begin("esp32-monitor")) {
      MDNS.addService("http", "tcp", 80);
      Serial.println("mDNS responder started: http://esp32-monitor.local");
    }
    return true; 
  }
  Serial.println("\n-> Connection Failed.");
  return false;
}

void connectMQTT() {
  if (client.connected() || !WiFi.isConnected() || mqttBroker.length() == 0) return;
  
  long now = millis();
  static long lastReconnectAttempt = 0;
  if (now - lastReconnectAttempt > 5000) { 
    lastReconnectAttempt = now;
    Serial.print("Attempting ESP32 MQTT connection to broker: " + mqttBroker);
    Serial.println(" Port: " + mqttStdPort);
    
    String clientId = "esp32-monitor-" + String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str(), mqttUser.c_str(), mqttPass.c_str())) {
      Serial.println(" -> Connected!");
      String topic = mqttDevice + "/relay/set";
      client.subscribe(topic.c_str());
      Serial.println("   Subscribed to: " + topic);
    } else {
      Serial.print(" -> Failed, rc="); Serial.println(client.state());
    }
  }
}

void publishToMQTT() {
  if (!client.connected()) return;

  StaticJsonDocument<512> doc;
  tempSensors.requestTemperatures();
  
  float v1 = readVoltage_INA()-0.9;
  float c1 = readCurrent(CURRENT1_PIN);

  doc["temp"] = tempSensors.getTempCByIndex(0);
  doc["voltage"] = v1;
  doc["soc"] = getBatteryPercentage(v1);
  doc["current"] = c1;
  doc["power"] = v1 * c1;
  doc["relay"] = relayState;
  doc["lat"] = latitude;
  doc["lng"] = longitude;
  
  char payload[512];
  serializeJson(doc, payload);
  
  String topic = mqttDevice + "/data";
  
  Serial.println("Publishing data from ESP32 to MQTT: " + String(payload));
  if (client.publish(topic.c_str(), payload, true)) { // Publish with retain
    Serial.println("-> ESP32 MQTT publish successful.");
  } else {
    Serial.println("-> ESP32 MQTT publish FAILED.");
  }
}


void saveConfig() {
  StaticJsonDocument<1024> doc;
  doc["web_password"] = webPassword;
  doc["wifi_mode"] = wifiMode;
  doc["ssid"] = wifi_ssid;
  doc["password"] = wifi_pass;
  doc["mqtt_broker"] = mqttBroker;
  doc["mqtt_port"] = mqttPort;
  doc["mqtt_std_port"] = mqttStdPort; 
  doc["mqtt_user"] = mqttUser;
  doc["mqtt_pass"] = mqttPass;
  doc["mqtt_device"] = mqttDevice;
  
  File configFile = LittleFS.open("/config.json", "w");
  if (!configFile) { Serial.println("ERROR: Failed to open config file for writing"); return; }
  serializeJson(doc, configFile);
  configFile.close();
  Serial.println("Configuration saved to LittleFS.");
}

void loadConfig() {
  File configFile = LittleFS.open("/config.json", "r");
  if (!configFile) { 
    Serial.println("INFO: No config file found, using defaults (including HiveMQ)."); 
    return; // Keep global defaults
  }
  
  StaticJsonDocument<1024> doc;
  if (deserializeJson(doc, configFile) == DeserializationError::Ok) {
    webPassword = doc["web_password"] | "admin";
    wifiMode = doc["wifi_mode"] | "sta";
    wifi_ssid = doc["ssid"] | "";
    wifi_pass = doc["password"] | "";
    // Load saved settings, or use HiveMQ defaults if keys are missing
    mqttBroker = doc["mqtt_broker"] | "broker.hivemq.com";
    mqttPort = doc["mqtt_port"] | "9001";
    mqttStdPort = doc["mqtt_std_port"] | "1883"; 
    mqttUser = doc["mqtt_user"] | "";
    mqttPass = doc["mqtt_pass"] | "";
    mqttDevice = doc["mqtt_device"] | "esp32-monitor";
    
    Serial.println("Configuration loaded from LittleFS.");
  } else {
    Serial.println("ERROR: Failed to parse config file, using defaults.");
  }
  configFile.close();
}

void updateUptime(char* buffer, size_t bufferSize) {
  unsigned long seconds = millis() / 1000;
  int days = seconds / 86400; seconds %= 86400;
  int hours = seconds / 3600; seconds %= 3600;
  int minutes = seconds / 60;
  snprintf(buffer, bufferSize, "%dd %dh %dm", days, hours, minutes);
}

void updateLCD() {
  if (millis() - lastLcdSwitchTime < lcdSwitchInterval) return;
  lastLcdSwitchTime = millis();
  
  displayState = (displayState + 1) % 3; 
  lcd.clear();

  char lineBuffer[21];

  switch (displayState) {
    case 0: {
      float v1 = readVoltage_INA(); float c1 = readCurrent(CURRENT1_PIN);
      float soc1 = getBatteryPercentage(v1);
      lcd.setCursor(0, 0); lcd.print("--- BATT 1 (INA) ---");
      snprintf(lineBuffer, sizeof(lineBuffer), "V:%.2fV I:%.2fA", v1, c1);
      lcd.setCursor(0, 1); lcd.print(lineBuffer);
      snprintf(lineBuffer, sizeof(lineBuffer), "SOC: %.0f%% P:%.1fW", soc1, v1 * c1);
      lcd.setCursor(0, 2); lcd.print(lineBuffer);
      break;
    }
    case 1: { 
      tempSensors.requestTemperatures();
      readGPS();
      lcd.setCursor(0, 0); lcd.print("--- SYSTEM STATUS --");
      snprintf(lineBuffer, sizeof(lineBuffer), "Temp: %.2fC", tempSensors.getTempCByIndex(0));
      lcd.setCursor(0, 1); lcd.print(lineBuffer);
      snprintf(lineBuffer, sizeof(lineBuffer), "Relay: %s", relayState ? "ON" : "OFF");
      lcd.setCursor(0, 2); lcd.print(lineBuffer);
      snprintf(lineBuffer, sizeof(lineBuffer), "Sats: %d", gps.satellites.value());
      lcd.setCursor(0, 3); lcd.print(lineBuffer);
      break;
    }
    case 2: 
      lcd.setCursor(0, 0); lcd.print("--- NETWORK STATUS --");
      if (WiFi.getMode() == WIFI_AP) {
          lcd.setCursor(0, 1); lcd.print("Mode: Access Point");
          lcd.setCursor(0, 2); lcd.print("IP: " + WiFi.softAPIP().toString());
          lcd.setCursor(0, 3); lcd.print("http://esp32-monitor.local");
      } else {
          lcd.setCursor(0, 1); lcd.print("Mode: STA Client");
          if (WiFi.isConnected()) {
              lcd.setCursor(0, 2); lcd.print("IP: " + WiFi.localIP().toString());
              lcd.setCursor(0, 3); 
              lcd.printf("MQTT(ESP): %s", client.connected() ? "OK" : "Offline");
          } else {
              lcd.setCursor(0, 2); lcd.print("Status: Disconnected");
          }
      }
      break;
  }
}

void logSensorData() {
    tempSensors.requestTemperatures();
    float v1 = readVoltage_INA();
    float c1 = readCurrent(CURRENT1_PIN);
    readGPS();
    Serial.println("\n----- SENSOR LOG -----");
    Serial.printf("  Temp: %.2f C\n", tempSensors.getTempCByIndex(0));
    Serial.printf("  Batt 1: %.2f V (INA), %.2f A (ACS)\n", v1, c1);
    Serial.printf("  GPS: %.6f, %.6f | Sats: %d\n", latitude, longitude, gps.satellites.value());
    Serial.printf("  State: Relay is %s | Wi-Fi is %s | Mode: %s\n", relayState ? "ON" : "OFF", WiFi.isConnected() ? "Connected" : "Disconnected", (WiFi.getMode() == WIFI_AP) ? "AP" : "STA");
    Serial.printf("  MQTT(ESP): %s\n", client.connected() ? "Connected" : "Disconnected");
    Serial.println("----------------------");
}

void readGPS() {
  while (neogps.available()) {
    if (gps.encode(neogps.read())) {
      if (gps.location.isUpdated() && gps.location.isValid()) {
        latitude = gps.location.lat();
        longitude = gps.location.lng();
        saveLastGPS();
      }
    }
  }
}
void saveLastGPS() {
  File file = LittleFS.open("/lastgps.txt", "w");
  if(file) {
    file.printf("%.6f,%.6f", latitude, longitude);
    file.close();
  }
}
void loadLastGPS() {
  if (LittleFS.exists("/lastgps.txt")) {
    File file = LittleFS.open("/lastgps.txt", "r");
    if (file) {
      String gpsData = file.readStringUntil('\n');
      file.close();
      int commaIndex = gpsData.indexOf(',');
      if (commaIndex > 0) {
        latitude = gpsData.substring(0, commaIndex).toFloat();
        longitude = gpsData.substring(commaIndex + 1).toFloat();
        Serial.println("INFO: Loaded last known GPS location from LittleFS.");
      }
    }
  } else {
    Serial.println("INFO: No GPS data file found, using default coordinates.");
  }
}

// --- NEW: INA226 Manual Setup Function ---
void setup_INA226(uint8_t address) {
  Wire.beginTransmission(address);
  Wire.write(INA_CONFIG_REG); // Point to the configuration register
  Wire.write(0x4F);       // Write the high byte of the config (1024x avg)
  Wire.write(0xFF);       // Write the low byte of the config (8.244ms conv time)
  Wire.endTransmission();
}

// --- UPDATED: INA226 Manual Voltage Reading Function ---
float readVoltage_INA() {
  Wire.beginTransmission(INA226_I2C_ADDRESS);
  Wire.write(INA_VOLTAGE_REG);
  Wire.endTransmission();

  Wire.requestFrom(INA226_I2C_ADDRESS, 2);

  if (Wire.available() >= 2) {
    uint16_t rawVoltage = (Wire.read() << 8) | Wire.read();
    float sensorVoltage = rawVoltage * INA_VOLTAGE_LSB;

    // Apply the moving average software filter
    total = total - readings[readIndex];         // Subtract the oldest reading
    readings[readIndex] = sensorVoltage;         // Store the new reading
    total = total + readings[readIndex];         // Add the new reading to the total
    readIndex = readIndex + 1;                   // Advance to the next position
    if (readIndex >= NUM_READINGS) {             // If at the end of the array...
      readIndex = 0;                             // ...wrap around to the beginning
    }
    averageVoltage = total / NUM_READINGS;       // Calculate the average

    return averageVoltage;
    
  } else {
    Serial.println("Failed to read from INA226.");
    return 0.0; // Return 0 on failure
  }
}

// --- NEW: Calibrate Current Sensor ---
void calibrateCurrentSensor() {
  Serial.println("Calibrating ACS712 zero-point. Do not apply current...");
  lcd.setCursor(0, 3);
  lcd.print("Calibrating Current...");
  
  long total_adc = 0;
  for (int i = 0; i < 1000; i++) {
    total_adc += analogRead(CURRENT1_PIN);
    delay(1);
  }
  uint32_t avg_adc = total_adc / 1000;
  zeroCurrentVoltage_mv = esp_adc_cal_raw_to_voltage(avg_adc, adc_chars);
  
  Serial.printf("ACS712 Zero-Point calibrated to: %.1f mV\n", zeroCurrentVoltage_mv);
  lcd.setCursor(0, 3);
  lcd.print("Current Sensor OK   ");
  delay(1000); // Show message for a second
}


// --- UPDATED: readCurrent for 30A Sensor ---
float readCurrent(uint8_t pin) {
  // Calibrated for ACS712-30A
  const float SENSITIVITY = 0.066; // 66mV/A for 30A module
  const float ZERO_VOLTAGE_V = zeroCurrentVoltage_mv / 1000.0; // Use auto-calibrated value
  
  uint32_t sum_raw = 0;
  for (int i = 0; i < 20; i++) { // 20 readings for stability
     sum_raw += analogRead(pin); 
     delay(1); 
  }
  uint32_t voltage_mv = esp_adc_cal_raw_to_voltage(sum_raw / 20, adc_chars);
  
  // Return absolute value as current can flow both ways
  return fabs(((voltage_mv / 1000.0) - ZERO_VOLTAGE_V) / SENSITIVITY);
}
