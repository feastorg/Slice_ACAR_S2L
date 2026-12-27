// The bench sketch on a model of the board: the carrier's OFF pin, the EZO's two lines, a
// jumper wire from one to the other, and a USB side that takes what the buffer holds.
#include <Arduino.h>
#include "check.h"
#include "../../src/main.cpp"

static const int STOP = 2, OFF = 5, TX = 7, RX = 8, LED = 12;

static bool offDriven = false; // OFF was HIGH from the Nano: as an output or a pull-up
static bool wire = false;      // the jumper from J3 pin 4 to pin 5
static unsigned long lowAt, lowUs;
static void onPin(uint8_t pin)
{
    offDriven |= hostLevel[OFF] == HIGH || hostMode[OFF] == INPUT_PULLUP;
    if (pin != TX)
        return;
    if (hostLevel[TX] == LOW)
        lowAt = hostUs;
    else
        lowUs = hostUs - lowAt;
    if (wire)
    {
        hostLevel[RX] = hostLevel[TX];
        if (hostLevel[TX] == LOW)
            ezo.receive(std::string(1, '\0')); // a start bit, if it listens
    }
}
static bool usbTakes = true;
static void run(int ms)
{
    while (ms--)
    {
        hostMs++;
        if (usbTakes)
            Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
        loop();
    }
}
// What the sketch prints when this is typed, and what it sent to the EZO.
static std::string toEzo;
static std::string type(const std::string &s)
{
    Serial.out.clear();
    ezo.out.clear();
    Serial.in += s;
    run((int)s.size() * 2 + 10);
    toEzo = ezo.out;
    return Serial.out;
}
static bool ledIs(int r, int g, int b) { return hostLed[0] == g && hostLed[1] == r && hostLed[2] == b; }
static bool isOff() { return hostMode[OFF] == OUTPUT && hostLevel[OFF] == LOW; }
static bool isOn() { return hostMode[OFF] == INPUT; }

int main()
{
    // The start: the stop line open, plain inputs, blue all through the boot wait, the
    // carrier on, and nothing for the EZO.
    hostOnPin = onPin;
    static bool blue = true;
    hostOnRead = [] { blue &= ledIs(0, 0, 50); };
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    hostOnRead = nullptr;
    CHECK(blue && ledIs(0, 0, 50) && hostMs >= 1000);
    CHECK(hostMode[STOP] == INPUT && hostMode[3] == INPUT && hostMode[4] == INPUT);
    CHECK(hostMode[LED] == OUTPUT && hostLevel[LED] == LOW);
    CHECK(isOn());
    for (int p : {0, 1, 6, 9, 10, 11, 13, 18, 19})
        CHECK(hostMode[p] == -1);
    CHECK(Serial.baud == 115200 && ezo.baud == 9600 && ezo.rx == RX && ezo.tx == TX);
    CHECK(Serial.out == "Slice_ACAR_S2L test sketch: off, on, d2, loop\r\n");
    CHECK(hostWdtWentOff && hostWdtOn && hostWdtTimeout == WDTO_1S && hostWdtOnMs >= 1000);

    // The LED, and a frame only when the colour changes.
    run(1);
    CHECK(ledIs(50, 0, 0));
    hostLedBytes = hostWdtResets = 0;
    run(100);
    CHECK(hostLedBytes == 0 && hostWdtResets == 100);
    CHECK(type("d2\r") == "D2=0\r\n" && toEzo.empty());
    hostLevel[STOP] = HIGH;
    run(20);
    CHECK(ledIs(50, 0, 0));
    run(20);
    CHECK(ledIs(0, 25, 0) && hostLedBytes == 3 && !hostLedTorn && !hostMasked);
    CHECK(type("d2\r") == "D2=1\r\n" && toEzo.empty());

    // Its own words, with each line end and in any case. None goes to the EZO.
    for (const char *end : {"\r", "\n", "\r\n"})
        for (int upper = 0; upper < 2; upper++)
        {
            CHECK(type(std::string(upper ? "OFF" : "off") + end) == "off\r\n" && toEzo.empty());
            CHECK(isOff());
            CHECK(type(std::string(upper ? "On" : "on") + end) == "on\r\n" && toEzo.empty());
            CHECK(isOn());
            CHECK(type(std::string(upper ? "D2" : "d2") + end) == "D2=1\r\n" && toEzo.empty());
            CHECK(type(std::string(upper ? "Loop" : "loop") + end) == "D8=1 1\r\n" && toEzo.empty());
            CHECK(type(end).empty() && toEzo.empty());
        }

    // A stop, and its end, leave the carrier as it is. The words count in a stop too.
    for (const char *word : {"off\r", "on\r"})
    {
        type(word);
        for (int level : {LOW, HIGH})
        {
            hostLevel[STOP] = level;
            run(100);
            CHECK(word[1] == 'f' ? isOff() : isOn());
            CHECK(ledIs(level ? 0 : 50, level ? 25 : 0, 0));
        }
    }
    hostLevel[STOP] = LOW;
    run(5);
    type("off\r");
    CHECK(isOff());
    type("on\r");
    CHECK(isOn());
    ezo.receive("7.001\r");
    CHECK(type("") == "7.001\r\n"); // readings go on
    hostLevel[STOP] = HIGH;
    run(50);

    // The data path, with and without the wire. Its LOW is no start bit at 9600 baud, which
    // is sampled after 52 us, and no character comes in from it.
    wire = true;
    CHECK(type("loop\r") == "D8=0 1\r\n" && toEzo.empty());
    CHECK(lowUs >= 5 && lowUs < 40);
    wire = false;
    CHECK(type("loop\r") == "D8=1 1\r\n");
    hostLevel[RX] = LOW;
    CHECK(type("loop\r") == "D8=0 0\r\n");
    hostLevel[RX] = HIGH;
    CHECK(hostLevel[TX] == HIGH);
    ezo.receive("*OK\r"); // it listens again
    CHECK(type("") == "*OK\r\n");

    // Every other line, as typed, with a CR and no line feed. A word as a part of it too.
    for (const char *end : {"\r", "\n", "\r\n"})
        for (const char *text : {"C,0", "i", "Status", "Cal,mid,7.00", "Name,off", "offs", "on1", "d", "loop,1", " off"})
        {
            CHECK(type(std::string(text) + end) == std::string("> ") + text + "\r\n");
            CHECK(toEzo == std::string(text) + "\r");
        }
    // One character a pass, as each holds the interrupts off for 1 ms.
    Serial.in = "Status\r";
    run(7);
    ezo.out.clear();
    for (int i = 1; i <= 7; i++)
    {
        run(1);
        CHECK((int)ezo.out.size() == i);
    }
    // Two lines at once go out one after the other.
    CHECK(type("C,0\r\ni\r\noff\r\n") == "> C,0\r\n> i\r\noff\r\n" && toEzo == "C,0\ri\r" && isOff());
    type("on\r");

    // The longest line, and one more; a backspace, a zero and a byte above 126 spoil a line.
    // The next line is good again.
    const std::string longest(40, 'x');
    CHECK(type(longest + "\r") == "> " + longest + "\r\n" && toEzo == longest + "\r");
    for (const std::string &bad : {longest + "x", std::string("of\bff"),
                                   std::string("off\0", 4), std::string("off\xE9"), std::string("C\x7F,0")})
    {
        CHECK(type(bad + "\r\n") == "not sent, type it again\r\n" && toEzo.empty() && isOn());
        CHECK(type("i\r\n") == "> i\r\n" && toEzo == "i\r");
    }

    // What the EZO says, with a new line for each CR.
    Serial.out.clear();
    ezo.receive("?i,pH,1.98\r*OK\r");
    run(20);
    CHECK(Serial.out == "?i,pH,1.98\r\n*OK\r\n");

    // USB that takes nothing: no wait, and the stop still shows. Nothing is lost by it.
    usbTakes = false;
    Serial.waited = false;
    Serial.room = 3;
    Serial.out.clear();
    ezo.receive("1.234\r");
    hostLevel[STOP] = LOW;
    run(50);
    CHECK(ledIs(50, 0, 0) && Serial.out == "1.");
    Serial.in = "d2\r";
    run(50);
    CHECK(Serial.out == "1.");
    Serial.room = 49;
    run(50);
    CHECK(Serial.out == "1.234\r\n" && Serial.in == "d2\r");
    usbTakes = true;
    CHECK(type("") == "D2=0\r\n");
    // The longest answer fits.
    Serial.room = 50;
    usbTakes = false;
    Serial.in = longest + "\r";
    run(100);
    CHECK(Serial.out.find("> " + longest + "\r\n") != std::string::npos);
    CHECK(!Serial.waited);

    CHECK(hostMode[STOP] == INPUT);
    CHECK(!offDriven); // never HIGH, in all of this
    return checkReport("test_sketch");
}
