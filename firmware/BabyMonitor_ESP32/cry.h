#pragma once
// Nhận tiếng khóc từ mic, chạy ngay trên chip, không lưu và không gửi âm thanh đi đâu.
// Đầu vào: khung 512 mẫu 16kHz, biên độ -1..1 (toàn thang của INMP441).
#include <math.h>
#include <stdint.h>
#include <string.h>

class CryFeatures {
 public:
  static const int N = 512;          // 32 ms
  static const int NF = 10;          // số đặc trưng mỗi khung
  float spl = 0;                     // mức âm ước tính (dB SPL)
  float f[NF];                       // 0 độ tuần hoàn, 1 cao độ 250-700Hz?, 2 độ phẳng phổ, 3..8 dải tần, 9 cao độ chuẩn hóa

  CryFeatures() {
    for (int i = 0; i < N; i++) _win[i] = 0.5f - 0.5f * cosf(2 * PI_ * i / N);
    for (int i = 0; i < M / 2; i++) { _c[i] = cosf(2 * PI_ * i / M); _s[i] = sinf(2 * PI_ * i / M); }
    memset(_re, 0, sizeof(_re)); memset(_im, 0, sizeof(_im));
    for (int i = 0; i < N; i++) _re[i] = _win[i];
    fft();
    for (int i = 0; i < M; i++) { _re[i] = _re[i] * _re[i] + _im[i] * _im[i]; _im[i] = 0; }
    fft();
    for (int l = 0; l < LMAX + 2; l++) _wac[l] = _re[l] / _re[0];
  }

  void frame(const float* x) {
    float e = 0;
    for (int i = 0; i < N; i++) {                  // lọc bỏ thành phần dưới ~100Hz
      _hp = x[i] - _px + 0.961f * _hp; _px = x[i];
      _re[i] = _hp * _win[i]; e += _hp * _hp;
    }
    for (int i = N; i < M; i++) _re[i] = 0;
    memset(_im, 0, sizeof(_im));
    spl = 10 * log10f(e / N + 1e-12f) + 120.0f;    // INMP441: -26 dBFS tại 94 dB SPL
    fft();
    static const float E[7] = {100, 250, 600, 1200, 2500, 5000, 8000};
    float band[6] = {0, 0, 0, 0, 0, 0}, tot = 1e-12f, lg = 0, li = 0; int cnt = 0;
    for (int k = 0; k <= M / 2; k++) {
      float p = _re[k] * _re[k] + _im[k] * _im[k], hz = k * 16000.0f / M;
      for (int b = 0; b < 6; b++) if (hz >= E[b] && hz < E[b + 1]) band[b] += p;
      tot += p;
      if (hz >= 250 && hz < 5000) { lg += logf(p + 1e-12f); li += p; cnt++; }
      float q = (hz >= 100 && hz < 4000) ? p : 0;  // cho tự tương quan
      _re[k] = q; if (k > 0 && k < M / 2) _re[M - k] = q;
    }
    memset(_im, 0, sizeof(_im));
    fft();
    float r0 = _re[0] + 1e-12f, mx = 0; 
    for (int l = LMIN; l <= LMAX; l++) { _ac[l] = _re[l] / r0 / _wac[l]; if (_ac[l] > mx) mx = _ac[l]; }
    int lag = 0;
    for (int l = LMIN + 1; l < LMAX && !lag; l++)   // đỉnh sớm nhất gần bằng đỉnh cao nhất
      if (_ac[l] >= 0.85f * mx && _ac[l] >= _ac[l - 1] && _ac[l] >= _ac[l + 1]) lag = l;
    float hz = lag ? 16000.0f / lag : 0;
    f[0] = mx > 1 ? 1 : mx;
    f[1] = (hz >= 250 && hz <= 700 && mx > 0.5f) ? 1 : 0;
    f[2] = (lg / cnt - logf(li / cnt + 1e-12f)) / 5;
    for (int b = 0; b < 6; b++) f[3 + b] = log10f(band[b] / tot + 1e-4f);
    f[9] = lag ? log2f(hz / 400) : 0;
  }

 private:
  static constexpr float PI_ = 3.14159265f;
  static const int M = 1024, LMIN = 18, LMAX = 200;   // 80-890 Hz
  void fft() {
    for (int i = 1, j = 0; i < M; i++) {
      int bit = M >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) { float t = _re[i]; _re[i] = _re[j]; _re[j] = t; t = _im[i]; _im[i] = _im[j]; _im[j] = t; }
    }
    for (int len = 2; len <= M; len <<= 1) {
      int h = len / 2, st = M / len;
      for (int i = 0; i < M; i += len)
        for (int k = 0; k < h; k++) {
          float wr = _c[k * st], wi = -_s[k * st];
          float xr = _re[i + k + h] * wr - _im[i + k + h] * wi, xi = _re[i + k + h] * wi + _im[i + k + h] * wr;
          _re[i + k + h] = _re[i + k] - xr; _im[i + k + h] = _im[i + k] - xi;
          _re[i + k] += xr; _im[i + k] += xi;
        }
    }
  }
  float _re[M], _im[M], _c[M / 2], _s[M / 2], _win[N], _ac[LMAX + 2], _wac[LMAX + 2];
  float _hp = 0, _px = 0;
};

// Chấm điểm cửa sổ 4 giây bằng hồi quy logistic, huấn luyện từ ESC-50 (40 đoạn khóc, 460 đoạn khác).
// Cần 2 lần vượt ngưỡng cách nhau ít nhất 3 giây mới coi là bé khóc.
class CryDetector {
 public:
  float minSpl = 58;                 // bỏ qua âm nhỏ hơn mức này
  float threshold = 1.0f;
  float score = -99;                 // điểm gần nhất, để xem khi chỉnh
  float spl() const { return _cf.spl; }

  void setSensitivity(int s) { minSpl = 68.0f - 0.2f * s; }   // 1..100; 50 -> 58 dB
  void reset() { _n = _pos = _since = 0; _hit = false; score = -99; }

  bool frame(const float* x) {       // true = bé khóc
    _cf.frame(x);
    float* d = _buf[_pos];
    d[0] = _cf.spl;
    for (int i = 0; i < CryFeatures::NF; i++) d[1 + i] = _cf.f[i];
    _pos = (_pos + 1) % W;
    if (_n < W) _n++;
    _frames++;
    if (++_since < 10 || _n < W) return false;
    _since = 0;
    score = evaluate();
    if (score <= threshold) {
      if (_hit && _frames - _hitAt > 375) _hit = false;       // 12 giây
      return false;
    }
    if (!_hit || _frames - _hitAt > 375) { _hit = true; _hitAt = _frames; return false; }
    if (_frames - _hitAt < 94) return false;                  // 3 giây
    _hit = false;
    return true;
  }

 private:
  static const int W = 125, NF = CryFeatures::NF;
  float evaluate() const {
    float mean[NF] = {0}, sq0 = 0, sq9 = 0;
    int n = 0, run = 0, mx = 0;
    for (int k = 0; k < W; k++) {
      const float* d = _buf[(_pos + k) % W];
      bool act = d[0] >= minSpl;
      run = (act && d[2] > 0.5f) ? run + 1 : 0;
      if (run > mx) mx = run;
      if (!act) continue;
      n++;
      for (int i = 0; i < NF; i++) mean[i] += d[1 + i];
      sq0 += d[1] * d[1]; sq9 += d[10] * d[10];
    }
    if (n < 20) return -99;
    for (int i = 0; i < NF; i++) mean[i] /= n;
    float s0 = sqrtf(fmaxf(0, sq0 / n - mean[0] * mean[0]));
    float s9 = sqrtf(fmaxf(0, sq9 / n - mean[9] * mean[9]));
    static const float B[15] = {1.0395f, 14.0836f, 2.4432f, 2.3639f, -2.0311f, 0.9129f, 0.3529f, 0.2558f,
                                0.3393f, 1.0491f, -0.3883f, 19.1945f, 2.9814f, 1.8688f, -18.0052f};
    float z = B[14] + B[0] * n / W + B[11] * s0 + B[12] * s9 + B[13] * (mx > 60 ? 60 : mx) / 60.0f;
    for (int i = 0; i < NF; i++) z += B[1 + i] * mean[i];
    return z;
  }
  CryFeatures _cf;
  float _buf[W][1 + NF];
  int _n = 0, _pos = 0, _since = 0;
  bool _hit = false;
  uint32_t _frames = 0, _hitAt = 0;
};
