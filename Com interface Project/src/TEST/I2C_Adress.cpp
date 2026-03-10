#include <Arduino.h>
#include <Wire.h>

#define TCA_ADDRESS 0x70

void TCA9548A(uint8_t bus){
  Wire.beginTransmission(TCA_ADDRESS);
  Wire.write(1 << bus);
  Wire.endTransmission();

  Serial.print("TCA Bus: "); // <--|-- Log the value
  Serial.println(bus);       // <--|
}

void setup() {
  Wire.begin();
  Serial.begin(115200);
  delay(1000);

  Serial.println("\nI2C Scanner with TCA9548A");


  for (uint8_t bus = 0; bus < 8; bus++) {

    TCA9548A(bus);
    Serial.print("\nScanning TCA Bus ");
    Serial.println(bus);

    byte error, address;
    int nDevices = 0;

    for(address = 1; address < 127; address++) {

      Wire.beginTransmission(address);
      error = Wire.endTransmission();

      if (error == 0) {
        Serial.print("Device found at 0x");
        if (address < 16) Serial.print("0");
        Serial.println(address, HEX);
        nDevices++;
      }

      else if (error == 4) {
        Serial.print("Unknown error at 0x");
        if (address < 16) Serial.print("0");
        Serial.println(address, HEX);
      }

    }

    if (nDevices == 0) {
      Serial.println("No I2C devices");
    }

  }

  Serial.println("\nScan complete\n");
}

void loop() {
}