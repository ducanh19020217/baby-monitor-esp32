# Baby Monitor ESP32 + Tapo TC70 (DIY)

Hệ thống theo dõi nhiệt độ/độ ẩm phòng bé và hỗ trợ dỗ bé tự động bằng **ESP32**, **LED 12V vàng ấm** (sáng dần dịu mắt), **DFPlayer Mini** (nhạc ru / White Noise) kết hợp nhận diện tiếng khóc từ **Camera Tapo TC70** qua **MacroDroid** và điều khiển qua **Blynk IoT**.

## Cấu trúc thư mục

```text
baby-monitor-esp32/
├── firmware/
│   └── BabyMonitor_ESP32/
│       ├── BabyMonitor_ESP32.ino   # Mã nguồn chính cho Arduino IDE
│       └── secrets.example.h       # File mẫu chứa WiFi & Blynk Token
├── docs/
│   └── Ke_Hoach_DIY_Theo_Doi_Em_Be_ESP32.md  # Tài liệu hướng dẫn chi tiết (BOM, Pinout, App)
├── 3d_case/
│   └── baby_monitor_case.scad      # File mẫu thiết kế vỏ 3D (OpenSCAD)
├── .gitignore
└── README.md
```

## Bắt đầu nhanh trên máy cá nhân

1. **Cấu hình thông tin WiFi & Blynk:**
   * Copy file `firmware/BabyMonitor_ESP32/secrets.example.h` thành `firmware/BabyMonitor_ESP32/secrets.h`.
   * Điền `BLYNK_TEMPLATE_ID`, `BLYNK_AUTH_TOKEN`, tên WiFi (2.4GHz) và mật khẩu vào `secrets.h` *(file `secrets.h` đã được đưa vào `.gitignore` để không bị đẩy lên Git).*
2. **Nạp code bằng Arduino IDE:**
   * Cài board `esp32 by Espressif Systems` (phiên bản **3.0.0 trở lên**).
   * Cài 3 thư viện: `Blynk`, `DFRobotDFPlayerMini`, `Adafruit SHT31 Library`.
   * Mở `firmware/BabyMonitor_ESP32/BabyMonitor_ESP32.ino` và nạp vào ESP32 DevKit V1.
3. **Xem tài liệu chi tiết:**
   * Đọc file `docs/Ke_Hoach_DIY_Theo_Doi_Em_Be_ESP32.md` để xem danh sách linh kiện, sơ đồ đấu dây và cách cài đặt Blynk / Tapo / MacroDroid.
