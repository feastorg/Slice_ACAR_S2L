// Host stand-in for SoftwareSerial: one port listens at a time, and a port that begins or
// takes over forgets what was received. A byte takes 1 ms to send.
#pragma once
#include <Arduino.h>

class SoftwareSerial
{
public:
    std::string in, out; // from and to the EZO
    long baud = 0;
    inline static SoftwareSerial *active = nullptr;
    const uint8_t rx, tx;
    SoftwareSerial(uint8_t receivePin, uint8_t transmitPin) : rx(receivePin), tx(transmitPin)
    {
        digitalWrite(tx, HIGH);
        pinMode(tx, OUTPUT);
        digitalWrite(rx, HIGH);
        pinMode(rx, INPUT_PULLUP);
    }
    void begin(long b)
    {
        baud = b;
        listen();
    }
    bool listen()
    {
        if (active == this)
            return false;
        active = this;
        in.clear();
        return true;
    }
    bool stopListening()
    {
        if (active != this)
            return false;
        active = nullptr;
        return true;
    }
    // The EZO sends.
    void receive(const std::string &s)
    {
        if (active == this)
            in += s;
    }
    int available() { return active == this ? (int)in.size() : 0; }
    int read()
    {
        if (!available())
            return -1;
        const int c = (unsigned char)in[0];
        in.erase(0, 1);
        return c;
    }
    size_t write(char c)
    {
        out += c;
        hostMs++;
        return 1;
    }
};
