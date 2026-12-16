#include <Arduino.h>

constexpr uint8_t LATCH = 10;
constexpr uint8_t DATA = 11;
constexpr uint8_t CLOCK = 12;
constexpr uint8_t BTN = 2;

enum LedSpeed {
  SLOW = 500,
  MEDIUM = 250,
  FAST = 50
};
uint8_t leds = 0b00000000;
unsigned long ledTimer = 0;
unsigned int ledSpeed = SLOW;

constexpr uint8_t btnSpeed = 50;
int lastState = HIGH;
int lastReading = HIGH;
unsigned long lastDebounceTime = 0;

void writeLeds(uint8_t);

void printBits(const char*, uint8_t);

void setup() {
  Serial.begin(9600);
  pinMode(LATCH, OUTPUT);
  pinMode(DATA, OUTPUT);
  pinMode(CLOCK, OUTPUT);
  pinMode(BTN, INPUT_PULLUP);

  writeLeds(leds);
  delay(800);

  leds |= (1 << 0);
  writeLeds(leds);
  printBits("Set bits 0 & 3 ( |= )", leds);
  delay(600);

  leds ^= 0b00000001;
  writeLeds(leds);
  printBits("Toggle lower nibble ( ^= )", leds);
  delay(600);

  leds ^= 0b11111111;
  writeLeds(leds);
  printBits("Toggle all bits ( ^= )", leds);
  delay(600);

  /*leds &= ~(1 << 0);
  writeLeds(leds);
  printBits("Clear bit 3 ( &= ~ )", leds);
  delay(1200);

  bool bit2IsOn = ((leds >> 2) & 0x01) != 0;
  Serial.print("Is bit 2 on?");
  Serial.println(bit2IsOn ? " Yes" : " No");
  delay(1200);*/
  
}

void loop() {
  unsigned long current = millis();
  if (current - ledTimer >= ledSpeed) {
    ledTimer = current;
    static uint8_t counter = 0;
    leds ^= (1 << counter);
    writeLeds(leds);
    counter++;
    if (counter == 8) counter = 0;
  }

  int reading = digitalRead(BTN);
  if (reading != lastReading) {
    lastDebounceTime = current;
  }
  if (current - lastDebounceTime > btnSpeed) {
    if (reading != lastState) {
      lastState = reading;
      if (lastState == LOW) {
        switch (ledSpeed) {
          case SLOW:
            ledSpeed = MEDIUM;
            break;
          case MEDIUM:
            ledSpeed = FAST;
            break;
          case FAST:
            ledSpeed = SLOW;
            break;
          default: break;
        }
      }
    }
  }
  lastReading = reading;
}

void writeLeds(uint8_t state) {
  digitalWrite(LATCH, LOW);
  shiftOut(DATA, CLOCK, LSBFIRST, state);
  digitalWrite(LATCH, HIGH);
}

void printBits(const char* label, uint8_t value) {
  Serial.print(label);
  Serial.print(" -> 0b");
  for (int bit = 7; bit >= 0; --bit) {
    Serial.print((value >> bit) & 0x01); 
  }
  Serial.print(" (0x");
  if (value < 0x10) Serial.print("0");
  Serial.print(value, HEX);
  Serial.println(")");
}