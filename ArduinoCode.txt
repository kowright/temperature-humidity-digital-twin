#include <DNSServer.h>
#include <WiFi.h>
#include "DHT.h"
#include <PubSubClient.h>

// Set the pin the sensor is connected to
#define DHTPIN 14     

// Define the sensor type. Most blue starter kit sensors are DHT11. 
// If your sensor is white, change this to DHT22.
#define DHTTYPE DHT11   

// Wi-fi credentials
const char* ssid = ""; //NEEDS TO BE FILLED IN
const char* password = ""; //NEEDS TO BE FILLED IN

// local broker IP (e.g., "192.168.1.50") or a test broker like "broker.hivemq.com"
const char* mqtt_server = ""; //NEEDS TO BE FILLED IN
const int mqtt_port = ; //NEEDS TO BE FILLED IN
const char* mqtt_topic = "building/room1/environment/kw";
const char* client_id = "esp32-env-node-01";

// Initialize the sensor and clients
DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastPublishMs = 0;
const unsigned long publishIntervalMs = 2000;

void connectToWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to Wi-Fi");
  unsigned long startAttempt = millis();

  // Try for up to 20 seconds so the loop isn't stuck forever if Wi-Fi drops
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 20000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected! IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection timed out. Check SSID, password, and 2.4 GHz band.");
  }
}

void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT broker...");
    if (client.connect(client_id)) {
      Serial.println("connected!");
    } else {
      Serial.print("failed (rc=");
      Serial.print(client.state());
      Serial.println("). Retrying in 3 seconds...");
      delay(3000);
    }
  }
}

void setup() {
  // Start the serial communication at 9600 bits per second
  Serial.begin(9600);
  Serial.println("Starting Sensor Test...");

  // Power up the sensor
  dht.begin();

  // Wi-fi connection
  connectToWiFi();

  // Data transfer
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  // Reconnect automatically if the connection drops
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Lost Wi-fi connection, reconnecting now");
    connectToWiFi();
  }


if (WiFi.status() == WL_CONNECTED) {
    if (!client.connected()) {
      Serial.println("Lost MQTT client, reconnecting now");
      reconnectMQTT();
    }
    client.loop();

    unsigned long now = millis();
    if (now - lastPublishMs >= publishIntervalMs) {
      lastPublishMs = now;

      float h = dht.readHumidity();
      float f = dht.readTemperature(true);

      if (isnan(h) || isnan(f)) {
        Serial.println("Failed to read from DHT sensor; skipping publish.");
        return;
      }

      char payload[128];
      snprintf(
        payload,
        sizeof(payload),
        "{\"device\":\"%s\",\"temperature_f\":%.1f,\"humidity\":%.1f}",
        client_id,
        f,
        h
      );

      bool ok = client.publish(mqtt_topic, payload);
      Serial.print("Topic: ");
      Serial.print(mqtt_topic);
      Serial.print(" | Payload: ");
      Serial.print(payload);
      Serial.println(ok ? " | Published OK" : " | Publish FAILED");
    }
  }  
}
