#pragma once
#include <string>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <deque>
#include <cassert>
class String: public std::string {
public:
 using std::string::string;
 String()=default;
 String(const std::string& s):std::string(s){}
 String(unsigned long long n):std::string(std::to_string(n)){}
 bool isEmpty() const {return empty();}
 bool startsWith(const String& s) const {return rfind(s,0)==0;}
 bool endsWith(const String& s) const {return size()>=s.size()&&compare(size()-s.size(),s.size(),s)==0;}
 void remove(size_t n) {erase(n);}
 int indexOf(char c,size_t n=0) const {auto i=find(c,n);return i==npos?-1:(int)i;}
 String substring(size_t n) const {return substr(n);}
 String substring(size_t n,size_t e) const {return substr(n,e-n);}
};
inline unsigned long testMillis=1000;
inline unsigned long millis(){return testMillis;}
class Stream {
public:
 std::deque<char> input; std::string output;
 int available(){return (int)input.size();}
 int read(){int c=(unsigned char)input.front();input.pop_front();return c;}
 void println(const String& s){output+=s+"\n";}
 void feed(const std::string& s){for(char c:s)input.push_back(c);}
};
using HardwareSerial=Stream;
