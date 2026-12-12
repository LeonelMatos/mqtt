//MQTT Subscriber
//ESP32 + LED (GPIO13)
//Subscribes movement.
//Publishes light state
//REQUIREMENTS
//  install library PubSubClient, by Nick O'Leary

#include <WiFi.h>
#include <PubSubClient.h>

#include "secrets.h"

//Configs
const uint16_t MQTT_PORT = 1883;

const int LED_PIN = 13;

//Topics
const char* T_MOV = "casa/porta/estado";
const char* T_LED = "casa/luz/estado";

WiFiClient net;
PubSubClient mqtt(net);

bool ledOn = false;

//Status Led blinks while condition is false. Loading status
void blinkWhile(bool (*done)(), unsigned long periodMs) {
    bool on = false;
    while (!done()) {
        on = !on;
        digitalWrite(LED_PIN, on);
        delay(periodMs);
    }
    digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
}

bool wifiUp() { return WiFi.status() == WL_CONNECTED; }

void setLed(bool on) {
    ledOn = on;
    digitalWrite(LED_PIN, on ? HIGH : LOW);
    mqtt.publish(T_LED, on ? "ON" : "OFF", true);
}

void onMessage(char* topic, byte* payload, unsigned int length) {
    String msg;
    for (unsigned int i = 0; i < length; i++)
        msg += (char)payload[i];
    Serial.printf("[%s] %s\n", topic, msg.c_str());

    if (msg == "ON") setLed(true);
    else if (msg == "OFF") setLed(false);
}

void connectWifi() {
    Serial.printf("Connecting to Wi-Fi %s", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    
    blinkWhile(wifiUp, 250);
    Serial.printf("\nWi-Fi OK, IP %s\n", WiFi.localIP().toString().c_str());
}

void connectMqtt() {
    while (!mqtt.connected()) {
        if (WiFi.status() != WL_CONNECTED) return;
        
        String id = "esp32-led-" + String((uint32_t)ESP.getEfuseMac(), HEX);
        Serial.printf("Connecting to broker %s...", MQTT_HOST);
        //Last Will. if this ESP32 disappears, the broker posts "offline"
        if (mqtt.connect(id.c_str(), T_LED, 1, true, "offline")) {
            Serial.println("OK");
            mqtt.subscribe(T_MOV, 1);
            mqtt.publish(T_LED, ledOn ? "ON" : "OFF", true);
        }
        else {
            Serial.printf("fail (rc=%d) new attempt in 2s\n", mqtt.state());
            delay(2000);
        }
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    connectWifi();
    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setCallback(onMessage);
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) connectWifi();
    if (!mqtt.connected()) connectMqtt();
    mqtt.loop();
}