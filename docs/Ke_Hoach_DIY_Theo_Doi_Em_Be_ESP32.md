# DỰ ÁN DIY: HỆ THỐNG THEO DÕI & DỖ EM BÉ THÔNG MINH (ESP32 + CAMERA TAPO TC70)

> **Bản cũ (12V, DFPlayer, MOSFET AOD4184).** Thiết kế hiện tại dùng ESP32-S3, nguồn 5V, MAX98357A. Linh kiện, sơ đồ chân và code trong tài liệu này **không còn khớp** với firmware; xem [Bang_Noi_Day.md](Bang_Noi_Day.md).

Tài liệu tổng hợp toàn bộ kiến trúc hệ thống, danh sách mua sắm vật tư (BOM), sơ đồ đấu dây chi tiết, cấu hình ứng dụng (Blynk IoT, Tapo, MacroDroid), mã nguồn Arduino IDE và kế hoạch triển khai.

---

## 1. TỔNG QUAN Ý TƯỞNG & NGUYÊN LÝ HOẠT ĐỘNG

Hệ thống kết hợp khả năng nhận diện tiếng khóc bằng AI của **Camera WiFi TP-Link Tapo TC70** với vi điều khiển **ESP32** nhằm tạo ra một thiết bị hỗ trợ dỗ bé tự động, an toàn điện tuyệt đối (chỉ sử dụng nguồn điện một chiều **12V/5V DC**, hoàn toàn không có điện lưới 220V trong hộp mạch).

### Luồng hoạt động tự động
1. **Phát hiện tiếng khóc**: Camera **Tapo TC70** phát hiện tiếng em bé khóc và gửi thông báo đẩy qua WiFi.
2. **Cầu nối kích hoạt**: **Điện thoại Samsung cũ** (cài MacroDroid) nhận thông báo từ app Tapo và lập tức gọi **Blynk Webhook API** để kích hoạt chân ảo trên ESP32.
3. **Phản ứng êm dịu tại phòng bé**:
   * **Ánh sáng**: ESP32 xuất xung PWM qua **MOSFET AOD4184** điều khiển **dải LED 12V vàng ấm** sáng dần từ `0% -> 30%` (*Fade-in*) giúp bé không bị giật mình hay chói mắt.
   * **Âm thanh**: ESP32 ra lệnh cho module **DFPlayer Mini** phát nhạc ru / tiếng ồn trắng (*White Noise*) qua loa 3W với âm lượng dịu nhẹ trong **10 phút**, sau đó tự động tắt đèn và nhạc.
4. **Giám sát & Điều khiển thủ công từ xa (iPhone 13 mini & Samsung chính)**:
   * Cảm biến **SHT30** gửi dữ liệu **Nhiệt độ (°C)** và **Độ ẩm (%)** lên ứng dụng **Blynk IoT** theo thời gian thực, tự động gửi cảnh báo về điện thoại nếu phòng quá nóng (`> 28°C`) hoặc quá lạnh (`< 23°C`).
   * Bố/mẹ có thể **bật/tắt thủ công** đèn & nhạc ru bất cứ lúc nào, chuyển bài nhạc ru, hoặc khóa/mở chế độ tự động từ Camera trực tiếp trên app Blynk.

### Sơ đồ kiến trúc tổng thể

```text
[ Cảm biến SHT30 ] ----(Nhiệt độ, Độ ẩm)----> [  ESP32   ] <---(Blynk Webhook)--- [ Samsung Cũ (MacroDroid) ]
                                              [ DevKitV1 ]                                   ^
                                                   |                                         | (Thông báo bé khóc)
                                     +-------------+-------------+                 [ Camera Tapo TC70 ]
                                     |             |             |
                                     v             v             v
                             [ MOSFET LED ] [ DFPlayer ]  [ App BLYNK IoT ]
                             (Sáng dần 30%) (Nhạc ru 10p) (iPhone 13 mini & Samsung)
```

---

## 2. DANH SÁCH VẬT TƯ & CHI PHÍ (BOM)

### A. Thiết bị sẵn có tại nhà (0đ)
* **01 Camera WiFi TP-Link Tapo TC70**: Lắp góc nhìn bao quát nôi/giường của bé.
* **01 Điện thoại Samsung cũ**: Đặt tại phòng khách hoặc bàn làm việc (cắm sạc định kỳ 2–3 ngày/lần, bật bảo vệ pin 80%) để chạy ngầm ứng dụng Tapo + MacroDroid.
* **iPhone 13 mini & Máy Samsung chính**: Cài đặt ứng dụng **Tapo** và **Blynk IoT** cho hai vợ chồng.

### B. Linh kiện điện tử cần đặt mua (Tổng chi phí: ~330.000đ – 360.000đ)

| STT | Tên linh kiện | Thông số kỹ thuật & Lưu ý chọn mua | SL | Giá tham khảo |
| :-: | :--- | :--- | :-: | --: |
| **1** | **ESP32 DevKit V1** | Bản 30 chân (chip nạp CP2102 hoặc CH340), tích hợp WiFi/Bluetooth | 01 | ~85.000đ |
| **2** | **Module MOSFET AOD4184** | Kích mở hoàn toàn ở mức logic `3.3V` của ESP32 (hỗ trợ xuất xung PWM làm đèn sáng dần). *Tránh dùng IRF520 vì cần 5V* | 01 | ~15.000đ |
| **3** | **LED dây dán 12V vàng ấm** | Nhiệt độ màu `3000K` (Warm White), bản 8mm hoặc 10mm | 1–2m | ~30.000đ |
| **4** | **Module DFPlayer Mini** | Mạch giải mã âm thanh MP3 + **01 điện trở 1kΩ** (nối chân RX chống rè) | 01 | ~30.000đ |
| **5** | **Thẻ nhớ MicroSD** | Dung lượng 2GB – 8GB (định dạng FAT32) để lưu file nhạc ru MP3 | 01 | ~25.000đ |
| **6** | **Loa mini 3W 4Ohm** | Chọn loại có sẵn hộp nhựa cộng hưởng nhỏ cho âm thanh ấm áp | 01 | ~25.000đ |
| **7** | **Cảm biến nhiệt ẩm SHT30** | Dạng module giao tiếp I2C (đo chính xác, ổn định hơn DHT11/DHT22) | 01 | ~45.000đ |
| **8** | **Nguồn Adapter 12V - 2A** | Kèm **01 giắc nguồn DC cái (5.5x2.1mm)** để cấp nguồn chung | 01 | ~45.000đ |
| **9** | **Mạch hạ áp LM2596 (hoặc Mini360)** | Hạ áp từ `12V` xuống `5.0V` cấp cho ESP32 và DFPlayer. *Ưu tiên LM2596 để chịu dòng đỉnh của loa tốt hơn* + **01 tụ hóa 470µF–1000µF (16V)** lọc nguồn 5V | 01 | ~20.000đ |
| **10** | **Phụ kiện lắp ráp** | Testboard 400 lỗ (hoặc mạch đục lỗ hàn), dây cắm Dupont (Đực-Cái, Cái-Cái), hộp nhựa kỹ thuật (~110x80x40mm) | 01 bộ | ~45.000đ |

---

## 3. SƠ ĐỒ ĐẤU DÂY CHI TIẾT (PINOUT)

> **CẢNH BÁO AN TOÀN NGUỒN ĐIỆN:** Trước khi kết nối mạch hạ áp **LM2596 / Mini360** vào chân `VIN (5V)` của ESP32, bắt buộc cấp nguồn 12V vào mạch hạ áp và dùng đồng hồ vạn năng vặn biến trở trên mạch cho đầu ra đạt đúng **`5.0V`**. Tuyệt đối không để điện áp vượt quá `5.2V` làm cháy chip ESP32.

### Bảng nối chân từng cụm linh kiện

#### 1. Hệ thống cấp nguồn (Chung mass GND toàn mạch)
* **Adapter 12V (+)**: Nối vào cực dương `IN+` của mạch hạ áp **LM2596 / Mini360** VÀ cực dương nguồn vào (`VIN+`) của **Module MOSFET AOD4184** (hoặc nối thẳng `+12V` của Dải LED nếu dùng loại module chỉ có chân `V- / OUT-`).
* **Adapter 12V (-)**: Nối vào cực âm `IN-` của mạch hạ áp VÀ chân `GND / VIN-` của **Module MOSFET AOD4184**.
* **Đầu ra hạ áp `OUT+` (5.0V)**: Nối qua **tụ hóa lọc nguồn 470µF–1000µF** (cực dương `+` tụ vào 5V, cực âm `-` vào GND), sau đó cấp vào chân `VIN` (hoặc `5V`) của **ESP32** và chân `VCC` của **DFPlayer Mini**.
* **Đầu ra hạ áp `OUT-` (GND)**: Nối vào chân `GND` của **ESP32** và toàn bộ chân `GND` của các cảm biến/module.

#### 2. Cụm điều khiển LED 12V (Module MOSFET AOD4184)
* `PWM / TRIG` (trên MOSFET) → **GPIO 25** (ESP32)
* `GND` (trên MOSFET) → **GND** (ESP32)
* `V+ / LOAD+` (đầu ra MOSFET) → Chân `+12V` của **Dải LED**
* `V- / LOAD-` (đầu ra MOSFET) → Chân `-` của **Dải LED**

#### 3. Cụm phát nhạc ru (DFPlayer Mini + Loa 3W)
* `VCC` → **5V** (từ mạch hạ áp)
* `GND` → **GND**
* `RX` → Nối nối tiếp qua **điện trở 1kΩ** vào **GPIO 17 (TX2)** của ESP32
* `TX` → **GPIO 16 (RX2)** của ESP32
* `SPK_1` & `SPK_2` → Nối thẳng vào 2 cực của **Loa 3W 4Ohm**

#### 4. Cụm cảm biến nhiệt độ & độ ẩm (SHT30 - Giao tiếp I2C)
* `VIN / VCC` → **3.3V** (ESP32)
* `GND` → **GND** (ESP32)
* `SDA` → **GPIO 21** (ESP32)
* `SCL` → **GPIO 22** (ESP32)

---

## 4. CẤU HÌNH PHẦN MỀM & ỨNG DỤNG

### Bước 1: Chuẩn bị thẻ nhớ MicroSD cho DFPlayer Mini
1. Định dạng thẻ nhớ ở chuẩn **FAT32**.
2. Tạo một thư mục gốc tên là `mp3`.
3. Chép các file nhạc ru / tiếng ồn trắng vào thư mục `mp3` và đặt tên theo quy tắc 4 chữ số:
   * `0001.mp3` (Ví dụ: Tiếng mưa rơi nhẹ)
   * `0002.mp3` (Ví dụ: Tiếng ồn trắng White Noise)
   * `0003.mp3` (Ví dụ: Nhạc ru không lời Piano)

### Bước 2: Cấu hình nền tảng Blynk IoT
1. Truy cập [blynk.cloud](https://blynk.cloud), đăng ký tài khoản miễn phí và tạo **New Template** tên `Baby Monitor ESP32` (Hardware: `ESP32`, Connection: `WiFi`).
2. Vào mục **Datastreams**, tạo các chân ảo (*Virtual Pins*) sau:
   * `V0` (Integer, Min `0`, Max `1`): Bật/Tắt dỗ bé thủ công & Hiển thị trạng thái đang dỗ (1 = Bật, 0 = Tắt)
   * `V1` (Double, Đơn vị `°C`): Hiển thị Nhiệt độ phòng
   * `V2` (Double, Đơn vị `%`): Hiển thị Độ ẩm phòng
   * `V4` (Integer, Min `0`, Max `1`): Khóa/Mở chế độ tự động từ Camera Tapo (1 = Cho phép tự động, 0 = Tạm khóa tự động)
   * `V5` (Integer, Min `1`, Max `3`): Chọn bài nhạc ru (`1`, `2` hoặc `3`)
   * `V6` (Integer, Min `0`, Max `1`): Chân nhận lệnh kích hoạt tự động từ Webhook MacroDroid
3. Vào mục **Events & Notifications** trong Template, bấm **+ Add New Event** và tạo sự kiện:
   * **Event Code**: `canh_bao_nhiet_do` (phải viết chính xác từng ký tự để khớp với code)
   * **Type**: Warning / Critical
   * Bật **Enable Push Notifications** cho Event này để nhận cảnh báo về điện thoại.
4. Tạo thiết bị mới từ Template vừa tạo để lấy 3 thông số: `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, và `BLYNK_AUTH_TOKEN`.
5. Cài app **Blynk IoT** trên **iPhone 13 mini** và **Samsung chính**, đăng nhập cùng tài khoản và kéo các Widget (*Gauge/Value Display* cho V1, V2; *Switch* cho V0, V4; *Segmented Switch* cho V5) ra màn hình chính.

### Bước 3: Cấu hình Camera Tapo TC70 & MacroDroid (Trên Samsung cũ)
1. **Trên app Tapo**: Vào **TC70 -> Cài đặt -> Phát hiện -> Phát hiện âm thanh -> Bật "Phát hiện tiếng trẻ em khóc"** (Độ nhạy: *Cao*). Chia sẻ quyền xem camera sang tài khoản Tapo trên chiếc Samsung cũ.
2. **Trên máy Samsung cũ**:
   * Tắt tối ưu hóa pin cho cả 2 ứng dụng **Tapo** và **MacroDroid**, đồng thời thêm cả 2 vào mục *"Ứng dụng không bao giờ ngủ"* (Never sleeping apps) trên Samsung OneUI và khóa trong màn hình Đa nhiệm.
   * Mở **MacroDroid -> Thêm Macro**:
     * **Kích hoạt (Trigger)**: *Thông báo đã nhận (Notification Received)* → Chọn ứng dụng **Tapo** → Chọn *Chứa văn bản* và nhập từ khóa `khóc` (hoặc `crying` nếu app để tiếng Anh).
     * **Hành động (Action)**: Chọn *Mở trang web / HTTP GET (Open Website / HTTP GET)* → Tích chọn *Chặn chuyển hướng / Chạy ngầm (HTTP GET without opening browser)* và dán đường link API của Blynk (kích hoạt chân `V6`):
       ```text
       https://blynk.cloud/external/api/update?token=DIEN_TOKEN_CUA_BAN_VAO_DAY&V6=1
       ```
       *(Lưu ý: Nếu dùng `blynk.cloud` bị lỗi trên MacroDroid, hãy đổi thành server khu vực của tài khoản bạn, ở Việt Nam thường là `sgp1.blynk.cloud`).*

---

## 5. MÃ NGUỒN ARDUINO IDE CHO ESP32

### Thư viện cần cài đặt trong Arduino IDE
Mở **Arduino IDE -> Sketch -> Include Library -> Manage Libraries**, tìm và cài đặt 3 thư viện sau:
1. `Blynk` (by Volodymyr Shymanskyy)
2. `DFRobotDFPlayerMini` (by DFRobot)
3. `Adafruit SHT31 Library` (by Adafruit)

*(Lưu ý: Trong **Boards Manager**, cài gói `esp32 by Espressif Systems` phiên bản **3.0.0 trở lên** để tương thích hàm `ledcAttach` trong code).*

### Code hoàn chỉnh (`BabyMonitor_ESP32.ino`)

```cpp
#define BLYNK_TEMPLATE_ID   "TMPL_DIEN_ID_CUA_BAN"
#define BLYNK_TEMPLATE_NAME "Baby Monitor ESP32"
#define BLYNK_AUTH_TOKEN    "DIEN_TOKEN_CUA_BAN"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include "Adafruit_SHT31.h"
#include "DFRobotDFPlayerMini.h"

// Cấu hình WiFi gia đình (Chỉ dùng băng tần 2.4GHz)
char ssid[] = "TEN_WIFI_NHA_BAN";
char pass[] = "MAT_KHAU_WIFI";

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
```

---

## 6. LỊCH TRÌNH TRIỂN KHAI CHI TIẾT (4 GIAI ĐOẠN)

* **Giai đoạn 1 — Đặt mua vật tư (Ngày 1)**:
  * Đặt mua trọn bộ 10 mục linh kiện điện tử tại cửa hàng linh kiện (Nshop, Linh kiện 3M, Minh Hà hoặc Shopee).
* **Giai đoạn 2 — Chuẩn bị môi trường phần mềm (Ngày 2–3, trong lúc chờ hàng — ~30 phút)**:
  * Cài đặt **Arduino IDE** trên máy tính, thêm gói board `esp32 by Espressif Systems` (bản `3.x`) và 3 thư viện cần thiết.
  * Tạo tài khoản **Blynk IoT**, tạo Template, Datastreams, Event `canh_bao_nhiet_do` và thiết kế giao diện trên điện thoại.
  * Chép 3 file nhạc ru MP3 vào thẻ nhớ MicroSD.
* **Giai đoạn 3 — Lắp ráp mạch thử nghiệm & Nạp code (Ngày 4 — ~1.5 tiếng)**:
  * Cấp nguồn 12V vào mạch hạ áp **LM2596 / Mini360**, chỉnh biến trở đầu ra về đúng **`5.0V`**.
  * Cắm linh kiện lên Testboard theo bảng Pinout Mục 3.
  * Nạp code vào ESP32 qua cáp USB, kiểm tra chỉ số SHT30, hiệu ứng sáng dần của LED và âm thanh loa trên app Blynk.
* **Giai đoạn 4 — Đóng hộp, tích hợp Tapo & Lắp đặt thực tế (Ngày 5 — ~45 phút)**:
  * Cố định mạch vào hộp nhựa kỹ thuật, khoét lỗ thoáng cho cảm biến **SHT30** (tránh đặt SHT30 sát mạch hạ áp để không bị sai số nhiệt).
  * Dán dải LED 12V vàng ấm dưới gầm nôi hoặc cạnh tủ (khuất tầm nhìn trực tiếp của mắt bé để ánh sáng hắt dịu nhẹ).
  * Cài đặt **MacroDroid** trên máy Samsung cũ và mở thử tiếng trẻ khóc trên YouTube đưa lại gần Camera Tapo TC70 để nghiệm thu toàn bộ hệ thống.
