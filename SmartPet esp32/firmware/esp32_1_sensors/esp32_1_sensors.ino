// SmartPet U3: real sensor values, fail closed if HX711 unavailable.
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HX711.h>
#include "../config.h"
#include "../common/SmartPetProtocol.h"
using namespace SmartPet;
SecureUart hub(Serial2);
HX711 scale;
constexpr int FOOD_PIN=5,WATER_PIN=19,FLOW_PIN=23;
constexpr float SCALE_FACTOR=420.09,FLOW_FACTOR=7.5; // Calibrate on actual hardware.
volatile uint32_t pulses=0;
unsigned long lastReading=0;
bool scaleReady=false;
void IRAM_ATTR pulseCounter() { pulses++; }
void setup() {
  Serial.begin(115200); Serial2.begin(115200,SERIAL_8N1,16,17);
  pinMode(FOOD_PIN,INPUT_PULLUP); pinMode(WATER_PIN,INPUT_PULLUP); pinMode(FLOW_PIN,INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(FLOW_PIN),pulseCounter,RISING);
  scale.begin(4,2); scale.set_scale(SCALE_FACTOR);
  // Boot with an empty dish for tare. Missing sensor remains a fault, never a fake 0 g.
  if(scale.wait_ready_timeout(1000)) { scale.tare(1); scaleReady=true; }
  if(!hub.begin(SMARTPET_SENSOR_KEY_HEX)) { Serial.println("Provisionar clave UART"); while(true) delay(1000); }
}
void loop() {
  hub.poll(); String command;
  if(hub.receive(command)) {
    StaticJsonDocument<128> doc;
    if(!deserializeJson(doc,command)&&doc["cmd"]=="READ") lastReading=millis()-2000;
  }
  unsigned long now=millis();
  if(now-lastReading>=2000) {
    unsigned long elapsed=now-lastReading; lastReading=now;
    noInterrupts(); uint32_t count=pulses; pulses=0; interrupts();
    bool valid=scaleReady&&scale.is_ready();
    float weight=valid?scale.get_units(1):NAN;
    valid=valid&&isfinite(weight)&&weight>=-2&&weight<=100;
    StaticJsonDocument<320> doc;
    doc["node"]="ESP32_1"; doc["status"]=valid?"OK":"SENSOR_FAULT";
    if(valid) doc["dish_weight_g"]=max(0.0f,weight);
    doc["water_status"]=digitalRead(WATER_PIN)==LOW?"FULL":"EMPTY";
    doc["food_status"]=digitalRead(FOOD_PIN)==LOW?"FULL":"EMPTY";
    doc["flow_rate_lmin"]=(count/(elapsed/1000.0f))/FLOW_FACTOR;
    String out; serializeJson(doc,out); hub.send(out);
  }
  delay(1);
}
