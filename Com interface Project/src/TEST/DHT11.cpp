#include <Arduino.h>
#include <DHT.h>

#define BAUD_RATE   115200
#define DHT_PIN     4
#define DHT_TYPE    DHT11   // or DHT22

DHT dht(DHT_PIN, DHT_TYPE);

void setup(){
    Serial.begin(BAUD_RATE);

    dht.begin();
    Serial.println("DHT Sensor Initialized");
}

void loop(){

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    if (isnan(temperature) || isnan(humidity)) {
        Serial.println("Failed to read from DHT sensor!");
        return;
    }

    Serial.print("Temp: ");
    Serial.print(temperature);
    Serial.print(" °C  |  Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    delay(2000);
}