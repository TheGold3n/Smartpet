#pragma once
#include <Arduino.h>
#include <esp_random.h>
#include <mbedtls/md.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/gcm.h>
#include <mbedtls/base64.h>
#include <mbedtls/platform_util.h>

namespace SmartPet {
constexpr unsigned KDF_ITERATIONS = 120000;
inline String base64(const uint8_t* bytes, size_t length) {
  unsigned char out[1500]; size_t n=0;
  if(mbedtls_base64_encode(out,sizeof(out),&n,bytes,length)) return "";
  return String((char*)out,n);
}
inline String randomHex() {
  uint8_t bytes[16]; esp_fill_random(bytes,sizeof(bytes));
  static const char* hex="0123456789abcdef"; String out;
  for(uint8_t b:bytes) { out+=hex[b>>4]; out+=hex[b&15]; } return out;
}
inline bool hex32(const String& s) {
  if(s.length()!=32) return false;
  for(char c:s) if(!((c>='0'&&c<='9')||(c>='a'&&c<='f'))) return false;
  return true;
}
inline bool pinValid(const char* p) {
  if(strlen(p)!=6) return false;
  for(size_t i=0;i<6;i++) if(p[i]<'0'||p[i]>'9') return false;
  return true;
}
inline bool derive(const char* pin,const uint8_t salt[16],uint8_t key[32]) {
  return mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256,(const unsigned char*)pin,
      strlen(pin),salt,16,KDF_ITERATIONS,32,key)==0;
}
inline String encrypt(const String& text,const uint8_t key[32]) {
  if(text.length()>1024) return "";
  uint8_t raw[1052]; esp_fill_random(raw,12);
  mbedtls_gcm_context g; mbedtls_gcm_init(&g);
  int rc=mbedtls_gcm_setkey(&g,MBEDTLS_CIPHER_ID_AES,key,256);
  if(!rc) rc=mbedtls_gcm_crypt_and_tag(&g,MBEDTLS_GCM_ENCRYPT,text.length(),raw,12,nullptr,0,
      (const unsigned char*)text.c_str(),raw+12,16,raw+12+text.length());
  mbedtls_gcm_free(&g); return rc ? String("") : base64(raw,28+text.length());
}
inline bool decrypt(const String& encoded,const uint8_t key[32],String& text) {
  if(encoded.length()>1404) return false;
  uint8_t raw[1052],plain[1025]; size_t n=0;
  if(mbedtls_base64_decode(raw,sizeof(raw),&n,(const unsigned char*)encoded.c_str(),encoded.length())||n<28||base64(raw,n)!=encoded) return false;
  mbedtls_gcm_context g; mbedtls_gcm_init(&g);
  int rc=mbedtls_gcm_setkey(&g,MBEDTLS_CIPHER_ID_AES,key,256);
  if(!rc) rc=mbedtls_gcm_auth_decrypt(&g,n-28,raw,12,nullptr,0,raw+n-16,16,raw+12,plain);
  mbedtls_gcm_free(&g);
  if(rc) return false;
  plain[n-28]=0; text=String((char*)plain,n-28);
  return text.length()==strlen(text.c_str());
}
inline bool positiveCounter(const String& s,uint64_t& value) {
  if(s.isEmpty()||s.length()>19) return false;
  value=0;
  for(char c:s) { if(c<'0'||c>'9') return false; value=value*10+(c-'0'); }
  return value>0&&value<=INT64_MAX;
}
// Incremental bounded reads: no readStringUntil timeout can stall actuator safety.
inline bool readLine(Stream& port,String& buffer,String& line,size_t limit=1404) {
  while(port.available()) {
    char c=(char)port.read();
    if(c=='\n') { line=buffer; buffer=""; if(line.endsWith("\r")) line.remove(line.length()-1); return true; }
    buffer+=c;
    if(buffer.length()>limit) { buffer=""; line="!OVERSIZE"; return true; }
  }
  return false;
}
// Each receiver owns a random challenge. Counters reset only when it rotates locally.
// Replayed peer challenges can deny service, but cannot replay accepted actuation.
class SecureUart {
  HardwareSerial& port; uint8_t key[32]{}; String own,peer,buffer;
  uint64_t sent=0,received=0; unsigned long lastRx=0,lastHello=0,rotated=0;
public:
  SecureUart(HardwareSerial& p):port(p){}
  bool begin(const char* hex) {
    if(strlen(hex)!=64) return false;
    for(int i=0;i<32;i++) {
      char pair[3]={hex[2*i],hex[2*i+1],0}; char* end;
      key[i]=(uint8_t)strtoul(pair,&end,16); if(*end) return false;
    }
    own=randomHex(); rotated=millis(); return true;
  }
  void poll() {
    unsigned long now=millis();
    if(now-lastRx>5000 && now-rotated>5000) { own=randomHex(); received=0; rotated=now; }
    if(now-lastHello>=1000) { lastHello=now; port.println("CHALLENGE;"+own); }
  }
  bool send(const String& json) {
    if(peer.isEmpty()||sent>=INT64_MAX) return false;
    String msg="U3;"+peer+";"+String((unsigned long long)++sent)+";"+json;
    String frame=encrypt(msg,key); if(frame.isEmpty()) return false;
    port.println(frame); return true;
  }
  bool receive(String& json) {
    String line; if(!readLine(port,buffer,line)) return false;
    if(line.startsWith("CHALLENGE;")) {
      String token=line.substring(10);
      if(hex32(token)&&token!=peer) { peer=token; sent=0; }
      return false;
    }
    String text;
    if(!decrypt(line,key,text)||!text.startsWith("U3;"+own+";")) return false;
    int sep=text.indexOf(';',36); if(sep<0) return false;
    uint64_t count;
    if(!positiveCounter(text.substring(36,sep),count)||count<=received) return false;
    json=text.substring(sep+1); received=count; lastRx=millis(); return true;
  }
  bool fresh() const { return received>0&&millis()-lastRx<=5000; }
};
}
