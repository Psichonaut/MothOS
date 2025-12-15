//IMPORTANT: COMMENT OUT ISOLED BELOW IF NOT USING ACTUAL OLED
#define ISOLED

#include <Arduino.h>

//MothSynth input manager init
#include "InputManager.h"
InputManager inputManager = InputManager();

//tracker init
#include "Tracker.h"
Tracker tracker = Tracker();

// Vega II button mux (CD74HC4067 wired as in DuelSynth sketch)
struct Mux16 {
  int sig, s[4];
  void begin(int z, int s0, int s1, int s2, int s3) {
    sig = z;
    s[0] = s0;
    s[1] = s1;
    s[2] = s2;
    s[3] = s3;
    pinMode(sig, INPUT_PULLUP);
    for (int i = 0; i < 4; i++) {
      pinMode(s[i], OUTPUT);
      digitalWrite(s[i], LOW);
    }
  }
  inline void sel(uint8_t ch) {
    digitalWrite(s[0], (ch >> 0) & 1);
    digitalWrite(s[1], (ch >> 1) & 1);
    digitalWrite(s[2], (ch >> 2) & 1);
    digitalWrite(s[3], (ch >> 3) & 1);
  }
  inline bool readBtn(uint8_t ch) {
    sel(ch);
    delayMicroseconds(4);
    int a = digitalRead(sig);
    delayMicroseconds(4);
    int b = digitalRead(sig);
    return ((a & b) == LOW);  // active low
  }
} mux;

const int MUX_SIG_PIN = 38;
const int MUX_S0_PIN = 15;
const int MUX_S1_PIN = 16;
const int MUX_S2_PIN = 18;
const int MUX_S3_PIN = 21;

// Map 16 mux channels to the original MothSynth keypad characters
// Channel order follows the 4x4 keypad layout (row-major: top-left = A)
const char muxKeymap[16] = {
  'A', 'B', 'C', 'D',
  'E', 'F', 'G', 'H',
  'I', 'J', 'K', 'L',
  'M', 'N', 'O', 'P'
};

bool muxPrev[16] = { false };
unsigned long muxTs[16] = { 0 };
const unsigned long MUX_DEB_MS = 20;

char readMuxKey() {
  for (uint8_t ch = 0; ch < 16; ++ch) {
    bool now = mux.readBtn(ch);
    unsigned long ms = millis();
    if (now != muxPrev[ch] && (ms - muxTs[ch]) > MUX_DEB_MS) {
      muxTs[ch] = ms;
      muxPrev[ch] = now;
      if (now) {
        return muxKeymap[ch];
      }
    }
  }
  return 0;
}

//i2s sound
#include <ESP_I2S.h>
I2SClass i2s;
const int sampleRate = 48000;  // sample rate in Hz (matches DuelSynth/Vega II sketch)

//OLED init
#include "ScreenManager.h"
#include <U8g2lib.h>
#include <Wire.h>


U8G2_SSD1306_128X64_NONAME_1_HW_I2C screen = U8G2_SSD1306_128X64_NONAME_1_HW_I2C(U8G2_R0, /* reset=*/U8X8_PIN_NONE, /* clock=*/12, /* data=*/11);
ScreenManager screenManager = ScreenManager();

//OLED Helers
TaskHandle_t Task2;  //OLED requires second core
char overlayCommandOLED;
String noteChars[12];
int volumeBars[4];

void setup() {

  noteChars[0] = String("C_");
  noteChars[1] = String("C#");
  noteChars[2] = String("D_");
  noteChars[3] = String("D#");
  noteChars[4] = String("E_");
  noteChars[5] = String("F_");
  noteChars[6] = String("F#");
  noteChars[7] = String("G_");
  noteChars[8] = String("G#");
  noteChars[9] = String("A_");
  noteChars[10] = String("A#");
  noteChars[11] = String("B");
  overlayCommandOLED = ' ';

  #ifdef ISOLED
  xTaskCreatePinnedToCore(
    Task2Loop,
    "Core 0 task",
    10000,
    NULL,
    1,
    &Task2,
    0);
  #endif
  Wire.begin(11, 12, 400000);
  mux.begin(MUX_SIG_PIN, MUX_S0_PIN, MUX_S1_PIN, MUX_S2_PIN, MUX_S3_PIN);

  i2s.setPins(2, 4, 5);
  if (!i2s.begin(I2S_MODE_STD, sampleRate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    while (1) {};
  }

  screen.begin();
}

void loop() {

  inputManager.UpdateInput(readMuxKey());
  char note = inputManager.note;
  char trackCommand = inputManager.trackCommand;
  int trackCommandArgument = inputManager.trackCommandArgument;
  char overlayCommand = inputManager.overlayCommand;
  if (overlayCommand != ' ') {
    overlayCommandOLED = overlayCommand;
  }

  if (trackCommand != ' ') {
    tracker.SetCommand(trackCommand, trackCommandArgument);
  }

  int sample = tracker.UpdateTracker();

  // New i2s only wants to write bytes out, so we need to split the sample before writing
  // Copy the high and low bytes of our 16bit sample into a buffer and write that
  byte outbuf[2];
  outbuf[0] = lowByte(tracker.sample);
  outbuf[1] = highByte(tracker.sample);
  i2s.write(outbuf, 2);

  inputManager.EndFrame();
}

void Task2Loop(void *parameter) {
  for (;;) {
    screen.firstPage();
    do {
      screenManager.Update(tracker, screen, overlayCommandOLED, volumeBars, noteChars);
    } while (screen.nextPage());
  }
}
