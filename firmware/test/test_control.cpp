// Chạy: g++ -std=c++17 -Wall -Wextra -o /tmp/t firmware/test/test_control.cpp && /tmp/t
#include "../BabyMonitor_ESP32/control.h"
#include "../BabyMonitor_ESP32/audio.h"
#include <cstdio>
#include <initializer_list>
static int bad = 0, n = 0;
#define CHECK(x) do { n++; if (!(x)) { bad++; printf("LOI dong %d: %s\n", __LINE__, #x); } } while (0)
const uint32_t M = 60000;
static int run(TouchGesture& g, uint32_t& t, bool down, uint32_t ms, Gesture want) {
  int c = 0; for (uint32_t e = t + ms; t != e; t += 10) if (g.update(down, t) == want) c++; return c;
}
int main() {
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
  for (int tr = 1; tr <= 3; tr++) { SoundGen s; float mx=0; double e=0; const int N=22050*35;
    for (int i=0;i<N;i++){float v=s.next(tr); if(fabsf(v)>mx)mx=fabsf(v); e+=v*v;} CHECK(mx<=1.0f && mx>0.2f); printf("bai %d: dinh %.2f rms %.3f\n",tr,mx,sqrt(e/N)); }
  printf("%d kiem tra, %d loi\n", n, bad); return bad != 0;
}
