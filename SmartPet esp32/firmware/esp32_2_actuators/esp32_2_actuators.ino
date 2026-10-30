// SmartPet U3: authenticated UART, local watchdog, bounded command validation.
#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>
#include "../config.h"
#include "../common/SmartPetProtocol.h"
using namespace SmartPet;
SecureUart hub(Serial2);
Servo gate;
constexpr int SERVO_PIN=13,PUMP_PIN=12,CLOSED_ANGLE=0,OPEN_ANGLE=85;
// Calibration must be measured with the actual servo and food; this is a time estimate.
constexpr unsigned long MS_PER_GRAM=SMARTPET_DISPENSE_MS_PER_GRAM,MAX_PUMP_MS=60000;
static_assert(MS_PER_GRAM>=1 && MS_PER_GRAM<=1000,"Invalid calibration");
bool pump=false,dispensing=false,waterOk=false;
String request,dispenseRequest,pumpRequest;
unsigned long dispenseAt=0,dispenseMs=0,pumpAt=0,heartbeatAt=0,lastStatus=0;
void ack(const char* action,const char* status) {
  StaticJsonDocument<192> doc; doc["node"]="ESP32_2"; doc["ack"]=action; doc["status"]=status; doc["request"]=request;
  String out; serializeJson(doc,out); hub.send(out);
}
void stopAll(bool notify=true) {
  bool wasPump=pump,wasDispensing=dispensing; gate.write(CLOSED_ANGLE); digitalWrite(PUMP_PIN,LOW); pump=false; dispensing=false;
  String saved=request;
  if(notify&&wasPump) { request=pumpRequest; ack("PUMP","OFF"); }
  if(notify&&wasDispensing) { request=dispenseRequest; ack("DISPENSE","STOPPED"); }
  request=saved;
}
void process(const String& raw) {
  StaticJsonDocument<256> doc;
  if(deserializeJson(doc,raw)) return;
  const char* cmd=doc["cmd"] | "";
  if(strcmp(cmd,"HEARTBEAT")) {
    request=doc["request"] | "";
    if(strcmp(cmd,"EMERGENCY_STOP")&&!hex32(request)) return;
  }
  if(!strcmp(cmd,"HEARTBEAT")) {
    if(!doc["water_ok"].is<bool>()||!doc["control_ok"].is<bool>()) return;
    if(!doc["control_ok"].as<bool>()) { stopAll(); waterOk=false; return; }
    heartbeatAt=millis(); waterOk=doc["water_ok"].as<bool>();
    if(!waterOk&&pump) { digitalWrite(PUMP_PIN,LOW); pump=false; ack("PUMP","OFF"); }
  } else if(!strcmp(cmd,"EMERGENCY_STOP")) { stopAll(); ack("EMERGENCY_STOP","EXECUTED"); }
  else if(!strcmp(cmd,"PUMP")) {
    if(!doc["state"].is<bool>()) { ack("PUMP","REJECTED"); return; }
    bool on=doc["state"].as<bool>();
    if(on&&(!waterOk||millis()-heartbeatAt>3000||pump)) { ack("PUMP","REJECTED"); return; }
    pump=on; pumpRequest=request; if(on) pumpAt=millis(); digitalWrite(PUMP_PIN,on?HIGH:LOW); ack("PUMP",on?"ON":"OFF");
  } else if(!strcmp(cmd,"DISPENSE")) {
    if(!doc["portion_g"].is<int>()) { ack("DISPENSE","REJECTED"); return; }
    int grams=doc["portion_g"].as<int>();
    if(grams<10||grams>100||dispensing||millis()-heartbeatAt>3000) { ack("DISPENSE","REJECTED"); return; }
    dispenseRequest=request;
    dispenseMs=constrain(grams*MS_PER_GRAM,800UL,5000UL); dispenseAt=millis();
    gate.write(OPEN_ANGLE); dispensing=true; ack("DISPENSE","IN_PROGRESS");
  }
}
void setup() {
  pinMode(PUMP_PIN,OUTPUT); digitalWrite(PUMP_PIN,LOW);
  gate.setPeriodHertz(50); gate.attach(SERVO_PIN,500,2400); gate.write(CLOSED_ANGLE);
  Serial.begin(115200); Serial2.begin(115200,SERIAL_8N1,16,17);
  if(!hub.begin(SMARTPET_ACTUATOR_KEY_HEX)) { Serial.println("Provisionar clave UART"); while(true) delay(1000); }
}
void loop() {
  hub.poll(); String raw; if(hub.receive(raw)) process(raw);
  unsigned long now=millis();
  if(!hub.fresh()||now-heartbeatAt>3000) { waterOk=false; stopAll(); }
  if(dispensing&&now-dispenseAt>=dispenseMs) { gate.write(CLOSED_ANGLE); dispensing=false; request=dispenseRequest; ack("DISPENSE","COMPLETED"); }
  if(pump&&now-pumpAt>=MAX_PUMP_MS) { digitalWrite(PUMP_PIN,LOW); pump=false; request=pumpRequest; ack("PUMP","TIMEOUT"); }
  if(now-lastStatus>=1000) {
    lastStatus=now;
    StaticJsonDocument<192> doc; doc["node"]="ESP32_2"; doc["pump"]=pump; doc["dispensing"]=dispensing;
    String out; serializeJson(doc,out); hub.send(out);
  }
  delay(1);
}
