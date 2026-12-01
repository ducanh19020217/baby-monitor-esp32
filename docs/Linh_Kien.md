# Danh sách linh kiện bản cuối: đèn bé bơ (cắm dây, không hàn)

Giá là **ước tính**, so lại ở shop. Khi đặt, nhắn: *"cho mình loại đã hàn chân sẵn"*.

## 1. Mạch điện

| # | Linh kiện | Loại cần mua | SL | Giá |
|:-:|---|---|:-:|--:|
| 1 | **ESP32-S3-Zero** | 4MB flash, đã hàn chân. Không lấy C3 | 1 | 130.000 |
| 2 | **MAX98357A** | I2S, đã hàn chân, có cọc vít loa, khoảng 19 × 18mm | 1 | 50.000 |
| 3 | **Mic INMP441** | I2S, đã hàn chân | 1 | 45.000 |
| 4 | **SHT30** | I2C 3,3V, đã hàn chân | 1 | 50.000 |
| 5 | **Loa tròn 28mm** | 4Ω 2–3W, có sẵn dây, dày không quá 12mm | 1 | 25.000 |
| 6 | **LED COB 5V** | Vàng ấm 2700K, bản 8mm, có sẵn dây, cần 0,3m (mua 0,5m). Không lấy 12V | 1 | 30.000 |
| 7 | **Module MOSFET** | Kích 3,3V, tải 5V, cọc vít, có trở kéo xuống, không quá 34 × 18mm | 1 | 15.000 |
| 8 | **Màn hình số TM1637** | 0,36 inch, đỏ, **có dấu chấm thập phân** (không lấy loại dấu `:`), đã hàn chân | 1 | 30.000 |
| 9 | **Nút nhấn nhả** | Lỗ 7mm, có sẵn dây | 1 | 10.000 |
| 10 | **Cút Wago 5 lỗ** | 221-415 hoặc loại cần gạt tương đương | 4 | 40.000 |
| 11 | **Dây Dupont 20cm** | 20 sợi cái–cái, 20 sợi đực–cái, 10 sợi đực–đực | 1 bộ | 20.000 |
| 12 | **Tụ 470µF/10V, cầu chì tự phục hồi 1A** | Mua dư 1 | 1 bộ | 10.000 |
| 13 | **Băng keo đồng** | Vòng chạm trong hột | 1 | 5.000 |
| 14 | **Keo nến, băng keo 2 mặt, vít, chân cao su** | M2.5 tự ren: 4 con 10mm, 4 con 8mm; chân cao su 5mm × 4 | 1 bộ | 35.000 |
| | **Tổng** | | | **~495.000** |

**Có sẵn:** sạc USB 5V từ 2A, cáp USB-C truyền được dữ liệu, tua vít nhỏ.

**Không mua:** camera Tapo, DFPlayer, thẻ nhớ, LM2596, adapter 12V, mỏ hàn.

## 2. In 3D

Khoảng **127g** nếu in đặc, nên dự trù 150g kể cả support. File ở `3d_case/stl/`.

| File | SL | Nhựa | Ghi chú |
|---|:-:|---|---|
| `body.stl` | 1 | PETG xanh lá nhạt, **cho sáng qua** (Bambu Olive 32500 hoặc tương đương) | Hở đáy xuống bàn, vòm trên cần support bên trong |
| `pit.stl` | 1 | PETG **cam trong** (Bambu Orange 32300) hoặc trong + giấy bóng kính cam | Vành xuống bàn |
| `win.stl` | 1 | Cam hoặc đỏ trong | In nằm, dày 0,8mm |
| `face.stl` | 1 | Kem | Đổi sang nâu/đen từ lớp 1,2mm; má tô hồng |
| `arm_l.stl`, `arm_r.stl` | 1 + 1 | Xanh lá | Cần support |
| `foot_l.stl`, `foot_r.stl` | 1 + 1 | Xanh lá | Mặt phẳng xuống bàn |
| `deck.stl` | 1 | Xanh lá | Trụ hướng lên |
| `base.stl` | 1 | Nâu | Đáy xuống bàn, cửa sổ và lỗ có thể cần support |

**CHƯA GỬI IN khi chưa đo linh kiện thật.** Chỗ lắp trong `base.stl` dựa trên kích thước giả định. Phần `body`, `face`, `pit`, `arm`, `foot` không phụ thuộc module.

Đo và sửa nhóm "Linh kiện" đầu file `avocado_lamp.scad`, rồi chạy lại `node make_stl.mjs` (tự kiểm tra va chạm).

| Cần đo | Giá trị đang giả định |
|---|---|
| ESP32-S3-Zero: dài × rộng, cao từ PCB tới tâm cổng USB | 23,5 × 18, khoảng 1,6mm |
| Loa: đường kính × dày | 28 × tối đa 12mm |
| TM1637: PCB, vùng số | 42 × 24, số 31 × 14mm |
| MAX98357A | 19 × 18mm |
| MOSFET | 34 × 18mm |
| Wago: dài × rộng × cao | 30 × 18,6 × 8,4mm (xếp 4 tầng) |
| Nút: đường kính thân | 7mm |
