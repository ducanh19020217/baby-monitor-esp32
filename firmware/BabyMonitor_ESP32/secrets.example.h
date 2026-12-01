#pragma once
// Copy thành secrets.h rồi điền thông tin thật (secrets.h không được đẩy lên Git)

// Lấy từ Blynk Console (blynk.cloud)
#define BLYNK_TEMPLATE_ID   "TMPL_DIEN_ID_CUA_BAN"
#define BLYNK_TEMPLATE_NAME "Baby Monitor ESP32"
#define BLYNK_AUTH_TOKEN    "DIEN_TOKEN_CUA_BAN"

// WiFi gia đình (chỉ băng tần 2.4GHz)
#define WIFI_SSID "TEN_WIFI_NHA_BAN"
#define WIFI_PASS "MAT_KHAU_WIFI"

// Khóa cho lệnh trong mạng nhà: http://<IP>/soothe?key=... (chữ và số, từ 12 ký tự)
#define LAN_KEY      "DoiKhoaNayDi123"
// Mật khẩu nạp code qua WiFi
#define OTA_PASSWORD "DoiMatKhauOTA123"
