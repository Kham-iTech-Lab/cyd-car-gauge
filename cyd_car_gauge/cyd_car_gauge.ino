/*
  CYD Car Smart Gauge - OBD2 via ELM327 Bluetooth
  K iTech Review (TikTok) / Kham iTech Lab (YouTube, Facebook)

  Board  : ESP32-2432S028R "Cheap Yellow Display" (CYD), 2.8" 320x240
  Adapter: ELM327 Bluetooth CLASSIC (not BLE, not Wi-Fi)
  Libs   : TFT_eSPI (set up for CYD - see README), ELMduino
  Shows  : RPM needle gauge, speed (km/h), coolant temp (C)

  Set it up while parked. Do not touch the screen while driving.
*/
#include <BluetoothSerial.h>
#include <ELMduino.h>
#include <TFT_eSPI.h>

// ---------- settings ----------
const char* OBD_NAME   = "OBDII";     // Bluetooth name of your ELM327 (often OBDII / OBD2 / V-LINK)
const bool  USE_MAC    = false;       // true = connect by MAC address below instead of name
uint8_t     OBD_MAC[6] = {0x00, 0x10, 0xCC, 0x4F, 0x36, 0x03};
const int   RPM_MAX    = 7000;        // gauge full scale
const int   RPM_RED    = 6000;        // red zone starts here
const float COOLANT_HOT = 105.0;      // coolant text turns red above this (C)
const int   BL_PIN     = 21;          // CYD backlight

BluetoothSerial SerialBT;
ELM327 elm;
TFT_eSPI tft;

enum Pid { P_RPM, P_SPEED, P_COOLANT };
Pid cur = P_RPM;

const int GX = 115, GY = 128, GR = 95;   // gauge centre + radius
int lastNx = -1, lastNy = -1;

float valToAngle(float v) {               // 270 degree sweep, bottom-left -> bottom-right
  v = constrain(v, 0.0f, (float)RPM_MAX);
  return (-225.0f + 270.0f * v / RPM_MAX) * DEG_TO_RAD;
}

void status(const char* msg, uint16_t col) {
  tft.setTextDatum(BC_DATUM);
  tft.setTextColor(col, TFT_BLACK);
  tft.setTextPadding(320);
  tft.drawString(msg, 160, 238, 2);
  tft.setTextPadding(0);
}

void drawDial() {
  tft.fillScreen(TFT_BLACK);
  for (int v = 0; v <= RPM_MAX; v += 250) {
    float a = valToAngle(v);
    bool major = (v % 1000 == 0);
    int r0 = major ? GR - 14 : GR - 7;
    uint16_t col = v >= RPM_RED ? TFT_RED : TFT_WHITE;
    tft.drawLine(GX + cos(a) * r0, GY + sin(a) * r0, GX + cos(a) * GR, GY + sin(a) * GR, col);
    if (major) {
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(col, TFT_BLACK);
      tft.drawNumber(v / 1000, GX + cos(a) * (GR + 11), GY + sin(a) * (GR + 11), 2);
    }
  }
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
  tft.drawString("RPM x1000", GX, GY + 40, 2);

  tft.drawRoundRect(228, 20, 88, 92, 8, TFT_CYAN);
  tft.drawRoundRect(228, 122, 88, 92, 8, TFT_GREEN);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString("km/h", 272, 96, 2);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.drawString("Coolant C", 272, 198, 2);
}

void drawNeedle(float rpm) {
  float a = valToAngle(rpm);
  int nx = GX + cos(a) * (GR - 20);
  int ny = GY + sin(a) * (GR - 20);
  if (lastNx >= 0) {
    for (int d = -1; d <= 1; d++) tft.drawLine(GX + d, GY, lastNx + d, lastNy, TFT_BLACK);
  }
  uint16_t col = rpm >= RPM_RED ? TFT_RED : TFT_ORANGE;
  for (int d = -1; d <= 1; d++) tft.drawLine(GX + d, GY, nx + d, ny, col);
  tft.fillCircle(GX, GY, 7, TFT_WHITE);
  lastNx = nx;
  lastNy = ny;

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextPadding(90);
  tft.drawNumber((long)rpm, GX, GY + 62, 4);
  tft.setTextPadding(0);
}

void drawBox(long value, int y, uint16_t col) {
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(col, TFT_BLACK);
  tft.setTextPadding(80);
  tft.drawNumber(value, 272, y, 6);       // font 6 = big digits
  tft.setTextPadding(0);
}

bool connectObd() {
  status("Connecting ELM327 ...", TFT_YELLOW);
  bool ok = USE_MAC ? SerialBT.connect(OBD_MAC) : SerialBT.connect(OBD_NAME);
  if (!ok) {
    status("Bluetooth: ELM327 not found", TFT_RED);
    return false;
  }
  if (!elm.begin(SerialBT, false, 2000)) {
    status("ELM327 no reply - engine on?", TFT_RED);
    return false;
  }
  status("OBD2 connected", TFT_GREEN);
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(BL_PIN, OUTPUT);
  digitalWrite(BL_PIN, HIGH);
  tft.init();
  tft.setRotation(1);                     // landscape 320x240
  drawDial();
  drawNeedle(0);
  drawBox(0, 62, TFT_CYAN);
  drawBox(0, 164, TFT_GREEN);

  SerialBT.begin("CYD-Gauge", true);      // true = master (we connect to the adapter)
  while (!connectObd()) delay(3000);
}

void loop() {
  if (!SerialBT.connected()) {
    status("Connection lost - retrying", TFT_RED);
    if (!connectObd()) delay(3000);
    return;
  }

  float v = 0;
  if (cur == P_RPM)        v = elm.rpm();
  else if (cur == P_SPEED) v = elm.kph();
  else                     v = elm.engineCoolantTemp();

  if (elm.nb_rx_state == ELM_SUCCESS) {
    if (cur == P_RPM)        drawNeedle(v);
    else if (cur == P_SPEED) drawBox((long)v, 62, TFT_CYAN);
    else                     drawBox((long)v, 164, v >= COOLANT_HOT ? TFT_RED : TFT_GREEN);
    cur = (Pid)((cur + 1) % 3);
  } else if (elm.nb_rx_state != ELM_GETTING_MSG) {
    elm.printError();                     // details in Serial Monitor
    cur = (Pid)((cur + 1) % 3);
  }
}
