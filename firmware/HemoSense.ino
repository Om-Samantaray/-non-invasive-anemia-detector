/*
HemoSense - Non-invasive anemia screener (Arduino Uno R3 version)
MAX30102 + 0.96" SSD1306 OLED (I2C)
Wiring (both modules): VCC->3.3V, GND->GND, SDA->A4, SCL->A5
Hb value is an ESTIMATE only. Not a medical diagnostic device.
*/
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "MAX30105.h"
// --- OLED CONFIGURATION ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
MAX30105 particleSensor;
const long IR_FINGER_THRESHOLD = 50000;     // below this = nothing on sensor
const unsigned long BEAT_TIMEOUT_MS = 5000; // no valid beat for this long = object, not finger
const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
byte rateCount = 0;
long lastBeat = 0;
float beatsPerMinute = 0;
int beatAvg = 0;
unsigned long lastValidBeat = 0;
float hbSmooth = 0;
bool hbInit = false;
long lastIR = 0;
unsigned long lastDraw = 0;
// --- Beat Detector ---
#define HISTORY_SIZE 32 // reduced from 40 to save Uno RAM
long irBuf[HISTORY_SIZE];
int bufIdx = 0;
bool bufFull = false;
long dcBaseline = 0;
bool risingEdge = false;
long peakVal = 0;
long lastEdgeMs = 0;
void pushSample(long ir) {
irBuf[bufIdx++] = ir;
if (bufIdx >= HISTORY_SIZE) { bufIdx = 0; bufFull = true; }
}
long getBaseline() {
int cnt = bufFull ? HISTORY_SIZE : bufIdx;
if (cnt == 0) return 0;
long sum = 0;
for (int i = 0; i < cnt; i++) sum += irBuf[i];
return sum / cnt;
}
long getPeak() {
int cnt = bufFull ? HISTORY_SIZE : bufIdx;
long mx = -999999;
for (int i = 0; i < cnt; i++) if (irBuf[i] > mx) mx = irBuf[i];
return mx;
}
long getValley() {
int cnt = bufFull ? HISTORY_SIZE : bufIdx;
long mn = 999999999L;
for (int i = 0; i < cnt; i++) if (irBuf[i] < mn) mn = irBuf[i];
return mn;
}
bool detectBeat(long ir) {
pushSample(ir);
if (!bufFull) return false;
dcBaseline = getBaseline();
long swing = getPeak() - getValley();
if (swing < 200) return false;
long ac = ir - dcBaseline;
long upThresh = swing / 4;
long downThresh = -swing / 6;
bool beat = false;
if (!risingEdge && ac > upThresh) {
risingEdge = true;
peakVal = ir;
} else if (risingEdge) {
if (ir > peakVal) peakVal = ir;
if (ac < downThresh) {
risingEdge = false;
long now = millis();
long delta = now - lastEdgeMs;
// Valid beat: 300ms-1500ms apart (40-200 BPM)
if (lastEdgeMs > 0 && delta > 300 && delta < 1500) {
beat = true;
}
lastEdgeMs = now;
}
}
return beat;
}
void resetDetector() {
bufIdx = 0;
bufFull = false;
risingEdge = false;
lastEdgeMs = 0;
lastBeat = 0;
rateSpot = 0;
rateCount = 0;
beatAvg = 0;
beatsPerMinute = 0;
lastValidBeat = 0;
hbInit = false;
}
// Heart-rate calculation
void MX3010x(long irValue) {
if (detectBeat(irValue)) {
long now = millis();
long delta = now - lastBeat;
lastBeat = now;
if (delta > 0) {
beatsPerMinute = 60000.0 / delta;
}
if (beatsPerMinute > 30 && beatsPerMinute < 220) {
rates[rateSpot++] = (byte)beatsPerMinute;
rateSpot %= RATE_SIZE;
if (rateCount < RATE_SIZE) rateCount++;
int sum = 0;
for (byte x = 0; x < rateCount; x++) sum += rates[x];
beatAvg = sum / rateCount;
lastValidBeat = millis(); // proof that a real pulse is present
}
}
}
// One sample from the sensor
void processSample(long redValue, long irValue) {
lastIR = irValue;
if (irValue < IR_FINGER_THRESHOLD) {
resetDetector(); // nothing on sensor
return;
}
MX3010x(irValue);
// Hb estimate using prototype ratio formula (smoothed)
float ratio = (float)redValue / (float)irValue;
float hb = 18.5 - (ratio * 5.5);
if (hb < 6.0) hb = 6.0;
if (hb > 18.0) hb = 18.0;
if (!hbInit) { hbSmooth = hb; hbInit = true; }
else { hbSmooth += 0.02 * (hb - hbSmooth); }
}
bool fingerConfirmed() {
return (lastIR >= IR_FINGER_THRESHOLD) &&
(lastValidBeat > 0) &&
(millis() - lastValidBeat < BEAT_TIMEOUT_MS);
}
// --- Display ---
void drawPlaceFinger() {
display.clearDisplay();
display.setTextColor(SSD1306_WHITE);
display.setTextSize(2);
display.setCursor(28, 0);
display.print(F("Please"));
display.setCursor(4, 18);
display.print(F("place your"));
display.setCursor(28, 36);
display.print(F("finger"));
if (lastIR >= IR_FINGER_THRESHOLD) { // something is there, checking for a pulse
display.setTextSize(1);
display.setCursor(34, 56);
display.print(F("checking..."));
}
display.display();
}
void drawResult() {
const char* category;
if (hbSmooth < 10.0) category = "Possible Anemia";
else if (hbSmooth < 12.0) category = "At Risk";
else category = "Normal";
display.clearDisplay();
display.setTextColor(SSD1306_WHITE);
display.setTextSize(1);
display.setCursor(0, 0);
display.print(F("HemoSense Monitor"));
display.drawLine(0, 9, 127, 9, SSD1306_WHITE);
display.setCursor(0, 13);
display.print(F("Hb: "));
display.print(hbSmooth, 1);
display.print(F(" g/dL"));
display.setCursor(0, 28);
display.print(F("Status: "));
display.print(category);
display.setCursor(0, 43);
display.print(F("Pulse: "));
display.print(beatAvg);
display.print(F(" BPM"));
display.display();
}
// --- Setup / Loop ---
void setup() {
Wire.begin(); // Uno: SDA = A4, SCL = A5
if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
for (;;); // OLED not found
}
display.clearDisplay();
display.setTextSize(1);
display.setTextColor(SSD1306_WHITE);
display.setCursor(0, 20);
display.println(F("HemoSense Booting..."));
display.display();
delay(1000);
if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
display.clearDisplay();
display.setCursor(0, 20);
display.println(F("MAX30102 not found"));
display.println(F("Check wiring"));
display.display();
for (;;);
}
particleSensor.setup(0x1F, 1, 2, 100, 411, 4096);
particleSensor.setPulseAmplitudeRed(0x0A);
particleSensor.setPulseAmplitudeGreen(0);
resetDetector();
}
void loop() {
// Read every sample from the sensor FIFO exactly once
particleSensor.check();
while (particleSensor.available()) {
long redValue = particleSensor.getFIFORed();
long irValue = particleSensor.getFIFOIR();
particleSensor.nextSample();
processSample(redValue, irValue);
}
if (millis() - lastDraw >= 300) {
lastDraw = millis();
if (fingerConfirmed()) drawResult();
else drawPlaceFinger();
}
}
