#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define TCA9548A   // Define if using TCA9548A

#define LCD_ADDRESS 0x27
#define LCD_COLUMN 16
#define LCD_ROWS 2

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

LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMN, LCD_ROWS);

bool checkLCD(){
    Wire.beginTransmission(LCD_ADDRESS);
    byte error = Wire.endTransmission();

    if(error == 0){
        Serial.println("LCD found!");
        return true;
    }else{
        Serial.println("LCD not found!");
        return false;
    }
}

void setup(){
    Serial.begin(115200);
    Wire.begin();

#ifdef TCA9548A
    TCA(3);   // select channel 3
#endif

    if(!checkLCD()){
        Serial.println("Failed to connect LCD");
        while(1);   // stop program
    }

    lcd.init();
    lcd.backlight();
}

void loop(){
    Serial.println("CONNECTED");
    lcd.setCursor(0,0);
    lcd.print("Hello, World!");
    delay(1000);

    lcd.clear();
    lcd.setCursor(0,1);
    lcd.print("Hello, World!");
    delay(1000);

    lcd.clear();
}