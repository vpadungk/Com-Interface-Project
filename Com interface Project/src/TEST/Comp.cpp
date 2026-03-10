#include <Arduino.h>

#define BAUD_RATE       115200
#define RED_BUTTON_PIN  33
#define BLUE_BUTTON_PIN 26
#define GREEN_LED_PIN   13
#define RED_LED_PIN     12

void setup(){
    Serial.begin(BAUD_RATE);

    pinMode(RED_LED_PIN, OUTPUT);
    pinMode(GREEN_LED_PIN, OUTPUT);

    pinMode(RED_BUTTON_PIN, INPUT_PULLDOWN);
    pinMode(BLUE_BUTTON_PIN, INPUT_PULLDOWN);
}

void loop(){

    int redState  = digitalRead(RED_BUTTON_PIN);
    int blueState = digitalRead(BLUE_BUTTON_PIN);

    Serial.print("Red Button: ");
    Serial.println(redState ? "HIGH" : "LOW");

    Serial.print("Blue Button: ");
    Serial.println(blueState ? "HIGH" : "LOW");

    Serial.println("-------------------");

    // LED follows button state
    digitalWrite(RED_LED_PIN, redState);
    digitalWrite(GREEN_LED_PIN, blueState);

    delay(200);
}