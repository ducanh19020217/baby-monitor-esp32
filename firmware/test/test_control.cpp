// Chạy: g++ -std=c++17 -Wall -Wextra -o /tmp/t firmware/test/test_control.cpp && /tmp/t
#include "../BabyMonitor_ESP32/control.h"
#include "../BabyMonitor_ESP32/audio.h"
#include "../BabyMonitor_ESP32/display.h"
#include "../BabyMonitor_ESP32/clip.h"
#include <vector>
#include <cstdio>
#include <initializer_list>
static int bad = 0, n = 0;
#define CHECK(x) do { n++; if (!(x)) { bad++; printf("LOI dong %d: %s\n", __LINE__, #x); } } while (0)
const uint32_t M = 60000;
static int run(TouchGesture& g, uint32_t& t, bool down, uint32_t ms, Gesture want) {
  int c = 0; for (uint32_t e = t + ms; t != e; t += 10) if (g.update(down, t) == want) c++; return c;
}
struct MemSrc { std::vector<uint8_t> d; size_t p = 0; int rew = 0; bool rewind() { p = adpcm::HEADER; rew++; return true; }
  int read(uint8_t* b, int n) { int k = 0; while (k < n && p < d.size()) b[k++] = d[p++]; return k; } };
int main(int argc, char** argv) {
  if (argc > 2) {   // giải mã file do trình duyệt nén: in SNR so với PCM float gốc
    MemSrc m; FILE* f = fopen(argv[1], "rb"); int ch; while ((ch = fgetc(f)) != EOF) m.d.push_back(ch); fclose(f);
    uint32_t ns = adpcm::samples(m.d.data(), m.d.size()); CHECK(ns > 0);
    std::vector<float> ref(ns); f = fopen(argv[2], "rb"); CHECK(fread(ref.data(), 4, ns, f) == ns); fclose(f);
    adpcm::Decoder d; double se = 0, ss = 0;
    for (uint32_t k = 0; k < ns; k++) { uint8_t b = m.d[8 + k / 2]; float v = d.next(k & 1 ? b >> 4 : b & 15) / 32767.0f; se += (v - ref[k]) * (v - ref[k]); ss += ref[k] * ref[k]; }
    printf("SNR %.1f dB, %u mau, %d loi\n", 10 * log10(ss / se), ns, bad);
    ClipPlayer<MemSrc> p; CHECK(p.start(&m, ns, 22050)); float mx = 0; for (uint32_t k = 0; k < ns * 4; k++) { float v = fabsf(p.next()); if (v > mx) mx = v; }
    CHECK(p.ok() && m.rew >= 3 && mx <= 1); printf("lap %d lan, dinh %.2f, %d loi\n", m.rew, mx, bad); return bad;
  }
  { uint8_t h[8] = {'B','B','A','1',0x80,0x3E,0,0}; CHECK(adpcm::samples(h, 8 + 8000) == 16000); CHECK(!adpcm::samples(h, 8 + 7999)); CHECK(!adpcm::samples(h, 8)); h[0] = 'X'; CHECK(!adpcm::samples(h, 8 + 8000)); }
  { float t = 30, h = 50; applyTempOffset(0, t, h); CHECK(t == 30 && h == 50); applyTempOffset(-3, t, h); CHECK(fabsf(t - 27) < 0.001f); CHECK(h > 58 && h < 61); applyTempOffset(3, t, h); CHECK(fabsf(h - 50) < 0.01f);
    t = 30; h = 95; applyTempOffset(-5, t, h); CHECK(h == 100); t = 25; h = 60; applyTempOffset(NAN, t, h); CHECK(t == 25 && h == 60); applyTempOffset(9, t, h); CHECK(t == 25); }
  for (uint32_t t0 : {5000u, 4294967000u}) {   // nhỏ dần, kể cả khi millis() tràn số
  { Controller c; c.setMusic(true, t0); CHECK(c.musicFade(t0) == 1); CHECK(c.musicFade(t0 + 50*M) == 1);
    float p = 1; bool mono = true; for (uint32_t k = 50*M; k <= 60*M; k += 1000) { float f = c.musicFade(t0 + k); if (f > p) mono = false; p = f; }
    CHECK(mono); CHECK(p == 0); CHECK(fabsf(c.musicFade(t0 + 55*M) - 0.25f) < 0.001f); }
  { Controller c; c.manualOnMs = 15*M; c.setMusic(true, t0); CHECK(c.musicFade(t0 + 10*M) == 1); CHECK(c.musicFade(t0 + 11*M) < 1); }
  { Controller c; c.onCry(t0); CHECK(c.musicFade(t0 + 8*M) == 1); CHECK(fabsf(c.musicFade(t0 + 9*M) - 0.25f) < 0.001f);
    c.onCry(t0 + 9*M); CHECK(c.musicFade(t0 + 9*M) == 1); }
  { Controller c; c.setMusic(true, t0 - 1000); c.onCry(t0); CHECK(c.musicFade(t0 + 10*M - 1) == 1); c.stopSoothe(t0); CHECK(c.musicFade(t0) == 0); }
  }
  { Controller c; c.manualOnMs = 15 * M; c.setMusic(true, 1000); CHECK(!c.sootheMusic()); c.tick(1000 + 15 * M); CHECK(!c.musicOn()); c.onCry(2000000); CHECK(c.sootheMusic()); }
  { TouchGesture g; uint32_t t = 100000; run(g,t,0,200,G_NONE);
    int s = run(g,t,1,150,G_SINGLE); s += run(g,t,0,600,G_SINGLE); CHECK(s == 1); }
  { TouchGesture g; uint32_t t = 100000; run(g,t,0,200,G_NONE); run(g,t,1,150,G_NONE); run(g,t,0,150,G_NONE);
    int d = run(g,t,1,150,G_DOUBLE); uint32_t t2=t; TouchGesture h=g; d += run(g,t,0,600,G_DOUBLE); CHECK(d == 1);
    CHECK(run(h,t2,0,600,G_SINGLE) == 0); }
  { TouchGesture g; uint32_t t = 100000; run(g,t,0,200,G_NONE); CHECK(run(g,t,1,1500,G_HOLD_START) == 1); CHECK(run(g,t,0,600,G_HOLD_END) == 1); }
  { TouchGesture g; uint32_t t = 100000; run(g,t,0,200,G_NONE); run(g,t,1,20,G_NONE); CHECK(run(g,t,0,900,G_SINGLE) == 0); } // nhiễu 20ms
  for (uint32_t t0 : {1000u, 0xFFFFFFFFu - 2 * M}) {            // gồm cả lúc millis() tràn
    { Controller c; CHECK(c.onCry(t0)); CHECK(c.soothing() && c.lightOn() && c.musicOn());
      c.tick(t0 + 10*M - 1); CHECK(c.soothing()); c.tick(t0 + 10*M); CHECK(!c.soothing() && !c.lightOn() && !c.musicOn());
      CHECK(!c.onCry(t0 + 12*M)); CHECK(c.onCry(t0 + 15*M)); }
    { Controller c; uint32_t stop = 0; c.onCry(t0);                // khóc liên tục: trần 25 phút
      for (uint32_t k = 1; k < 40*M/1000; k++) { uint32_t t = t0 + k*1000; if (k % 60 == 0) c.onCry(t); c.tick(t); if (!c.soothing() && !stop) stop = t; }
      CHECK(stop - t0 == 25*M); }
    { Controller c; c.setLight(true, t0); c.onCry(t0); c.tick(t0+10*M); CHECK(c.lightOn() && !c.musicOn()); // đèn bật tay còn nguyên
      c.tick(t0 + 60*M); CHECK(!c.lightOn()); }
    { Controller c; c.onCry(t0); c.toggleLight(t0+M); CHECK(!c.lightOn() && c.musicOn());
      c.onCry(t0+2*M); CHECK(!c.lightOn());                                      // khóc tiếp không bật lại đèn
      c.toggleMusic(t0+3*M); CHECK(!c.soothing()); CHECK(!c.onCry(t0+17*M)); CHECK(c.onCry(t0+18*M)); }
    { Controller c; c.onCry(t0); c.stopSoothe(t0+M); CHECK(!c.onCry(t0+10*M)); c.startSoothe(t0+11*M); CHECK(c.soothing()); }
    { Controller c; c.toggleLight(t0); CHECK(c.lightOn() && !c.musicOn()); c.toggleMusic(t0); c.toggleLight(t0); CHECK(!c.lightOn() && c.musicOn()); }
    { Controller c; c.autoEnabled = false; CHECK(!c.onCry(t0)); for (int k=1;k<=5;k++) { c.onCry(t0+k*M); c.tick(t0+k*M);} 
      CHECK(c.takeEvents() == (EV_CRY | EV_CRY_NEW)); c.onCry(t0+6*M); CHECK(c.takeEvents() == 0); }    // vẫn báo khóc, chỉ 1 lần
    { Controller c; c.onCry(t0); c.takeEvents(); c.tick(t0+90*M); CHECK(!c.takeEvents()); c.onMic(false); c.onMic(false); CHECK(c.takeEvents()==EV_MIC); }
    { Controller c; c.ping(t0); c.tick(t0+30*M); CHECK(c.takeEvents() == EV_PHONE); c.tick(t0+31*M); CHECK(!c.takeEvents());
      c.ping(t0+32*M); c.tick(t0+62*M); CHECK(c.takeEvents() == EV_PHONE); }
    { Controller c; c.onTemp(29,t0); CHECK(c.takeEvents()==EV_TEMP); c.onTemp(29,t0+M); CHECK(!c.takeEvents());
      c.onTemp(29,t0+30*M); CHECK(c.takeEvents()==EV_TEMP); c.onTemp(27.8f,t0+31*M); c.onTemp(28.1f,t0+32*M); CHECK(!c.takeEvents());
      c.onTemp(25,t0+33*M); c.onTemp(19,t0+34*M); CHECK(c.takeEvents()==EV_TEMP); }
    { Controller c; for (int i=0;i<5;i++) c.onSensorFail(); CHECK(!c.takeEvents()); c.onSensorFail(); CHECK(c.takeEvents()==EV_SENSOR); }
  }
  for (uint32_t t0 : {1000u, 0xFFFFFFFFu - 60000u}) {           // loa kêu thì không nghe; mỗi 2 phút nghe 12 giây
    ListenGate g; uint32_t lis = 0, bad1 = 0, mutes = 0, off = t0; bool idle = true, pm = false;
    for (uint32_t k = 0; k < 300000; k += 10) { uint32_t t = t0 + k; bool m = g.update(true, idle, t);
      if (m && !pm) { mutes++; off = t; } pm = m; idle = m && t - off > 2500;
      if (g.listening()) { lis += 10; if (!m && k > 1000) bad1++; } }
    CHECK(mutes == 2); CHECK(bad1 <= 2); CHECK(lis >= 2 * 11500 && lis <= 2 * 12600);
    g.update(false, true, t0 + 400000); g.update(false, true, t0 + 401000); CHECK(g.listening());
  }
  for (uint32_t t0 : {1000u, 0xFFFFFFFFu - 2 * M}) {
    { Controller c; c.onHum(80,t0); CHECK(c.takeEvents()==EV_HUM); c.onHum(80,t0+60*M); CHECK(!c.takeEvents()); c.onHum(80,t0+360*M); CHECK(c.takeEvents()==EV_HUM);
      c.onHum(74,t0+361*M); c.onHum(76,t0+362*M); CHECK(!c.takeEvents()); c.onHum(60,t0+363*M); c.onHum(30,t0+364*M); CHECK(c.takeEvents()==EV_HUM); }
    { Controller c; c.setBrightness(100); c.toggleLight(t0); CHECK(c.lightTarget()==60); c.setBrightness(100); CHECK(c.lightTarget()==100); }
    { Controller c; c.onCry(t0); CHECK(c.lightTarget()==20); }
    { DisplayLogic d; uint8_t s[4]; CHECK(d.render(t0,27.5f,65,s)==-1 && s[0]==0); d.show(t0);
      CHECK(d.render(t0+100,27.5f,65,s)==2); CHECK(s[0]==0x5B && s[1]==(0x07|0x80) && s[2]==0x6D && s[3]==0x39);
      CHECK(d.render(t0+5000,27.5f,65,s)==2 && s[0]==0x7D && s[1]==0x6D && s[2]==0 && s[3]==0x76);
      CHECK(d.render(t0+10000,27.5f,65,s)==-1); d.always=true; CHECK(d.render(t0+20000,27.5f,65,s)==0); }
  }
  { uint8_t s[4]; DisplayLogic::temp(NAN,s); CHECK(s[0]==0x40 && s[3]==0x40); DisplayLogic::temp(9.96f,s); CHECK(s[0]==0x06 && s[1]==0xBF && s[2]==0x3F);
    DisplayLogic::temp(5,s); CHECK(s[0]==0); DisplayLogic::temp(-3,s); CHECK(s[1]==0x40); DisplayLogic::hum(100,s); CHECK(s[0]==6 && s[2]==0x3F && s[3]==0x76); DisplayLogic::hum(NAN,s); CHECK(s[2]==0x40); }
  for (int tr = 1; tr <= 3; tr++) { SoundGen s; float mx=0; double e=0; const int N=22050*35;
    for (int i=0;i<N;i++){float v=s.next(tr); if(fabsf(v)>mx)mx=fabsf(v); e+=v*v;} CHECK(mx<=1.0f && mx>0.2f); printf("bai %d: dinh %.2f rms %.3f\n",tr,mx,sqrt(e/N)); }
  printf("%d kiem tra, %d loi\n", n, bad); return bad != 0;
}
