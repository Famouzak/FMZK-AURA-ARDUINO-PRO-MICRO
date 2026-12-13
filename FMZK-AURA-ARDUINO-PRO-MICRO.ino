#include <FastLED.h>

#define STRIP_PIN       2
#define FAN_PIN         3
#define STRIP_LED_COUNT 24
#define FAN_LED_COUNT   12
#define TOTAL_LEDS      (STRIP_LED_COUNT + FAN_LED_COUNT)
#define SERIAL_BAUD     115200

CRGB leds[TOTAL_LEDS];
const uint8_t MAGIC[] = {'A', 'd', 'a'};

void setup() {
  FastLED.addLeds<WS2812B, STRIP_PIN, GRB>(leds, STRIP_LED_COUNT);
  FastLED.addLeds<WS2812B, FAN_PIN, GRB>(leds + STRIP_LED_COUNT, FAN_LED_COUNT);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 450);
  fill_solid(leds, TOTAL_LEDS, CRGB::Black);
  FastLED.show();
  Serial.begin(SERIAL_BAUD);
  Serial.setTimeout(50);
}

void loop() {
  if (Serial.available() >= 6) {
    if (Serial.read() == MAGIC[0] && Serial.read() == MAGIC[1] && Serial.read() == MAGIC[2]) {
      uint8_t hi = Serial.read(), lo = Serial.read(), chk = Serial.read();
      if (chk == (hi ^ lo ^ 0x55)) {
        uint16_t count = ((uint16_t)hi << 8) + lo + 1;
        uint16_t ledsToRead = min(count, (uint16_t)TOTAL_LEDS);
        Serial.readBytes((char*)leds, ledsToRead * 3);
        for (uint16_t i = ledsToRead; i < count; i++) {
          uint8_t dump[3];
          Serial.readBytes((char*)dump, 3);
        }
        FastLED.show();
      }
    }
  }
}
