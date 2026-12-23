// WS2812 snowflake demo: four winter effects that cycle on their own.
// Press the BOOT button to skip to the next one.
//
// Builds for a Seeed XIAO ESP32-S3 wired to the flake's pads (env xiao-s3), or for the Snowflake C3
// board with the ESP32-C3 on its back (env snowflake-c3, see board_c3.h).
//
// The LEDs are wired in one chain that zig-zags around the board, so chain order means nothing
// visually. Every effect instead works from where each LED physically sits (led_map.h): its
// distance from the centre and its angle around it.
#include <Arduino.h>
#include "led_map.h"
#include "ws2812.h"

#ifdef SNOWFLAKE_C3
#include "board_c3.h"
const uint8_t LED_PIN = 10;            // C3 board: LED data into the level shifter
const uint8_t BUTTON_PIN = 9;          // C3 board: BOOT button
#else
const uint8_t LED_PIN = D4;            // XIAO pin wired to the snowflake's DIN
const uint8_t BUTTON_PIN = 0;          // the XIAO's BOOT button
#endif

// 103 LEDs can draw several amps at full white. Keep this low when powering from USB.
const float BRIGHTNESS = 0.25f;        // 0-1
const uint32_t EFFECT_MS = 15000;      // time on each effect
const float FADE_S = 2.0f;             // crossfade between effects

Ws2812 strip(LED_PIN, LED_COUNT);

// --- colour ---------------------------------------------------------------------------------------

struct Rgb { float r, g, b; };         // each channel 0-1

const Rgb BLACK = {0.00f, 0.00f, 0.00f};
const Rgb NIGHT = {0.00f, 0.08f, 0.35f};
const Rgb ICE   = {0.20f, 0.70f, 1.00f};
const Rgb WHITE = {1.00f, 1.00f, 1.00f};

float clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }

// Blend from a (k = 0) to b (k = 1).
Rgb mix(Rgb a, Rgb b, float k) {
  k = clamp01(k);
  return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k};
}

// A smooth 0-1 wave that repeats every time x goes up by 1.
float wave(float x) { return 0.5f + 0.5f * sinf(x * TWO_PI); }

// A fully saturated colour from the rainbow; hue repeats every 1.
Rgb rainbow(float hue) {
  return {wave(hue), wave(hue - 1 / 3.0f), wave(hue - 2 / 3.0f)};
}

// --- geometry -------------------------------------------------------------------------------------

float radius(int led) { return LED_MAP[led].r / 81.0f; }   // 0 at the centre, 1 at the tips
float angle(int led) { return LED_MAP[led].a / 256.0f; }   // 0-1 for one turn around the centre

// A fixed pseudo-random number (0-1) for each LED.
float scatter(int led) { return (uint16_t)(led * 40503u) / 65536.0f; }

// --- effects: the colour of one LED, t seconds after the effect started ---------------------------

// Rings of ice flowing out from the centre, with white crests.
Rgb ripple(int led, float t) {
  float w = wave(radius(led) * 1.5f - t * 0.6f);
  return mix(mix(NIGHT, ICE, w), WHITE, w * w * w * 0.6f);
}

// A rainbow spiral turning around the centre.
Rgb pinwheel(int led, float t) {
  return rainbow(angle(led) + radius(led) * 0.4f - t * 0.25f);
}

// Each LED sparkles white at its own pace over a deep blue glow.
Rgb twinkle(int led, float t) {
  float sparkle = powf(wave(t * (0.2f + 0.4f * scatter(led)) + scatter(led + 1)), 10);
  return mix(NIGHT, WHITE, sparkle);
}

// Frost grows from the centre to the tips behind a bright edge, then melts back.
Rgb frost(int led, float t) {
  float edge = 1.4f * wave(t / 8 - 0.25f) - 0.2f;   // radius the frost has reached; 8 s per cycle
  float d = edge - radius(led);                      // how far this LED is behind the edge
  Rgb ice = mix(BLACK, ICE, d * 8);
  return mix(ice, WHITE, 1 - fabsf(d) * 8);
}

typedef Rgb (*Effect)(int led, float t);
const Effect EFFECTS[] = {ripple, pinwheel, twinkle, frost};
const int EFFECT_COUNT = sizeof(EFFECTS) / sizeof(EFFECTS[0]);

// --- main -----------------------------------------------------------------------------------------

int current = 0, previous = 0;               // effect showing, and the one it is fading in from
uint32_t startedAt = 0, previousStartedAt = 0;

// True once per press of the button (debounced).
bool buttonPressed() {
  static bool wasDown = false;
  static uint32_t changedAt = 0;
  bool down = digitalRead(BUTTON_PIN) == LOW;
  if (down == wasDown || millis() - changedAt < 50) return false;
  wasDown = down;
  changedAt = millis();
  return down;
}

// Converts one colour channel (0-1) to the byte sent to the LED.
// At low brightness only a few of the 256 levels are in use, so a slow fade would visibly step and
// its colour would shift as red, green and blue step at different moments. Instead the rounding
// error is carried into the next frame: the LED flips between the two nearest levels, too fast to
// see, and averages out at the exact value.
uint8_t toByte(float v, float &error) {
  v = clamp01(v);
  v = v * v * (0.25f + 0.75f * v);           // gamma: LEDs are far from linear to the eye
  float exact = v * BRIGHTNESS * 255 + error;
  int level = constrain((int)(exact + 0.5f), 0, 255);
  error = exact - level;
  return level;
}

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
#ifdef SNOWFLAKE_C3
  board::begin();
  Serial.printf("[board] LED driver: %s\n", strip.begin() ? "ok" : "FAILED");
#else
  strip.begin();
#endif
}

void loop() {
  static uint8_t wire[LED_COUNT * 3];        // the frame as sent: green, red, blue per LED
  static float error[LED_COUNT][3];          // rounding error carried between frames

#ifdef SNOWFLAKE_C3
  board::poll();
#endif
  uint32_t now = millis();
  if (buttonPressed() || now - startedAt > EFFECT_MS) {
    previous = current;
    previousStartedAt = startedAt;
    current = (current + 1) % EFFECT_COUNT;
    startedAt = now;
  }

  float t = (now - startedAt) / 1000.0f;
  float tPrevious = (now - previousStartedAt) / 1000.0f;
  float fade = t / FADE_S;                   // the previous effect keeps moving while it fades out

  for (int led = 0; led < LED_COUNT; led++) {
    Rgb c = EFFECTS[current](led, t);
    if (fade < 1) c = mix(EFFECTS[previous](led, tPrevious), c, fade);
    wire[led * 3 + 0] = toByte(c.g, error[led][0]);
    wire[led * 3 + 1] = toByte(c.r, error[led][1]);
    wire[led * 3 + 2] = toByte(c.b, error[led][2]);
  }
  strip.write(wire);                         // no delay: the faster the frames, the smoother the dither
}
