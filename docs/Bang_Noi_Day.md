# Bảng nối dây và cài đặt: đèn bé bơ (ESP32-S3-DevKitC N8R2, tự hàn)

Chân đặt theo **ESP32-S3-DevKitC N8R2**. Đối chiếu chữ in trên board trước khi nối: cần 5V (có bản in `5Vin`), 3V3, GND và GPIO 1–14. Không dùng chân TX/RX (43, 44), 19, 20.

**Cách làm:** hàn thanh chân vào module rồi cắm dây đầu cái, để tháo thay được. Chỉ hàn dây ở 4 điểm chụm nguồn, cầu chì, LED, vòng đồng, nút và chỗ nối dài dây cảm biến.

## 1. Hàn

### Trước khi hàn
- Rút hết điện. Tay hàn 330–350°C, mỗi mối 2–3 giây. Làm chỗ thoáng, xa bé, hàn xong rửa tay.
- Hàn thử vài mối trên thanh chân dư trước.
- Chân đúng: thiếc hình nón bóng, ôm kín chân, không dính sang chân bên. Dính thì chấm mỡ hàn, dùng dây hút thiếc.
- **Luồn ống co nhiệt vào dây trước khi hàn**, đẩy xa mối hàn.

### Thứ tự hàn
1. **Kiểm tra chân 5V của ESP32** khi chưa hàn: cắm USB, đo chân 5V với GND phải được khoảng 4,6–5V. Không có thì phải nối mối IN-OUT trên board hoặc đổi board.
2. **Thanh chân** cho ESP32, MAX98357A, INMP441, SHT30 (module nào có sẵn chân thì bỏ qua). Hàn 2 chân ở hai đầu, chỉnh cho thẳng rồi hàn nốt. ESP32: chân quay về phía không có chip.
   - **INMP441:** dán băng keo che lỗ thu âm lúc hàn, không để mỡ hàn gần lỗ. Chân dài quay về phía **ngược với lỗ**, vì lỗ phải áp vào thành đế.
   - **SHT30:** không để mỡ hàn chạm chip, hàn nhanh.
   - **MAX98357A:** hàn cả cọc vít loa nếu chưa có.
   - **TM1637:** giữ nguyên chân có sẵn, chưa hàn. Chân chìa ngang có thể đụng thành đế, đợi đo xong mới quyết.
3. **4 điểm chụm A, B, C, D** (bảng dưới).
4. **Cầu chì, LED, vòng đồng, nút, dây cảm biến** (mục 3).

### 4 điểm chụm

| Điểm | Là | Gồm dây số | Số đầu |
|:-:|---|---|:-:|
| **A** | 5V sau cầu chì | 2, 4, 6 | 3 |
| **B** | GND | 3, 5, 7, 15, B–D | 5 |
| **C** | 3V3 | C, 18, 23, 29, 34 | 5 |
| **D** | GND | B–D, 19, 24, 25, 30 | 5 |

Làm mỗi điểm: cắt dây còn một đầu cái, tuốt 8–10mm, chia hai nhóm chụm đối đầu nhau, xoắn chặt, hàn, rồi bọc co nhiệt 5mm phủ qua vỏ dây hai bên. Ghi A, B, C, D lên băng dính. Không lắp nút phụ thì bỏ dây 33, 34.

Dây bus cái–cái dài 20cm, cắt đôi được hai dây 10cm mỗi dây một đầu cái. **Dây dài 10cm hay 20cm: ướm vị trí thật rồi mới cắt.** Dùng đỏ cho 5V, đen cho GND, cam hoặc màu riêng cho 3V3 để không lẫn với 5V.

## 2. Bảng nối dây

**Hàn** = hàn cứng; **cái** = đầu cái cắm vào chân; **vít** = bắt cọc vít. Đầu bắt vít chỉ tuốt và xoắn, không tráng thiếc (thiếc mềm, lâu ngày bị lỏng).

### Nguồn
| # | Từ | Tới | Hai đầu dây |
|:-:|---|---|---|
| 1 | ESP32 **5V** | Một dây của vỏ cầu chì 1A | Cái – hàn |
| 2 | Dây còn lại của vỏ cầu chì | Điểm A | Hàn |
| 3 | ESP32 **GND** | Điểm B | Cái – hàn |
| B–D | Điểm B | Điểm D | Hàn – hàn |
| C | ESP32 **3V3** | Điểm C | Cái – hàn |
| 4 | Điểm A | MAX98357A **VIN** | Hàn – cái |
| 5 | Điểm B | MAX98357A **GND** | Hàn – cái |
| 6 | Điểm A | MOSFET **VIN+** | Hàn – vít |
| 7 | Điểm B | MOSFET **VIN−** | Hàn – vít |
| 8 | Tụ 470µF: **(+)** vào VIN+, **(−, có vạch)** vào VIN− của MOSFET | | Bắt chung cọc vít với dây 6, 7, chân tụ bọc co nhiệt |

Nhầm cực tụ hoặc nhầm 5V/GND có thể làm hỏng mạch.

### Âm thanh (MAX98357A)
| # | MAX98357A | Tới | Hai đầu dây |
|:-:|---|---|---|
| 9 | BCLK | GPIO **4** | Cái – cái |
| 10 | LRC | GPIO **5** | Cái – cái |
| 11 | DIN | GPIO **6** | Cái – cái |
| 12 | SD | GPIO **7** | Cái – cái |
| 13 | Cọc vít loa + / − | Hai dây loa (không nối dây loa nào vào GND) | Vít – hàn vào loa (nếu loa chưa có dây) |

Chân GAIN để trống.

### Đèn
| # | Từ | Tới | Hai đầu dây |
|:-:|---|---|---|
| 14 | MOSFET **PWM/TRIG** | GPIO **10** | Cái – cái (hoặc hàn vào lỗ PWM) |
| 15 | MOSFET **GND** (phía tín hiệu) | Điểm B | Cái – hàn |
| 16 | MOSFET **OUT+** | LED **+** | Vít – hàn |
| 17 | MOSFET **OUT−** | LED **−** | Vít – hàn |

### Cảm biến SHT30 (trong vỏ hột bơ, kẹp trên dây nguồn, cách đế 10–15cm)
| # | SHT30 | Tới | Hai đầu dây |
|:-:|---|---|---|
| 18 | VIN | Điểm **C** (3V3, **không phải 5V**) | Cái – nối dài – hàn |
| 19 | GND | Điểm **D** | Cái – nối dài – hàn |
| 20 | SDA | GPIO **8** | Cái – nối dài – cái |
| 21 | SCL | GPIO **9** | Cái – nối dài – cái |

### Chạm
| # | Từ | Tới | Hai đầu dây |
|:-:|---|---|---|
| 22 | Miếng đồng trong vách đế (sau dấu chạm) | GPIO **1** | Hàn – cái |

### Mic INMP441
| # | INMP441 | Tới | Hai đầu dây |
|:-:|---|---|---|
| 23 | VDD | Điểm **C** (3V3, **không nối 5V**) | Cái – hàn |
| 24 | GND | Điểm D | Cái – hàn |
| 25 | L/R | Điểm D | Cái – hàn |
| 26 | SCK | GPIO **11** | Cái – cái |
| 27 | WS | GPIO **12** | Cái – cái |
| 28 | SD | GPIO **13** | Cái – cái |

Đặt mic xa loa, lỗ thu âm hướng ra ngoài về phía nôi, không bịt lỗ.

### Màn hình số TM1637 và nút phụ
| # | Từ | Tới | Hai đầu dây |
|:-:|---|---|---|
| 29 | TM1637 VCC | Điểm **C** (3V3) | Cái – hàn |
| 30 | TM1637 GND | Điểm D | Cái – hàn |
| 31 | TM1637 CLK | GPIO **14** | Cái – cái |
| 32 | TM1637 DIO | GPIO **3** | Cái – cái |
| 33 | Nút phụ, dây 1 (không bắt buộc) | GPIO **2** | Hàn – cái |
| 34 | Nút phụ, dây 2 (không bắt buộc) | Điểm **C** (3V3, **không nối 5V**) | Hàn |

Loại TM1637 có dấu `:` hiện nhiệt độ dạng `27:5C`, nghĩa là 27,5°C.

## 3. Các chỗ hàn cần để ý

**LED COB.** Không quấn xoắn quanh trụ (cong quá gắt). Cắt 4 đoạn khoảng 50mm, **chỉ cắt đúng vạch cắt**, dán đứng quanh trụ. Nối **song song**: mọi (+) về dây 16, mọi (−) về dây 17. Thử sáng từng đoạn trước khi dán. Dây 16, 17 luồn trong lòng trụ xuống đế. Trong đèn, LED ấm là bình thường; nóng rát tay thì rút điện.

**Miếng chạm trên đế.** Chỗ chạm là dấu khắc chìm (vòng tròn có chấm) trên **hông phải đế**, nhìn từ phía trước. Miếng đồng dán vào **hốc lõm 19 × 19mm ở mặt trong vách đế, ngay sau dấu**; đế đục và có sơn nên không lộ. Ở hốc, vách chỉ còn 1,2mm (chỗ khác 2mm) nên chạm nhạy hơn; vách gần như mặt trụ đứng nên băng dán phẳng, không nhăn. Xem nút "Băng đồng chạm" trong `xem_thiet_ke.html`.
1. Cắt miếng băng đồng **18 × 18mm**. Hàn dây 22 vào một góc **trước khi dán** (nhựa in chảy khi gặp tay hàn).
2. Đặt miếng đồng vào hốc lõm (ngay trên dãy khe thoáng bên phải, cạnh trụ vít giữa hông phải), góc có dây quay xuống. Miết phẳng bằng đầu tăm bông cho đồng áp sát đáy hốc.
3. Không ấn mạnh vào dấu khắc từ bên ngoài: chỗ đó vách chỉ còn khoảng 0,8mm. Đo từ đầu dây 22 tới mép đồng: gần 0Ω.
- Miếng đồng không được chạm chân ESP32, cổng USB hay trụ vít. Dây 22 đi vòng qua phía trên ESP32 tới GPIO 1, ngắn nhất có thể, tách xa dây loa và dây LED.
- Giấy **bạc** (nhôm) cũng được: không hàn được, kẹp đầu dây tuốt dưới lớp bạc gập đôi rồi dán bằng băng keo 2 mặt mỏng.
- Hột bơ giờ chỉ để phát sáng, không cần dán gì bên trong.

**Dây cảm biến.** Làm đúng thứ tự, vì đầu cái phải qua lỗ trước khi nối:
1. Lấy 4 dây cái–cái còn dính liền, luồn một cụm 4 đầu cái qua **lỗ đuôi `pod`**, cắm vào SHT30, kéo lại, chip quay về phía nắp có khe, đậy `pod_lid`. (Cắt đầu kia để luồn cho dễ.)
2. Luồn đầu đã cắt qua ống lưới (bọc chung với cáp USB) rồi qua **khe trên cổng USB** vào đế.
3. Trong đế: dây 20, 21 hàn nối với đoạn còn đầu cái; dây 18, 19 hàn nối vào dây từ điểm C, D. Bọc co nhiệt 2mm từng mối, **các mối so le nhau**.
4. Buộc một nút hoặc dây rút bên trong đế để kéo dây không bung mối hàn.

**Cầu chì.** Lắp vào vỏ, hàn hai đầu, bọc kín kim loại hở. **Bản vẽ đế chưa có ngăn riêng**: để ở chỗ trống của Wago cũ (30 × 18,6 × 34mm), đo vỏ cầu chì trước khi in.

## 4. Kiểm tra trước khi cấp điện

Chưa cắm USB, đồng hồ để thang Ω thấp, chập hai que chỉnh về 0.

| Đo | Phải được |
|---|---|
| A với B | Không gần 0 (kim vọt lên rồi tụt xuống là tụ đang nạp, bình thường) |
| C với B | Không gần 0 |
| A với C | Không gần 0 |
| B với D | Gần 0 (thông nhau) |
| Hai đầu cầu chì | Gần 0 (chưa đứt) |
| Hai chân cạnh nhau trên từng module | Không chập (trừ các chân vốn cùng GND) |

Có chỗ nào gần 0 mà không nên: **không cấp điện**, tìm chỗ thiếc dính hoặc sợi đồng tòi ra.

## 5. Thử từng bước

Làm ngoài bàn, **trước khi** lắp vào đế. Đầu dây trần chưa bắt vít (6, 7, 16, 17) phải quấn băng dính.

1. Chưa cắm gì, nạp code qua USB (mục 6). Serial Monitor 115200 phải hiện `IP: ...`.
2. Rút điện, cắm dây 3 (GND) và C (3V3), rồi SHT30. Nhiệt độ phải hiện trên trang web sau khoảng 15 giây.
3. Rút điện, cắm dây 1, rồi MAX98357A + loa. Cấp điện, đo A với B khoảng 4,6–5V. Bấm **Nhạc**.
4. Rút điện, lắp MOSFET + tụ + LED. Bấm **Đèn**.
5. Rút điện, cắm mic. Trang web hiện `Mic: ... dB`, vỗ tay thì số phải tăng.
6. Rút điện, cắm dây chạm. Không để tay gần dấu chạm trên đế lúc cấp điện vì máy đang lấy mốc.
7. Rút điện, cắm màn hình và nút. Chạm hột hoặc ấn nút: số hiện nhiệt độ rồi độ ẩm, đèn đổi trạng thái. Hiện `----` là SHT30 chưa đọc được.

Có mùi khét, linh kiện nóng rát hoặc ESP32 tự khởi động lại: **rút điện ngay**, xem lại dây 1–8 và các mối hàn A, B.

**Chạm không nhạy hoặc tự bật:** đổi `TOUCH_DEBUG` thành `true`, xem phần trăm lúc chạm và không chạm. Đặt `TOUCH_ON` khoảng một nửa mức lúc chạm, `TOUCH_OFF` khoảng một nửa `TOUCH_ON`. Chỉnh lại sau khi đã lắp xong vỏ.

**Chỉnh mic:** phát tiếng trẻ khóc từ điện thoại đặt ở vị trí bé nằm. Không bắt được thì tăng V13, báo nhầm nhiều thì giảm. Đổi `MIC_DEBUG` thành `true` để xem điểm; vượt `CRY_THRESHOLD` (trong `cry_model.h`, hiện 2,0) hai lần cách nhau ít nhất 3 giây là kích hoạt.

## 6. Nạp code

1. Copy `secrets.example.h` thành `secrets.h` và điền thông tin.
2. Arduino IDE, core `esp32` **4.0.0**, thư viện **Blynk** 1.4.0 và **Adafruit SHT31 Library** 2.2.2 (các bản đã biên dịch đạt).
3. Board: **ESP32S3 Dev Module**. USB CDC On Boot: **Enabled**. Flash Size: **8MB**. Partition Scheme: **Custom** (tự dùng `partitions.csv` cạnh file `.ino`). Arduino IDE có thể báo tối đa 16MB; mức thật là **2.097.152 byte**, code hiện dùng khoảng 1.205.000. **Lần đầu phải nạp qua USB.**
4. Board có 2 cổng USB-C, **chỉ cắm một cổng mỗi lần**. Serial Monitor dùng cổng in chữ **USB** (không phải UART/COM).
5. Không nạp được thì giữ nút BOOT khi cắm USB.

## 7. Blynk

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

## 8. Camera Tapo + MacroDroid (không bắt buộc)

Chỉ làm khi sau này mua camera. Không có phần này, mic vẫn tự nghe.

Đặt IP cố định cho ESP32 trên router, thay `IP` và `KHOA` (LAN_KEY):

| Macro | Kích hoạt | Hành động (HTTP GET) |
|---|---|---|
| Bé khóc | Thông báo Tapo chứa `khóc` hoặc `crying` | 1) `http://IP/soothe?key=KHOA` |
| | | 2) `https://blynk.cloud/external/api/update?token=TOKEN&V6=1` |
| Còn sống | Mỗi 10 phút | `http://IP/ping?key=KHOA` |

Hai lệnh trùng nhau không sao. Trang điều khiển trong nhà: `http://IP/?key=KHOA`. **Không mở cổng ra Internet**, kết nối này không mã hóa.

## 9. Cách dùng

| Thao tác | Kết quả |
|---|---|
| Chạm 1 lần | Bật/tắt riêng đèn |
| Chạm 2 lần | Bật/tắt riêng nhạc |
| Giữ dấu chạm từ 1 giây | Chỉnh độ sáng, lần giữ sau đổi chiều |
| Giữ nút phụ từ 1 giây | Chỉ xem số, không đổi đèn |

Chạm 1 lần và 2 lần dùng được trên cả dấu chạm và nút phụ. Mỗi thao tác đều hiện nhiệt độ 5 giây, độ ẩm 5 giây rồi tắt.
Bật đèn bằng chạm không sáng quá 60%; muốn sáng hơn thì giữ dấu chạm hoặc chỉnh trên app.

- Dỗ bé 10 phút, khóc tiếp thì kéo dài tối đa 25 phút, rồi nghỉ 5 phút.
- Nhạc phát 2 phút thì nhỏ dần để nghe 12 giây; còn khóc thì dỗ tiếp. Trong lúc nhạc kêu, mic không nghe.
- Dừng dỗ bé trên app/web: khóa tự động 15 phút. Tắt cả đèn lẫn nhạc bằng chạm trong lượt dỗ cũng vậy.
- Đèn hoặc nhạc bật tay tự tắt sau 60 phút, đổi được trên web hoặc V18.
- Nhạc nhỏ dần trước khi tự tắt: nhạc bật tay trong 10 phút cuối (không quá 1/3 giờ hẹn), dỗ bé trong 2 phút cuối. Bé khóc lại khi đang dỗ thì to trở lại.
- Cài đặt thời gian nằm ở đầu `control.h`.

**Bù nhiệt độ (nếu cần):** cho đèn chạy 1 giờ có bật đèn và nhạc, đặt nhiệt kế cạnh vỏ cảm biến 20 phút. Đèn báo cao hơn 0,8°C thì nhập `-0.8` ở mục **Nhiệt độ** trên web. Lệch dưới 0,5°C thì để 0.

## 10. Cài nhạc của bạn

1. Điện thoại vào cùng WiFi nhà, mở `http://IP/?key=KHOA`.
2. Mục **Nhạc của bạn**: chọn Bài 4 hoặc 5, chọn file (MP3, M4A, ghi âm), bấm **Tải lên đèn**. Trình duyệt tự nén và cân mức âm.
3. Mục **Âm thanh**: chọn bài khi bé khóc, bài khi chạm 2 lần, âm lượng, giờ tự tắt.

Tổng khoảng **8 phút** cho cả hai bài, dài hơn sẽ bị cắt; bài tự lặp lại. Muốn thay bài khi gần đầy thì xóa bài cũ trước. Trong lúc tải lên nhạc tạm ngừng, đèn vẫn chạy. Bài bị xóa hoặc hỏng thì máy dùng white noise.

## 11. An toàn

- Đặt cách nôi ít nhất 1m, dây ngoài tầm với của bé. Đây là đèn, không phải đồ chơi.
- Đo âm lượng tại chỗ bé nằm, giữ dưới khoảng 50 dB. Nếu còn to, giảm `VOL_MAX`.
- Thiết bị chỉ hỗ trợ, không thay việc trông bé. Mic có thể bỏ sót tiếng khóc.
