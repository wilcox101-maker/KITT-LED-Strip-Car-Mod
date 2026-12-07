#pragma once
#include <string>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
typedef uint8_t byte;
#define F(x) (reinterpret_cast<const __FlashStringHelper*>(x))
#define PROGMEM
class __FlashStringHelper;
class String : public std::string {
public:
  String() {}
  String(const char* s) : std::string(s ? s : "") {}
  String(const std::string& s) : std::string(s) {}
  String(char c) : std::string(1, c) {}
  explicit String(int v) : std::string(std::to_string(v)) {}
  explicit String(unsigned v) : std::string(std::to_string(v)) {}
  explicit String(long v) : std::string(std::to_string(v)) {}
  explicit String(unsigned long v) : std::string(std::to_string(v)) {}
  void trim() { auto a=find_first_not_of(" \t\r\n"); auto b=find_last_not_of(" \t\r\n"); *this = (a==npos)?String(""):String(substr(a,b-a+1)); }
  void toLowerCase() { for (auto& c : *this) c = tolower(c); }
  String substring(unsigned a) const { return a>=size()?String(""):String(substr(a)); }
  String substring(unsigned a, unsigned b) const { return String(substr(a, b-a)); }
  int indexOf(char c) const { auto p=find(c); return p==npos?-1:(int)p; }
  bool startsWith(const char* p) const { return rfind(p,0)==0; }
  char charAt(unsigned i) const { return at(i); }
  long toInt() const { return atol(c_str()); }
  String& operator+=(const String& s){ append(s); return *this; }
  String& operator+=(const char* s){ append(s); return *this; }
  String& operator+=(char c){ push_back(c); return *this; }
};
inline String operator+(const String& a, const String& b){ String r(a); r.append(b); return r; }
inline String operator+(const String& a, const char* b){ String r(a); r.append(b); return r; }
inline String operator+(const char* a, const String& b){ String r(a); r.append(b); return r; }
inline bool operator==(const String& a, const char* b){ return std::string(a)==b; }
inline bool operator!=(const String& a, const char* b){ return !(a==b); }
inline bool operator==(const String& a, const String& b){ return std::string(a)==std::string(b); }
inline bool operator!=(const String& a, const String& b){ return !(a==b); }
struct SerialC { void begin(long){} int available(){return 0;} int read(){return -1;} void flush(){}
  template<class T> void print(T){} template<class T> void println(T){} void println(){} void printf(const char*, ...){} };
extern SerialC Serial;
uint32_t millis(); void delay(uint32_t);
enum { LOW=0, HIGH=1, INPUT_PULLUP=2, OUTPUT=3 };
int digitalRead(uint8_t); void pinMode(uint8_t, int); int analogRead(uint8_t); void analogReadResolution(int);
long map(long, long, long, long, long);
template<class T, class L, class H> auto constrain(const T& x, const L& l, const H& h) -> decltype(x<l?l:(x>h?h:x)) { return x<l?l:(x>h?h:x); }
template<class A, class B> auto max(const A& a, const B& b) -> decltype(a>b?a:b) { return a>b?a:b; }
inline bool isDigit(char c){return c>='0'&&c<='9';}
inline bool isAlphaNumeric(char c){return isalnum((unsigned char)c);}
#if defined(ARDUINO_ARCH_RP2040)
struct RP2040C { void reboot(); uint32_t getFreeHeap(); }; extern RP2040C rp2040;
#else
struct ESPC { void restart(); uint32_t getFreeHeap(); }; extern ESPC ESP;
#endif
