#include "../../firmware/common/SmartPetProtocol.h"
#include <iostream>
using namespace SmartPet;
static void transfer(Stream& a,Stream& b){b.feed(a.output);a.output.clear();}
static String hex(const uint8_t* bytes,size_t n){static const char* h="0123456789abcdef";String s;for(size_t i=0;i<n;i++){s+=h[bytes[i]>>4];s+=h[bytes[i]&15];}return s;}
int main(){
 uint8_t salt[16],key[32];for(int i=0;i<16;i++)salt[i]=i;
 assert(derive("234567",salt,key));
 assert(hex(key,32)=="41dc365667d54ea9bea55ea6f42f148b3b2a33e41ed9464e8bc96de1f17792f9");
 String peerPlain;assert(decrypt("AAECAwQFBgcICQoLPJPCJFyHBO847An1L0RZBT40GlhziTfAXvzpsMB0BlTZf624po6XOBIB8A==",key,peerPlain)&&peerPlain=="V2;session;C;1;CMD;pump;OFF");
 String cipher=encrypt("CMD;dispense;30",key),plain;
 assert(decrypt(cipher,key,plain)&&plain=="CMD;dispense;30");
 cipher[20]=cipher[20]=='A'?'B':'A';assert(!decrypt(cipher,key,plain));
 assert(!decrypt("AA==",key,plain));
 uint64_t count;assert(positiveCounter("1",count)&&count==1);assert(!positiveCounter("0",count));assert(!positiveCounter("9223372036854775808",count));assert(!positiveCounter("1x",count));
 Stream a,b;SecureUart ua(a),ub(b);String secret="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
 assert(ua.begin(secret.c_str())&&ub.begin(secret.c_str()));ua.poll();ub.poll();transfer(a,b);transfer(b,a);ua.receive(plain);ub.receive(plain);
 assert(ua.send("{\"cmd\":\"PUMP\",\"state\":true}"));String captured=a.output; a.feed(captured);assert(!ua.receive(plain));transfer(a,b);assert(ub.receive(plain)&&plain=="{\"cmd\":\"PUMP\",\"state\":true}");
 b.feed(captured);assert(!ub.receive(plain));assert(ub.fresh());testMillis+=5001;assert(!ub.fresh());ub.poll();b.feed(captured);assert(!ub.receive(plain));transfer(b,a);ua.receive(plain);assert(ua.send("{\"cmd\":\"PUMP\",\"state\":false}"));transfer(a,b);assert(ub.receive(plain));
 Stream longPort;String buffer,line;longPort.feed(std::string(1405,'x'));assert(readLine(longPort,buffer,line)&&line=="!OVERSIZE");
 std::cout<<"WIRE "<<encrypt("V2;session;S;1;LECTURA;agua;100",key)<<"\n";
 std::cout<<"PASS native: production header KDF vector/GCM tamper/counters/UART transfer/replay/expiry/bounded frame\n";
}

