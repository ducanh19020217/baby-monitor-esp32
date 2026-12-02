// Đèn ngủ bé bơ - ESP32-S3-DevKitC N8R2, đã biên dịch với arduino-esp32 core 4.0.0
// Arduino IDE: Board "ESP32S3 Dev Module", USB CDC On Boot: Enabled, Flash Size: 8MB,
//              Partition Scheme: "Custom" (dùng partitions.csv cạnh file này)
// Lần đầu phải nạp qua USB vì đổi cách chia bộ nhớ.
// Thư viện: Blynk, Adafruit SHT31 Library
#include "secrets.h"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <WebServer.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <Wire.h>
#include <ESP_I2S.h>
#include "Adafruit_SHT31.h"
#include "control.h"
#include "audio.h"
#include "cry.h"
#include "display.h"
#include "clip.h"
#include "web_page.h"

static_assert(sizeof(LAN_KEY) > 12, "LAN_KEY phai tu 12 ky tu");

// ---- Chân (xem docs/Bang_Noi_Day.md) ----
const int PIN_TOUCH = 1;
const int PIN_I2S_BCLK = 4, PIN_I2S_LRC = 5, PIN_I2S_DIN = 6, PIN_AMP_SD = 7;
const int PIN_SDA = 8, PIN_SCL = 9;
const int PIN_LED = 10;
const int PIN_BTN = 2;                                          // nút phụ, nối xuống 3V3
const int PIN_TM_CLK = 14, PIN_TM_DIO = 3;                      // TM1637 (không dùng 43/44: DevKitC nối chip USB)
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
int    gTrack = 1;                  // bài khi bé khóc (1-5; 4, 5 là nhạc tải lên)
int    gTrackM = 1;                 // bài khi bật tay
int    gVolume = 40;                // 0-100% của VOL_MAX
int    gSens = 50;                  // độ nhạy mic 1-100
bool   gAlways = false;             // luôn hiện số
int    gOff10 = 0;                  // bù nhiệt độ, đơn vị 0,1 độ (-50..50)
bool   gSave = false;               // cần lưu cài đặt

volatile float    audioGain = 0;    // loop() ghi, audioTask đọc
volatile int      audioTrack = 1;
volatile bool     fsBusy = false;   // đang ghi/xóa nhạc: audioTask phải đóng file
volatile bool     fsReleased = true;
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
struct FsSource {
  File f;
  bool rewind() { return f && f.seek(adpcm::HEADER); }
  int read(uint8_t* b, int n) { return f.read(b, n); }
};
String slotPath(int slot) { return String("/t") + slot + ".bba"; }

// Mở bài tải lên; false nếu không có hoặc hỏng
bool openClip(FsSource& src, ClipPlayer<FsSource>& clip, int slot) {
  clip.stop();
  if (src.f) src.f.close();
  if (!LittleFS.exists(slotPath(slot))) return false;
  src.f = LittleFS.open(slotPath(slot), "r");
  uint8_t h[adpcm::HEADER];
  if (!src.f || src.f.read(h, sizeof(h)) != sizeof(h)) return false;
  uint32_t n = adpcm::samples(h, src.f.size());
  return n && clip.start(&src, n, SoundGen::RATE);
}

void audioTask(void*) {
  static int16_t buf[256 * 2];
  static SoundGen gen;
  static FsSource src;
  static ClipPlayer<FsSource> clip;
  int opened = 0;                   // bài 4/5 đang mở, 0 = không
  float g = 0;
  bool amp = false;
  for (;;) {
    float target = audioGain;
    if (fsBusy) target = 0;
    if (opened && (fsBusy || (target <= 0 && g < 0.0005f))) { clip.stop(); src.f.close(); opened = 0; }
    fsReleased = opened == 0;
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
    if (track != opened && opened) { clip.stop(); src.f.close(); opened = 0; }
    if (track >= 4 && !opened && !fsBusy) {
      fsReleased = false;
      if (openClip(src, clip, track)) opened = track;
      else if (src.f) src.f.close();
    }
    if (track >= 4 && !(opened && clip.ok())) track = 1;   // không có bài: dùng white noise
    for (int i = 0; i < 256; i++) {
      g += (target - g) * (target < g ? 0.0001f : 0.00003f);   // to dần ~4 giây, nhỏ dần ~2 giây
      int16_t s = (int16_t)((track >= 4 ? clip.next() : gen.next(track)) * g * 32767.0f);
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
  Blynk.syncVirtual(V4, V5, V9, V10, V11, V13, V14, V15, V16, V17, V18);
  blynkDirty = true;
}
BLYNK_WRITE(V0) {
  bool on = param.asInt() == 1;
  Lock l;
  if (on) ctl.startSoothe(millis()); else ctl.stopSoothe(millis());
}
BLYNK_WRITE(V4) { Lock l; ctl.autoEnabled = param.asInt() == 1; }
BLYNK_WRITE(V5) { int t = param.asInt(); if (t >= 1 && t <= 5) { Lock l; gTrack = t; gSave = true; } }
BLYNK_WRITE(V17) { int t = param.asInt(); if (t >= 1 && t <= 5) { Lock l; gTrackM = t; gSave = true; } }
BLYNK_WRITE(V18) { int m = param.asInt(); if (m >= 5 && m <= 240) { Lock l; ctl.manualOnMs = m * cfg::MIN_MS; gSave = true; } }
BLYNK_WRITE(V19) { float o = param.asFloat(); if (o >= -TEMP_OFFSET_MAX && o <= TEMP_OFFSET_MAX) { Lock l; gOff10 = (int)roundf(o * 10); gSave = true; } }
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

BLYNK_WRITE(V14) { bool on = param.asInt() == 1; Lock l; gAlways = on; gSave = true; }
BLYNK_WRITE(V15) { float h = param.asFloat(); if (h >= 50 && h <= 100) { Lock l; ctl.humHigh = h; } }
BLYNK_WRITE(V16) { float h = param.asFloat(); if (h >= 5 && h < 50) { Lock l; ctl.humLow = h; } }
BLYNK_WRITE(V13) { int s = param.asInt(); if (s >= 1 && s <= 100) { Lock l; gSens = s; gSave = true; } }

void blynkPush() {
  static bool s0, s7, s12;
  static int s8 = -1;
  static float sentT = NAN;
  static uint32_t sentAt = 0;
  static uint8_t pending = 0;       // cảnh báo chờ gửi, không mất khi rớt mạng

  bool a, b, c; int br; float t, h;
  int cur[5];                       // cài đặt đổi trên web: báo lại app
  static int sent[5] = {-1, -1, -1, -1, 0};
  {
    Lock l;
    a = ctl.soothing(); b = ctl.lightOn(); c = ctl.musicOn();
    br = (int)(ctl.brightness + 0.5f); t = gTemp; h = gHum;
    cur[0] = gTrack; cur[1] = gVolume; cur[2] = gTrackM; cur[3] = ctl.manualOnMs / cfg::MIN_MS; cur[4] = gOff10;
    pending |= ctl.takeEvents();
  }
  if (sent[0] < 0) memcpy(sent, cur, sizeof(cur));
  if (!Blynk.connected()) return;

  static const int PIN[5] = {V5, V9, V17, V18, V19};
  for (int k = 0; k < 5; k++)
    if (cur[k] != sent[k]) {
      if (k == 4) Blynk.virtualWrite(PIN[k], cur[k] / 10.0f); else Blynk.virtualWrite(PIN[k], cur[k]);
      sent[k] = cur[k];
    }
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
    else if ((pending & (EV_TEMP | EV_HUM)) && isnan(t)) pending &= ~(EV_TEMP | EV_HUM);  // cảm biến lỗi, không có số để báo
    else if (pending & EV_TEMP)   {
      Blynk.logEvent("canh_bao_nhiet_do", String("Nhiệt độ phòng bé ") + String(t, 1) + "°C, độ ẩm " + String(h, 0) + "%");
      pending &= ~EV_TEMP;
    }
    else if (pending & EV_HUM)    {
      Blynk.logEvent("canh_bao_nhiet_do", String("Độ ẩm phòng bé ") + String(h, 0) + "%, nhiệt độ " + String(t, 1) + "°C");
      pending &= ~EV_HUM;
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

const size_t FS_RESERVE = 24 * 1024;
size_t clipSize(int slot) {
  if (fsBusy || !LittleFS.exists(slotPath(slot))) return 0;
  File f = LittleFS.open(slotPath(slot), "r");
  return f ? f.size() : 0;
}
size_t fsRoom() {
  size_t used = LittleFS.usedBytes() + FS_RESERVE, all = LittleFS.totalBytes();
  return used < all ? all - used : 0;
}
// Yêu cầu audioTask đóng file rồi mới được ghi/xóa
bool fsAcquire() {
  fsBusy = true;
  for (int k = 0; k < 100; k++) {
    vTaskDelay(pdMS_TO_TICKS(20));
    if (fsReleased) return true;
  }
  fsBusy = false;
  return false;
}

// Nhận file vào /up.tmp, kiểm tra xong mới thay bài cũ
const char* UP_TMP = "/up.tmp";
File upFile;
int upSlot = 0;
size_t upBytes = 0, upRoom = 0;
bool upOk = false;
const char* upErr = "";
void upFail(const char* e) {
  if (upFile) upFile.close();
  LittleFS.remove(UP_TMP);
  upOk = false; upErr = e; upSlot = 0;
  fsBusy = false;
}
void onUpload() {
  HTTPUpload& u = web.upload();
  if (u.status == UPLOAD_FILE_START) {
    upOk = false; upErr = "Tải lên lỗi"; upBytes = 0;
    upSlot = web.arg("slot").toInt();
    if (web.arg("key") != LAN_KEY || upSlot < 4 || upSlot > 5) { upSlot = 0; upErr = "Sai khóa hoặc sai bài"; return; }
    LittleFS.remove(UP_TMP);
    upRoom = fsRoom();
    if (!fsAcquire()) { upSlot = 0; upErr = "Đèn đang bận, thử lại"; return; }
    upFile = LittleFS.open(UP_TMP, "w");
    if (!upFile) upFail("Không ghi được bộ nhớ");
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (!upSlot) return;
    upBytes += u.currentSize;
    if (upBytes > upRoom) upFail("Hết chỗ, hãy xóa bài cũ");
    else if (upFile.write(u.buf, u.currentSize) != u.currentSize) upFail("Không ghi được bộ nhớ");
    netBeat = millis();
  } else if (u.status == UPLOAD_FILE_END) {
    if (!upSlot) return;
    upFile.close();
    uint8_t h[adpcm::HEADER] = {0};
    size_t size = 0, got = 0;
    { File f = LittleFS.open(UP_TMP, "r"); if (f) { size = f.size(); got = f.read(h, sizeof(h)); } }
    if (got != sizeof(h) || !adpcm::samples(h, size)) { upFail("File không hợp lệ"); return; }
    LittleFS.remove(slotPath(upSlot));
    if (!LittleFS.rename(UP_TMP, slotPath(upSlot))) { upFail("Không lưu được"); return; }
    upOk = true; upSlot = 0;
    fsBusy = false;
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    if (upSlot) upFail("Tải lên bị ngắt");
  }
}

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
  web.on("/status", []() {
    if (!webAuth()) return;
    char buf[420];
    size_t s4 = clipSize(4), s5 = clipSize(5), room = fsRoom();
    Lock l;
    char temp[48];
    if (isnan(gTemp)) snprintf(temp, sizeof(temp), "\"t\":null,\"h\":null");
    else snprintf(temp, sizeof(temp), "\"t\":%.1f,\"h\":%.0f", gTemp, gHum);
    snprintf(buf, sizeof(buf),
             "{%s,\"mic\":%.0f,\"light\":%d,\"music\":%d,\"soothe\":%d,\"track\":%d,\"trackm\":%d,"
             "\"vol\":%d,\"timer\":%lu,\"off\":%d,\"free\":%u,\"s4\":%u,\"s5\":%u}",
             temp, (float)micSpl, ctl.lightOn(), ctl.musicOn(), ctl.soothing(), gTrack, gTrackM, gVolume,
             (unsigned long)(ctl.manualOnMs / cfg::MIN_MS), gOff10, (unsigned)room, (unsigned)s4, (unsigned)s5);
    web.send(200, "application/json", buf);
  });
  web.on("/set", []() {
    if (!webAuth()) return;
    {
      Lock l;
      int t = web.arg("track").toInt(), m = web.arg("trackm").toInt(), v = web.arg("vol").toInt(), k = web.arg("timer").toInt();
      if (t >= 1 && t <= 5) gTrack = t;
      if (m >= 1 && m <= 5) gTrackM = m;
      if (v >= 1 && v <= 100) gVolume = v;
      if (k >= 5 && k <= 240) ctl.manualOnMs = k * cfg::MIN_MS;
      if (web.hasArg("off") && web.arg("off").length()) {
        int o = web.arg("off").toInt();          // đơn vị 0,1 độ
        if (o >= -50 && o <= 50) gOff10 = o;
      }
      gSave = true;
    }
    webOk("OK");
  });
  web.on("/del", []() {
    if (!webAuth()) return;
    int s = web.arg("slot").toInt();
    if (s < 4 || s > 5) { web.send(400, "text/plain; charset=utf-8", "Sai bài"); return; }
    bool ok = fsAcquire() && LittleFS.remove(slotPath(s));
    fsBusy = false;
    if (ok) webOk("OK"); else web.send(500, "text/plain; charset=utf-8", "Không xóa được");
  });
  web.on("/upload", HTTP_POST, []() {
    if (!webAuth()) return;
    if (upOk) webOk("OK"); else web.send(400, "text/plain; charset=utf-8", upErr);
  }, onUpload);
  web.on("/", []() {
    if (!webAuth()) return;
    web.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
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

DisplayLogic disp;

// Dùng chung cho chỗ chạm trên đế và nút phụ; gọi khi đã giữ Lock. Giữ nút phụ chỉ để xem số.
void onGesture(Gesture g, uint32_t now) {
  if (g == G_NONE) return;
  disp.show(now);
  if (g == G_SINGLE) ctl.toggleLight(now);
  else if (g == G_DOUBLE) ctl.toggleMusic(now);
}

void handleInput(uint32_t now) {
  static TouchGesture tg, bg;
  static bool holding = false;
  static int dir = 1;
  static uint32_t stepAt = 0;
  Gesture g = tg.update(readTouch(now), now);
  Gesture b = bg.update(digitalRead(PIN_BTN) == HIGH, now);
  Lock l;
  onGesture(g, now);
  onGesture(b, now);
  if (g == G_HOLD_START) {
    ctl.setLight(true, now);
    dir = ctl.brightness >= 99 ? -1 : (ctl.brightness <= 2 ? 1 : -dir);
    holding = true; stepAt = now;
  } else if (g == G_HOLD_END) { holding = false; gSave = true; }
  if (holding && now - stepAt >= 40) {
    stepAt = now;
    ctl.setBrightness(ctl.brightness + dir);
  }
}

// ---- Màn hình số TM1637 ----
void tmByte(uint8_t v) {
  for (int k = 0; k < 8; k++, v >>= 1) {
    digitalWrite(PIN_TM_CLK, LOW); delayMicroseconds(5);
    digitalWrite(PIN_TM_DIO, v & 1); delayMicroseconds(5);
    digitalWrite(PIN_TM_CLK, HIGH); delayMicroseconds(5);
  }
  digitalWrite(PIN_TM_CLK, LOW);
  pinMode(PIN_TM_DIO, INPUT_PULLUP); delayMicroseconds(5);   // nhường đường cho chip trả ACK
  digitalWrite(PIN_TM_CLK, HIGH); delayMicroseconds(5);
  digitalWrite(PIN_TM_CLK, LOW); delayMicroseconds(5);
  digitalWrite(PIN_TM_DIO, LOW);
  pinMode(PIN_TM_DIO, OUTPUT);
}
void tmStart() {
  digitalWrite(PIN_TM_DIO, HIGH); digitalWrite(PIN_TM_CLK, HIGH); delayMicroseconds(5);
  digitalWrite(PIN_TM_DIO, LOW); delayMicroseconds(5);
}
void tmStop() {
  digitalWrite(PIN_TM_CLK, LOW); digitalWrite(PIN_TM_DIO, LOW); delayMicroseconds(5);
  digitalWrite(PIN_TM_CLK, HIGH); delayMicroseconds(5);
  digitalWrite(PIN_TM_DIO, HIGH); delayMicroseconds(5);
}
void updateDisplay(uint32_t now) {
  static uint8_t last[4] = {1, 1, 1, 1};
  static int lastB = 99;
  static uint32_t sentAt = 0;
  uint8_t seg[4];
  float t, h;
  { Lock l; t = gTemp; h = gHum; disp.always = gAlways; }
  int b = disp.render(now, t, h, seg);
  // gửi khi đổi; gửi lại mỗi 5 giây phòng khi dây bị nhiễu
  if (b == lastB && memcmp(seg, last, 4) == 0 && now - sentAt < 5000) return;
  lastB = b; memcpy(last, seg, 4); sentAt = now;
  tmStart(); tmByte(0x40); tmStop();
  tmStart(); tmByte(0xC0); for (int k = 0; k < 4; k++) tmByte(seg[k]); tmStop();
  tmStart(); tmByte(b < 0 ? 0x80 : (uint8_t)(0x88 | b)); tmStop();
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
  if (ok) { applyTempOffset(gOff10 / 10.0f, t, h); gTemp = t; gHum = h; ctl.onTemp(t, now); ctl.onHum(h, now); }
  else    { gTemp = gHum = NAN; began = false; ctl.onSensorFail(); }
}

void saveSettings(uint32_t now) {
  static uint32_t due = 0;
  static bool waiting = false;
  float b; int v, t, s, tm, mn, of; bool a;
  {
    Lock l;
    if (gSave) { gSave = false; waiting = true; due = now; }
    b = ctl.brightness; v = gVolume; t = gTrack; s = gSens; a = gAlways; tm = gTrackM; mn = ctl.manualOnMs / cfg::MIN_MS; of = gOff10;
  }
  if (waiting && now - due >= 3000) {   // gộp nhiều lần đổi thành một lần ghi flash
    waiting = false;
    prefs.putFloat("bright", b); prefs.putInt("vol", v); prefs.putInt("track", t); prefs.putInt("sens", s); prefs.putBool("always", a); prefs.putInt("trackm", tm); prefs.putInt("timer", mn); prefs.putInt("off10", of);
  }
}

void setup() {
  ledcAttach(PIN_LED, 500, 12);       // 500 Hz: module MOSFET có opto không kịp ở 5 kHz
  ledcWrite(PIN_LED, 0);
  pinMode(PIN_BTN, INPUT_PULLDOWN);
  pinMode(PIN_TM_CLK, OUTPUT);
  pinMode(PIN_TM_DIO, OUTPUT);
  pinMode(PIN_AMP_SD, OUTPUT);
  digitalWrite(PIN_AMP_SD, LOW);
  Serial.begin(115200);

  mtx = xSemaphoreCreateMutex();
  prefs.begin("bebo", false);
  ctl.setBrightness(prefs.getFloat("bright", 30));
  gVolume = prefs.getInt("vol", 40);
  gTrack = prefs.getInt("track", 1);
  gSens = prefs.getInt("sens", 50);
  gAlways = prefs.getBool("always", false);
  gTrackM = prefs.getInt("trackm", 1);
  gOff10 = prefs.getInt("off10", 0);
  if (gOff10 < -50 || gOff10 > 50) gOff10 = 0;
  ctl.manualOnMs = prefs.getInt("timer", 60) * cfg::MIN_MS;

  if (!LittleFS.begin(true)) Serial.println("Loi bo nho nhac");   // lần đầu tự định dạng
  LittleFS.remove("/up.tmp");

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setTimeOut(50);

  i2s.setPins(PIN_I2S_BCLK, PIN_I2S_LRC, PIN_I2S_DIN);
  if (i2s.begin(I2S_MODE_STD, (uint32_t)SoundGen::RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO))
    xTaskCreatePinnedToCore(audioTask, "audio", 6144, nullptr, 3, nullptr, 1);
  else Serial.println("Loi I2S");

  micI2s.setPins(PIN_MIC_SCK, PIN_MIC_WS, -1, PIN_MIC_SD);
  if (micI2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT))
    xTaskCreatePinnedToCore(micTask, "mic", 6144, nullptr, 2, nullptr, 1);
  else { Serial.println("Loi mic"); ctl.onMic(false); }

  delay(300);                       // hiệu chuẩn chạm: không đặt tay lên dấu chạm trên đế lúc cấp điện
  for (int i = 0; i < 50; i++) { touchBase += touchRead(PIN_TOUCH) / 50.0f; delay(10); }
  if (touchBase < 1) touchBase = 1;

  netBeat = millis();
  xTaskCreatePinnedToCore(netTask, "net", 10240, nullptr, 1, nullptr, 0);
  enableLoopWDT();
}

void loop() {
  uint32_t now = millis();
  handleInput(now);
  updateDisplay(now);
  static ListenGate gate;
  if (micHeard) { micHeard = false; gate.heard(now); }
  {
    Lock l;
    ctl.tick(now);
    bool mute = gate.update(ctl.musicOn(), ampIdle, now);
    audioTrack = ctl.sootheMusic() ? gTrack : gTrackM;
    audioGain = (ctl.musicOn() && !mute) ? VOL_MAX * gVolume / 100.0f * ctl.musicFade(now) : 0;
  }
  listenNow = gate.listening();
  updateLight();
  readSensor(now);
  saveSettings(now);
  uint32_t beat = netBeat;
  if ((int32_t)(now - beat) > 300000) ESP.restart();   // task mạng treo quá 5 phút
  delay(10);
}
