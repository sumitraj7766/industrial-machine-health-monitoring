#include "https://wokwi.com/libraries/PubSubClient.h"
#include "https://wokwi.com/libraries/Adafruit_MPU6050.h"
#include "https://wokwi.com/libraries/Adafruit_Sensor.h"
#include "https://wokwi.com/libraries/DHT.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "DHT.h"

// --------- SENSOR PINS ----------
#define DHTPIN 4
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);
Adafruit_MPU6050 mpu;

// --------- WIFI SETTINGS ----------
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// --------- MQTT (HiveMQ Cloud) ----------
const char* mqtt_server = "1de8813352d84e7aa033735124400d6b.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_user = "SUMIT";
const char* mqtt_pass = "Sumitraj@123";

WiFiClientSecure espClient;
PubSubClient client(espClient);

// -------- WIFI CONNECT ----------
void setup_wifi() {
  delay(100);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");
}

// -------- MQTT RECONNECT ----------
void reconnect() {
  while (!client.connected()) {
    Serial.println("Connecting to MQTT...");

    if (client.connect("ESP32Client", mqtt_user, mqtt_pass)) {
      Serial.println("Connected to HiveMQ!");
    } else {
      Serial.print("Failed, rc=");
      Serial.print(client.state());
      Serial.println(" retrying in 2s...");
      delay(2000);
    }
  }
}

// -------- SETUP ----------
void setup() {
  Serial.begin(115200);
  delay(1000);

  dht.begin();
  mpu.begin();

  setup_wifi();

  // TLS required for HiveMQ
  espClient.setInsecure();

  client.setServer(mqtt_server, mqtt_port);
}

// -------- MAIN LOOP ----------
void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Read temperature
  float temp = dht.readTemperature();

  // Read vibration using accelerometer
  sensors_event_t a, g, temp_mpu;
  mpu.getEvent(&a, &g, &temp_mpu);

  float vibration = abs(a.acceleration.x) +
                    abs(a.acceleration.y) +
                    abs(a.acceleration.z);

  // ------ Create JSON payload ------
  String payload = "{";
  payload += "\"temperature\":" + String(temp) + ",";
  payload += "\"vibration\":" + String(vibration);
  payload += "}";

  // Publish to MQTT
  client.publish("factory/machine01", payload.c_str());

  Serial.println("Published: " + payload);

  delay(1000);  // 1 second delay
}