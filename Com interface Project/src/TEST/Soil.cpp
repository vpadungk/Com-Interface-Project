#include <Arduino.h>

#define SOIL_PIN  35
#define AIR_MOIST 3825
#define WATER_MOIST 1700
#define BAUD_RATE 115200


void setup(){
    Serial.begin(BAUD_RATE);
    analogSetAttenuation(ADC_11db);
}

void loop(){
  int value = analogRead(SOIL_PIN); // read the analog value from sensor
  int soilmoisturepercent = map(value, AIR_MOIST, WATER_MOIST, 0, 100);
  Serial.print("Moisture value: ");
  Serial.println(soilmoisturepercent);

  delay(500);
}