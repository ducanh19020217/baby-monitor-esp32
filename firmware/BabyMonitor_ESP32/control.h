#pragma once
// Logic thuần: không dùng thư viện Arduino để test được trên máy tính.
// Mọi hàm nhận `now` = millis(); phép trừ uint32_t nên không lỗi khi millis() tràn.
#include <math.h>
#include <stdint.h>

namespace cfg {
const uint32_t MIN_MS = 60000UL;
const uint32_t SOOTHE_MS      = 10 * MIN_MS;  // mỗi lần khóc dỗ 10 phút
const uint32_t SOOTHE_MAX_MS  = 25 * MIN_MS;  // khóc tiếp cũng không quá 25 phút/lượt
const uint32_t COOLDOWN_MS    = 5 * MIN_MS;   // nghỉ sau khi hết lượt
const uint32_t MANUAL_LOCK_MS = 15 * MIN_MS;  // tắt tay thì khóa tự động 15 phút
const uint32_t MANUAL_ON_MS   = 60 * MIN_MS;  // mặc định: đèn/nhạc bật tay tự tắt
const uint32_t CRY_ALERT_MS   = 5 * MIN_MS;   // còn khóc sau 5 phút thì báo
const uint32_t CRY_GAP_MS     = 10 * MIN_MS;  // im 10 phút thì coi là đợt khóc mới
const uint32_t PING_LOST_MS   = 30 * MIN_MS;  // mất tín hiệu điện thoại cũ
const uint32_t TEMP_REPEAT_MS = 30 * MIN_MS;  // nhắc lại cảnh báo nhiệt độ
const uint32_t FADE_MANUAL_MS = 600000UL;     // nhạc bật tay: nhỏ dần trong 10 phút cuối (không quá 1/3 giờ hẹn)
const uint32_t FADE_SOOTHE_MS = 120000UL;     // dỗ bé: nhỏ dần trong 2 phút cuối
const uint32_t PLAY_MS   = 120000UL;          // phát nhạc 2 phút thì ngừng để nghe
const uint32_t LISTEN_MS = 12000UL;           // nghe 12 giây
const uint8_t  SENSOR_FAILS   = 6;            // 6 lần x 10s
const float    TEMP_HYST      = 0.5f;
const uint32_t HUM_REPEAT_MS  = 6 * 60 * MIN_MS; // độ ẩm: nhắc lại mỗi 6 giờ
const float    HUM_HYST       = 3;
const float    TOUCH_LIGHT_MAX = 60;          // bật bằng chạm/nút không sáng quá mức này
const float    SOOTHE_LIGHT   = 20;           // % độ sáng khi dỗ bé
}

enum Event : uint8_t { EV_TEMP = 1, EV_SENSOR = 2, EV_CRY = 4, EV_PHONE = 8, EV_CRY_NEW = 16, EV_MIC = 32, EV_HUM = 64 };
enum Gesture : uint8_t { G_NONE, G_SINGLE, G_DOUBLE, G_HOLD_START, G_HOLD_END };

// ---- Chạm: 1 lần / 2 lần / giữ ----
class TouchGesture {
 public:
  Gesture update(bool raw, uint32_t now) {
    if (raw != _raw) { _raw = raw; _rawAt = now; }
    if (_raw != _down && now - _rawAt >= 40) {       // chống rung
      _down = _raw;
      if (_down) { _downAt = now; return G_NONE; }
      if (_holding) { _holding = false; _taps = 0; return G_HOLD_END; }
      _upAt = now;
      if (++_taps >= 2) { _taps = 0; return G_DOUBLE; }
      return G_NONE;
    }
    if (_down && !_holding && now - _downAt >= 1000) { _holding = true; _taps = 0; return G_HOLD_START; }
    if (!_down && !_raw && _taps == 1 && now - _upAt >= 300) { _taps = 0; return G_SINGLE; }
    return G_NONE;
  }
 private:
  bool _raw = false, _down = false, _holding = false;
  uint8_t _taps = 0;
  uint32_t _rawAt = 0, _downAt = 0, _upAt = 0;
};

// ---- Trạng thái đèn, nhạc, dỗ bé, cảnh báo ----
class Controller {
 public:
  // Cài đặt
  bool  autoEnabled = true;
  float brightness = 30;             // % khi bật đèn bằng tay
  float tempLow = 20, tempHigh = 28; // đổi được trên Blynk
  float humLow = 35, humHigh = 75;
  uint32_t manualOnMs = cfg::MANUAL_ON_MS;   // hẹn giờ tắt, đổi được

  // -- đầu ra --
  bool  soothing() const { return _soothing; }
  bool  lightOn()  const { return lightTarget() > 0; }
  bool  musicOn()  const { return _manualMusic || (_soothing && !_musicMuted); }
  bool  sootheMusic() const { return _soothing && !_musicMuted; }  // dùng bài dỗ bé hay bài bật tay
  bool  slowFade() const { return !_manualLight && _soothing; }   // sáng dần chậm khi dỗ
  float lightTarget() const {
    if (_manualLight) return brightness;
    return (_soothing && !_lightMuted) ? cfg::SOOTHE_LIGHT : 0;
  }
  uint8_t takeEvents() { uint8_t e = _events; _events = 0; return e; }

  // -- đầu vào --
  // Hệ số âm lượng 0..1: nhỏ dần trước khi nhạc tự tắt. Khóc lại thì về 1.
  float musicFade(uint32_t now) const {
    float f = 0;
    if (_manualMusic) {
      uint32_t w = cfg::FADE_MANUAL_MS < manualOnMs / 3 ? cfg::FADE_MANUAL_MS : manualOnMs / 3;
      f = tail(now - _musicAt, manualOnMs, w);
    }
    if (sootheMusic()) {
      float a = tail(now - _sootheUntilBase, cfg::SOOTHE_MS, cfg::FADE_SOOTHE_MS);
      float b = tail(now - _sootheStart, cfg::SOOTHE_MAX_MS, cfg::FADE_SOOTHE_MS);
      if (b < a) a = b;
      if (a > f) f = a;
    }
    return f;
  }
  // Trả về true nếu lệnh tự động được thực hiện
  bool onCry(uint32_t now, bool fromPhone = false) {
    trackCry(now);
    if (fromPhone) ping(now);
    if (!autoEnabled) return false;
    if (_soothing) { _sootheUntilBase = now; return true; }
    if (_locked && now - _lockAt < _lockLen) return false;
    startSoothe(now);
    return true;
  }
  void startSoothe(uint32_t now) {   // bấm tay: bỏ qua thời gian khóa
    _locked = false;
    _lightMuted = _musicMuted = false;
    if (!_soothing) _sootheStart = now;
    _soothing = true;
    _sootheUntilBase = now;
  }
  void stopSoothe(uint32_t now) {    // tắt tay: cả lượt dỗ và nhạc, giữ đèn bật tay
    _manualMusic = false;
    if (_soothing) endSoothe(now, cfg::MANUAL_LOCK_MS);
    else lock(now, cfg::MANUAL_LOCK_MS);
  }
  void setLight(bool on, uint32_t now) {
    if (on) { _manualLight = true; _lightAt = now; }
    else {
      _manualLight = false;
      if (_soothing) { _lightMuted = true; endIfAllMuted(now); }
    }
  }
  void setMusic(bool on, uint32_t now) {
    if (on) { _manualMusic = true; _musicAt = now; }
    else {
      _manualMusic = false;
      if (_soothing) { _musicMuted = true; endIfAllMuted(now); }
    }
  }
  void toggleLight(uint32_t now) {
    if (!lightOn() && brightness > cfg::TOUCH_LIGHT_MAX) brightness = cfg::TOUCH_LIGHT_MAX;
    setLight(!lightOn(), now);
  }
  void toggleMusic(uint32_t now) { setMusic(!musicOn(), now); }
  void setBrightness(float b) { brightness = b < 1 ? 1 : (b > 100 ? 100 : b); }
  void ping(uint32_t now) { _lastPing = now; _phoneLost = false; _phoneSeen = true; }

  void onTemp(float t, uint32_t now) {
    _fails = 0; _sensorLost = false;
    if (t < tempLow || t > tempHigh) {
      if (!_tempBad || now - _tempAt >= cfg::TEMP_REPEAT_MS) {
        _tempBad = true; _tempAt = now; _events |= EV_TEMP;
      }
    } else if (t >= tempLow + cfg::TEMP_HYST && t <= tempHigh - cfg::TEMP_HYST) _tempBad = false;
  }
  void onHum(float h, uint32_t now) {
    if (h < humLow || h > humHigh) {
      if (!_humBad || now - _humAt >= cfg::HUM_REPEAT_MS) { _humBad = true; _humAt = now; _events |= EV_HUM; }
    } else if (h >= humLow + cfg::HUM_HYST && h <= humHigh - cfg::HUM_HYST) _humBad = false;
  }
  void onSensorFail() {
    if (_fails < 255) _fails++;
    if (_fails >= cfg::SENSOR_FAILS && !_sensorLost) { _sensorLost = true; _events |= EV_SENSOR; }
  }

  void onMic(bool ok) {
    if (!ok && !_micLost) _events |= EV_MIC;
    _micLost = !ok;
  }

  void tick(uint32_t now) {
    if (_soothing && (now - _sootheUntilBase >= cfg::SOOTHE_MS || now - _sootheStart >= cfg::SOOTHE_MAX_MS))
      endSoothe(now, cfg::COOLDOWN_MS);
    if (_locked && now - _lockAt >= _lockLen) _locked = false;
    if (_manualLight && now - _lightAt >= manualOnMs) _manualLight = false;
    if (_manualMusic && now - _musicAt >= manualOnMs) _manualMusic = false;
    if (_crying && now - _cryLast >= cfg::CRY_GAP_MS) _crying = false;
    if (_phoneSeen && !_phoneLost && now - _lastPing >= cfg::PING_LOST_MS) { _phoneLost = true; _events |= EV_PHONE; }
  }

 private:
  static float tail(uint32_t age, uint32_t total, uint32_t w) {
    if (age >= total) return 0;
    uint32_t left = total - age;
    if (left >= w) return 1;
    float x = (float)left / w;
    return x * x;                    // bình phương: tai nghe nhỏ dần đều hơn
  }
  void lock(uint32_t now, uint32_t len) { _locked = true; _lockAt = now; _lockLen = len; }
  void endSoothe(uint32_t now, uint32_t len) {
    _soothing = _lightMuted = _musicMuted = false;
    lock(now, len);
  }
  void endIfAllMuted(uint32_t now) {
    if (_lightMuted && _musicMuted) endSoothe(now, cfg::MANUAL_LOCK_MS);
  }
  void trackCry(uint32_t now) {
    if (!_crying || now - _cryLast >= cfg::CRY_GAP_MS) { _crying = true; _cryFirst = now; _cryAlerted = false; _events |= EV_CRY_NEW; }
    _cryLast = now;
    if (!_cryAlerted && now - _cryFirst >= cfg::CRY_ALERT_MS) { _cryAlerted = true; _events |= EV_CRY; }
  }

  bool _soothing = false, _manualLight = false, _manualMusic = false;
  bool _lightMuted = false, _musicMuted = false, _locked = false;
  bool _crying = false, _cryAlerted = false, _tempBad = false, _sensorLost = false, _phoneLost = false;
  bool _phoneSeen = false, _micLost = false, _humBad = false;
  uint32_t _humAt = 0;
  uint8_t _fails = 0, _events = 0;
  uint32_t _sootheStart = 0, _sootheUntilBase = 0, _lockAt = 0, _lockLen = 0;
  uint32_t _lightAt = 0, _musicAt = 0, _cryFirst = 0, _cryLast = 0, _tempAt = 0, _lastPing = 0;
};

// ---- Bù nhiệt độ cảm biến: giữ nguyên lượng hơi nước, tính lại độ ẩm theo nhiệt độ mới (Magnus) ----
const float TEMP_OFFSET_MAX = 5;
inline float satVapor(float t) { return expf(17.62f * t / (243.12f + t)); }
inline void applyTempOffset(float off, float& t, float& h) {
  if (!(off >= -TEMP_OFFSET_MAX && off <= TEMP_OFFSET_MAX) || off == 0) return;
  float n = h * satVapor(t) / satVapor(t + off);
  t += off;
  h = n < 0 ? 0 : (n > 100 ? 100 : n);
}

// ---- Xen kẽ phát nhạc và nghe: mic không phân biệt được khi loa đang kêu ----
class ListenGate {
 public:
  // want: đang muốn phát nhạc; idle: loa đã tắt hẳn. Trả về true = phải tắt tiếng để nghe.
  bool update(bool want, bool idle, uint32_t now) {
    if (!want) { _mute = false; _playing = false; }
    else if (!_playing) { _playing = true; _playAt = now; _mute = false; }
    else if (!_mute && now - _playAt >= cfg::PLAY_MS) { _mute = true; _muteAt = now; }
    if (idle && !_idle) _idleAt = now;
    _idle = idle;
    _listen = idle && now - _idleAt >= 500;          // chờ hết tiếng vọng
    if (_mute && ((_idle && now - _idleAt >= cfg::LISTEN_MS + 500) || now - _muteAt >= 2 * cfg::LISTEN_MS)) resume(now);
    return _mute;
  }
  void heard(uint32_t now) { if (_mute) resume(now); }   // nghe thấy khóc: phát lại ngay
  bool listening() const { return _listen; }
 private:
  void resume(uint32_t now) { _mute = false; _playAt = now; _listen = false; }
  bool _mute = false, _playing = false, _idle = false, _listen = false;
  uint32_t _playAt = 0, _muteAt = 0, _idleAt = 0;
};
