// Chạy đúng mã cry.h của firmware trên máy tính.
//   cryfeat feat < f32le_16k_mono  -> mỗi khung 11 số float32: spl, f[0..9]
//   cryfeat det  < f32le_16k_mono  -> mỗi lần chấm điểm 1 dòng: "khung điểm khóc"
#include <cstdio>
#include <cstring>
#include "cry.h"

int main(int argc, char** argv) {
  bool det = argc > 1 && strcmp(argv[1], "det") == 0;
  static float x[CryFeatures::N];
  static CryFeatures cf;
  static CryDetector cd;
  long k = 0;
  float last = -1000;
  while (fread(x, sizeof(float), CryFeatures::N, stdin) == (size_t)CryFeatures::N) {
    if (det) {
      bool c = cd.frame(x);
      if (cd.score != last || c) printf("%ld %.4f %d\n", k, cd.score, c ? 1 : 0);
      last = cd.score;
    } else {
      cf.frame(x);
      float o[1 + CryFeatures::NF];
      o[0] = cf.spl;
      memcpy(o + 1, cf.f, sizeof(cf.f));
      fwrite(o, sizeof(float), 1 + CryFeatures::NF, stdout);
    }
    k++;
  }
  return 0;
}
