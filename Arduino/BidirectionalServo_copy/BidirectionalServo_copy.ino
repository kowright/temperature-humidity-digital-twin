#include <ESP32Servo.h>
#include <DNSServer.h>
#include <WiFi.h>
#include <PubSubClient.h>

Servo servol;
const int rightButtonPin = 4;
const int leftButtonPin = 26;

const char* ssid = ""; // NEED TO FILL IN
const char* password = ""; // NEED TO FILL IN

const char* mqtt_server = "10.0.0.241"; // local
const int mqtt_port = 1883;
const char* mqtt_topic = "bridge/node01/input/button";
const char* client_id = "esp32-env-node-01";

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastPublishMs = 0;
const unsigned long publishIntervalMs = 2000;

const char* servo_command_topic = "bridge/node01/command/servo";
const char* servo_state_topic   = "bridge/node01/state/servo";

const unsigned long debounceDelayMs = 80;

int lastRightReading = HIGH;
int debouncedRightState = HIGH;
unsigned long lastRightDebounceTime = 0;

int lastLeftReading = HIGH;
int debouncedLeftState = HIGH;
unsigned long lastLeftDebounceTime = 0;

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
      client.subscribe(servo_command_topic);
    } else {
      Serial.print("failed (rc=");
      Serial.print(client.state());
      Serial.println("). Retrying in 3 seconds...");
      delay(3000);
    }
  }
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200); //  initializes serial communication on an Arduino and sets the data transmission speed (baud rate) so the board can exchange data with a computer or other devices

  pinMode(rightButtonPin, INPUT_PULLUP);
  pinMode(leftButtonPin, INPUT_PULLUP);

  servol.attach(13); // which in signal is connected to

  connectToWiFi();

  // Data transfer
  client.setServer(mqtt_server, mqtt_port);

  client.setCallback(mqttCallback);

  // set servo
  servol.write(0);

  delay(100);
}

void loop() {
  //put your main code here, to run repeatedly:

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Lost Wi-fi connection, reconnecting now");
    connectToWiFi();
  }

  if (!client.connected()) {
    reconnectMQTT();
  }

  client.loop();

      //servo check
      // Serial.println("servo check");
      // servol.write(0);
      // delay(1000);
      // servol.write(180);
      // delay(1000);

      unsigned long now = millis();

  //RIGHT button (buttonPin, INPUT_PULLUP -> LOW when pressed)
  int rightReading = digitalRead(rightButtonPin);
  if (rightReading != lastRightReading) {
    lastRightDebounceTime = now;
  }
  if ((now - lastRightDebounceTime) >= debounceDelayMs) {
    if (rightReading != debouncedRightState) {
      debouncedRightState = rightReading;
      if (debouncedRightState == LOW) {
        Serial.println("RIGHT Button PRESSED");
        char payload[128];
        snprintf(
          payload,
          sizeof(payload),
          "{\"device\":\"%s\",\"button\":\"%s\",\"action\":\"%s\"}",
          client_id,
          "right",
          "pressed"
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
  lastRightReading = rightReading;

  // LEFT button (otherButtonPin, INPUT_PULLUP -> LOW when pressed)
  int leftReading = digitalRead(leftButtonPin);
  if (leftReading != lastLeftReading) {
    lastLeftDebounceTime = now;
  }
  if ((now - lastLeftDebounceTime) >= debounceDelayMs) {
    if (leftReading != debouncedLeftState) {
      debouncedLeftState = leftReading;
      if (debouncedLeftState == LOW) {
        Serial.println("LEFT Button PRESSED");
        char payload[128];
        snprintf(
          payload,
          sizeof(payload),
          "{\"device\":\"%s\",\"button\":\"%s\",\"action\":\"%s\"}",
          client_id,
          "left",
          "pressed"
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
  lastLeftReading = leftReading;
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  msg.reserve(length);
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }

  Serial.print("[MQTT RX] ");
  Serial.print(topic);
  Serial.print(" -> ");
  Serial.println(msg);

  if (String(topic) == servo_command_topic) {
    // Extract number after "target_angle": e.g. {"target_angle":90}
    int keyIndex = msg.indexOf("target_angle");
    if (keyIndex != -1) {
      int colonIndex = msg.indexOf(':', keyIndex);
      if (colonIndex != -1) {
        int angle = msg.substring(colonIndex + 1).toInt();
        angle = constrain(angle, 0, 180);

        servol.write(angle);
        Serial.print("Moved SG90 to angle: ");
        Serial.println(angle);

        // Optional: report confirmed angle back to Unity
        char statePayload[96];
        snprintf(
          statePayload,
          sizeof(statePayload),
          "{\"device\":\"%s\",\"angle\":%d,\"source\":\"command\"}",
          client_id,
          angle
        );
        client.publish(servo_state_topic, statePayload);
      }
    }
  }
}

