//MQTT Publisher
//Publishes ON/OFF in home/entrance/motion

#include <WiFi.h>
#include <PubSubClient.h>

#include "secrets.h"

//Configs
const uint16_t MQTT_PORT = 1883;

const int TRIG_PIN = 26;
const int ECHO_PIN = 27;
const float NEAR_CM = 30.0; //below = ON

const char* T_MOV = "casa/porta/estado";
const char* T_STATE = "casa/porta/active"; //online/offline

WiFiClient net;
PubSubClient mqtt(net);

const unsigned long HOLD_MS = 300;
unsigned long lastSeen = 0;

bool present = false;
unsigned long lastDistance = 0;

float readDistanceCm() {
    digitalWrite(TRIG_PIN, LOW); delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    unsigned long us = pulseIn(ECHO_PIN, HIGH, 30000);
    if (us == 0) return -1;
    return us * 0.0343 / 2.0;
}

void connectWifi() {
  Serial.printf("Connecting to Wi-Fi %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\nWi-Fi OK, IP %s\n", WiFi.localIP().toString().c_str());
}

void connectMqtt() {
    while (!mqtt.connected()) {
        if (WiFi.status() != WL_CONNECTED) return;

        String id = "esp32-sensor-" + String((uint32_t)ESP.getEfuseMac(), HEX);
        Serial.printf("Connecting to broker %s...", MQTT_HOST);
        //Last Will. If disconnected, the broker shows as offline
        if (mqtt.connect(id.c_str(), T_STATE, 1, true, "offline")) {
            Serial.println("OK");
            mqtt.publish(T_STATE, "online", true);
            mqtt.publish(T_MOV, present ? "ON" : "OFF", true);
        }
        else {
            Serial.printf("failed (rc=%d), new attempt in 2s\n", mqtt.state());
            delay(2000);
        }
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    connectWifi();
    mqtt.setServer(MQTT_HOST, MQTT_PORT);
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) connectWifi();
    if (!mqtt.connected()) connectMqtt();
    mqtt.loop();

    float d = readDistanceCm();

    if (d > 0 && d < NEAR_CM) {
        lastSeen = millis();
        if (!present) {
            present = true;
            mqtt.publish(T_MOV, "ON", true);
            Serial.printf("ON (%.1f cm)\n", d);
        }
    }
    else if (present && millis() - lastSeen > HOLD_MS) {
        present = false;
        mqtt.publish(T_MOV, "OFF", true);
        Serial.println("OFF");
    }

    //Check distance d each 1s
    if (present && d > 0 && millis() - lastDistance > 1000) {
        lastDistance = millis();
        char buf[12];
        snprintf(buf, sizeof(buf), "%.1f", d);
    }

    delay(200);
}