#pragma once
// Nhạc tải lên: IMA ADPCM 4 bit, 16 kHz, 1 kênh (8 KB mỗi giây).
// File: "BBA1" + số mẫu (uint32 little-endian) + dữ liệu, nibble thấp trước.
#include <stdint.h>
#include <string.h>

namespace adpcm {
const int RATE = 16000;
const int HEADER = 8;
const int16_t STEP[89] = {
  7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107,
  118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
  1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
  6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
const int8_t IDX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

struct Decoder {
  int pred = 0, index = 0;
  void reset() { pred = 0; index = 0; }
  int16_t next(uint8_t nib) {
    int st = STEP[index], d = st >> 3;
    if (nib & 1) d += st >> 2;
    if (nib & 2) d += st >> 1;
    if (nib & 4) d += st;
    pred += (nib & 8) ? -d : d;
    if (pred > 32767) pred = 32767;
    if (pred < -32768) pred = -32768;
    index += IDX[nib & 7];
    if (index < 0) index = 0;
    if (index > 88) index = 88;
    return (int16_t)pred;
  }
};

// Kiểm tra đầu file; trả về số mẫu, 0 nếu không hợp lệ
inline uint32_t samples(const uint8_t h[HEADER], uint32_t fileSize) {
  if (memcmp(h, "BBA1", 4) != 0 || fileSize <= (uint32_t)HEADER) return 0;
  uint32_t n = h[4] | (uint32_t)h[5] << 8 | (uint32_t)h[6] << 16 | (uint32_t)h[7] << 24;
  return (n >= (uint32_t)RATE && (n + 1) / 2 == fileSize - HEADER) ? n : 0;   // ít nhất 1 giây
}
}  // namespace adpcm

// Đọc vòng lặp và đổi 16 kHz sang tần số loa. Src cần: bool rewind(); int read(uint8_t*, int).
template <class Src>
class ClipPlayer {
 public:
  bool start(Src* s, uint32_t n, float outRate) {
    _s = s; _n = n; _inc = adpcm::RATE / outRate;
    return rewind();
  }
  bool ok() const { return _s != nullptr; }
  void stop() { _s = nullptr; }
  float next() {
    if (!_s) return 0;
    _frac += _inc;
    while (_frac >= 1) { _frac -= 1; _a = _b; if (!pull(_b)) { _s = nullptr; return 0; } }
    return (_a + (_b - _a) * _frac) / 32768.0f;
  }

 private:
  bool rewind() {
    _dec.reset(); _pos = 0; _len = _at = 0; _hi = false;
    if (!_s->rewind()) { _s = nullptr; return false; }
    return true;
  }
  bool pull(float& v) {
    if (_pos >= _n && !rewind()) return false;
    uint8_t nib;
    if (_hi) { nib = _byte >> 4; _hi = false; }
    else {
      if (_at >= _len) { _len = _s->read(_buf, sizeof(_buf)); _at = 0; if (_len <= 0) return false; }
      _byte = _buf[_at++]; nib = _byte & 15; _hi = true;
    }
    _pos++;
    v = _dec.next(nib);
    return true;
  }
  Src* _s = nullptr;
  adpcm::Decoder _dec;
  uint32_t _n = 0, _pos = 0;
  float _inc = 1, _frac = 0, _a = 0, _b = 0;
  uint8_t _buf[512], _byte = 0;
  int _len = 0, _at = 0;
  bool _hi = false;
};
