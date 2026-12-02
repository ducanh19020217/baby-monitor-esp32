# Huấn luyện lại bộ nhận tiếng khóc

`train.py` huấn luyện lại hệ số hồi quy logistic dùng trong `firmware/BabyMonitor_ESP32/cry.h` rồi ghi
`cry_model.h`. Đặc trưng từng khung được lấy bằng `cryfeat`, tức chính mã `cry.h` biên dịch trên máy tính,
nên khớp với chip. Phần gộp cửa sổ 4 giây và bước xác nhận 2 lần được viết lại bằng Python; đã đối chiếu
với `cryfeat det` (lệch điểm < 1e-4, thời điểm báo khóc trùng).

Cần: `g++`, `ffmpeg`, Python 3 có `numpy`. Dữ liệu khoảng 1,5 GB, nên để ngoài repo.

## 1. Tải dữ liệu

```bash
D=/duong/dan/du_lieu            # chỗ còn trống ~2 GB
mkdir -p $D && cd $D
curl -L -o esc50.zip https://github.com/karoldvl/ESC-50/archive/master.zip && unzip -q esc50.zip && rm esc50.zip
git clone --depth 1 https://github.com/gveres/donateacry-corpus.git
git clone --depth 1 https://github.com/giulbia/baby_cry_detection.git
curl -L https://openslr.magicdatatech.com/resources/12/dev-clean.tar.gz | tar xz   # LibriSpeech (tiếng nói)
```

## 2. Biên dịch và huấn luyện

```bash
cd <repo>
g++ -O2 -Ifirmware/BabyMonitor_ESP32 -o $D/cryfeat tools/cry_train/cryfeat.cpp
python3 tools/cry_train/train.py --data $D --cryfeat $D/cryfeat            # ghi cry_model.h
python3 tools/cry_train/train.py --data $D --cryfeat $D/cryfeat --dry      # chỉ xem kết quả
```

Chạy khoảng 5 phút với 12 nhân. Đặc trưng được lưu ở `$D/cache`. Khi sửa phần đặc trưng trong `cry.h`,
phải biên dịch lại `cryfeat` và xóa `$D/cache`.

Script in bảng theo từng ngưỡng: tỉ lệ đoạn khóc 15–20 giây được báo, và số lần báo nhầm mỗi giờ của
từng loại âm. Ngưỡng được chọn là ngưỡng thấp nhất cho báo nhầm trên tiếng nói (`noi`) ≤ `--max-fa`
(mặc định 1,5 lần/giờ). Muốn ít báo nhầm hơn thì tăng ngưỡng: sửa `--max-fa` hoặc sửa thẳng
`CRY_THRESHOLD` trong `cry_model.h`.

## 3. Thêm bản ghi của chính bé (hiệu quả nhất)

Dữ liệu công khai thu bằng mic khác, ở phòng khác, của bé khác. Thêm bản ghi trong phòng của bé giúp
mô hình nhiều nhất:

```
$D/rieng/khoc/   tiếng bé khóc (mỗi file vài giây đến vài phút, cắt bỏ đoạn im lặng dài)
$D/rieng/khac/   âm thường có trong phòng: người nói, TV, quạt, điều hòa, bé ê a, bé cười, hát ru
```

Ghi bằng điện thoại đặt cạnh đèn; định dạng nào ffmpeg đọc được cũng dùng được. Rồi chạy thêm `--own $D/rieng`.
File trong `khac` được tính chung với tiếng nói khi chọn ngưỡng.

## Hạn chế đã đo

- Mô hình tuyến tính 14 đầu vào. Với dữ liệu trên, AUC cửa sổ khoảng 0,92. Đã thử mạng 1 lớp ẩn
  16 nút: không tốt hơn rõ rệt (hơn ở ESC-50/donateacry, kém ở baby_cry_detection và tiếng bé cười).
- Dễ nhầm nhất: tiếng bé cười, mèo kêu, còi xe, còi hú (âm có cao độ rõ trong dải 250–700 Hz).
- donateacry thu ở 8 kHz. Vì thế đặc trưng phổ trong `cry.h` chỉ lấy tới 4 kHz.
- Số báo nhầm đo trên âm to liên tục (mỗi đoạn đặt ở 64–76 dB). Ban đêm phòng phần lớn yên tĩnh
  dưới ngưỡng `minSpl`, khi đó không chấm điểm nên không báo nhầm.
