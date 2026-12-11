/*
  1D LiDAR Distance Meter
  ESP32 38-pin + VL53L0X ToF (GY-530 / "VL53LDK") + 1.3" I2C OLED + laser pointer + buttons

  Libraries (Arduino IDE > Library Manager):
    - U8g2                (by olikraus)
    - Adafruit VL53L0X    (install its dependencies when asked)
  Board: ESP32 Dev Module
*/

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_VL53L0X.h>

// ---------------- Settings ----------------
#define OLED_IS_SH1106 1   // 1.3" modules are usually SH1106. Set to 0 if yours is SSD1306.

#define PIN_SDA         21
#define PIN_SCL         22
#define PIN_LASER       18
#define PIN_BTN_LASER    4   // button between G4 and GND  (toggles laser)
#define PIN_BTN_MODE    19   // optional 2nd button between G19 and GND (cycles unit)

const int           MAX_RANGE_MM    = 2000;  // above this = out of range
const int           MIN_RANGE_MM    = 30;    // below this = too close
const int           AVG_SAMPLES     = 5;     // moving average size
const unsigned long BTN_LOCKOUT_MS  = 150;   // ignore button bounce
const unsigned long SENSOR_RETRY_MS = 2000;  // retry sensor if not found

// ---------------- Objects ----------------
#if OLED_IS_SH1106
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
#else
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
#endif

Adafruit_VL53L0X lox = Adafruit_VL53L0X();

// ---------------- State ----------------
bool          laserOn   = false;
uint8_t       unitMode  = 0;       // 0 = cm, 1 = m, 2 = mm
bool          sensorOK  = false;
unsigned long lastRetry = 0;

int samples[AVG_SAMPLES];
int sampleCount = 0;
int sampleIdx   = 0;

struct Button {
  uint8_t       pin;
  bool          last;
  unsigned long lastPress;
};

Button btnLaser = {PIN_BTN_LASER, HIGH, 0};
Button btnMode  = {PIN_BTN_MODE,  HIGH, 0};

// Returns true once each time the button is pressed
bool wasPressed(Button &b) {
  bool now = digitalRead(b.pin);
  bool pressed = (b.last == HIGH && now == LOW && (millis() - b.lastPress) > BTN_LOCKOUT_MS);
  if (pressed) b.lastPress = millis();
  b.last = now;
  return pressed;
}

bool initSensor() {
  for (int i = 0; i < 3; i++) {
    if (lox.begin()) return true;
    delay(200);
  }
  return false;
}

void drawScreen(const char *status, bool haveValue, int mm) {
  char val[16];
  const char *unit;

  if (unitMode == 0)      unit = "cm";
  else if (unitMode == 1) unit = "m";
  else                    unit = "mm";

  if (haveValue) {
    if (unitMode == 0)      snprintf(val, sizeof(val), "%.1f", mm / 10.0);
    else if (unitMode == 1) snprintf(val, sizeof(val), "%.2f", mm / 1000.0);
    else                    snprintf(val, sizeof(val), "%d", mm);
  } else {
    snprintf(val, sizeof(val), "--");
  }

  u8g2.clearBuffer();

  // Top line
  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(0, 10, "1D LIDAR");
  const char *ls = laserOn ? "LASER ON" : "LASER OFF";
  u8g2.drawStr(128 - u8g2.getStrWidth(ls), 10, ls);
  u8g2.drawHLine(0, 13, 128);

  // Big distance value + unit
  u8g2.setFont(u8g2_font_logisoso24_tr);
  u8g2.drawStr(0, 46, val);
  int w = u8g2.getStrWidth(val);
  u8g2.setFont(u8g2_font_10x20_tr);
  u8g2.drawStr(w + 4, 46, unit);

  // Status line
  u8g2.setFont(u8g2_font_6x12_tr);
  char line[28];
  snprintf(line, sizeof(line), "STATUS: %s", status);
  u8g2.drawStr(0, 62, line);

  u8g2.sendBuffer();
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_LASER, OUTPUT);
  digitalWrite(PIN_LASER, LOW);          // laser off at boot
  pinMode(PIN_BTN_LASER, INPUT_PULLUP);  // internal pull-up, no resistor needed
  pinMode(PIN_BTN_MODE, INPUT_PULLUP);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  u8g2.begin();
  u8g2.setBusClock(400000);

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(30, 28, "1D LIDAR");
  u8g2.drawStr(30, 46, "Starting...");
  u8g2.sendBuffer();
  delay(800);

  sensorOK = initSensor();
  if (!sensorOK) Serial.println("VL53L0X not found - check VIN, GND, SDA, SCL");
}

void loop() {
  // Buttons
  if (wasPressed(btnLaser)) {
    laserOn = !laserOn;
    digitalWrite(PIN_LASER, laserOn ? HIGH : LOW);
  }
  if (wasPressed(btnMode)) {
    unitMode = (unitMode + 1) % 3;
  }

  // Sensor missing: show error and retry
  if (!sensorOK) {
    drawScreen("SENSOR ERROR", false, 0);
    if (millis() - lastRetry > SENSOR_RETRY_MS) {
      lastRetry = millis();
      sensorOK = initSensor();
    }
    delay(50);
    return;
  }

  // Measure
  VL53L0X_RangingMeasurementData_t m;
  lox.rangingTest(&m, false);

  bool valid = (m.RangeStatus != 4) && (m.RangeMilliMeter <= MAX_RANGE_MM);

  if (valid) {
    int mm = m.RangeMilliMeter;

    samples[sampleIdx] = mm;
    sampleIdx = (sampleIdx + 1) % AVG_SAMPLES;
    if (sampleCount < AVG_SAMPLES) sampleCount++;

    long sum = 0;
    for (int i = 0; i < sampleCount; i++) sum += samples[i];
    int avg = (int)(sum / sampleCount);

    drawScreen(avg < MIN_RANGE_MM ? "TOO CLOSE" : "OK", true, avg);
    Serial.println(avg);
  } else {
    sampleCount = 0;
    sampleIdx = 0;
    drawScreen("OUT OF RANGE", false, 0);
    Serial.println(-1);
  }
}
