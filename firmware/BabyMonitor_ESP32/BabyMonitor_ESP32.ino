// Đèn ngủ bé bơ - ESP32-S3 (SuperMini / S3-Zero), đã biên dịch với arduino-esp32 core 4.0.0
// Arduino IDE: Board "ESP32S3 Dev Module", USB CDC On Boot: Enabled, Flash Size: 4MB,
//              Partition Scheme: "Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)"
// Thư viện: Blynk, Adafruit SHT31 Library
#include "secrets.h"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <WebServer.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <Wire.h>
#include <ESP_I2S.h>
#include "Adafruit_SHT31.h"
#include "control.h"
#include "audio.h"
#include "cry.h"

static_assert(sizeof(LAN_KEY) > 12, "LAN_KEY phai tu 12 ky tu");

// ---- Chân (xem docs/Bang_Noi_Day.md) ----
const int PIN_TOUCH = 1;
const int PIN_I2S_BCLK = 4, PIN_I2S_LRC = 5, PIN_I2S_DIN = 6, PIN_AMP_SD = 7;
const int PIN_SDA = 8, PIN_SCL = 9;
const int PIN_LED = 10;
const int PIN_MIC_SCK = 11, PIN_MIC_WS = 12, PIN_MIC_SD = 13;   // INMP441, L/R nối GND

// ---- Giới hạn phần cứng ----
const float LED_MAX_DUTY = 0.40f;   // không cho LED vượt 40% công suất
const float VOL_MAX = 0.25f;        // trần âm lượng; đo tại chỗ bé nằm, giữ dưới khoảng 50 dB
const float TOUCH_ON = 0.04f;       // tăng 4% là chạm; chỉnh theo Serial khi lắp
const float TOUCH_OFF = 0.02f;
const bool  TOUCH_DEBUG = false;    // true: in giá trị chạm ra Serial
const bool  MIC_DEBUG = false;      // true: in mức âm và điểm tiếng khóc

// ---- Dùng chung giữa các task, bảo vệ bằng mtx ----
SemaphoreHandle_t mtx;
struct Lock {
  Lock()  { xSemaphoreTake(mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(mtx); }
};
Controller ctl;
float  gTemp = NAN, gHum = NAN;
int    gTrack = 1;
int    gVolume = 40;                // 0-100% của VOL_MAX
int    gSens = 50;                  // độ nhạy mic 1-100
bool   gSave = false;               // cần lưu cài đặt

volatile float    audioGain = 0;    // loop() ghi, audioTask đọc
volatile int      audioTrack = 1;
volatile bool     ampIdle = true;   // audioTask ghi: loa đã tắt hẳn
volatile bool     listenNow = false; // loop() ghi: mic được phép nghe
volatile bool     micHeard = false; // micTask ghi: vừa nghe thấy khóc
volatile float    micSpl = 0;
volatile uint32_t netBeat = 0;      // netTask còn sống

Adafruit_SHT31 sht31;
Preferences prefs;
WebServer web(80);
I2SClass i2s;
I2SClass micI2s;

// ================= Âm thanh =================
void audioTask(void*) {
  static int16_t buf[256 * 2];
  static SoundGen gen;
  float g = 0;
  bool amp = false;
  for (;;) {
    float target = audioGain;
    if (target <= 0 && g < 0.0005f) {
      if (amp) { digitalWrite(PIN_AMP_SD, LOW); amp = false; }
      ampIdle = true;
      g = 0;
      vTaskDelay(pdMS_TO_TICKS(30));
      continue;
    }
    ampIdle = false;
    if (!amp) { digitalWrite(PIN_AMP_SD, HIGH); amp = true; }
    int track = audioTrack;
    for (int i = 0; i < 256; i++) {
      g += (target - g) * (target < g ? 0.0001f : 0.00003f);   // to dần ~4 giây, nhỏ dần ~2 giây
      int16_t s = (int16_t)(gen.next(track) * g * 32767.0f);
      buf[2 * i] = buf[2 * i + 1] = s;
    }
    i2s.write((const uint8_t*)buf, sizeof(buf));
  }
}

// ================= Mic nghe tiếng khóc =================
void micTask(void*) {
  static int32_t raw[CryFeatures::N];
  static float x[CryFeatures::N];
  static CryDetector det;
  bool was = false;
  uint32_t goodAt = millis(), dbg = 0;
  for (;;) {
    size_t got = micI2s.readBytes((char*)raw, sizeof(raw));
    uint32_t now = millis();
    bool alive = false;
    if (got == sizeof(raw))
      for (int i = 1; i < CryFeatures::N && !alive; i++) alive = raw[i] != raw[0];
    if (alive) goodAt = now;
    { Lock l; ctl.onMic(now - goodAt < 10000UL); det.setSensitivity(gSens); }
    if (!alive) { was = false; vTaskDelay(pdMS_TO_TICKS(50)); continue; }
    if (!listenNow) { was = false; continue; }
    if (!was) { det.reset(); was = true; }
    for (int i = 0; i < CryFeatures::N; i++) x[i] = raw[i] / 2147483648.0f;
    bool cry = det.frame(x);
    micSpl = det.spl();
    if (cry) {
      { Lock l; ctl.onCry(now); }
      micHeard = true;
    }
    if (MIC_DEBUG && now - dbg > 500) { dbg = now; Serial.printf("mic %.0f dB  diem %.1f\n", det.spl(), det.score); }
  }
}

// ================= Blynk (chỉ chạy trong netTask) =================
bool blynkDirty = true;             // cần gửi lại toàn bộ trạng thái

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V4, V5, V9, V10, V11, V13);
  blynkDirty = true;
}
BLYNK_WRITE(V0) {
  bool on = param.asInt() == 1;
  Lock l;
  if (on) ctl.startSoothe(millis()); else ctl.stopSoothe(millis());
}
BLYNK_WRITE(V4) { Lock l; ctl.autoEnabled = param.asInt() == 1; }
BLYNK_WRITE(V5) { int t = param.asInt(); if (t >= 1 && t <= 3) { Lock l; gTrack = t; gSave = true; } }
BLYNK_WRITE(V6) {
  if (param.asInt() != 1) return;
  { Lock l; ctl.onCry(millis(), true); }
  Blynk.virtualWrite(V6, 0);
}
BLYNK_WRITE(V7) { bool on = param.asInt() == 1; Lock l; ctl.setLight(on, millis()); }
BLYNK_WRITE(V8) { int b = param.asInt(); Lock l; ctl.setBrightness(b); gSave = true; }
BLYNK_WRITE(V9) { int v = param.asInt(); if (v >= 1 && v <= 100) { Lock l; gVolume = v; gSave = true; } }
BLYNK_WRITE(V10) { float t = param.asFloat(); if (t >= 22 && t <= 40) { Lock l; ctl.tempHigh = t; } }
BLYNK_WRITE(V11) { float t = param.asFloat(); if (t >= 10 && t < 22) { Lock l; ctl.tempLow = t; } }
BLYNK_WRITE(V12) { bool on = param.asInt() == 1; Lock l; ctl.setMusic(on, millis()); }

BLYNK_WRITE(V13) { int s = param.asInt(); if (s >= 1 && s <= 100) { Lock l; gSens = s; gSave = true; } }

void blynkPush() {
  static bool s0, s7, s12;
  static int s8 = -1;
  static float sentT = NAN;
  static uint32_t sentAt = 0;
  static uint8_t pending = 0;       // cảnh báo chờ gửi, không mất khi rớt mạng

  bool a, b, c; int br; float t, h;
  {
    Lock l;
    a = ctl.soothing(); b = ctl.lightOn(); c = ctl.musicOn();
    br = (int)(ctl.brightness + 0.5f); t = gTemp; h = gHum;
    pending |= ctl.takeEvents();
  }
  if (!Blynk.connected()) return;

  if (blynkDirty || a != s0)  { Blynk.virtualWrite(V0, a ? 1 : 0); s0 = a; }
  if (blynkDirty || b != s7)  { Blynk.virtualWrite(V7, b ? 1 : 0); s7 = b; }
  if (blynkDirty || c != s12) { Blynk.virtualWrite(V12, c ? 1 : 0); s12 = c; }
  static uint32_t brAt = 0;
  if (blynkDirty || (br != s8 && millis() - brAt > 2000)) { Blynk.virtualWrite(V8, br); s8 = br; brAt = millis(); }
  blynkDirty = false;

  // Nhiệt ẩm: 3 phút/lần, hoặc khi đổi từ 0,5 độ (không dày hơn 30 giây)
  if (!isnan(t)) {
    uint32_t dt = millis() - sentAt;
    if (isnan(sentT) || dt >= 180000UL || (fabsf(t - sentT) >= 0.5f && dt >= 30000UL)) {
      Blynk.virtualWrite(V1, roundf(t * 10) / 10.0f);
      Blynk.virtualWrite(V2, (int)roundf(h));
      sentT = t; sentAt = millis();
    }
  }
  static uint32_t evAt = 0;
  if (pending && millis() - evAt >= 6000) {     // Blynk yêu cầu cách nhau ít nhất 5 giây
    evAt = millis();
    if (pending & EV_CRY_NEW)     { Blynk.logEvent("be_khoc", "Nghe thấy tiếng bé khóc"); pending &= ~EV_CRY_NEW; }
    else if (pending & EV_CRY)    { Blynk.logEvent("be_khoc_lau", "Bé vẫn khóc sau 5 phút, hãy vào xem bé"); pending &= ~EV_CRY; }
    else if (pending & EV_TEMP)   {
      Blynk.logEvent("canh_bao_nhiet_do", String("Nhiệt độ phòng bé ") + String(t, 1) + "°C, độ ẩm " + String(h, 0) + "%");
      pending &= ~EV_TEMP;
    }
    else if (pending & EV_SENSOR) { Blynk.logEvent("loi_cam_bien", "Không đọc được cảm biến nhiệt độ"); pending &= ~EV_SENSOR; }
    else if (pending & EV_MIC)    { Blynk.logEvent("loi_cam_bien", "Mic không hoạt động, không nghe được tiếng khóc"); pending &= ~EV_MIC; }
    else if (pending & EV_PHONE)  { Blynk.logEvent("mat_dien_thoai", "30 phút không có tín hiệu từ điện thoại cũ"); pending &= ~EV_PHONE; }
  }
}

// ================= Web trong mạng nhà =================
bool webAuth() {
  if (web.arg("key") == LAN_KEY) return true;
  web.send(403, "text/plain", "Sai khoa");
  return false;
}
void webOk(const char* msg) { web.send(200, "text/plain; charset=utf-8", msg); }

void setupWeb() {
  web.on("/soothe", []() {
    if (!webAuth()) return;
    bool done;
    { Lock l; done = ctl.onCry(millis(), true); }
    webOk(done ? "OK" : "Bo qua (dang khoa tu dong)");
  });
  web.on("/ping",  []() { if (!webAuth()) return; { Lock l; ctl.ping(millis()); } webOk("OK"); });
  web.on("/start", []() { if (!webAuth()) return; { Lock l; ctl.startSoothe(millis()); } webOk("OK"); });
  web.on("/stop",  []() { if (!webAuth()) return; { Lock l; ctl.stopSoothe(millis()); } webOk("OK"); });
  web.on("/light", []() { if (!webAuth()) return; { Lock l; ctl.toggleLight(millis()); } webOk("OK"); });
  web.on("/music", []() { if (!webAuth()) return; { Lock l; ctl.toggleMusic(millis()); } webOk("OK"); });
  web.on("/", []() {
    if (!webAuth()) return;
    bool a, b, c; float t, h;
    { Lock l; a = ctl.soothing(); b = ctl.lightOn(); c = ctl.musicOn(); t = gTemp; h = gHum; }
    String p = F("<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'>"
                 "<title>Bé bơ</title><style>body{font:18px sans-serif;max-width:420px;margin:24px auto;padding:0 16px}"
                 "button{font-size:18px;padding:14px;width:100%;margin:6px 0}</style><h2>Bé bơ</h2><p>");
    p += isnan(t) ? String("Chưa có nhiệt độ") : String(t, 1) + "°C, " + String(h, 0) + "%";
    p += String("<br>Dỗ bé: ") + (a ? "bật" : "tắt") + " | Đèn: " + (b ? "bật" : "tắt") + " | Nhạc: " + (c ? "bật" : "tắt") +
         "<br>Mic: " + String((float)micSpl, 0) + " dB</p>";
    p += F("<button onclick=\"go('start')\">Dỗ bé</button><button onclick=\"go('stop')\">Dừng dỗ bé</button>"
           "<button onclick=\"go('light')\">Đèn</button><button onclick=\"go('music')\">Nhạc</button>"
           "<script>function go(x){fetch('/'+x+location.search).then(()=>setTimeout(()=>location.reload(),300))}</script>");
    web.send(200, "text/html; charset=utf-8", p);
  });
  web.begin();
}

void netTask(void*) {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("bebo");
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Blynk.config(BLYNK_AUTH_TOKEN);

  bool services = false;
  uint32_t tryWifi = millis(), tryBlynk = 0;
  bool first = true;
  for (;;) {
    netBeat = millis();
    if (WiFi.status() == WL_CONNECTED) {
      if (!services) {
        ArduinoOTA.setHostname("bebo");
        ArduinoOTA.setPassword(OTA_PASSWORD);
        ArduinoOTA.begin();
        setupWeb();
        services = true;
        Serial.print("IP: "); Serial.println(WiFi.localIP());
      }
      web.handleClient();
      ArduinoOTA.handle();
      if (Blynk.connected()) Blynk.run();
      else if (first || millis() - tryBlynk >= 30000UL) {
        first = false;
        Blynk.connect(2000);
        tryBlynk = millis();
      }
      tryWifi = millis();
    } else if (millis() - tryWifi >= 20000UL) {
      tryWifi = millis();
      WiFi.reconnect();
    }
    blynkPush();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ================= Chạm, đèn, cảm biến (loop) =================
float touchBase = 0;
bool  touchState = false;
uint32_t touchSince = 0;

bool readTouch(uint32_t now) {
  float v = touchRead(PIN_TOUCH);
  float d = (v - touchBase) / touchBase;
  bool was = touchState;
  touchState = was ? d > TOUCH_OFF : d > TOUCH_ON;
  if (touchState && !was) touchSince = now;
  if (touchState && now - touchSince > 20000UL) {     // kẹt: lấy lại mốc
    touchBase = v; touchState = false;
  }
  if (!touchState) touchBase += (v - touchBase) * (v < touchBase ? 0.05f : 0.002f);
  if (TOUCH_DEBUG) {
    static uint32_t p = 0;
    if (now - p > 200) { p = now; Serial.printf("touch %.0f  nen %.0f  %.1f%%\n", v, touchBase, d * 100); }
  }
  return touchState;
}

void handleTouch(uint32_t now) {
  static TouchGesture tg;
  static bool holding = false;
  static int dir = 1;
  static uint32_t stepAt = 0;
  Gesture g = tg.update(readTouch(now), now);
  Lock l;
  switch (g) {
    case G_SINGLE: ctl.toggleLight(now); break;
    case G_DOUBLE: ctl.toggleMusic(now); break;
    case G_HOLD_START:
      ctl.setLight(true, now);
      dir = ctl.brightness >= 99 ? -1 : (ctl.brightness <= 2 ? 1 : -dir);
      holding = true; stepAt = now;
      break;
    case G_HOLD_END: holding = false; gSave = true; break;
    default: break;
  }
  if (holding && now - stepAt >= 40) {
    stepAt = now;
    ctl.setBrightness(ctl.brightness + dir);
  }
}

void updateLight() {
  static float level = 0;           // % đang sáng
  float target; bool slow;
  { Lock l; target = ctl.lightTarget(); slow = ctl.slowFade(); }
  // vòng lặp 10ms: sáng dần chậm ~20 giây khi dỗ bé, ~1 giây khi bật tay; tắt luôn êm
  float step = slow ? cfg::SOOTHE_LIGHT / 2000.0f : 0.5f;
  if (target < level && !slow) step = level / 60.0f + 0.02f;
  if (level < target) level = fminf(target, level + step);
  else level = fmaxf(target, level - step);
  float x = level / 100.0f;
  uint32_t duty = level <= 0 ? 0 : (uint32_t)(powf(x, 2.2f) * LED_MAX_DUTY * 4095.0f + 1.0f);
  static uint32_t last = 0xFFFFFFFF;
  if (duty != last) { ledcWrite(PIN_LED, duty); last = duty; }
}

void readSensor(uint32_t now) {
  static uint32_t at = 0;
  static bool began = false;
  static bool first = true;
  if (!first && now - at < 10000UL) return;
  first = false;
  at = now;
  if (!began) began = sht31.begin(0x44);
  float t = NAN, h = NAN;
  bool ok = began && sht31.readBoth(&t, &h) && !isnan(t) && !isnan(h);
  Lock l;
  if (ok) { gTemp = t; gHum = h; ctl.onTemp(t, now); }
  else    { gTemp = gHum = NAN; began = false; ctl.onSensorFail(); }
}

void saveSettings(uint32_t now) {
  static uint32_t due = 0;
  static bool waiting = false;
  float b; int v, t, s;
  {
    Lock l;
    if (gSave) { gSave = false; waiting = true; due = now; }
    b = ctl.brightness; v = gVolume; t = gTrack; s = gSens;
  }
  if (waiting && now - due >= 3000) {   // gộp nhiều lần đổi thành một lần ghi flash
    waiting = false;
    prefs.putFloat("bright", b); prefs.putInt("vol", v); prefs.putInt("track", t); prefs.putInt("sens", s);
  }
}

void setup() {
  ledcAttach(PIN_LED, 5000, 12);
  ledcWrite(PIN_LED, 0);
  pinMode(PIN_AMP_SD, OUTPUT);
  digitalWrite(PIN_AMP_SD, LOW);
  Serial.begin(115200);

  mtx = xSemaphoreCreateMutex();
  prefs.begin("bebo", false);
  ctl.setBrightness(prefs.getFloat("bright", 10));
  gVolume = prefs.getInt("vol", 40);
  gTrack = prefs.getInt("track", 1);
  gSens = prefs.getInt("sens", 50);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setTimeOut(50);

  i2s.setPins(PIN_I2S_BCLK, PIN_I2S_LRC, PIN_I2S_DIN);
  if (i2s.begin(I2S_MODE_STD, (uint32_t)SoundGen::RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO))
    xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 3, nullptr, 1);
  else Serial.println("Loi I2S");

  micI2s.setPins(PIN_MIC_SCK, PIN_MIC_WS, -1, PIN_MIC_SD);
  if (micI2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT))
    xTaskCreatePinnedToCore(micTask, "mic", 6144, nullptr, 2, nullptr, 1);
  else { Serial.println("Loi mic"); ctl.onMic(false); }

  delay(300);                       // hiệu chuẩn chạm: không đặt tay lên hột lúc cấp điện
  for (int i = 0; i < 50; i++) { touchBase += touchRead(PIN_TOUCH) / 50.0f; delay(10); }
  if (touchBase < 1) touchBase = 1;

  netBeat = millis();
  xTaskCreatePinnedToCore(netTask, "net", 10240, nullptr, 1, nullptr, 0);
  enableLoopWDT();
}

void loop() {
  uint32_t now = millis();
  handleTouch(now);
  static ListenGate gate;
  if (micHeard) { micHeard = false; gate.heard(now); }
  {
    Lock l;
    ctl.tick(now);
    bool mute = gate.update(ctl.musicOn(), ampIdle, now);
    audioTrack = gTrack;
    audioGain = (ctl.musicOn() && !mute) ? VOL_MAX * gVolume / 100.0f : 0;
  }
  listenNow = gate.listening();
  updateLight();
  readSensor(now);
  saveSettings(now);
  uint32_t beat = netBeat;
  if ((int32_t)(now - beat) > 300000) ESP.restart();   // task mạng treo quá 5 phút
  delay(10);
}
