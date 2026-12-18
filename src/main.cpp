
#include <Arduino.h>
#include <DHT.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <SD.h>
#include <math.h>

// sensor and LED
#define DHTPIN 15
#define DHTTYPE DHT22
#define LEDPIN 2

// SD-card SPI labak
#define SD_CS 5
#define SD_SCK 18
#define SD_MISO 19
#define SD_MOSI 23

const char* configFile = "/config.txt";

// Wi-Fi
const char* wifiSSID = "Wokwi-GUEST";
const char* wifiPassword = "";

// MQTT
const char* mqttServer = "test.mosquitto.org";
const int mqttPort = 1883;

const char* statusTopic = "iot-csenge-2026/status";
const char* controlTopic = "iot-csenge-2026/control";

DHT dht(DHTPIN, DHTTYPE);

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

// running es saved conf
float threshold = 25.0;
float savedThreshold = 25.0;

bool sdReady = false;
bool hasSavedConfig = false;

unsigned long lastMeasurement = 0;

// good number for the weather?
bool validThreshold(float value) {
  return isfinite(value) &&
         value >= -40.0 &&
         value <= 80.0;
}

// text to string
bool parseThreshold(String text, float &result) {
  text.trim();

  if (text.length() == 0) {
    return false;
  }

  char* endPtr;
  result = strtof(text.c_str(), &endPtr);

  return endPtr != text.c_str() &&
         *endPtr == '\0' &&
         validThreshold(result);
}

// conf reading from sd card
bool readSavedConfig() {
  if (!sdReady) {
    Serial.println("SD card unavailable!");
    return false;
  }

  if (!SD.exists(configFile)) {
    Serial.println("No saved config.");
    return false;
  }

  File file = SD.open(configFile, FILE_READ);

  if (!file) {
    Serial.println("Cannot open config file!");
    return false;
  }

  String content = file.readStringUntil('\n');
  file.close();

  float value;

  if (!parseThreshold(content, value)) {
    Serial.println("Invalid saved config!");
    return false;
  }

  savedThreshold = value;
  hasSavedConfig = true;

  Serial.print("Saved threshold: ");
  Serial.println(savedThreshold);

  return true;
}

// actual treshold saving
bool saveConfig() {
  if (!sdReady) {
    Serial.println("SD card unavailable!");
    return false;
  }

  File file = SD.open(configFile, "w");

  if (!file) {
    Serial.println("Cannot write config!");
    return false;
  }

  bool ok = file.println(threshold, 2) > 0;
  file.close();

  if (ok) {
    savedThreshold = threshold;
    hasSavedConfig = true;
    Serial.println("Configuration saved!");
  } else {
    Serial.println("Save failed!");
  }

  return ok;
}

// measurenement and conf sending
void publishStatus() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Sensor error!");
    return;
  }

  bool ledOn = temperature > threshold;
  digitalWrite(LEDPIN, ledOn ? HIGH : LOW);

  String message = "{";
  message += "\"temperature\":" + String(temperature, 2);
  message += ",\"humidity\":" + String(humidity, 2);
  message += ",\"threshold\":" + String(threshold, 2);
  message += ",\"saved_threshold\":";

  if (hasSavedConfig) {
    message += String(savedThreshold, 2);
  } else {
    message += "null";
  }

  message += ",\"sd_ready\":";
  message += (sdReady ? "true" : "false");

  message += ",\"led\":";
  message += (ledOn ? "true" : "false");
  message += "}";

  if (mqtt.connected()) {
    mqtt.publish(statusTopic, message.c_str());
  }

  Serial.println("Status: " + message);
}

// MQTT orders receving
void mqttCallback(char* topic, byte* payload,
                  unsigned int length) {

  String command = "";

  for (unsigned int i = 0; i < length; i++) {
    command += (char)payload[i];
  }

  command.trim();
  Serial.println("Received: " + command);

  if (command == "get" ||
      command == "get_saved") {
    if (command == "get_saved") {
      readSavedConfig();
    }
    publishStatus();
  }
  else if (command.startsWith("set:")) {
    float value;

    if (parseThreshold(command.substring(4), value)) {
      threshold = value;
      Serial.println("Threshold changed!");
    } else {
      Serial.println("Invalid threshold!");
    }

    publishStatus();
  }
  else if (command == "save") {
    saveConfig();
    publishStatus();
  }
  else if (command == "load") {
    if (readSavedConfig()) {
      threshold = savedThreshold;
      Serial.println("Configuration loaded!");
    }
    publishStatus();
  }
  else {
    Serial.println("Unknown command!");
  }
}

// Wi-Fi connection
void connectWiFi() {
  Serial.print("Connecting to WiFi");

  WiFi.begin(wifiSSID, wifiPassword, 6);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected!");
}

// MQTT connection
void connectMQTT() {
  while (!mqtt.connected()) {
    Serial.println("Connecting to MQTT...");

    String clientId = "esp32-monitor-";
    clientId += String((uint32_t)ESP.getEfuseMac(), HEX);

    if (mqtt.connect(clientId.c_str())) {
      Serial.println("MQTT connected!");
      mqtt.subscribe(controlTopic);
    } else {
      Serial.print("MQTT error: ");
      Serial.println(mqtt.state());
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LEDPIN, OUTPUT);
  digitalWrite(LEDPIN, LOW);

  dht.begin();

  // SD-card initialisation
  SPI.begin();
  sdReady = SD.begin(5, SPI, 1000000);

  if (sdReady) {
    Serial.println("SD card initialized!");

    // loading saved treshold 
    if (readSavedConfig()) {
      threshold = savedThreshold;
    }
  } else {
    Serial.println("SD initialization failed!");
  }

  connectWiFi();

  mqtt.setServer(mqttServer, mqttPort);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(512);

  connectMQTT();

  Serial.println("IoT Temperature Monitor started!");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (!mqtt.connected()) {
    connectMQTT();
  }

  mqtt.loop();

  if (millis() - lastMeasurement >= 2000) {
    lastMeasurement = millis();
    publishStatus();
  }
}
