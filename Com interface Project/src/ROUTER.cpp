#include <Arduino.h>
#include <WiFi.h>
#include <SPI.h>
#include <LoRa.h>
#include <PubSubClient.h>

#define WIFI_SSID       "J.Kalof"
#define WIFI_PASSWORD   "Totu3197"

#define MQTT_SERVER     "broker.emqx.io"   // Broker IP
#define MQTT_PORT       1883
#define MQTT_TOPIC_SUB  "greenhouse/pump"
#define MQTT_TOPIC_PUB  "greenhouse/data"

#define BAUD_RATE       115200

// Define LoRa Pin
#define RST             14
#define DIO0            2
#define SS              5
#define SCK             18
#define MOSI            23
#define MISO            19
#define BANDWITH        433E6

// Global Variable
int pumpState = 0;
unsigned long lastLoRaSend = 0;
const long sendInterval = 1000;

WiFiClient espClient;
PubSubClient client(espClient);

void callback(char* topic, byte* payload, unsigned int length) {

  String message = "";

  for(int i=0;i<length;i++){
    message += (char)payload[i];
  }

  Serial.print("MQTT Received: ");
  Serial.println(message);

  pumpState = message.toInt();
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT...");
    if (client.connect("ESP32_Sub")) {
      Serial.println("connected");
      client.subscribe(MQTT_TOPIC_SUB);
      Serial.println("Subscribed to greenhouse/pump");
    } else {
      Serial.print("Failed, rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void ReceiveLoRa() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String received = "";
    while (LoRa.available()) {
      received += (char)LoRa.read();
    }

    Serial.print("LoRa Received: ");
    Serial.println(received);

    // Parse CSV values
    int moisture, pump, uv, humidity;
    float lux, temp;

    sscanf(received.c_str(), "%d,%d,%f,%d,%f,%d",
           &moisture, &pump, &lux, &uv, &temp, &humidity);

    // Create JSON payload
    String json = "{";
    json += "\"Air\":{";
    json += "\"Temp\":" + String(temp) + ",";
    json += "\"Humidity\":" + String(humidity);
    json += "},";

    json += "\"Soil\":{";
    json += "\"Moisture\":" + String(moisture) + ",";
    json += "\"Pump_ops\":" + String(pump);
    json += "},";

    json += "\"Light\":{";
    json += "\"Lux\":" + String(lux) + ",";
    json += "\"UV_ops\":" + String(uv);
    json += "}";

    json += "}";

    Serial.println("MQTT Publish:");
    Serial.println(json);

    client.publish(MQTT_TOPIC_PUB, json.c_str());
  }
}

void SendLoRaCommand(){

  String payload = "PUMP:" + String(pumpState);

  LoRa.beginPacket();
  LoRa.print(payload);
  LoRa.endPacket();

  Serial.print("LoRa Sent: ");
  Serial.println(payload);
}

void setup() {
  Serial.begin(BAUD_RATE);
  // WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected");

  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(callback);
  // LoRa setup
  SPI.begin(SCK, MISO, MOSI, SS);
  LoRa.setPins(SS, RST, DIO0);

  if (!LoRa.begin(BANDWITH)) {
    Serial.println("LoRa init failed!");
    while (1);
  }

  Serial.println("LoRa Receiver Ready");
}

void loop(){

  if (!client.connected()){
    reconnect();
  }

  client.loop();

  // Listen for LoRa data from pump node
  ReceiveLoRa();

  // Send command to pump node
  if(millis() - lastLoRaSend > sendInterval){
    SendLoRaCommand();
    lastLoRaSend = millis();
  }
}