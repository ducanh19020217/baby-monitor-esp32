# Đèn ngủ bé bơ (ESP32-S3, DIY)

Đèn ngủ hình quả bơ cho phòng em bé: nghe tiếng khóc bằng mic trong đèn (xử lý ngay trên chip, không gửi âm thanh đi đâu), tự bật đèn vàng ấm và nhạc để dỗ bé, theo dõi nhiệt độ và độ ẩm, báo về điện thoại.

![Bé bơ: tắt đèn, ban ngày, mặt sau và các lớp tháo rời](3d_case/avocado_preview.png)

> **Tình trạng (12/2026):** phần mềm biên dịch được và qua test trên máy tính. **Chưa chạy trên phần cứng thật.** Kích thước linh kiện trong bản vẽ là giả định: đo hàng thật trước khi in `base`, `deck`, `win`, `ring`, `pod`, `pod_lid`.

## Tính năng

| Nhóm | Chi tiết |
|---|---|
| Dỗ bé tự động | Nghe khóc thì bật đèn 20% và phát nhạc 10 phút. Còn khóc thì kéo dài tối đa 25 phút rồi nghỉ 5 phút. Phát 2 phút lại nhỏ dần để nghe 12 giây |
| Đèn ngủ | LED COB vàng ấm, sáng dần, chỉnh 1–100% (công suất LED giới hạn 40%), tự tắt sau 60 phút (đổi được) |
| Âm thanh | 3 tiếng có sẵn (white noise, ồn trầm, hộp nhạc) và 2 bài tải lên, tổng khoảng 8 phút. Nhạc nhỏ dần trước khi tắt |
| Chạm dấu trên hông đế | 1 lần: đèn. 2 lần: nhạc. Giữ: chỉnh sáng |
| Màn hình số | Hiện nhiệt độ rồi độ ẩm khi chạm, hoặc luôn hiện mờ |
| Cảm biến | SHT30 trong vỏ hột bơ, kẹp trên dây nguồn để tránh nhiệt của mạch; bù nhiệt độ trên web hoặc app |
| Điều khiển | Trang web trong nhà, app Blynk, nạp code qua WiFi (OTA) |
| Cảnh báo điện thoại | Bé khóc, khóc quá 5 phút, nóng/lạnh, ẩm/khô, cảm biến hoặc mic lỗi |
| Tùy chọn | Nút phụ phía sau; camera Tapo + MacroDroid báo khóc thêm |

Mất Internet thì đèn, nhạc và nghe khóc vẫn chạy, chỉ không có cảnh báo về điện thoại.

## Phần cứng

| Bộ phận | Linh kiện |
|---|---|
| Mạch chính | ESP32-S3-DevKitC **N8R2** (flash 8MB) |
| Loa | MAX98357A + loa 28mm 4Ω 2–3W (đế lắp được loa 40mm) |
| Mic | INMP441 |
| Nhiệt độ, độ ẩm | SHT30 (GY-SHT30-D) |
| Đèn | LED COB 5V 3000K + module MOSFET kép 15A (HW-517) |
| Màn hình | TM1637 4 số |
| Chạm | Miếng đồng trong vách đế, sau dấu khắc; dùng chân cảm ứng của ESP32 |
| Nguồn | USB-C 5V từ 2A, cầu chì 1A cho nhánh đèn và loa |

Khoảng **655.000đ** kể cả bộ hàn và đồng hồ đo, chưa gồm in 3D. Vỏ 104 × 98 × 139mm, 13 chi tiết, khoảng 154g, in 2 loại nhựa (trong và đục) rồi sơn.

## Làm theo thứ tự

1. **Mua:** [docs/Linh_Kien.md](docs/Linh_Kien.md).
2. **Nạp code:** copy `firmware/BabyMonitor_ESP32/secrets.example.h` thành `secrets.h`, điền WiFi, Blynk, khóa LAN, mật khẩu OTA. Arduino IDE, core `esp32` 4.0.0, thư viện Blynk 1.4.0 và Adafruit SHT31 2.2.2, board **ESP32S3 Dev Module**, Flash 8MB, Partition **Custom**, USB CDC On Boot **Enabled**. Lần đầu nạp qua USB.
3. **Hàn, nối dây và thử từng bước ngoài bàn:** [docs/Bang_Noi_Day.md](docs/Bang_Noi_Day.md).
4. **Đo linh kiện**, sửa số đo ở đầu `3d_case/avocado_lamp.scad`, dựng lại STL rồi mới in.
5. **Lắp, chỉnh** độ nhạy chạm, mic, âm lượng và bù nhiệt độ.

`secrets.h` đã nằm trong `.gitignore`, đừng đưa lên Git. Trang web trong nhà không mã hóa, **không mở cổng ra Internet**.

## Cấu trúc thư mục

```text
baby-monitor-esp32/
├── firmware/
│   ├── BabyMonitor_ESP32/
│   │   ├── BabyMonitor_ESP32.ino   # Chương trình chính, khai báo chân
│   │   ├── control.h               # Logic chạm, đèn, dỗ bé, cảnh báo, bù nhiệt độ
│   │   ├── audio.h                 # Tạo âm thanh có sẵn
│   │   ├── clip.h                  # Nhạc tải lên (nén ADPCM)
│   │   ├── cry.h                   # Nhận tiếng khóc
│   │   ├── cry_model.h             # Hệ số mô hình khóc (sinh bởi tools/cry_train)
│   │   ├── display.h               # Nội dung màn hình số
│   │   ├── web_page.h              # Trang điều khiển và tải nhạc
│   │   ├── partitions.csv          # Chia bộ nhớ 8MB
│   │   └── secrets.example.h       # Mẫu WiFi, Blynk, khóa LAN, OTA
│   └── test/test_control.cpp       # Test chạy trên máy tính
├── tools/cry_train/                # Huấn luyện lại bộ nhận khóc
├── docs/
│   ├── Linh_Kien.md                # Danh sách mua, in 3D, số đo cần lấy
│   ├── Bang_Noi_Day.md             # Hàn, nối dây, nạp code, Blynk, cách dùng
│   ├── mo_phong_be_bo.html         # Mô phỏng sáng tối và sơ đồ nối dây
│   ├── xem_thiet_ke.html           # Mô hình 3D
│   └── Ke_Hoach_DIY_Theo_Doi_Em_Be_ESP32.md  # Kế hoạch ban đầu (bản cũ, không dùng)
├── 3d_case/
│   ├── avocado_lamp.scad           # Thông số và bản vẽ vỏ
│   ├── make_stl.mjs                # Dựng STL, kiểm tra va chạm
│   ├── stl/                        # 13 file in
│   └── baby_monitor_case.scad      # Hộp cũ, không dùng
└── README.md
```

Hai file `.html` mở bằng trình duyệt.

## Cho người sửa code

```sh
# Test logic
g++ -std=c++17 -o /tmp/t firmware/test/test_control.cpp && /tmp/t

# Dựng lại STL và kiểm tra va chạm
cd 3d_case && npm i manifold-3d@3.0.1 && node make_stl.mjs
```

`make_stl.mjs` đọc thông số trong `avocado_lamp.scad`, nhưng sửa **hình dạng** thì phải sửa ở cả hai file.

## An toàn

- Đặt cách nôi ít nhất 1m, dây ngoài tầm với của bé. Đây là đèn, không phải đồ chơi.
- Đo âm lượng tại chỗ bé nằm, giữ dưới khoảng 50 dB.
- Thiết bị chỉ hỗ trợ, không thay việc trông bé. Mic có thể bỏ sót tiếng khóc.

## Giấy phép dữ liệu

Hệ số trong `cry_model.h` được huấn luyện từ: ESC-50 (K. J. Piczak, CC BY-NC), donateacry-corpus và baby_cry_detection (trên GitHub, không ghi giấy phép), LibriSpeech dev-clean (CC BY 4.0). Chỉ dùng cá nhân, phi thương mại. Cách huấn luyện lại: [tools/cry_train/README.md](tools/cry_train/README.md).
