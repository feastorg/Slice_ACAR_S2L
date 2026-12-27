// Slice_ACAR_S2L bench test sketch, for the steps of docs/testing.md. It is not the
// product firmware: nothing on I2C, and it does not understand what the EZO says.
//
// It joins USB (115200 baud) and the EZO (9600 baud, SW1 at 5V UART). A line ends with
// CR, LF or both. These words stay here, in any case; every other line goes to the EZO
// with a CR, and is shown behind a ">":
//   off   D5 LOW: the carrier and its EZO are off
//   on    D5 an input again: the carrier pulls its OFF pin up and is on
//   d2    prints the e-stop input, D2=0 is a stop
//   loop  prints D8 with D7 LOW, then with D7 HIGH: D8=0 1
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>

static const uint8_t ESTOP_PIN = 2;
static const uint8_t INT_PIN = 3;
static const uint8_t SYNC_PIN = 4;
static const uint8_t OFF_PIN = 5; // the carrier's OFF: LOW or an input, never HIGH
static const uint8_t TX_PIN = 7;
static const uint8_t RX_PIN = 8;
static const uint8_t LED_PIN = 12; // PB4. bread-slice-core's StatusLed drives D5

static const uint8_t LINE_CHARS = 40;
// Of the 63 bytes that wait for USB, the longest answer to a line. Printing never waits.
static const uint8_t ANSWER_ROOM = 50;

// A stop only shows. It leaves the carrier as it is: its supply moves nothing and heats
// nothing, and the readings go on.
static bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
static SoftwareSerial ezo(RX_PIN, TX_PIN);

static char line[LINE_CHARS + 1];
static uint8_t len = 0;
static const char *sending = nullptr; // the rest of the line that goes to the EZO

// One byte to the WS2812B on D12. It takes a HIGH of 220 to 380 ns for a 0, one of 580 to
// 1000 ns for a 1, and a LOW of 580 to 1000 ns (WS2812B-4020 datasheet). Here the HIGH
// lasts 5 or 10 cycles of 62.5 ns, and a bit 20 or 21.
static void ledByte(uint8_t v)
{
#if defined(BSC_HOST_TEST)
    hostLedByte(v);
#else
    for (uint8_t i = 0; i < 8; i++)
    {
        asm volatile(
            "sbi  %[port], 4\n\t"
            "nop\n\tnop\n\t"
            "sbrs %[v], 7\n\t"
            "cbi  %[port], 4\n\t" // LOW after 5 cycles for a 0
            "nop\n\tnop\n\tnop\n\tnop\n\t"
            "cbi  %[port], 4\n\t" // after 10 for a 1
            :: [v] "r"(v), [port] "I"(_SFR_IO_ADDR(PORTB)));
        __builtin_avr_delay_cycles(4);
        v <<= 1;
    }
#endif
}

static void showLed(uint8_t red, uint8_t green, uint8_t blue)
{
    noInterrupts();
    ledByte(green);
    ledByte(red);
    ledByte(blue);
    interrupts();
}

static void loopTest()
{
    // Or the LOW would come in as a character.
    ezo.stopListening();
    // 10 us each: too short for a start bit at 9600 baud, should an EZO be there.
    digitalWrite(TX_PIN, LOW);
    delayMicroseconds(10);
    const int low = digitalRead(RX_PIN);
    digitalWrite(TX_PIN, HIGH);
    delayMicroseconds(10);
    const int high = digitalRead(RX_PIN);
    ezo.listen();
    Serial.print(F("D8="));
    Serial.print(low);
    Serial.print(' ');
    Serial.println(high);
}

static void doLine()
{
    if (!strcasecmp(line, "off"))
    {
        digitalWrite(OFF_PIN, LOW);
        pinMode(OFF_PIN, OUTPUT);
        Serial.println(F("off"));
    }
    else if (!strcasecmp(line, "on"))
    {
        pinMode(OFF_PIN, INPUT);
        Serial.println(F("on"));
    }
    else if (!strcasecmp(line, "d2"))
    {
        Serial.print(F("D2="));
        Serial.println(digitalRead(ESTOP_PIN));
    }
    else if (!strcasecmp(line, "loop"))
        loopTest();
    else
    {
        Serial.print(F("> "));
        Serial.println(line);
        sending = line;
    }
}

static void takeChar(char c)
{
    static bool bad = false; // too long, or with a character that no command has
    if (c == '\r' || c == '\n')
    {
        line[len] = 0;
        if (bad)
            Serial.println(F("not sent, type it again"));
        else if (len)
            doLine();
        len = 0;
        bad = false;
    }
    else if (c < ' ' || c > '~' || len == LINE_CHARS)
        bad = true;
    else
        line[len++] = c;
}

void setup()
{
    // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
    // wdt_disable() does. Without a bootloader nothing else clears it.
    MCUSR = 0;
    wdt_disable();
    // Both go straight to the slot bus, which other Slices share.
    pinMode(INT_PIN, INPUT);
    pinMode(SYNC_PIN, INPUT);
    pinMode(OFF_PIN, INPUT);
    estop.begin();
    digitalWrite(LED_PIN, LOW);
    pinMode(LED_PIN, OUTPUT);
    showLed(0, 0, 50);
    Serial.begin(115200);
    ezo.begin(9600);
    bsc::bootWait(estop, 1000, nullptr);
    Serial.println(F("Slice_ACAR_S2L test sketch: off, on, d2, loop"));
    wdt_enable(WDTO_1S);
}

void loop()
{
    wdt_reset();
    estop.poll(millis());
    static int8_t shown = -1; // a frame only when the colour changes
    if (shown != estop.asserted())
    {
        shown = estop.asserted();
        if (shown)
            showLed(50, 0, 0);
        else
            showLed(0, 25, 0);
    }

    // The EZO ends a line with CR alone, which a terminal does not take for a new line.
    if (ezo.available() && Serial.availableForWrite() >= 2)
    {
        const char c = ezo.read();
        Serial.write(c);
        if (c == '\r')
            Serial.write('\n');
    }

    // One character a pass: each takes 1 ms, with the interrupts off.
    if (sending)
    {
        ezo.write(*sending ? *sending : '\r');
        sending = *sending ? sending + 1 : nullptr;
    }
    else if (Serial.available() && Serial.availableForWrite() >= ANSWER_ROOM)
        takeChar(Serial.read());
}
