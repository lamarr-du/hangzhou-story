#include "legend.h"
int cuts[] = {0,  0,  4,  9,  12, 16, 20, 24, 29, 32, 36,  40,  44,  48,  53,  56,
              60, 64, 68, 72, 76, 80, 85, 88, 92, 96, 100, 104, 108, 112, 115, 120};
void draw() {
  state = ID * 331;
  autoFog = true;
  reflectOn = false;
  mist = .002;
  fade = 1;
  ripple = 0;
  fill(dep.begin(), dep.end(), 0.f);
  fill(wet.begin(), wet.end(), 0);
  switch (ID) {
  case 1:
  case 2:
  case 30:
    lake();
    break;
  case 7:
    isles();
    break;
  case 24:
    surfCut();
    break;
  case 25:
    stadium(u, false);
    break;
  case 26:
    sunMoon();
    break;
  case 27:
  case 28:
    network();
    break;
  case 13:
  case 14:
  case 16:
  case 19:
    canal();
    break;
  case 15:
    silk();
    break;
  case 17:
    noodles();
    break;
  case 8:
  case 9:
  case 10:
  case 18:
  case 20:
    river();
    break;
  case 11:
    field();
    break;
  case 12:
    cong();
    break;
  case 3:
    road();
    break;
  case 4:
    tea();
    break;
  case 5:
    wok();
    break;
  case 6:
    forest();
    break;
  case 21:
  case 22:
  case 23:
    bore();
    break;
  case 29:
    urban();
    break;
  }
}
float tint[1024][1024];
int main(int argc, char **argv) {
#ifdef _WIN32
  if (_setmode(_fileno(stdout), _O_BINARY) == -1) return 2;
#endif
  if (argc < 5)
    return 1;
  W = atoi(argv[1]);
  S = W / 1920.f;
  H = W * 9 / 16;
  canvas.resize(W * H);
  dep.resize(W * H);
  wet.resize(W * H);
  vector<unsigned char> rgb(W * H * 3);
  initNoise();
  for (int j = 0; j < 1024; j++)
    for (int i = 0; i < 1024; i++)
      tint[j][i] = lut[j][i] * 9 + fb[j][i] * 3;
  for (frame = atoi(argv[2]); frame < atoi(argv[3]); frame += atoi(argv[4])) {
    T = frame / 30.f;
    ID = upper_bound(cuts + 1, cuts + 32, T) - cuts - 1;
    duration = cuts[ID + 1] - cuts[ID];
    t = T - cuts[ID];
    u = t / duration;
    draw();
    lettering();
    for (int y = 0; y < H; y++) {
      float v = 1.06 - .36 * sq(float(y) / H - .445f);
      for (int x = 0; x < W; x++) {
        int k = y * W + x;
        C l = canvas[k];
        float a = fade * (v - .44f * sq(float(x) / W - .5f)), b = tint[y & 1023][x & 1023];
        auto out = [&](float c) { return (unsigned char)clamp((c + b) * a, 0.f, 255.f); };
        rgb[3 * k] = out(l.x);
        rgb[3 * k + 1] = out(l.y);
        rgb[3 * k + 2] = out(l.z);
      }
    }
    fwrite(rgb.data(), 1, W * H * 3, stdout);
  }
}
