# Đèn ngủ bé bơ: Baby Monitor ESP32-S3 (DIY)

Đèn ngủ hình bé bơ: theo dõi nhiệt độ/độ ẩm phòng bé và hỗ trợ dỗ bé bằng đèn vàng ấm và âm thanh, kích hoạt khi **mic trong đèn** nghe tiếng khóc (xử lý ngay trên chip). Camera Tapo + MacroDroid là tùy chọn. Điều khiển bằng chạm, trang web trong nhà và **Blynk IoT**.

Phần cứng: ESP32-S3-DevKitC N8R2, MAX98357A + loa 28mm, mic INMP441, SHT30, LED COB 5V + MOSFET, màn hình số TM1637, nút phụ, nguồn USB-C 5V.

## Cấu trúc thư mục

```text
baby-monitor-esp32/
├── firmware/
│   ├── BabyMonitor_ESP32/
│   │   ├── BabyMonitor_ESP32.ino   # Chương trình chính
│   │   ├── control.h               # Logic chạm, đèn, dỗ bé, cảnh báo
│   │   ├── audio.h                 # Tạo âm thanh
│   │   ├── cry.h                   # Nhận tiếng khóc
│   │   ├── display.h               # Nội dung màn hình số
│   │   ├── clip.h                  # Nhạc tải lên (nén ADPCM)
│   │   ├── web_page.h              # Trang điều khiển và tải nhạc
│   │   ├── partitions.csv          # Chia bộ nhớ 8MB
│   │   └── secrets.example.h       # Mẫu WiFi, Blynk, khóa LAN, OTA
│   └── test/test_control.cpp       # Test chạy trên máy tính
├── docs/
│   ├── Linh_Kien.md                # Danh sách mua và in 3D bản cuối
│   ├── Bang_Noi_Day.md             # Nối dây, nạp code, Blynk, MacroDroid
│   ├── mo_phong_be_bo.html         # Mô phỏng sáng tối và sơ đồ cắm dây
│   ├── xem_thiet_ke.html           # Mô hình 3D
│   └── Ke_Hoach_DIY_Theo_Doi_Em_Be_ESP32.md  # Kế hoạch ban đầu (bản cũ)
├── 3d_case/
│   ├── stl/                        # File in
│   ├── make_stl.mjs                # Dựng STL, kiểm tra va chạm
│   ├── avocado_lamp.scad           # Vỏ bé bơ bản cắm dây (phải sửa theo số đo linh kiện thật)
│   └── baby_monitor_case.scad      # Hộp cũ
└── README.md
```

## Bắt đầu nhanh

1. Copy `firmware/BabyMonitor_ESP32/secrets.example.h` thành `secrets.h`, điền thông tin (đã có trong `.gitignore`).
2. Làm theo [docs/Bang_Noi_Day.md](docs/Bang_Noi_Day.md).

Chạy test logic: `g++ -std=c++17 -o /tmp/t firmware/test/test_control.cpp && /tmp/t`

Mô hình trong `cry.h` được huấn luyện từ bộ dữ liệu ESC-50 (K. J. Piczak, giấy phép CC BY-NC: chỉ dùng phi thương mại).
