#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>

// Sensor lib
#include <DHT.h>
#include <BH1750.h>
#include <LiquidCrystal_I2C.h>

#define BAUD_RATE       115200

// Setup Sensor address and type
#define TCA_ADDRESS     0x70
#define TCA_BH1750      2
#define TCA_LCD         3

#define DHT_TYPE        DHT11

#define LCD_ADDRESS     0x27
#define LCD_COLUMN      16
#define LCD_ROWS        2

// Define Pin
#define DHT_PIN         4
#define SOIL_PIN        35
#define RED_BUTTON_PIN  33
#define BLUE_BUTTON_PIN 26
#define GREEN_LED_PIN   13
#define RED_LED_PIN     12

// Define Constant Value
#define AIR_MOIST       3825
#define WATER_MOIST     1701
#define MOIST_THRESHOLD 40
#define LUX_THRESHOLD   10

// Define LoRa Pin
#define RST             14
#define DIO0            2
#define SS              5
#define SCK             18
#define MOSI            23
#define MISO            19
#define BANDWITH        433E6

// Define Setup for all sensor
BH1750 lightMeter;
DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMN, LCD_ROWS);

// Variable Structure
struct DHTValue{
  float DHT_Temp;
  float DHT_Human;
};

struct BH1750Value{
  float lux;
  bool  UV_ON;
};

struct SoilValue{
  int Percentage;
  bool Pump_ON;
};

// LCD Page Value
int lcdPage = 0;

// Pump Value
int manualPumpCommand = -1;

// Timer Config
unsigned long lastSend = 0;
const long sendInterval = 5000;   // 5 seconds

// Function for open each bus for TCA9548A
void TCA9548A(uint8_t bus){
  Wire.beginTransmission(TCA_ADDRESS);
  Wire.write(1 << bus);
  Wire.endTransmission();

  // Serial.print("TCA Bus: "); // <--|-- Log the value
  // Serial.println(bus);       // <--|
}

int MoistMap(int AnalogInput){
  return map(AnalogInput, AIR_MOIST, WATER_MOIST, 0, 100);
}

bool CheckComp(){
  DHTValue dht_value = {dht.readTemperature(), dht.readHumidity()};

  TCA9548A(TCA_BH1750);
  if(!lightMeter.begin()){
    Serial.println("Failed to find BH1750");
    return false;
  }
  
  if(isnan(dht_value.DHT_Temp) || isnan(dht_value.DHT_Human)){
    Serial.print("Failed to read from DHT sensor (type: DHT");
    Serial.print(DHT_TYPE);
    Serial.println(")");
    return false;
  }

  TCA9548A(TCA_LCD);
  Wire.beginTransmission(LCD_ADDRESS);
  byte error = Wire.endTransmission();

  if(error != 0){
    Serial.println("LCD not found!");
    return false;
  }

  return true;
}

bool PumpOperate(int Percentage){
  if (Percentage <= MOIST_THRESHOLD){
    digitalWrite(GREEN_LED_PIN, HIGH);
    return true;
  }
  digitalWrite(GREEN_LED_PIN, LOW);
  return false;
}

bool PumpControl(int soilPercent){

  bool pump = false;
  if(manualPumpCommand == 1){
    pump = true;
  }
  if(digitalRead(RED_BUTTON_PIN)){
    pump = true;
  }
  if(soilPercent <= MOIST_THRESHOLD){
    pump = true;
  }
  digitalWrite(GREEN_LED_PIN, pump);

  return pump;
}

bool UVOperate(int lux){
  if (lux <= LUX_THRESHOLD){
    digitalWrite(RED_LED_PIN, HIGH);
    return true;
  }
  digitalWrite(RED_LED_PIN, LOW);
  return false;
}

void HandleButton(){
  static bool lastState = LOW;
  bool currentState = digitalRead(BLUE_BUTTON_PIN);

  if(currentState == HIGH && lastState == LOW){
    lcdPage++;
    if(lcdPage > 2) lcdPage = 0;   // 3 pages
  }

  lastState = currentState;
}

void DisplayLCD(SoilValue soil, BH1750Value light, DHTValue dht){

  TCA9548A(TCA_LCD);

  lcd.clear();
  lcd.setCursor(0,0);

  if(lcdPage == 0){
    lcd.print("Moist:");
    lcd.print(soil.Percentage);
    lcd.print("%");

    lcd.setCursor(0,1);
    lcd.print("Pump:");
    lcd.print(soil.Pump_ON ? "ON" : "OFF");
  }

  else if(lcdPage == 1){
    lcd.print("Lux:");
    lcd.print(light.lux);

    lcd.setCursor(0,1);
    lcd.print("UV:");
    lcd.print(light.UV_ON ? "ON" : "OFF");
  }

  else if(lcdPage == 2){
    lcd.print("Temp:");
    lcd.print(dht.DHT_Temp);
    lcd.print("C");

    lcd.setCursor(0,1);
    lcd.print("Hum:");
    lcd.print(dht.DHT_Human);
    lcd.print("%");
  }
}

void SendLoRa(SoilValue soil, BH1750Value light, DHTValue dht){
  String payload =
      String(soil.Percentage) + "," +
      String(soil.Pump_ON) + "," +
      String(light.lux) + "," +
      String(light.UV_ON) + "," +
      String(dht.DHT_Temp) + "," +
      String(dht.DHT_Human);

  LoRa.beginPacket();
  LoRa.print(payload);
  LoRa.endPacket();

  Serial.print("LoRa Sent: ");
  Serial.println(payload);
}

void ReceiveLoRaCommand(){
  int packetSize = LoRa.parsePacket();
  if(packetSize){
    String received = "";
    while(LoRa.available()){
      received += (char)LoRa.read();
    }
    // Only process pump commands
    if(received.startsWith("PUMP:")){
      Serial.print("LoRa Command: ");
      Serial.println(received);
      if(received == "PUMP:1"){
        manualPumpCommand = 1;
      }
      if(received == "PUMP:0"){
        manualPumpCommand = 0;
      }
    }
  }
}

// Dump Log Function
void Log_BH1750(float lux, bool uv_ops){
  Serial.print("Light: ");
  Serial.print(lux);
  Serial.print(" lx | UV light: ");
  if (uv_ops){
    Serial.println("Operate");
  }else{
    Serial.println("Not Operate");
  }
  
}

void Log_DHT(float temperature, float humidity){
  Serial.print("Temp: ");
  Serial.print(temperature);
  Serial.print(" °C  |  Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");
}

void Log_Bus(){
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
}

void Log_Soil(int analogValue, bool pump_ops){
  Serial.print("Moist %: ");
  Serial.print(MoistMap(analogValue));
  Serial.print(" | Pump State: ");
  if (pump_ops){
    Serial.print("Operate");
  }else{
    Serial.println("Not Operate");
  }
}

void setup() {
  Serial.begin(BAUD_RATE);
  Wire.begin();
  dht.begin();
  delay(2000);

  Log_Bus(); // <--- Dump all address of all the bus in the TCA9548A

  if(!CheckComp()){
    while (1);
  }

  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);

  pinMode(RED_BUTTON_PIN, INPUT_PULLDOWN);
  pinMode(BLUE_BUTTON_PIN, INPUT_PULLDOWN);

  TCA9548A(TCA_LCD);
  lcd.init();
  lcd.backlight();

  SPI.begin(SCK, MISO, MOSI, SS);  
  LoRa.setPins(SS, RST, DIO0);
  if (!LoRa.begin(BANDWITH)) {
    Serial.println("LoRa init failed!");
    while (1);
  }

  Serial.println("LoRa initialized");
}

void loop() {

  ReceiveLoRaCommand();

  HandleButton();

  int SoilAnalog = analogRead(SOIL_PIN);
  int soilPercent = MoistMap(SoilAnalog);
  SoilValue soil_value = {soilPercent, PumpControl(soilPercent)};

  DHTValue dht_value = {dht.readTemperature(), dht.readHumidity()};

  TCA9548A(TCA_BH1750);
  float lux = lightMeter.readLightLevel();
  BH1750Value bh1750_value = {lux, UVOperate(lux)};

  DisplayLCD(soil_value, bh1750_value, dht_value);

  // Log_BH1750(bh1750_value.lux, bh1750_value.UV_ON);
  // Log_DHT(dht_value.DHT_Temp, dht_value.DHT_Human);
  // Log_Soil(soil_value.Percentage, soil_value.Pump_ON);

  Serial.print("RSSI: ");
  Serial.println(LoRa.packetRssi());
  Serial.println(manualPumpCommand);

  // Send only every 5 seconds
  if(millis() - lastSend > sendInterval){
    SendLoRa(soil_value, bh1750_value, dht_value);
    lastSend = millis();
  }

  delay(300);
}