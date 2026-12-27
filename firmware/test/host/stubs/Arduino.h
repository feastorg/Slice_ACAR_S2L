// Host stand-in for the Arduino core: the calls the firmware makes, no more.
// A test sets the pins and the clock and reads what the firmware printed.
#pragma once
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <string>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2

// millis() returns hostMs and then adds hostMsStep, so a wait loop can end.
inline unsigned long hostMs = 0;
inline unsigned long hostMsStep = 0;
inline unsigned long hostUs = 0; // of delayMicroseconds()
inline int hostLevel[22];        // what digitalRead sees, and the last digitalWrite
// The last pinMode, -1 before the first.
inline int hostMode[22] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                           -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
inline void (*hostOnRead)() = nullptr;
inline void (*hostOnPin)(uint8_t pin) = nullptr; // after a digitalWrite or pinMode

inline unsigned long millis() { const unsigned long t = hostMs; hostMs += hostMsStep; return t; }
inline void delayMicroseconds(unsigned us) { hostUs += us; }
inline void pinMode(uint8_t pin, uint8_t mode)
{
    hostMode[pin] = mode;
    if (hostOnPin)
        hostOnPin(pin);
}
inline int digitalRead(uint8_t pin)
{
    if (hostOnRead)
        hostOnRead();
    return hostLevel[pin];
}
inline void digitalWrite(uint8_t pin, uint8_t level)
{
    hostLevel[pin] = level;
    if (hostOnPin)
        hostOnPin(pin);
}

inline bool hostMasked = false;
inline void noInterrupts() { hostMasked = true; }
inline void interrupts() { hostMasked = false; }

// The status LED: the last three bytes, and whether an interrupt could have come between.
inline uint8_t hostLed[3];
inline int hostLedBytes = 0;
inline bool hostLedTorn = false;
inline void hostLedByte(uint8_t v)
{
    hostLed[hostLedBytes++ % 3] = v;
    hostLedTorn |= !hostMasked;
}

#define F(s) (s)

#define SERIAL_TX_BUFFER_SIZE 64
class HardwareSerial
{
public:
    std::string in, out;
    unsigned long baud = 0;
    int room = SERIAL_TX_BUFFER_SIZE - 1;
    bool waited = false; // it was sent more than the buffer had room for
    void begin(unsigned long b) { baud = b; }
    int available() { return (int)in.size(); }
    int availableForWrite() { return room; }
    int read()
    {
        const int c = in.empty() ? -1 : (unsigned char)in[0];
        in.erase(0, 1);
        return c;
    }
    size_t write(char c)
    {
        waited |= room == 0;
        room -= room > 0;
        out += c;
        return 1;
    }
    void print(const char *s) { while (*s) write(*s++); }
    void print(char c) { write(c); }
    void print(int v) { print(std::to_string(v).c_str()); }
    void println() { print("\r\n"); }
    template <typename T> void println(T v) { print(v); println(); }
};
inline HardwareSerial Serial;
