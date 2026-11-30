#include "secrets.h"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include "Adafruit_SHT31.h"
#include "DFRobotDFPlayerMini.h"

char ssid[] = WIFI_SSID;
char pass[] = WIFI_PASS;

// Định nghĩa chân GPIO
#define LED_PIN         25  // Chân PWM điều khiển MOSFET LED 12V
#define DF_RX_PIN       16  // Nối với chân TX của DFPlayer Mini
#define DF_TX_PIN       17  // Nối qua trở 1k tới RX của DFPlayer Mini

// Cấu hình PWM cho LED (ESP32 Core v3.x)
const int ledFreq = 5000;
const int ledResolution = 8;     // Độ phân giải 0 - 255
const int maxLedBrightness = 76; // ~30% độ sáng tối đa (76/255) để dịu mắt bé

// Thời gian tự động tắt sau khi dỗ bé (10 phút = 600,000 ms)
const unsigned long SOOTHE_DURATION = 600000UL;

Adafruit_SHT31 sht31 = Adafruit_SHT31();
HardwareSerial mySoftwareSerial(2);
DFRobotDFPlayerMini myDFPlayer;
BlynkTimer timer;

// Biến trạng thái hệ thống
bool isSoothing = false;
bool autoModeEnabled = true;
bool tempAlertSent = false;
bool dfPlayerReady = false;
int currentTrack = 1;
int currentBrightness = 0;
unsigned long sootheStartTime = 0;

// Hàm bật chu trình dỗ bé (Đèn sáng dần + Phát nhạc)
void startSoothing() {
  if (isSoothing) {
    // Gia hạn thêm 10 phút nếu có lệnh kích hoạt lại
    sootheStartTime = millis();
    return;
  }
  isSoothing = true;
  sootheStartTime = millis();
  Blynk.virtualWrite(V0, 1);

  // Phát nhạc ru
  if (dfPlayerReady) {
    myDFPlayer.volume(16); // Âm lượng vừa phải (thang 0 - 30)
    myDFPlayer.loop(currentTrack);
  }
}

// Hàm tắt chu trình dỗ bé
void stopSoothing() {
  isSoothing = false;
  currentBrightness = 0;
  ledcWrite(LED_PIN, 0);
  if (dfPlayerReady) {
    myDFPlayer.stop();
  }
  Blynk.virtualWrite(V0, 0);
}

// Nút bật/tắt thủ công trên App Blynk (V0) - Luôn hoạt động kể cả khi tắt Auto
BLYNK_WRITE(V0) {
  int manualVal = param.asInt();
  if (manualVal == 1) {
    startSoothing();
  } else {
    stopSoothing();
  }
}

// Chân nhận lệnh kích hoạt tự động từ Webhook Tapo/MacroDroid (V6)
BLYNK_WRITE(V6) {
  if (param.asInt() == 1) {
    if (autoModeEnabled) {
      startSoothing();
    }
    Blynk.virtualWrite(V6, 0); // Reset cờ trigger về 0
  }
}

// Nút khóa/mở chế độ tự động từ Camera trên App Blynk (V4)
BLYNK_WRITE(V4) {
  autoModeEnabled = (param.asInt() == 1);
}

// Chọn bài nhạc ru trên App Blynk (V5)
BLYNK_WRITE(V5) {
  currentTrack = param.asInt();
  if (isSoothing && dfPlayerReady) {
    myDFPlayer.loop(currentTrack);
  }
}

// Đồng bộ trạng thái khi ESP32 kết nối lại WiFi
BLYNK_CONNECTED() {
  Blynk.syncVirtual(V4, V5);
  Blynk.virtualWrite(V0, isSoothing ? 1 : 0);
}

// Hàm đọc cảm biến Nhiệt độ & Độ ẩm định kỳ mỗi 3 giây
void readSensors() {
  float t = sht31.readTemperature();
  float h = sht31.readHumidity();

  if (!isnan(t) && !isnan(h)) {
    Blynk.virtualWrite(V1, round(t * 10) / 10.0);
    Blynk.virtualWrite(V2, round(h));

    // Cảnh báo nếu nhiệt độ phòng vượt ngưỡng an toàn (23°C - 28°C)
    if ((t < 23.0 || t > 28.0) && !tempAlertSent) {
      String msg = "Nhiệt độ phòng bé hiện là " + String(t, 1) + "°C, độ ẩm " + String(h, 0) + "%";
      Blynk.logEvent("canh_bao_nhiet_do", msg);
      tempAlertSent = true;
    } else if (t >= 23.5 && t <= 27.5) {
      tempAlertSent = false; // Reset cờ cảnh báo khi nhiệt độ ổn định lại
    }
  }
}

// Hiệu ứng đèn sáng dần (Fade-in) mượt mà
void handleLedFade() {
  if (isSoothing && currentBrightness < maxLedBrightness) {
    currentBrightness++;
    ledcWrite(LED_PIN, currentBrightness);
  }
}

// Kiểm tra và tự kết nối lại WiFi/Blynk không gây treo mạch
void checkConnection() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
  } else if (!Blynk.connected()) {
    Blynk.connect(1000);
  }
}

void setup() {
  Serial.begin(115200);

  // Khởi tạo chân LED PWM (Tương thích ESP32 Arduino Core 3.0+)
  ledcAttach(LED_PIN, ledFreq, ledResolution);
  ledcWrite(LED_PIN, 0);

  // Khởi tạo cảm biến SHT30
  Wire.begin(21, 22);
  sht31.begin(0x44);

  // Khởi tạo DFPlayer Mini
  mySoftwareSerial.begin(9600, SERIAL_8N1, DF_RX_PIN, DF_TX_PIN);
  if (myDFPlayer.begin(mySoftwareSerial, false)) { // false: bỏ qua ACK để tương thích tốt hơn với mạch clone
    dfPlayerReady = true;
    myDFPlayer.setTimeOut(500);
    myDFPlayer.volume(16);
    myDFPlayer.EQ(DFPLAYER_EQ_SOFT); // Chế độ âm thanh êm dịu
  }

  // Kết nối WiFi & Blynk (non-blocking)
  WiFi.begin(ssid, pass);
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect(3000);

  // Thiết lập bộ định thời
  timer.setInterval(3000L, readSensors);      // Đọc cảm biến mỗi 3 giây
  timer.setInterval(80L, handleLedFade);      // Tăng độ sáng LED mỗi 80ms (~6 giây đạt 30%)
  timer.setInterval(15000L, checkConnection); // Tự kết nối lại nếu rớt WiFi
}

void loop() {
  if (Blynk.connected()) {
    Blynk.run();
  }
  timer.run();

  // Tự động tắt đèn và nhạc sau 10 phút
  if (isSoothing && (millis() - sootheStartTime >= SOOTHE_DURATION)) {
    stopSoothing();
  }
}
