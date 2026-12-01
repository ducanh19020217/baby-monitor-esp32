#pragma once
// Nội dung màn hình số 4 chữ (TM1637). Logic thuần, test được trên máy tính.
#include <math.h>
#include <stdint.h>

class DisplayLogic {
 public:
  static const uint32_t EACH_MS = 5000;       // nhiệt độ 5 giây, rồi độ ẩm 5 giây
  static const uint8_t BRIGHT_SHOW = 2;       // 0-7, khi chạm
  static const uint8_t BRIGHT_ALWAYS = 0;     // mờ nhất, khi "luôn hiện số"
  bool always = false;

  void show(uint32_t now) { _at = now; _on = true; }

  // Trả về độ sáng 0-7, hoặc -1 nếu tắt. seg nhận 4 byte đoạn sáng.
  int render(uint32_t now, float t, float h, uint8_t seg[4]) {
    if (_on && now - _at >= 2 * EACH_MS) _on = false;
    if (!_on && !always) { for (int i = 0; i < 4; i++) seg[i] = 0; return -1; }
    uint32_t e = _on ? now - _at : now;
    if ((e / EACH_MS) % 2 == 0) temp(t, seg); else hum(h, seg);
    return _on ? BRIGHT_SHOW : BRIGHT_ALWAYS;
  }

  static void temp(float t, uint8_t s[4]) {   // "27.5C"
    int n = isnan(t) ? -1 : (int)lroundf(t * 10);
    if (n < 0 || n > 999) return dashes(s);
    s[0] = n >= 100 ? digit(n / 100) : 0;
    s[1] = digit(n / 10 % 10) | 0x80;         // dấu chấm thập phân
    s[2] = digit(n % 10);
    s[3] = 0x39;                              // C
  }
  static void hum(float h, uint8_t s[4]) {    // "65 H"
    int n = isnan(h) ? -1 : (int)lroundf(h);
    if (n < 0 || n > 100) return dashes(s);
    if (n == 100) { s[0] = digit(1); s[1] = s[2] = digit(0); }
    else { s[0] = n >= 10 ? digit(n / 10) : 0; s[1] = digit(n % 10); s[2] = 0; }
    s[3] = 0x76;                              // H
  }

 private:
  static void dashes(uint8_t s[4]) { for (int i = 0; i < 4; i++) s[i] = 0x40; }
  static uint8_t digit(int d) {
    static const uint8_t F[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    return F[d];
  }
  bool _on = false;
  uint32_t _at = 0;
};
