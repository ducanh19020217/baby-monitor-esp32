#pragma once
// Tạo âm thanh trực tiếp, không cần thẻ nhớ. Bài 1: white noise, 2: tiếng ồn trầm, 3: hộp nhạc.
#include <math.h>
#include <stdint.h>

class SoundGen {
 public:
  static constexpr float RATE = 22050.0f;
  float next(int track) {            // trả về -1..1
    if (track == 2) {                // ồn nâu, giống mưa/biển xa
      _brown = (_brown + 0.02f * rnd()) / 1.02f;
      return clamp(_brown * 3.5f);
    }
    if (track == 3) return box();
    _lp += 0.35f * (rnd() - _lp);    // white noise bớt gắt
    return clamp(_lp);
  }
 private:
  static float clamp(float v) { return v > 1 ? 1 : (v < -1 ? -1 : v); }
  float rnd() {
    _s ^= _s << 13; _s ^= _s >> 17; _s ^= _s << 5;
    return (float)(int32_t)_s / 2147483648.0f;
  }
  float box() {                      // "Twinkle Twinkle" (giai điệu công cộng)
    static const uint8_t N[] = {60,60,67,67,69,69,67,0, 65,65,64,64,62,62,60,0,
                                67,67,65,65,64,64,62,0, 67,67,65,65,64,64,62,0,
                                60,60,67,67,69,69,67,0, 65,65,64,64,62,62,60,0};
    if (_left == 0) {
      uint8_t n = N[_i]; _i = (_i + 1) % sizeof(N);
      _left = (uint32_t)(RATE * 0.7f);
      if (n) { _step = 6.2831853f * 440.0f * powf(2.0f, (n - 69) / 12.0f) / RATE; _env = 1; _att = 0; }
    }
    _left--;
    _ph += _step; if (_ph > 6.2831853f) _ph -= 6.2831853f;
    _env *= 0.99992f;
    _att += (1 - _att) * 0.005f;     // bớt tiếng "tách" đầu nốt
    return 0.6f * _env * _att * (sinf(_ph) + 0.2f * sinf(2 * _ph));
  }
  uint32_t _s = 2463534242UL, _left = 0;
  uint8_t _i = 0;
  float _lp = 0, _brown = 0, _ph = 0, _step = 0, _env = 0, _att = 0;
};
