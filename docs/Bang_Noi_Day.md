# Bảng nối dây và cài đặt: đèn bé bơ (ESP32-S3-DevKitC N8R2, cắm dây, không hàn)

Chân đặt theo **ESP32-S3-DevKitC N8R2**. Đối chiếu chữ in trên board trước khi cắm: cần 5V (có bản in `5Vin`), 3V3, GND và GPIO 1–14. Không dùng chân TX/RX (43, 44), 19, 20.

**Kiểm tra chân 5V:** vài board bản sao chỉ nhận điện vào ở chân 5V, cắm USB không có điện ra. Cắm USB, đo chân 5V với GND phải được khoảng 4,6–5V. Không có thì phải nối mối hàn IN-OUT trên board, hoặc đổi board.

## 1. Nối dây (rút điện khi cắm)

Wago A = **5V**, Wago B và D = **GND** (nối B với D bằng một dây đực–đực), Wago C = **3V3**.

### Nguồn
| # | Từ | Tới | Dây |
|:-:|---|---|---|
| 1 | ESP32 **5V** | Một chân cầu chì 1A | Cái–cái |
| 2 | Chân còn lại của cầu chì | Wago A | Kẹp thẳng |
| 3 | ESP32 **GND** | Wago B | Cái–đực |
| 4 | Wago A | MAX98357A **VIN** | Đực–cái |
| 5 | Wago B | MAX98357A **GND** | Đực–cái |
| 6 | Wago A | MOSFET **VIN+** (cọc vít) | Đực, bắt vít |
| 7 | Wago B | MOSFET **VIN−** (cọc vít) | Đực, bắt vít |
| 8 | Tụ 470µF: **(+)** vào VIN+, **(−, có vạch)** vào VIN− của MOSFET | | Bắt chung cọc vít với dây 6, 7 |

Cắm nhầm cực tụ hoặc nhầm 5V/GND có thể làm hỏng mạch.

### Âm thanh (MAX98357A)
| # | MAX98357A | ESP32 |
|:-:|---|---|
| 9 | BCLK | GPIO **4** |
| 10 | LRC | GPIO **5** |
| 11 | DIN | GPIO **6** |
| 12 | SD | GPIO **7** |
| 13 | Cọc vít loa + / − | Hai dây loa (không nối dây loa nào vào GND) |

Chân GAIN để trống.

### Đèn
| # | Từ | Tới |
|:-:|---|---|
| 14 | MOSFET **PWM/TRIG** | GPIO **10** |
| 15 | MOSFET **GND** (phía tín hiệu) | Wago B |
| 16 | MOSFET **OUT+** | LED **+** |
| 17 | MOSFET **OUT−** | LED **−** |

### Cảm biến SHT30 (trong vỏ hột bơ, kẹp trên dây nguồn, cách đế 10–15cm)
| # | SHT30 | Tới |
|:-:|---|---|
| 18 | VIN | Wago **C** (nối Wago C tới ESP32 **3V3**, không phải 5V) |
| 19 | GND | Wago D |
| 20 | SDA | GPIO **8** |
| 21 | SCL | GPIO **9** |

Mỗi dây 18–21 nối thêm một sợi đực–cái cho đủ dài, quấn băng keo chỗ nối. Dây ra ở khe trên cổng USB, bọc chung ống lưới với cáp USB. Luồn 4 đầu cái qua lỗ đuôi `pod`, cắm vào SHT30, kéo lại rồi đậy `pod_lid`; chip quay về phía nắp có khe thoáng.

### Chạm
| # | Từ | Tới |
|:-:|---|---|
| 22 | Băng keo đồng trong hột (vòng sát mép, không che giữa) | GPIO **1** |

### Mic INMP441
| # | INMP441 | Tới |
|:-:|---|---|
| 23 | VDD | Wago **C** (3V3, **không cắm 5V**) |
| 24 | GND | Wago D |
| 25 | L/R | Wago D |
| 26 | SCK | GPIO **11** |
| 27 | WS | GPIO **12** |
| 28 | SD | GPIO **13** |

### Màn hình số TM1637 và nút phụ
| # | Từ | Tới |
|:-:|---|---|
| 29 | TM1637 VCC | Wago **C** (3V3) |
| 30 | TM1637 GND | Wago **D** |
| 31 | TM1637 CLK | GPIO **14** |
| 32 | TM1637 DIO | GPIO **3** |
| 33 | Nút phụ, dây 1 | GPIO **2** |
| 34 | Nút phụ, dây 2 | Wago **C** (3V3, **không nối 5V**) |

Đủ chỗ vừa khít: Wago C và D đều dùng hết 5 lỗ.

Đặt mic xa loa, lỗ thu âm hướng ra ngoài về phía nôi, không bịt lỗ.

Loại TM1637 có dấu `:` hiện nhiệt độ dạng `27:5C`, nghĩa là 27,5°C.

## 2. Thử từng bước

1. Chưa cắm gì, nạp code qua USB. Serial Monitor 115200 phải hiện `IP: ...`.
2. Rút điện, cắm dây 3 (GND → Wago B), dây nối Wago B–D, dây 3V3 → Wago C, rồi SHT30. Nhiệt độ phải hiện trên trang web sau khoảng 15 giây.
3. Rút điện, cắm phần nguồn và MAX98357A + loa. Bấm **Nhạc**.
4. Rút điện, cắm MOSFET + LED. Bấm **Đèn**.
5. Rút điện, cắm mic. Trang web hiện `Mic: ... dB`, vỗ tay thì số phải tăng.
6. Cắm dây chạm. Không để tay gần hột lúc cấp điện vì máy đang lấy mốc.
7. Rút điện, cắm màn hình và nút. Ấn nút: số hiện nhiệt độ rồi độ ẩm, đèn đổi trạng thái. Hiện `----` là SHT30 chưa đọc được.

Có mùi khét, linh kiện nóng rát hoặc ESP32 tự khởi động lại: **rút điện ngay**, xem lại dây 1–8.

**Chạm không nhạy hoặc tự bật:** đổi `TOUCH_DEBUG` thành `true`, xem phần trăm lúc chạm và không chạm. Đặt `TOUCH_ON` khoảng một nửa mức lúc chạm, `TOUCH_OFF` khoảng một nửa `TOUCH_ON`.

**Chỉnh mic:** phát tiếng trẻ khóc từ điện thoại đặt ở vị trí bé nằm. Không bắt được thì tăng V13, báo nhầm nhiều thì giảm. Đổi `MIC_DEBUG` thành `true` để xem điểm; trên 1,0 hai lần cách nhau ít nhất 3 giây là kích hoạt.

## 3. Nạp code

1. Copy `secrets.example.h` thành `secrets.h` và điền thông tin.
2. Arduino IDE, core `esp32` **4.0.0**, thư viện **Blynk** 1.4.0 và **Adafruit SHT31 Library** 2.2.2 (các bản đã biên dịch đạt).
3. Board: **ESP32S3 Dev Module**. USB CDC On Boot: **Enabled**. Flash Size: **8MB**. Partition Scheme: **Custom** (tự dùng `partitions.csv` cạnh file `.ino`). Arduino IDE có thể báo tối đa 16MB; mức thật là **2.097.152 byte**, code hiện dùng khoảng 1.205.000. **Lần đầu phải nạp qua USB.**
4. Không nạp được thì giữ nút BOOT khi cắm USB.

## 4. Blynk

| Chân | Kiểu | Khoảng | Mặc định | Ý nghĩa |
|---|---|---|---|---|
| V0 | Integer | 0–1 | 0 | Dỗ bé (đèn + nhạc) |
| V1 | Double | °C | | Nhiệt độ |
| V2 | Integer | % | | Độ ẩm |
| V4 | Integer | 0–1 | **1** | Cho phép tự động |
| V5 | Integer | 1–5 | 1 | Bài khi bé khóc: 1 white noise, 2 ồn trầm, 3 hộp nhạc, 4–5 nhạc tải lên |
| V6 | Integer | 0–1 | 0 | Lệnh từ MacroDroid |
| V7 | Integer | 0–1 | 0 | Đèn |
| V8 | Integer | 1–100 | 30 | Độ sáng |
| V9 | Integer | 1–100 | 40 | Âm lượng |
| V10 | Double | 22–40 | 28 | Ngưỡng nóng |
| V11 | Double | 10–21,9 | 20 | Ngưỡng lạnh |
| V12 | Integer | 0–1 | 0 | Nhạc riêng |
| V13 | Integer | 1–100 | 50 | Độ nhạy mic |
| V14 | Integer | 0–1 | 0 | Luôn hiện số (mờ nhất) |
| V15 | Double | 50–100 | 75 | Ngưỡng ẩm |
| V16 | Double | 5–49 | 35 | Ngưỡng khô |
| V17 | Integer | 1–5 | 1 | Bài khi bật tay (chạm 2 lần) |
| V18 | Integer | 5–240 | 60 | Hẹn giờ tắt đèn/nhạc bật tay (phút) |
| V19 | Double | -5–5 | 0 | Bù nhiệt độ (°C), độ ẩm tự tính lại |

Events, bật Push Notifications, mã phải đúng từng chữ: `be_khoc`, `be_khoc_lau`, `canh_bao_nhiet_do`, `loi_cam_bien`, `mat_dien_thoai`. Bật thêm thông báo **offline** của thiết bị.

Cảnh báo độ ẩm dùng chung mã `canh_bao_nhiet_do` vì bản Blynk miễn phí chỉ có 5 event; nhắc lại mỗi 6 giờ.

Ngưỡng 20/28°C và 35/75% chỉ là mặc định, hãy hỏi bác sĩ nhi mức phù hợp.

## 5. Camera Tapo + MacroDroid (không bắt buộc)

Chỉ làm khi sau này mua camera. Không có phần này, mic vẫn tự nghe.

Đặt IP cố định cho ESP32 trên router, thay `IP` và `KHOA` (LAN_KEY):

| Macro | Kích hoạt | Hành động (HTTP GET) |
|---|---|---|
| Bé khóc | Thông báo Tapo chứa `khóc` hoặc `crying` | 1) `http://IP/soothe?key=KHOA` |
| | | 2) `https://blynk.cloud/external/api/update?token=TOKEN&V6=1` |
| Còn sống | Mỗi 10 phút | `http://IP/ping?key=KHOA` |

Hai lệnh trùng nhau không sao. Trang điều khiển trong nhà: `http://IP/?key=KHOA`. **Không mở cổng ra Internet**, kết nối này không mã hóa.

## 6. Cách dùng

| Thao tác | Kết quả |
|---|---|
| Chạm 1 lần | Bật/tắt riêng đèn |
| Chạm 2 lần | Bật/tắt riêng nhạc |
| Giữ hột từ 1 giây | Chỉnh độ sáng, lần giữ sau đổi chiều |
| Giữ nút phụ từ 1 giây | Chỉ xem số, không đổi đèn |

Chạm 1 lần và 2 lần dùng được trên cả hột và nút phụ. Mỗi thao tác đều hiện nhiệt độ 5 giây, độ ẩm 5 giây rồi tắt.
Bật đèn bằng chạm không sáng quá 60%; muốn sáng hơn thì giữ hột hoặc chỉnh trên app.

- Dỗ bé 10 phút, khóc tiếp thì kéo dài tối đa 25 phút, rồi nghỉ 5 phút.
- Nhạc phát 2 phút thì nhỏ dần để nghe 12 giây; còn khóc thì dỗ tiếp. Trong lúc nhạc kêu, mic không nghe.
- Dừng dỗ bé trên app/web: khóa tự động 15 phút. Tắt cả đèn lẫn nhạc trên hột trong lượt dỗ cũng vậy.
- Đèn hoặc nhạc bật tay tự tắt sau 60 phút, đổi được trên web hoặc V18.
- Nhạc nhỏ dần trước khi tự tắt: nhạc bật tay trong 10 phút cuối (không quá 1/3 giờ hẹn), dỗ bé trong 2 phút cuối. Bé khóc lại khi đang dỗ thì to trở lại.
- Cài đặt thời gian nằm ở đầu `control.h`.

**Bù nhiệt độ (nếu cần):** cho đèn chạy 1 giờ có bật đèn và nhạc, đặt nhiệt kế cạnh vỏ cảm biến 20 phút. Đèn báo cao hơn 0,8°C thì nhập `-0.8` ở mục **Nhiệt độ** trên web. Lệch dưới 0,5°C thì để 0.

## 7. Cài nhạc của bạn

1. Điện thoại vào cùng WiFi nhà, mở `http://IP/?key=KHOA`.
2. Mục **Nhạc của bạn**: chọn Bài 4 hoặc 5, chọn file (MP3, M4A, ghi âm), bấm **Tải lên đèn**. Trình duyệt tự nén và cân mức âm.
3. Mục **Âm thanh**: chọn bài khi bé khóc, bài khi chạm 2 lần, âm lượng, giờ tự tắt.

Tổng khoảng **8 phút** cho cả hai bài, dài hơn sẽ bị cắt; bài tự lặp lại. Muốn thay bài khi gần đầy thì xóa bài cũ trước. Trong lúc tải lên nhạc tạm ngừng, đèn vẫn chạy. Bài bị xóa hoặc hỏng thì máy dùng white noise.

## 8. An toàn

- Đặt cách nôi ít nhất 1m, dây ngoài tầm với của bé. Đây là đèn, không phải đồ chơi.
- Đo âm lượng tại chỗ bé nằm, giữ dưới khoảng 50 dB. Nếu còn to, giảm `VOL_MAX`.
- Thiết bị chỉ hỗ trợ, không thay việc trông bé. Mic có thể bỏ sót tiếng khóc.
