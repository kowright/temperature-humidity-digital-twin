# This repo holds a Unity scene for the 2 projects below:

<details> 
  <summary> 
    Smart Building Room Environmental Twin 
    <img width="1157" height="624" alt="image" src="https://github.com/user-attachments/assets/9f24ecdf-0101-47f9-994f-883440f7b55f" />
  </summary>

  # Smart Building Room Environmental Twin (ESP32 + MQTT + Unity)

A real-time room environmental digital twin that reads live temperature (`°F`) and relative humidity (`% RH`) from an **ESP32** and **DHT11** sensor node, publishes JSON telemetry over **MQTT** through a local **Eclipse Mosquitto** broker, and drives scene materials, `TextMeshPro` readouts, and stale/disconnected state indicators inside **Unity**.



---

## System Architecture

Arduino IDE with Arduino/TempHumidity_copy/TempHumidity_copy.ino running

```text
[DHT11 Sensor] --(GPIO 14 + pull-up)--> [DOIT ESP32 DevKit V1 (Wi-Fi)]
                                                  |
                                          MQTT Publish (5s)
                                        Port 1883 | JSON Payload
                                                  v
                                    [Local Eclipse Mosquitto Broker]
                                      (listener 1883, anonymous)
                                                  |
                                        MQTT Subscribe (QoS 1)
                                                  v
                             [M2MqttUnity / MQTTClientSubscriber.cs]
                                      (Main-Thread Queue + _lock)
                                                  |
                                                  v
                                    [TemperatureRenderer.cs]
                        (Material Colors, TMP Readouts, Stale Check)


```

# Example JSON Payload Schema
```
{
  "device": "esp32-env-node-01",
  "temperature_f": 73.4,
  "humidity": 31.0
}
```

# Setup

Microcontroller: DOIT ESP32 DEVKIT V1 (flash/serial over USB on COM3 in Windows)

Sensor: DHT11 temperature & humidity sensor on a breadboard

VCC / VIN: Row 3 (3.3V / VIN rail per sensor spec)

Data / Signal: Row 4 connected to GPIO 14 (#define DHTPIN 14) with a 10kΩ pull-up resistor between data and power

GND: Row 5 (GND)

Sketch Libraries: WiFi.h, DHT.h (Adafruit DHT sensor library), PubSubClient.h

Firmware Config: Set your 2.4 GHz Wi-Fi credentials, mqtt_server to your PC's local IPv4 address (e.g., 192.168.x.x), mqtt_port = 1883, and mqtt_topic = "building/room1/environment/kw".

local configuration file for Mosquitto broker:
```
listener 1883
allow_anonymous true
```

Use executable in `BuildsTempHumidity/RoomTemp.exe`

</details>

<details> 
  <summary> 
    Bidirectional Spatial Computing Bridge 
    <img width="1204" height="514" alt="bidir1" src="https://github.com/user-attachments/assets/8e0e20b7-c7ef-44c9-a5aa-16f47db76902" />
  </summary>



  ## Stack / Setup

  Arduino IDE with `Arduino/BidirectionalServo_copy/BidirectionalServo_copy.ino` filled out and running

Embedded Hardware:

- ESP32 DevKit V1
- SG90 micro servo on PWM GPIO 13
- tactile pushbuttons on GPIO 4 and GPIO 26
- ESP32Servo
- Arduino C++

Software

- Local Eclipse Mosquitto MQTT broker
- Unity
- C#
- C++
- **PubSubClient** is the lightweight C++ MQTT client library that lets your ESP32 (`esp32-env-node-01`) talk to your local Eclipse Mosquitto broker (`10.0.0.241:1883`) over Wi-Fi

local configuration file for Mosquitto broker:
```
listener 1883
allow_anonymous true
```

Use executable in `BuildsBidirectional/RoomTemp.exe`

## System Architecture

Topic	Direction	Purpose	Example Payload:
bridge/node01/input/button	ESP32 → Broker → Unity	Reports a debounced physical button press from GPIO 4 or GPIO 26 on node01 (esp32-env-node-01).	{"device":"esp32-env-node-01","button":"left","action":"pressed"}
bridge/node01/command/servo	Unity → Broker → ESP32	Sends a requested target angle (0–180) to actuate the SG90 servo on node01 (PWM GPIO 13).	{"target_angle":180}
bridge/node01/state/servo	ESP32 → Broker → Unity	Confirms the servo angle that was actually applied on the hardware after a command runs.	{"device":"esp32-env-node-01","angle":180,"source":"command"}
building/room1/environment/kw	ESP32 / Sensor → Broker → Unity	Streams environmental room telemetry (EnvironmentPayload) used by your room twin and staleness checks.	{"temperature":...,"humidity":...}

#### FLOW PHYSICAL TO DIGITAL

ESP32 button press on GPIO 4/26 → publishes `{"device":"esp32-env-node-01","button":"left"/"right","action":"pressed"}` to `bridge/node01/input/button`.

Mosquitto → Unity → `MQTTClientSubscriber` that handles MQTT 

`MQTTClientSubscriber.DecodeMessage()` calls `EventHub` that controls events & actions

`EventHub.HandleIncomingMqttMessage()` (enqueues under `_lock`) → `Update()` fires:

`OnButtonPressed` → `ButtonComponent` is subscribed 

`OnServoStateReported` → `ServoComponent` is subscribed

`ButtonComponent` checks `payload.button == side`, flashes the button visual, and invokes `eventHub.RequestServoMove(degrees)` (or virtual twin logic)

`ServoComponent`plays the servo animation

#### FLOW DIGITAL TO PHYSICAL

- 2D button click → `RequestServoMove(angle)` calls `MQTTClientSubscriber.PublishServoCommand()`
- `MQTTClientSubscriber.PublishServoCommand()`  publishes `{"target_angle":0..180}` to `bridge/node01/command/servo`.
- Mosquitto → ESP32
- ESP32 `mqttCallback()` → constrains `0`–`180` and calls `servol.write(angle)` on GPIO 13.


</details>

