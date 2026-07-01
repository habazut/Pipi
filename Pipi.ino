
#define VERBOSE_SEND

static int sensorPin = 34;
static int outPin=23;
int sensorValue;
int oldSensorValue;
static int sensorLimit=800;
int once = 0;
int counter=0;
/*
int eepromval;
int eepromaddr=0;
int storagefactor=2; // we can save vals 1 to 255 and as sensorLimit is 400 we scale vals to half.
*/

//#include "esp_wifi.h"
#include <WiFi.h>
#include <Ticker.h>
#include <AsyncMQTT_ESP32.h>

/* credentials.h contains defines of WIFI_SSID and WIFI_PASSWORD */
#include "credentials.h"

// Raspberri Pi Mosquitto MQTT Broker
#define MQTT_HOST IPAddress(192, 168, 0, 17)
#define MQTT_PORT 1883
// MQTT Topic
#define MQTT_PUB "tingfast45/pippi/"

/////////////// MQTT and WIFI routines

AsyncMqttClient mqttClient;
Ticker mqttReconnectTimer;
/*
WiFiEventHandler wifiConnectHandler;
WiFiEventHandler wifiDisconnectHandler;
*/
Ticker wifiReconnectTimer;

void connectToWifi() {
  Serial.println("Connecting to Wi-Fi...");
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

/*
void onWifiConnect(const WiFiEventStationModeGotIP& event) {
  (void)event;
  Serial.println("Connected to Wi-Fi.");
  connectToMqtt();
}

void onWifiDisconnect(const WiFiEventStationModeDisconnected& event) {
  (void)event;
  Serial.println("Disconnected from Wi-Fi.");
  mqttReconnectTimer.detach(); // ensure we don't reconnect to MQTT while reconnecting to Wi-Fi
  wifiReconnectTimer.once(2, connectToWifi);
}
*/
void connectToMqtt() {
  Serial.println("Connecting to MQTT...");
  mqttClient.connect();
}

void onMqttConnect(bool sessionPresent) {
  Serial.println("Connected to MQTT.");
  Serial.print("Session present: ");
  Serial.println(sessionPresent);
}

void onMqttDisconnect(AsyncMqttClientDisconnectReason reason) {
  (void)reason;
  Serial.println("Disconnected from MQTT.");

  if (WiFi.isConnected()) {
    mqttReconnectTimer.once(2, connectToMqtt);
  }
}

void onMqttPublish(uint16_t packetId) {
  (void)packetId;
#ifdef VERBOSE_OK
  Serial.print("Pub OK packetId: ");
  Serial.println(packetId);
#endif
}

//////// setup

void setup() {
  Serial.begin(115200);
  Serial.println("Start");
  Serial.println("GPLv3");

  //wifiConnectHandler = WiFi.onStationModeGotIP(onWifiConnect);
  //wifiDisconnectHandler = WiFi.onStationModeDisconnected(onWifiDisconnect);

  //mqttClient.onConnect(onMqttConnect);
  //mqttClient.onDisconnect(onMqttDisconnect);
  //mqttClient.onSubscribe(onMqttSubscribe);
  //mqttClient.onUnsubscribe(onMqttUnsubscribe);
  mqttClient.onPublish(onMqttPublish);
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  
  connectToWifi();

  Serial.println("Wifi has run");
  delay(5000);
  connectToMqtt();
  Serial.println("MQTT has run");

  pinMode(outPin, OUTPUT);
  digitalWrite(outPin, HIGH);
}


void publish(String t, String v) {
  uint16_t packetIdPub1 = 0;
  String str = String(MQTT_PUB) + t;
  packetIdPub1 = mqttClient.publish(str.c_str(), 1, true, v.c_str());
#ifdef VERBOSE_SEND
  Serial.printf("Pub topic %s, packetId: %i val %s\n", str.c_str(), packetIdPub1, v.c_str());
#endif
}

void loop() {  
  sensorValue = analogRead(sensorPin);

//  if (sensorValue != oldSensorValue) {
  if ((sensorValue - oldSensorValue > 100) || (sensorValue - oldSensorValue < -100)) {
    Serial.print("Sensor: ");
    Serial.println(sensorValue);
    publish(String("1"), String(sensorValue));
    oldSensorValue = sensorValue;
  }

  if (sensorValue < sensorLimit) {
    Serial.println("Alarm counter");
    if (counter > 20) {
      Serial.println("Alarm!");
      digitalWrite(outPin, LOW);
      publish(String("1"), String(sensorValue));
    } else {
      counter++;
    }
  }
  if (counter && sensorValue > 4000) {
    Serial.println("Reset");
    if (counter > 0)
      counter--; 
    if (counter == 0)
      digitalWrite(outPin, HIGH);
  }
      
  // once per sec we test
  delay(1000);
}
