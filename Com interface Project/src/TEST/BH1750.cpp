// I2C Communication

#include <Arduino.h>
#include <Wire.h>
#include <BH1750.h>

#define TCA9548A   // Define if using TCA9548A

#ifdef TCA9548A
    #define TCA_ADDRESS 0x70
    
    void TCA(uint8_t bus){
        Wire.beginTransmission(TCA_ADDRESS);
        Wire.write(1 << bus);
        Wire.endTransmission();

        Serial.print("TCA Bus: ");
        Serial.println(bus);
    }
#endif

BH1750 lightMeter;

void setup(){
    Serial.begin(115200);
    Wire.begin();

    #ifdef TCA9548A
        TCA(2);   // choose channel 2
    #endif

    if(!lightMeter.begin()){
        Serial.println("Can't find BH1750");
        while(1);
    }

    Serial.println("BH1750 Initialized");
}

void loop(){

    float lux = lightMeter.readLightLevel();

    Serial.print("Light: ");
    Serial.print(lux);
    Serial.println(" lx");

    delay(1000);
}