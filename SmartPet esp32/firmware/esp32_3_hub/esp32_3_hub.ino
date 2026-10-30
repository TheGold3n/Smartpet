// SmartPet U3 — Wi-Fi TCP 5050, Android V3 + authenticated UART links.
#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include "../config.h"
#include "../common/SmartPetProtocol.h"
using namespace SmartPet;
#if SMARTPET_ENABLE_RTC
#include <Wire.h>
#include <RTClib.h>
#include <Preferences.h>
RTC_DS3231 rtc;
Preferences rtcStore;
bool rtcReady=false;
#endif
bool autonomousActive=false;

WiFiServer server(5050);
WiFiClient client;
SecureUart sensors(Serial1),actuators(Serial2);
uint8_t controlKey[32]{},readKey[32]{},sessionKey[32]{};
String tcpBuffer,session,clientNonce,serverNonce,nodeAccess;
uint64_t received=0,sent=0;
int stage=0;
unsigned long started=0,lastRx=0,lastPing=0,lastTelemetry=0,lastHeartbeat=0,retryAfter=0;
float weight=0; bool water=false,food=false,sensorOk=false,pump=false,dispensing=false;
unsigned long sensorAt=0;
String pending,pendingRequest;
unsigned long pendingAt=0;

bool sendRaw(const String& text) {
  String frame=encrypt(text,sessionKey);
  return !frame.isEmpty()&&client.println(frame)>0;
}
void sendMessage(const String& text) {
  if(stage!=3||sent>=INT64_MAX) return;
  if(!sendRaw("V2;"+session+";S;"+String((unsigned long long)++sent)+";"+text)) client.stop();
}
void stopActuators(const String& request="") { autonomousActive=false; actuators.send("{\"cmd\":\"EMERGENCY_STOP\",\"request\":\""+request+"\"}"); }
void disconnect() {
  stopActuators(); client.stop(); stage=0; session=""; nodeAccess=""; tcpBuffer=""; pending=""; pendingRequest="";
  mbedtls_platform_zeroize(controlKey,32); mbedtls_platform_zeroize(readKey,32); mbedtls_platform_zeroize(sessionKey,32);
}
void error(const String& key,const String& reason) { sendMessage("ERROR;"+key+";"+reason); }
bool freshSensors() { return sensorOk&&millis()-sensorAt<=5000&&sensors.fresh(); }
void processCommand(const String& msg) {
  int a=msg.indexOf(';'),b=msg.indexOf(';',a+1);
  if(a<0||b<0||msg.indexOf(';',b+1)>=0) { disconnect(); return; }
  String type=msg.substring(0,a),key=msg.substring(a+1,b),value=msg.substring(b+1);
  if(key.isEmpty()||value.isEmpty()||key.length()>128||value.length()>128) { disconnect(); return; }
  if(type=="PING") return;
  if(type!="CMD") { disconnect(); return; }
  if(nodeAccess!="operador") { error(key,"Permiso de operador requerido"); return; }
  if(key=="emergency_stop" && value=="ON") {
#if SMARTPET_ENABLE_RTC
    if(rtcReady) { DateTime n=rtc.now(); if(rtcStore.putUInt("stopDay",n.year()*10000+n.month()*100+n.day())!=sizeof(uint32_t)) rtcReady=false; }
#endif
    pending=key; pendingRequest=randomHex(); pendingAt=millis(); stopActuators(pendingRequest); return; }
  if(!pending.isEmpty()) { error(key,"Operacion pendiente"); return; }
  StaticJsonDocument<192> doc;
  if(key=="pump"&&value=="OFF") { doc["cmd"]="PUMP"; doc["state"]=false; }
  else {
    if(!freshSensors()||!actuators.fresh()) { error(key,"Sensores o actuadores sin datos vigentes"); return; }
    if(key=="dispense") {
      uint64_t grams;
      if(!positiveCounter(value,grams)||grams<10||grams>100||weight+grams>100||!food||dispensing) { error(key,"Racion invalida o tolva vacia"); return; }
      doc["cmd"]="DISPENSE"; doc["portion_g"]=(int)grams;
    } else if(key=="pump"&&value=="ON"&&water) { doc["cmd"]="PUMP"; doc["state"]=true; }
    else { error(key,"Orden invalida o agua insuficiente"); return; }
  }
  pendingRequest=randomHex(); doc["request"]=pendingRequest;
  String out; serializeJson(doc,out);
  if(!actuators.send(out)) { error(key,"Actuador no vinculado"); return; }
  pending=key; pendingAt=millis();
}
void processFrame(const String& line) {
  String plain;
  if(stage==1) {
    bool operatorPin=decrypt(line,controlKey,plain);
    if(!operatorPin&&!decrypt(line,readKey,plain)) { retryAfter=millis()+1000; disconnect(); return; }
    int p=plain.indexOf(';',6);
    if(!plain.startsWith("HELLO;")||p<0||!hex32(plain.substring(p+1))) { disconnect(); return; }
    String role=plain.substring(6,p);
    if(role!="operador"&&role!="observador") { disconnect(); return; }
    nodeAccess=operatorPin&&role=="operador"?"operador":"observador";
    memcpy(sessionKey,operatorPin?controlKey:readKey,32);
    clientNonce=plain.substring(p+1); serverNonce=randomHex();
    if(!sendRaw("CHALLENGE;"+clientNonce+";"+serverNonce)) { disconnect(); return; }
    stage=2;
  } else if(stage==2) {
    if(!decrypt(line,sessionKey,plain)||plain!="AUTH;"+serverNonce) { disconnect(); return; }
    if(!sendRaw("READY;"+nodeAccess)) { disconnect(); return; }
    stage=3; session=clientNonce+serverNonce; received=sent=0; lastRx=millis();
    mbedtls_platform_zeroize(controlKey,32); mbedtls_platform_zeroize(readKey,32);
    sensors.send("{\"cmd\":\"READ\"}");
    sendMessage("META;origen;ESP32");
    // Binary float switch, not a continuous percentage measurement.
    sendMessage("META;agua;BINARIA");
  } else if(stage==3) {
    if(!decrypt(line,sessionKey,plain)) { disconnect(); return; }
    String prefix="V2;"+session+";C;";
    if(!plain.startsWith(prefix)) { disconnect(); return; }
    int p=plain.indexOf(';',prefix.length()); uint64_t count;
    if(p<0||!positiveCounter(plain.substring(prefix.length(),p),count)||count<=received) { disconnect(); return; }
    received=count; lastRx=millis(); processCommand(plain.substring(p+1));
  }
}
void readNodes() {
  String raw;
  if(sensors.receive(raw)) {
    StaticJsonDocument<384> doc;
    if(!deserializeJson(doc,raw)&&doc["node"]=="ESP32_1") {
      float w=doc["dish_weight_g"] | NAN;
      const char* ws=doc["water_status"] | ""; const char* fs=doc["food_status"] | "";
      sensorOk=doc["status"]=="OK"&&isfinite(w)&&w>=0&&w<=100&&
        (!strcmp(ws,"FULL")||!strcmp(ws,"EMPTY"))&&(!strcmp(fs,"FULL")||!strcmp(fs,"EMPTY"));
      if(sensorOk) { weight=w; water=!strcmp(ws,"FULL"); food=!strcmp(fs,"FULL"); sensorAt=millis(); }
      if(!sensorOk||!water) stopActuators();
    }
  }
  if(actuators.receive(raw)) {
    StaticJsonDocument<256> doc;
    if(!deserializeJson(doc,raw)&&doc["node"]=="ESP32_2") {
      if(doc["pump"].is<bool>()&&doc["dispensing"].is<bool>()) {
        pump=doc["pump"].as<bool>(); dispensing=doc["dispensing"].as<bool>();
      }
      String action=doc["ack"] | "",status=doc["status"] | "";
      if(action=="PUMP"&&status!="REJECTED") { pump=status=="ON"; sendMessage("ESTADO;pump;"+String(pump?"ON":"OFF")); }
      if(action=="DISPENSE"&&status!="REJECTED") { dispensing=status=="IN_PROGRESS"; sendMessage("ESTADO;dispense;"+String(dispensing?"ON":"OFF")); }
      String key=action=="DISPENSE"?"dispense":action=="PUMP"?"pump":action=="EMERGENCY_STOP"?"emergency_stop":"";
      if(!key.isEmpty()&&key==pending&&String(doc["request"] | "")==pendingRequest) {
        if(status=="REJECTED") error(key,"Orden rechazada por actuador");
        else sendMessage("ACK;"+key+";"+status);
        if(pending==key&&status!="IN_PROGRESS") { pending=""; autonomousActive=false; }
      }
    }
  }
}
void checkAutonomousSchedule() {
#if SMARTPET_ENABLE_RTC
  // Clock must have been set explicitly. Never invent a date after RTC power loss.
  if(!rtcReady||rtc.lostPower()||stage||autonomousActive||!pending.isEmpty()||!freshSensors()||!actuators.fresh()||!food||dispensing) return;
  DateTime n=rtc.now();
  if(!n.isValid()||n.hour()!=SMARTPET_RTC_HOUR||n.minute()!=SMARTPET_RTC_MINUTE||weight+SMARTPET_RTC_GRAMS>100) return;
  uint32_t day=n.year()*10000+n.month()*100+n.day();
  if(rtcStore.getUInt("lastDay",0)==day||rtcStore.getUInt("stopDay",0)==day) return;
  // Record BEFORE enqueue: a reset or lost ACK must never double-dose this day.
  if(rtcStore.putUInt("lastDay",day)!=sizeof(uint32_t)) return;
  pendingRequest=randomHex();
  StaticJsonDocument<192> doc; doc["cmd"]="DISPENSE"; doc["portion_g"]=SMARTPET_RTC_GRAMS; doc["request"]=pendingRequest;
  String out; serializeJson(doc,out);
  autonomousActive=true;
  actuators.send("{\"cmd\":\"HEARTBEAT\",\"control_ok\":true,\"water_ok\":false}");
  if(!actuators.send(out)) { autonomousActive=false; return; }
  pending="dispense"; pendingAt=millis();
#endif
}
void setup() {
  Serial.begin(115200); Serial1.begin(115200,SERIAL_8N1,26,27); Serial2.begin(115200,SERIAL_8N1,16,17);
  if(!pinValid(SMARTPET_CONTROL_PIN)||!pinValid(SMARTPET_READ_PIN)||!strcmp(SMARTPET_CONTROL_PIN,SMARTPET_READ_PIN)||
      strlen(SMARTPET_AP_PASSWORD)<12||!strcmp(SMARTPET_AP_PASSWORD,"CHANGE_ME")||
      !sensors.begin(SMARTPET_SENSOR_KEY_HEX)||!actuators.begin(SMARTPET_ACTUATOR_KEY_HEX)) {
    Serial.println("Provisionar config.h antes de arrancar"); while(true) delay(1000);
  }
#if SMARTPET_ENABLE_RTC
  static_assert(SMARTPET_RTC_HOUR<24 && SMARTPET_RTC_MINUTE<60 && SMARTPET_RTC_GRAMS>=10 && SMARTPET_RTC_GRAMS<=100,"Invalid RTC schedule");
  Wire.begin(21,22); rtcReady=rtc.begin()&&!rtc.lostPower();
  if(rtcReady) rtcReady=rtcStore.begin("smartpet-rtc",false);
#endif
  WiFi.mode(WIFI_AP);
  if(!WiFi.softAP(SMARTPET_AP_SSID,SMARTPET_AP_PASSWORD)) { while(true) delay(1000); }
  server.begin(); server.setNoDelay(true); Serial.println(WiFi.softAPIP());
}
void loop() {
  sensors.poll(); actuators.poll(); readNodes();
  unsigned long now=millis();
  if(now-lastHeartbeat>=1000) {
    lastHeartbeat=now;
    bool safe=(stage==3||autonomousActive)&&freshSensors()&&water;
    actuators.send(String("{\"cmd\":\"HEARTBEAT\",\"control_ok\":")+((stage==3||autonomousActive)&&freshSensors()?"true":"false")+",\"water_ok\":"+(safe?"true":"false")+"}");
    if(!freshSensors()||!actuators.fresh()) stopActuators();
  }
  if(server.hasClient()) {
    WiFiClient incoming=server.available();
    if(stage||((int32_t)(now-retryAfter)<0)) incoming.stop();
    else {
      stopActuators(); pending=""; client=incoming; uint8_t salt[16]; esp_fill_random(salt,16);
      started=millis(); stage=1; tcpBuffer="";
      client.println("SALT;V3;"+base64(salt,16));
      if(!derive(SMARTPET_CONTROL_PIN,salt,controlKey)||!derive(SMARTPET_READ_PIN,salt,readKey)) disconnect();
    }
  }
  now=millis();
  if(stage) {
    if(!client.connected()||(stage<3&&now-started>10000)||(stage==3&&now-lastRx>8000)) disconnect();
    else {
      String line; if(readLine(client,tcpBuffer,line)) processFrame(line);
      if(stage==3&&now-lastPing>=2000) { lastPing=now; sendMessage("PING;enlace;OK"); }
      if(stage==3&&now-lastTelemetry>=2000) {
        lastTelemetry=now;
        sendMessage("META;origen;ESP32");
        sendMessage("META;agua;BINARIA");
        if(actuators.fresh()) {
          sendMessage("ESTADO;pump;"+String(pump?"ON":"OFF"));
          sendMessage("ESTADO;dispense;"+String(dispensing?"ON":"OFF"));
        }
        if(freshSensors()) {
          sendMessage("LECTURA;peso;"+String(weight,1));
          sendMessage("LECTURA;agua;"+String(water?100:0));
        } else error("sensores","Lecturas no vigentes");
      }
    }
  }
  now=millis();
  if(!pending.isEmpty()&&now-pendingAt>6000) { error(pending,"Sin confirmacion del actuador"); pending=""; stopActuators(); }
  checkAutonomousSchedule();
  delay(1);
}
