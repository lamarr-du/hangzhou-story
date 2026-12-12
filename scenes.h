// The bore. Horizontal flow in camera coordinates, with wind-blown spray.
void bore() {
  bool head = ID == 21, sideShot = ID == 22, crash = ID == 23, over = ID == 24;
  float phase = head ? u : sideShot ? 1 + u : crash ? 2 + u : 3 + u;
  camera({0, 2, 0}, {0, head ? .2f : sideShot ? .55f : crash ? 1.29f : -2.f, 8}, .85);
  Sky s = dawn;
  s.top = 0x284d65;
  s.x = .23;
  s.y = .51;
  sky(s, true, .06 * u);
  hills(s, 3, .081, -.1 * u);
  float a1 = crash ? ramp(.04, .59, u) : 0;
  float slope = head ? -.027 : sideShot ? -.59 : crash ? .178 : .6;
  float offset = head       ? .44 + .36 * u
                 : sideShot ? .679f + .18f * u
                 : crash    ? .72f + .09f * u
                            : .4 + u * .3;
  float size = head ? .14 + .15 * u : sideShot ? .47 : crash ? .57 : .27 - .2 * u;
  float flow = (sideShot ? u * 600 : head ? u * 36 : crash ? u * 88 : u * 390);
  C light{255, 248, 215};
  for (int i = 0; i < W; i++) {
    float x = float(i) / W, xx = x * W / H;
    float pivot = .67 - .17 * u;
    float mound = fall(sq((x - pivot) * 7));
    float b = offset + slope * (x - .5) + .047f * f(x * 490 + flow, 30 * T);
    float amp = size * (.36f + .36f * f(x * 716 + flow, 44 * T) + .1f * f(x * 89 + flow, 9 * T) +
                        .06f * n(x * 350 + flow, T * 22)) +
                a1 * mound * (.42 - .22 * u);
    if (over)
      amp = size * .7;
    float rim = b - amp;
    float r = .019f * size;
    float loc = x * 970 + flow * 1.7;
    for (int j = 0; j < H; j++) {
      float y = float(j) / H, h = (y - hor / H), d = (b - y) / size, e = y - rim;
      float z = over ? y * 740 - T * 145 : y * 1300 - T * 280;
      float a = f(loc * .71, z * .53), p = f(loc * 1.1 + a * 47, z * 1.2 + a * 38);
      float q = n(loc * .4, z * .25);
      float foam = a + .4f * p + .18f * q;
      float glint = fall(sq((x - .25) * 7));
      C l = mix(col(0x99b6b8), col(0x093c54), sat(h * 1.69f + .15f)) + a * 41 +
            sunC * (glint * sat((a - .23) * 5) * .87);
      if (j < hor)
        l = canvas[j * W + i];
      if (e > -.075f || over) {
        float depth = sat((e + foam * size * .031) / (amp + .005f));
        float surf = fall(25 * sq(d + .08f + .17f * a));
        C sea = mix(col(0x7db7b2), col(0x0c3849), sat(.48 + depth * .5 + foam));
        C white = mix(col(0x70a6b4), light, sat(.89f - depth * .51f + foam * .86f + glint * .26f));
        float cover = sm(1.2f + foam * 1.55f - 1.57f * depth + surf * 1.09f);
        if (over)
          cover = sm(.4 + foam * 1.9 + .78 * surf - .24 * abs(d));
        C wave = mix(sea, white, cover);
        float amount = ramp(-.056, .017, e + foam * size * .105) * ramp(-.44, -.09, d + foam * .26);
        if (over)
          amount = 1;
        l = mix(l, wave, amount);
        if (crash && j >= hor)
          l = l + light * (.23f * a1 * mound * fall(sq((e - .13) * 4)));
      }
      canvas[j * W + i] = l;
    }
  }
  if (crash) {
    C k = col(0x2c4951);
    float y = H * .68;
    flat(.74 * W, y, W, H * .55, W, H, k);
    flat(.74 * W, y, .9 * W, H, W, H, k);
    for (int j = 0; j < 10; j++)
      line(.74 * W, y + j * S, W, H * .55 + j * S, 2 * S, col(0x998a78));
  }
  state = 889;
  for (int j = 0; j < (crash ? 26000 : 9300); j++) {
    float v = fmod(rnd() + u * (crash ? .82 : 1.6), 1.f);
    float x = randf(-.05, 1.05), radius = randf(.25, 2.75);
    float m = crash ? fall(sq((x - .67 + .17 * u) * 7)) : 0;
    float y = offset + slope * (x - .5);
    float ht = size * randf(.03, .72) + a1 * m * randf(.02, .75);
    float xx = x - v * ht * (.095 + rnd() * .29);
    float yy = y - ht * (4 * v * (1 - v)) + .07 * n(j * 12, 4);
    dot2(xx * W, yy * H, radius * S, radius * S * (1 + v), light, randf(.12, .87) * (1 - v * v));
  }
  if (!over)
    glow(sunX, sunY, .45 * H, {247, 166, 88}, .39);
  if (crash)
    for (int i = 0; i < 30; i++) {
      float a = rnd(), b = rnd();
      dot2(a * W, (b + .21 * u) * H, S * randf(2, 17), S * randf(6, 22), light, .24 * a1, 1);
    }
}
struct Flare {
  P a;
  float size;
  C c;
};
vector<Flare> lights;
void pointLight(V v, float size, C c) {
  P p = proj(v);
  if (p.z <= 0 || p.x < 0 || p.y < 0 || p.x >= W || p.y >= H)
    return;
  lights.push_back({p, size * S, c});
}
void bloom() {
  for (auto &i : lights) {
    P p = i.a;
    int j = int(p.y) * W + int(p.x);
    if (dep[j] < p.z * 1.04f)
      glow(p.x, p.y, i.size, i.c, .74);
  }
  lights.clear();
}
const C gold = {345, 175, 57}, ice = {94, 193, 255};
void cityline(float z, float h, float center = 0) {
  state = 329;
  for (int j = 0; j < 96; j++) {
    float x = randf(-94, 94) + center, d = z + randf(0, 28), w = randf(2.2, 6.9), height = randf(3, h);
    if (fabsf(x) < 9)
      height *= .67;
    V o{x, 0, d};
    C c = mix(col(0x040e23), col(0x235379), rnd() * .82);
    block(o, w, height, w, c);
    V p = o + V{-w * .474f, 0, -w * .505f};
    V b = p + up * (height - .03f);
    C l = mix(gold, ice, float(rnd() > .66)) * randf(.72, 1.17);
    if (j % 4 == 0) {
      block(o + up * height, w * .65, .74, w * .65, c);
      rod(o + up * height, o + up * (height + 2.7), .062, c);
      pointLight(o + up * (height + 2.7), 11, {255, 23, 13});
    }
    if (j % 3) {
      rod(p, b, .071, l * .53);
      rod(b, b + V{w * .95f, 0, 0}, .105, l);
      pointLight(b, 21, l);
    }
    int rows = height / .49f, nx = w / .45f;
    for (int r = 0; r < rows; r++) {
      V a = p + up * (.28f + .48 * r);
      if (j % 5 == 0) {
        rod(a, a + V{.94f * w, 0, 0}, .097, l * (.33 + .21 * sin(T * 2.5 + r * .225)));
        continue;
      }
      for (int k = 0; k < nx; k++) {
        float v = rnd();
        if (v > .37)
          continue;
        V aa = a + V{k * .433f, 0, 0};
        rod(aa, aa + V{.29, 0, 0}, .166, l * (.42 + v * 1.46));
      }
    }
  }
  V p{center - 82, .57, z - 9};
  block({center, 0, z - 9}, 163, .58, 1, col(0x102336));
  rod(p, p + V{164, 0, 0}, .11, gold);
  for (int i = 0; i < 105; i++) {
    V a = p + V{rnd() * 153, 0, -.54};
    pointLight(a, randf(12, 39), gold);
    rod(a, a + up * .15, .23, gold);
  }
}
void bridgeNight() {
  for (int h : {-1, 1}) {
    V p{0, 1.6, 0}, a{1, .016, .35}, b{-1.28, 0, 3.66};
    p = p + b * (.5 * h) + V{0, 0, 23};
    if (h == -1)
      box(p, a * 98, up * .38, b, col(0x283b4f));
    rod(p - a * 48 + up * .45, p + a * 48 + up * .45, .09, gold);
    for (int i = -4; i <= 4; i++) {
      V o = p + a * (i * 10.5);
      rod(o + up * .55, o - up * 3, .6, col(0x26364b));
    }
    for (float z : {-13.f, 13.f}) {
      V o = p + a * z, top = o + up * 10.2 + V{0, 0, -h * 1.44f};
      rod(o, top, .51, col(0xbb8d63));
      rod(o + up * .8, top, .15, gold);
      pointLight(top, 43, gold);
      for (int i = -12; i <= 12; i++)
        rod(top - up * (abs(i) * .24), o + a * (i * 1.067) + up * .48, .043, i % 2 ? gold : ice * .8);
    }
    for (int i = 0; i < 102; i++) {
      V o = p + a * (fmod(i * 2.33 + T * 2.15 * h, 66) - 33) + up * .62;
      C c = h == 1 ? C{472, 64, 14} : C{425, 351, 196};
      rod(o, o + a * randf(.21, 1.15), .065, c);
      if (i % 4 == 0)
        pointLight(o, 12, c);
    }
  }
}
void urban() {
  camera({-4 + u * 9, 5 + u * 4, -3 - u * 7}, {2, 5.55f + u * 2, 42}, .8);
  Sky s = night;
  s.r = 0;
  sky(s, true, .03 * u);
  mist = .0025;
  fog = col(0x255488);
  cityline(61, 23);
  bridgeNight();
  pond(1.63, .29);
  bloom();
  if (u > .63) {
    float z = ramp(.63, 1, u);
    for (C &l : canvas)
      l = mix(l, C{9, 20, 46}, z * .88);
    float x = W * .508, y = H * .158f;
    for (int i = 0; i < 380; i++) {
      float a = randf(0, TAU) + z * 1.18, r = randf(.08, 1) * H * (1 - z * .949f);
      dot2(x + r * cosf(a), y + r * sinf(a), 2.6 * S, 2.6 * S, gold, z, 2);
    }
    glow(x, y, H * .31, col(0xffdf87), z * .61);
    dot2(x, y, H * .07 * z, H * .07 * z, col(0xfff4d5), z);
  }
}
// Natural scenery
void veils(float y, float r, float alpha, C color = col(0xfff6da), int speed = 1) {
  int y0 = max(0, int((y - r) * H)), y1 = min(H, int((y + r) * H));
  for (int j = y0; j < y1; j++) {
    float m = alpha * sq(1 - sq((j - y * H) / (r * H)));
    for (int i = 0; i < W; i++) {
      float p = f(float(i) / W * 570 + T * 24 * speed, float(j) / H * 760 - T * 20 * speed);
      int k = j * W + i;
      canvas[k] = mix(canvas[k], color, sat((.56f + .85f * p) * m));
    }
  }
}
void house(V, V, float, float, bool);
// Silhouette breakup for leaves and needles, keyed to world-space positions.
void canopyLight(float distance, float rate) {
  copyBuf = canvas;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int k = y * W + x;
      if (dep[k] < 1.f / distance)
        continue;
      V a = reconstruct(x, y, dep[k]);
      V p = a * rate;
      float g = f(p.x * 83 + p.z * 98, p.y * 251), w = n(3 * p.x + 2 * p.z, p.y * 4);
      float v = n(p.z * 6 + p.y * 3, p.x * 7);
      int X = clamp(int(x + (g + v) * S * 5), 0, W - 1), Y = clamp(int(y + (w + g) * S * 7), 0, H - 1);
      C c = mix(copyBuf[k], copyBuf[Y * W + X], .57f);
      canvas[k] = c * (.98f + .28f * g + .26f * v + .29f * w);
    }
}
void tea() {
  camera({-4 + 6 * u, 3.15f + u * u * 6, -12 + 13 * u}, {2, 1.6f + u * 1.7f, 16 + u * 7}, .77,
         .054 * cos(3 * u));
  sky(dawn, false, .054 * u);
  hills(dawn, 5, .29, .071 * u);
  mist = .018;
  fog = col(0xdde2ba);
  auto height = [](float x, float z) {
    return 1.23 * sinf(x * .208f + z * .098f) + .91f * cosf(z * .206f - x * .044f) + .043f * z;
  };
  auto A = [&](float j, float i, float a) {
    float z = i * .45f;
    float x = j * 1.88f + 2.4f * sinf(i * .042f) + .79f * cosf(a);
    return V{x, float(height(x, z)) + .31f + .69f * sinf(a) + n(i, j) * .11f, z};
  };
  state = 424;
  for (int j = -20; j < 21; j++)
    for (int i = -29; i < 115; i++) {
      state = hash1((j + 22) * 1200 + i + 553);
      V o = A(j, i, 1.58);
      if (dot(o - eye, axisZ) < .4f)
        continue;
      if (fabsf(dot(o - eye, side)) > dot(o - eye, axisZ) * .84f + 4)
        continue;
      V a = o - up * 1.17f, k{1.35, 0, 0};
      quad(a - k, a + k, a + k + V{0, 0, 1.34}, a - k + V{0, 0, 1.34}, col(0x664421));
      for (int q = 0; q < 7; q++) {
        float g = q * PI / 7;
        V p = A(j, i, g), b = A(j, i, g + PI / 7), c = A(j, i + 1, g + PI / 7), d = A(j, i + 1, g);
        float l = sat(.089f + .60f * sinf(g - .32f) + .077f * o.y + .22f * n(i, j * 8 + q) +
                      .27f * f(p.x * 16, p.z * 16));
        C leaf = mix(col(0x0d4228), col(0x91b338), l);
        quad(p, b, c, d, leaf);
        tri(p, d, A(j, i + 1, g + PI / 7), leaf * .94);
        if (o.z - eye.z < 42) {
          for (int h = 0; h < 10; h++) {
            float a = rnd(), v = rnd();
            V x = mix(mix(p, b, a), mix(d, c, a), v);
            V D = spin(randf(0, TAU));
            C hue = leaf * randf(.69, 1.3);
            crown(x, .086f, leaf * .83f, .93);
            V q = x + D * randf(.04, .17) + up * randf(.06, .207) + k * (.015f * sinf(T * 2 + o.z));
            V m = mix(x, q, .42f) + up * .017f, Z = cross(D, up) * randf(.024, .056);
            for (int j : {-1, 1}) {
              V w = m + Z * j - up * .011;
              tri(x, w, q, hue * (1 + .19 * j));
              tri(x, m, q, hue);
            }
            if (h % 3 == 1)
              rod(x, q, .008f, hue * 1.26f);
          }
        }
      }
    }
  state = 191;
  for (int i = -6; i <= 6; i++) {
    float x = i * 4.9, z = 37 + 2.2f * sinf(x * .47f);
    V p{x, float(height(x, z)), z};
    if (i % 3 != 0)
      house(p - up * .73, north * -1, 4.39f, randf(3.75, 4.55), false);
    float dx = x + 2.41f;
    tree({dx, float(height(dx, z)), z}, randf(3, 6.94), col(0x305832));
    for (int k = 0; k < 3; k++)
      tree({x + randf(-3.42, 3.42), float(height(dx, z)), z + 5.64f}, randf(5.68, 8.42), col(0x264d3b));
  }
  canopyLight(34, 7);
  grainStone(86, .147, 53);
  soften(.49);
  glow(sunX, sunY, H * .51, {245, 191, 75}, .61);
}
void studio(C a, C b) {
  for (int j = 0; j < H; j++) {
    C c = mix(a, b, j * 1.f / H);
    for (int i = 0; i < W; i++)
      canvas[j * W + i] = c + f(430.f * i / W, 230.f * j / H) * 8;
  }
  for (int i = 0; i < 54; i++) {
    float x = randf(-.02, 1.02), y = rnd(), r = randf(.008, .17) * H;
    dot2(W * x, H * y, r, r, {255, 182, 91}, randf(.018, .14), 2);
  }
}
#include "culinary.h"
void forest() {
  float v = ramp(.11, .95, u);
  camera({-1 + u * 3, 2 + 32 * v, -4 + u * 9}, {1, 18 + v * 12, 26}, .69, -.14 + v * .15);
  Sky s = blue;
  s.x = .38;
  s.y = .48;
  sky(s, false, .12 * u);
  hills(s, 6, .38, .066 * u, .24);
  fog = col(0xbbcdb2);
  mist = .032;
  for (int i = 0; i < 164; i++) {
    float x = randf(-27, 25), z = randf(2, 51), h = randf(13, 27);
    if (z < 18 && fabsf(x) < 10)
      x += x > 0 ? 10 : -10;
    V a{x, -1, z}, b = a + up * h;
    C c = col(0x352b22);
    tube(a, b, h * .031f, .021f, c, 12);
    for (int k = 0; k < 31; k++) {
      float v = (k + .15f) / 31.f;
      V d = spin(k * 2.398f + i * .81f), L = cross(d, up);
      V p = b - up * (h * v * .579f);
      float span = h * (.038f + .141f * v) * randf(.64f, 1.21f);
      V end = p + d * span + up * (.038f * h * (1.12f - v));
      rod(p, end, h * .004f, c, .014f);
      V last = p;
      for (int j = 1; j < 10; j++) {
        float g = j * .1f;
        V m = mix(p, end, g) - up * (.111f * span * sinf(PI * g));
        rod(last, m, h * .004f * (1 - g), c, h * .003f * (1 - g));
        last = m;
      }
      C fern = mix(col(0x0d3428), col(0x81a442), .28f + .41f * rnd() - .27f * v);
      for (int j = 0; j < 9; j++) {
        float z = .14f + j * .105f;
        V o = mix(p, end, z) - up * (.111f * span * sinf(PI * z));
        float w = .35f * span * (1.29f - z);
        V r = o + L * ((j % 2 ? 1 : -1) * w) + d * .23f * span + up * (randf(.05, .41) * w);
        rod(o, r, .039, c, .012);
        C hue = fern * randf(.69, 1.43);
        crown(o, .184f * span, hue * .86f, .56f);
        for (int m = 0; m < 10; m++) {
          V y = mix(o, r, m * .099f);
          float rad = span * randf(.026f, .093f);
          V a = y + spin(m * 2.4) * rad * 1.22;
          crown(a, rad, hue * (.84f + .033f * m), randf(.59, 1));
          if (i % 3 != 1)
            rod(y, a + up * rad * 1.75f, rad * .79f, hue * 1.43, .012f);
        }
      }
    }
  }
  canopyLight(54, 2.53f);
  grainStone(19, .215, 49);
  soften(.56);
  glow(.38 * W, .18 * H, .59 * H, {255, 211, 122}, .81);
  veils(.1 + .45 * v, .52, .43 + .7 * sin(v * PI), col(0xfff7dd));
  veils(hor / H, .25, .93f * ramp(.64f, .95f, v), col(0xbdded7));
  for (int j = 0; j < 140; j++)
    dot2(rnd() * W, fmod(rnd() + u * .48, 1.) * H, S * 2, S * 2, col(0xffeb96), .6);
}
void archBridge(V o, int num, float R, float deep, bool rail, C c) {
  V Z{0, 0, deep};
  for (int l = -num / 2; l <= num / 2; l++) {
    float h = (1 - .35 * abs(l) / max(1.f, num / 2.f)) * R;
    V center = o + V{l * R * 2.38f, 0, 0};
    auto stone = [&](float i, float b) {
      float a = PI * i / 48;
      return center + V{-R * cosf(a) * b, (h * sinf(a) + .08f * R) * b, 0};
    };
    auto way = [&](float x) { return V{x, R * (1.6f - .787f * sq((x - o.x) / (num * R * 1.19f))), o.z}; };
    for (int i = 0; i < 48; i++) {
      V p = stone(i, 1), q = stone(i + 1, 1), a = stone(i, 1.17), b = stone(i + 1, 1.17);
      quad(p, q, q + Z, p + Z, c * .48);
      quad(p, q, b, a, c * randf(1.07, 1.52));
      V x = way(a.x), y = way(b.x);
      quad(a, b, y, x, c * randf(.92, 1.02));
      quad(x, y, y + Z, x + Z, c * 1.54);
      rod(a, b, R * .025, c * .73);
      for (int j = 0; j < 4; j++) {
        float v = j * .25;
        V P = mix(a, x, v), Q = mix(b, y, v);
        rod(P, Q, .011 * R, c * .72);
      }
    }
    for (int j = -1; j < 2; j += 2) {
      V a = center + V{j * R * 1.17f, 0, 0}, b = a + V{j * .023f * R, 0, 0};
      V m = center + V{j * R, 0, 0};
      quad(m, b, way(b.x), way(m.x), c * .98);
      block(m + V{j * .097f * R, 0, deep * .5f}, .195f * R, .17 * R, deep, c * .83);
    }
    for (int j = 0; j < 12; j++) {
      float x = center.x + (j / 6.f - 1) * 1.19 * R;
      V a = way(x), b = way(x + R * .199), U = up * R * (rail ? .243 : .12);
      for (int k = 0; k < 2; k++) {
        V p = a + Z * k, q = b + Z * k;
        rod(p, p + U * 1.18, R * .05, c * 1.3);
        rod(p + U, q + U, .043 * R, c * 1.6);
        rod(p + U * .48, q + U * .48, .071 * R, c * 1.26);
        rod(p, q, .096 * R, c * 1.18);
      }
      if (l == 0 && j == 8) {
        stroll(o - east * (.52 * R) + Z * .43f, east, .62, .81, .15, col(0xbd3924),
               [&](V p) { return way(p.x).y; });
      }
    }
  }
}

void hillside(V p, float size, C c, float lift, bool reflect) {
  crown(p, size, c, lift);
  if (reflect)
    crown(p, size, c, lift, true);
}
void river() {
  bool misty = ID == 8, narrow = ID == 9, print = ID == 10, quiet = ID == 18, reeds = ID == 20;
  float u1 = u * .86;
  Sky s = quiet ? dusk : reeds ? blue : misty ? blue : dawn;
  if (reeds) {
    s.top = 0x314e5f;
    s.middle = 0x88a6aa;
    s.low = 0xffdbab;
    s.x = .23;
  }
  if (misty) {
    s.x = .68;
    s.y = .48;
    s.sea = 0x366b7c;
  }
  if (narrow)
    camera({-2 + 4 * u, 2.2f + 3 * u * u, -11 + u * 22}, {float(sin(3.6 * u) * 4), 4.9f, 29}, .72,
           .038 * sin(u * 6));
  else if (print)
    camera({-12 + 24 * u, 11, 0}, {-12 + 24 * u, 5, 46}, .91);
  else if (quiet)
    camera({2 + 4 * u, 1.09f + 1.66f * u, -6 - 6 * u}, {1, 2, 26}, .76);
  else if (reeds)
    camera({1 - u, 1.6, 0}, {0, .77f, 20}, .76 + .48 * u);
  else
    camera({-6 + u * 7, 1.3, -4}, {0, 2, 16}, 1.03);
  sky(s, true, print ? -.13 * u : -.04 * u);
  hills(s, 7,
        narrow  ? .48
        : print ? .298
        : reeds ? .09
                : .32,
        print ? .42 * u : .075 * u, narrow ? .86 : .33, ID * 6);
  mist = misty ? .018 : .007;
  state = 749;
  if (print || narrow) {
    for (int j : {-1, 1})
      for (int k = 0; k < 13; k++) {
        float z = k * 7 + 3;
        V o{j * randf(19, 32) + 6 * sinf(z * .158f), 0, z};
        o.x = j * max(abs(o.x), 21.f);
        if (print)
          o.x = j * max(abs(o.x) + 15.f, 31.f + 12.f * fall(sq((z - 55) * .07)));
        float h = narrow ? randf(10, 26) : randf(2, 13);
        C c = mix(col(0x073540), col(0x436757), rnd());
        vector<V> a(101), b(101);
        for (int i = 0; i <= 36; i++) {
          float v = i / 36.f;
          for (int g = 0; g <= 100; g++) {
            V D = spin(TAU * g / 100);
            float tilt = f(D.x * 23 + k, D.z * 29 + k * 64);
            float r = (narrow ? 12.f : 19.f) * powf(1 - v, narrow ? .38f : .6f) *
                      (.93f + .205f * tilt + .074f * f(D.x * 82 + z - 4 * v, D.z * 76 + 13 * v));
            r = min(r, abs(o.x) - (narrow ? 9.75f : 14.f));
            b[g] = o + D * r + up * (h * v * (.89f + .3f * f(D.x * r * 1.6f + z, D.z * r * 1.6f)));
            float rock = ramp(.05, .4, tilt) * ramp(.96, .68, v);
            C hue = mix(c, col(0x937d64), rock);
            if (i && g) {
              quad(a[g - 1], b[g - 1], b[g], a[g],
                   hue * (.73 + .36 * v - .35 * D.x + .29 * f(D.x * 163, D.z * 64)));
              if (v > .045 && (rock < .5 || rnd() < .082)) {
                float sz = randf(.14, .44) * (1 + .43 * v);
                V o = b[g];
                C leaf = c * randf(.76, 1.68);
                hillside(o, sz, leaf, randf(.96, 1.55), true);
                if (narrow)
                  for (int j = 0; j < 6; j++) {
                    V p = o + spin(j * 2.4) * .67 * sz + up * (.57 * sz);
                    hillside(p, sz * randf(.13, .52), leaf * randf(.78, 1.33), randf(.8, 1.4), false);
                  }
              }
            }
          }
          a.swap(b);
        }
      }
    if (narrow) {
      lathe({-12, 0, 35}, 6.05, 3.4, 8.7, col(0x315143), 72);
      for (int i = 0; i < 2300; i++) {
        float h = randf(.19, 8.28);
        V p = V{-12, h, 35} + spin(randf(0, TAU)) * (6.04 - .294 * h);
        hillside(p, randf(.14, .37), mix(col(0x1b4738), col(0x70844d), rnd()), randf(1, 1.6), true);
      }
      pagoda({-12, 8.65, 35}, 5.5, false);
      for (int j = 0; j < 29; j++)
        tree(V{-12, 7.3, 35} + spin(j * 2.4f) * 3.47, randf(1.8, 3.4), col(0x274e3b));
    } else {
      for (int i = -7; i <= 7; i++) {
        float x = 5 * i, z = 51 + sinf(x * .13f) * 3;
        block({x, 0, z + 4}, 5.03, .61, 11, col(0x544836));
        house({x, .61f, z}, north * -1, 4.41, randf(2.6, 4.27), false);
        tree({x + 2.44f, .55f, z - .83f}, randf(3.36, 6.74), col(0x234642), i % 3 == 0);
        for (int k = 0; k < 16; k++)
          hillside({x + randf(-2.61, 2.61), .34f, z - 1.55f}, randf(.19, .53),
                   col(0x384f2b) * randf(.62, 1.4), 1.19, true);
      }
    }
  }
  if (quiet) {
    for (float i : {-22.9f, 4.9f, 17.f}) {
      lathe({i, 0, i == 17 ? 45.f : 31.f}, 6.71, 4.41, 1.39, col(0x463b42), 18);
      for (int j = 0; j < 13; j++)
        tree({i + randf(-4.5, 4.5), .68f, (i == 17 ? 45.f : 31.f) + randf(-2, 2)}, randf(1.6, 4.16),
             col(0x223942));
    }
    archBridge({-9, 0, 31}, 3, 3.48, 3, true, col(0x64564c));
    pagoda({17, 0, 45}, 9, true);
  }
  if (!reeds) {
    boat({misty    ? -2.7f + u * 4
          : quiet  ? 3 - u * 3.2f
          : narrow ? -2.f + u * 4
                   : 1 + u * 3,
          .015f,
          misty   ? 14.f
          : quiet ? 8.f
          : print ? 33.f
                  : 26.f},
         misty ? 2.65 : 2.07, quiet, !misty);
  }
  if (reeds) {
    for (int j = 0; j < 32; j++)
      rod({-56, 0, 167.f + j * .35f}, {48, .03f + j * .005f, 167.f + j * .35f}, .31,
          col(0xfcf6dd) * (.34 + u * .75));
  }
  if (narrow) {
    // Resolve twig-scale edges on the wooded slopes, anchored to the terrain.
    copyBuf = canvas;
    for (int y = 1; y < H; y++)
      for (int x = 1; x < W; x++) {
        int k = y * W + x;
        if (wet[k] || dep[k] < .01f)
          continue;
        V q = reconstruct(x, y, dep[k]);
        if (abs(q.x) < 5.65f || q.y < .1f)
          continue;
        float d = dep[k] * focal;
        float g = f(q.x * 111 + q.z * 256, q.y * 192), b = f(q.x * 432 + q.z * 233, 451 * q.y);
        float a = n(q.x * 9 + q.z * 13, q.y * 12);
        int i = clamp(int(x + .12f * d * (a + b)), 0, W - 1),
            j = clamp(int(y + .16f * d * (g - a)), 0, H - 1);
        C l = copyBuf[k];
        if (!wet[j * W + i] && abs(dep[j * W + i] - dep[k]) < .04f)
          l = mix(l, copyBuf[j * W + i], .63f);
        canvas[k] = l * C{.98f, .94f, .83f} * (.94f + .4f * g + .28f * b + .31f * a);
      }
  }
  if (narrow || print || quiet)
    grainStone(31, .26, 66);
  pond(.75, quiet ? .87 : .55);
  if (!reeds)
    flock(.34, .27, .011, 5, col(0x213639));
  if (misty) {
    veils(.55, .265, .61, col(0xddecec));
    veils(.675, .204, .62, col(0xecf6ed), -1);
    branch(1.08, -.095, .92, -1);
  }
  if (print) {
    veils(.335, .22, .67);
    float z = ramp(.11, .84, u);
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        auto &l = canvas[y * W + x];
        float v = dot(l, {.22, .59, .19}) / 255;
        C ink = mix(col(0x122b30), col(0xfff4da), sm(v + .074));
        float m = hypotf(float(x) / W - .5, (float(y) / H - .51) * .62) +
                  .055 * f(float(x) / W * 530, float(y) / H * 312);
        l = mix(mix(l, ink, z), col(0x192f2a), ramp(m, m + .048, .73 * ramp(.827, 1, u)));
      }
  }
  if (quiet) {
    glow(sunX, sunY, H * .49, {255, 136, 51}, .61);
    branch(-.015, -.02, .68);
  }
  if (reeds) {
    flock(.42, .48 - .32 * ramp(.1, 1, u), .027, 19, col(0xfff8e7));
    // Separate stems of constant arc length. The gust travels left to right.
    for (int i = 0; i < 169; i++) {
      float x = randf(-.182f, 1.114f), d = randf(.24, .755), base = randf(-.251, .22f),
            phase = randf(-1.34, 1.4);
      float wind =
          .137f * sinf(T * 2.3f + phase - 5 * x) + .674f * ramp(.068 + .23 * x, .82 + .12 * x, u);
      C c = mix(col(0x192925), col(0x89672e), rnd());
      C seed = mix(col(0x645036), col(0xe2ba71), rnd());
      float X = x * W, Y = 1.183f * H;
      for (int j = 0; j < 18; j++) {
        float v = (j + .5f) / 18, a = base + wind * v + .072f * sinf(v * 4 + phase);
        float D = H * d / 18, dx = D * sinf(a), dy = -D * cosf(a);
        line(X, Y, X + dx, Y + dy, S * (2.83f - 1.46f * v), j >= 13 ? seed : c);
        if (j == 8 || j == 11) {
          float k = j == 8 ? 1 : -1;
          flat(X, Y, X + dx * 4 + 2.4f * D * k, Y + dy * 2, X + dx * 6 + D * 3.3f * k, Y + dy * 4,
               c * 1.36);
        }
        if (j >= 13) {
          for (int q = 0; q < 11; q++) {
            float t = rnd(), z = (D * .72f) * (q % 2 ? 1 : -1) * sinf(PI * (j - 13 + t) / 5.f);
            float A = X + t * dx, B = Y + t * dy;
            line(A, B, A + dx * .95f + z * cosf(a), B + dy * .95f + z * sinf(a), S * 1.44f,
                 seed * randf(.8f, 1.5f), .86);
          }
        }
        X += dx;
        Y += dy;
      }
    }
  }
}
void field() {
  camera({-4 + u * 11, 15 - u * 9, -11 + u * 11}, {1, 0, 25}, .75, .048 * cos(u * 3.14));
  Sky s = dawn;
  s.x = .59;
  sky(s, true, .07 * u);
  hills(s, 5, .214, .13 * u);
  mist = .0065;
  for (int j = 0; j < 12; j++)
    for (int k = -4; k < 5; k++) {
      float z = j * 7.35;
      V p{k * 12.7f + 4 * sinf(z * .19f) + randf(-.16, .16), 0, z};
      if (j == 3 && abs(k) < 2)
        continue;
      C c = mix(col(0xb28524), col(0xf1c548), rnd());
      block(p, 12.26, .41, 6.97, c * .81);
      for (int i = 0; i < 46; i++) {
        V x = p + V{-6.1f + i * .266f, .42, 0}, d{0, 0, 3.42};
        float h = .29 + .036 * cosf(i * .28 + T);
        rod(x - d, x + d, .29, c * (.77 + randf(0, .28)));
        for (int r = 0; r < (j < 3 ? 41 : 7); r++) {
          V a = x + V{randf(-.13, .13), 0, randf(-3.4, 3.4)};
          rod(a, a + V{.116f * sinf(a.x + T * 3 + a.z), h, 0}, .068, c * randf(.87, 1.45), .016);
        }
      }
      if (k % 2 && j % 2 == 0)
        tree(p + V{5.6f, .39, 2}, randf(2, 5), col(0x4d753b));
    }
  for (int i = 0; i < 4; i++) {
    float y = i * .62f, w = 19 - i * 2.1f, d = 9 - i * 1.42f;
    block({1, y, 22}, w, .638, d, col(0x947543));
    block({1, y + .61f, 22}, w + .041, .084, d + .064, col(0x76803b));
    for (int j = 0; j < 7; j++) {
      float h = y + j * .077f;
      C earth = mix(col(0x836236), col(0xb69656), rnd());
      block({1, h, 22}, w + .014f, .079, d + .021f, earth);
    }
    for (int k = 0; k < 195; k++) {
      V a{1 + randf(-.5, .5) * w, y + .69f, 22 + randf(-.5, .5) * d};
      rod(a, a + V{.035f, randf(.033, .133), 0}, .037, col(0x929836), .005);
    }
  }
  for (int j = -12; j <= 12; j++)
    for (int k = 0; k < 3; k++) {
      V x{j * .51f + 1, 2.539f, 20.37f + k * 1.34f};
      float h = randf(.24, 1.08);
      tube(x, x + up * h, .089f, .084f, col(0x71442b), 13);
      lathe(x + up * h, .084f, 0, .007, col(0xb7956b), 14);
    }
  canopyLight(69, 3.23f);
  grainStone(49, .24, 67);
  pond(.35, .33);
  glow(sunX, sunY, H * .38, {255, 187, 83}, .43);
  flock(.58, .25, .019, 7, col(0xfcfbf0));
  fade = .31 + .69 * ramp(0, .59, t);
}
void cong() {
  float g = ramp(.725, 1, u), r = .27 + u * 1.08;
  float angle = .29 + g * 1.28;
  float radius = 6.6 - u * 1.19 - 3.75 * g;
  camera({radius * sinf(r) * cosf(angle), radius * sinf(angle), -radius * cosf(r) * cosf(angle)},
         {0, 0, 0}, .783, -.02);
  studio(col(0x10191b), col(0x313429));
  mist = 0;
  C jade = col(0xc89758);
  for (int j = 0; j < 288; j++) {
    auto v = [&](int i, float h, float scale) {
      V e = spin(i * TAU / 288);
      float l = scale > 1.1 ? scale / max(fabsf(e.x), fabsf(e.z)) : scale;
      return e * l + up * h;
    };
    C c = jade * (.76 + .15 * f(220 * cosf(j * TAU / 288), 60 * sinf(j * TAU / 288)) +
                  .25 * cosf(j * TAU / 288 + 2));
    for (int k : {-1, 1}) {
      quad(v(j, k * 1.02, 1.31), v(j + 1, k * 1.02, 1.31), v(j + 1, k * 1.02, 1.09), v(j, k * 1.02, 1.09),
           c * 1.25);
      quad(v(j, k * 1.02, 1.09), v(j + 1, k * 1.02, 1.09), v(j + 1, k * 1.23, 1.04), v(j, k * 1.23, 1.04),
           c * 1.16);
      quad(v(j, k * 1.23, 1.04), v(j + 1, k * 1.23, 1.04), v(j + 1, k * 1.23, .734), v(j, k * 1.23, .734),
           c * 1.55);
    }
    quad(v(j, -1.23, .734), v(j + 1, -1.23, .734), v(j + 1, 1.23, .734), v(j, 1.23, .734), c * .46);
  }
  for (int j = 0; j < 4; j++) {
    V Z = spin(j * PI * .5), X = cross(up, Z);
    C c = jade * (.77 - .31 * Z.z);
    auto a = [&](float x, float y, float h = 1.32f) { return X * x + Z * h + up * y; };
    for (int i = 0; i < 70; i++) {
      float y = i * .02915 - 1.02;
      quad(a(-1.31, y, 1.31), a(1.31, y, 1.31), a(1.31, y + .03, 1.31), a(-1.31, y + .03, 1.31),
           c * randf(.88, 1.09));
    }
    for (int k : {-1, 1})
      for (int r = 0; r < 2; r++) {
        float y = r - .5;
        box(a(.83 * k, y), X * .982, up * .465, Z * .071, c * .88);
        for (int i = 0; i < 11; i++) {
          float b = y - .37 + .026 * i;
          rod(a(.34 * k, b, 1.37), a(1.315 * k, b, 1.37), i % 3 ? .013 : .024,
              c * (.57 + .96 * fall(49 * sq(t - 1.25 - i * .068))));
        }
        for (int d = 0; d < 4; d++)
          for (int i = 0; i < 42; i++) {
            float q = d * .041 + .059;
            auto R = [&](int i) {
              float v = TAU * i / 42;
              return a(.91 * k + q * cosf(v), y + .186 + q * sinf(v), 1.37);
            };
            rod(R(i), R(i + 1), .025, c * (d % 2 ? .53 : 1.56));
          }
        for (int d = 0; d < 5; d++)
          rod(a(.46 * k, y + .07 * d, 1.36), a(.67 * k, y + .26 - .045 * d, 1.36), .025, c * .6);
      }
    for (int i = -1; i <= 1; i++) {
      float y = i * .61;
      for (int k : {-1, 1})
        for (int r = 0; r < 6; r++) {
          V p = a(.11 * k, y + r * .047);
          rod(p, p + X * k * .14 + up * .12, .024, c * 1.45);
          rod(p, p - X * k * .086 + up * .05, .016, c * .55);
        }
    }
  }
  // Mineral veins follow the body through its turn, not the screen.
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int i = y * W + x;
      if (dep[i] < .04f)
        continue;
      V p = reconstruct(x, y, dep[i]);
      float z = f(98 * p.x + 24 * p.z, 98 * p.y + 71 * p.z);
      float vein = f(253 * p.x + 176 * p.z, 399 * p.y + 104 * p.z + 42 * z);
      float a = fall(sq((vein + .35f * z - .056f) * 16));
      C l = canvas[i];
      l = mix(l, C{96, 117, 66}, sat(.175f - z * .63f));
      canvas[i] = l * (.943f + .223f * z + .118f * vein + .071f * a);
    }
  grainStone(274, .162f, 12);
  soften(.39f);
  glow(W * .28, H * .15, H * .57, {248, 184, 74}, .36);
  fade = 1 - .79 * ramp(.965, 1, u);
}
// Canal architecture. All houses use a local orthonormal frame.
void house(V o, V face, float w, float h, bool lamps) {
  V x = cross(face, up), y = up, z = face;
  auto a = [&](float i, float j, float k = 0) { return o + x * (w * i) + y * (h * j) + z * k; };
  C ink = col(0x152935), wood = col(0x593423), wall = mix(col(0xcebd9e), col(0xfff2d3), rnd());
  box(o - z * 2, x * w, y * h, z * 4, wall);
  box(o - z * 1.97, x * (w * 1.025), y * .46, z * 4.26, ink);
  for (float k : {.04f, .5f, .935f})
    rod(a(-.5, k, .09), a(.5, k, .09), .113, wood);
  for (int k = -2; k <= 2; k++) {
    float t = k * .2;
    for (int j = 0; j < 2; j++) {
      float b = .09 + j * .462;
      quad(a(t - .084, b, .08), a(t + .084, b, .08), a(t + .084, b + .31, .08), a(t - .084, b + .31, .08),
           lamps ? mix(col(0xea8836), col(0x341f1a), .44 * rnd()) : ink);
      for (int i = -2; i <= 2; i++)
        rod(a(t + .041 * i, b, .132), a(t + .041 * i, b + .32, .132), i % 2 ? .027 : .063, wood);
      for (float i : {0.f, .096f, .267f, .313f})
        rod(a(t - .085, b + i, .132), a(t + .085, b + i, .132), .048, wood);
    }
    rod(a(t - .098, .05, .21), a(t - .098, .99, .21), .099, wood);
  }
  for (int i = 0; i < 2; i++) {
    float L = .46 + i * .5f;
    auto tile = [&](float v, float t) {
      return a(v, L + .08 * powf(1.82 * fabsf(v), 6) + .142 * sq(t), .91 - t * (i ? 2.93f : 1.16f));
    };
    for (int j = -18; j < 18; j++)
      for (int l = 0; l < 3; l++) {
        float v = j * .03f, b = l / 3.f;
        V p = tile(v, b), q = tile(v + .03, b), r = tile(v + .03, b + .334), s = tile(v, b + .334);
        quad(p, q, r, s, ink * randf(1.03, 1.64));
        rod(p, s, .049, ink * 2);
        if (l == 0)
          rod(p, q, .117, ink);
      }
    if (i)
      rod(tile(-.55, 1), tile(.55, 1), .137, ink);
  }
  if (lamps)
    for (int i : {-1, 1}) {
      V p = a(i * .325, .359, .935);
      rod(p, p + y * .68, .03, ink);
      ball(p, .315, col(0xf84219), 10, 1.28);
      pointLight(p, .9 * focal * proj(p).z / S, {255, 73, 11});
      for (int j = -1; j <= 1; j++)
        lathe(p + up * (j * .25), j ? .253 : .322, j ? .253 : .322, .028, gold, 24);
      rod(p - up * .41, p - up * .71, .049, col(0xed851e));
    }
}
void canal() {
  bool ancient = ID == 13, old = ID == 19, fair = ID == 16;
  if (ancient)
    camera({-10 * u * u, 1.8f + 8.56f * u, 24 - 54 * sinf(1.47 * u)}, {.5f, 1.9f, 32}, .72);
  else if (fair)
    camera({-.64f + u, 1.6f + .35f * u, 7 * u - 4}, {0, 2.65f, 22}, .69);
  else if (old)
    camera({-.96f + 2 * u, 1.4f + 10 * u * u, -6}, {0, 3 + 6 * u * u, 38}, .76);
  else
    camera({-6 + 11 * u, 1.72f, -6 + u * 3}, {1, 2, 27}, .88);
  Sky s = old ? dusk : fair ? night : ancient ? dawn : blue;
  sky(s, true, .035 * u);
  hills(s, 5, .213, .04 * u);
  fog = col(s.far);
  mist = fair ? .022 : .009;
  float r = old ? 6 : fair ? 4 : ancient ? 23 : 18;
  if (old) {
    fog = col(0xa49595);
    cityline(74, 23);
  }
  for (int j : {-1, 1}) {
    block({j * (r + 4.5f), 0, 34}, 9, .84, 89, col(0x5c544b));
    for (int k = 0; k < 14; k++) {
      V o{j * (r + 1.94f), .85f, k * 6.f - 4};
      house(o, {-float(j), 0, 0}, 6, randf(4, 8), fair || old);
      if (!fair && k % 3 == 1)
        tree({j * r, .83f, k * 6.f - 4}, randf(5.5, 9.2), old ? col(0x424532) : col(0x497329), true);
    }
    for (int i = 0; i < 70; i++) {
      float z = i * 1.23 - 8;
      V p{j * r, 0, z};
      block(p, .14, 1.17, .21, col(0x756e5c));
    }
  }
  if (!fair) {
    float R = ancient ? 2.92f : old ? 2.5f : 4.08f;
    archBridge({0, 0, old ? 35.f : 26.f}, ancient ? 7 : 3, R, 3.6, true, col(0x79695a));
    if (!old && !ancient)
      for (int j : {-1, 1})
        block({j * 17.f, 0, 28}, 5.5, 3.48, 4, col(0x6a6257));
    if (ancient) {
      boat({2 + u * 6, .02f, 38}, 2.35);
      boat({-6 + u * 5, .02, 14}, 2.53);
    } else
      boat({-3.f + u * 5, .02, 10}, old ? 1.77 : 3.12, old);
  } else {
    auto level = [](V) { return .006f; };
    stroll({-1.29, 0, 4.44}, north, .88, 1, 0, col(0xcf3823), level, true);
    stroll({1.48, 0, 13.2}, north * -1, .73, 1, .2, col(0xffc267), level, true);
    stroll({.38, 0, 18}, north, .83, .96, .31, col(0x65b1ac), level, true);
    stroll({-1.66, 0, 26}, north * -1, .61, 1.01, .39, col(0xd2452c), level, true);
    for (int i = 0; i < 180; i++) {
      float z = randf(5, 46), x = randf(-5, 5);
      rod({x, 0, z}, {x + randf(.1, 1.4), 0, z}, .014, col(0x494652));
    }
    pagoda({.1, 0, 59}, 14, true);
  }
  grainStone(47, .2, 72);
  pond(fair ? .127 : .68, fair ? .1 : .52);
  if (fair) {
    for (int y = max(0, int(hor) + 1); y < H; y++)
      for (int x = 0; x < W; x++) {
        int k = y * W + x;
        if (!wet[k])
          continue;
        V dir = axisZ * focal + side * (x - W * .5f) + vert * (H * .5f - y);
        V p = eye - dir * (eye.y / dir.y);
        if (p.z > 52)
          continue;
        float h = p.z * 1.58f, z = p.x * .75f + floorf(h) * .5f;
        float tile = prnd((int(floorf(h)) + 12) * 52 + int(floorf(z)) + 8);
        float gap = min(abs(h - roundf(h)), abs(z - roundf(z)) * 2);
        float a = ramp(51, 13, p.z);
        C c = canvas[k];
        float gr = f(76 * p.x, 96 * p.z);
        c = mix(c, col(0x535369) * (.65f + tile * .39f + gr * .28f), .37f + .3f * gr);
        canvas[k] = mix(canvas[k], c * (.63f + .37f * ramp(.003, .028, gap)), a);
      }
  }
  bloom();
  if (ancient)
    fade = .2 + .8 * ramp(0, .37, t);
  if (!fair && !old)
    flock(.52, .184, .012, 6, col(0x433c37));
  if (fair) {
    for (int j = 0; j < 835; j++) {
      float x = randf(-.11, 1.11), y = fmod(rnd() + T * randf(1, 2.01), 1.22) - .1;
      float d = randf(.016, .084);
      line((x + .1 * y) * W, y * H, (x + .1 * (y + d)) * W, (y + d) * H, 1.22 * S, {212, 231, 249}, .17);
    }
    if (u < .22) {
      float a = H * (1.3 - u * 8.5);
      dot2(W * .533, H * .22, a * 1.65, a, col(0xbc3325), ramp(.19, .04, u));
    }
  }
  if (old)
    glow(W * .74, H * .28, .74 * H, {246, 135, 66}, ramp(.73, 1, u) * 1.4);
}
void silk() {
  float g = ramp(.045, .688, u), dolly = ramp(.791, 1, u);
  V a = norm({.25f - .33f * u, .45f - .56f * u, -1}), X = norm(cross(a, up)), Y = cross(X, a),
    p = a * .58f;
  V cam = mix(V{.7f * cosf(u * 4), .39f, -3.16f + .67f * u}, p + a * 1.25f + X * .28f, dolly);
  camera(cam, mix(V{}, p + X * .373f, dolly), .85f + .38f * dolly);
  studio(col(0x332723), col(0x855136));
  float omega = 1.64f * u;
  auto vec = [&](float v) { return X * cosf(v + omega) + Y * sinf(v + omega); };
  // Integrate the direction along a slightly bowed, inextensible bamboo rib.
  float bend = .237f + .22f * g, phi = .381f + 1.001f * g;
  auto point = [&](float v, float h) {
    float radial = (cosf(phi - bend * h) - cosf(phi)) * 1.35f / bend;
    float high = (sinf(phi) - sinf(phi - bend * h)) * 1.35f / bend;
    return p + vec(v) * radial - a * high;
  };
  float r = dot(point(0, 1) - p, vec(0));
  tube(p, p - a * 2.44f, .027f, .035f, col(0x704624), 18);
  V mid = point(0, .49f) - p;
  float dx = dot(mid, vec(0));
  float slide = -dot(mid, a) + sqrtf(sq(.666f) - sq(dx));
  V ring = p - a * slide;
  tube(ring - a * .034f, ring + a * .042f, .054f, .055f, col(0xad7738), 24);
  for (int k = 0; k < 48; k++) {
    float v = k * TAU / 48, q = (k + 1) * TAU / 48;
    C silk = mix(col(0x95231f), col(0xf25a35), .51 + .44 * sin(v + 1.7 * u) + .04 * (k % 2));
    for (int j = 0; j < 14; j++) {
      float t = j / 14.f, h = (j + 1) / 14.f;
      V A = point(v, t), B = point(q, t), C1 = point(q, h), D = point(v, h);
      quad(A, B, C1, D, silk * (.73 + .27 * sqrtf(t)));
      rod(A + a * .0036f, D + a * .0036f, .0047, col(0xefaa64));
      if (j == 13 || j == 11 || j == 3)
        rod(D + a * .0036f, C1 + a * .0036f, .0056, col(0xffc373));
    }
    tube(ring, point(v, .49f) - a * .009f, .005f, .005f, col(0xba7a39), 6);
    tube(point(v, .93), point(v, 1.034), .009f, .0078f, col(0xedaf5e), 8);
    ell(point(v, 1.035f), X * .011, Y * .011, a * .014, col(0xe9ae52), 4);
  }
  // Map branches, petals and stamens to the same rib coordinates as the silk.
  state = 751;
  auto silkPos = [&](float v, float h) {
    return point(v, h) + (vec(v) * cosf(phi - bend * h) + a * sinf(phi - bend * h)) * .0082f;
  };
  for (int k = 0; k < 8; k++) {
    float v = TAU * k / 8, phase = k * .38f;
    auto shoot = [&](float h) { return v + .25f * h + .091f * sinf(8 * h + phase); };
    for (int i = 0; i < 36; i++) {
      float h = .19f + i * .0192f, b = shoot(h);
      V o = silkPos(b, h);
      rod(o, silkPos(shoot(h + .0192f), h + .0192f), .0085f - .005 * h, col(0xfcbe67));
      if (i % 5 == 2) {
        float m = b + randf(.069, .192) * (i % 2 ? 1 : -1);
        V center = silkPos(m, h + .039f);
        rod(o, center, .004f, col(0xffb65f));
        float size = randf(.057, .076);
        auto bloom = [&](float x, float y) {
          return silkPos(m + x * size / (h + .039f), h + .039f + y * size);
        };
        for (int j = 0; j < 5; j++) {
          float a = j * TAU / 5 + phase;
          V d = spin(a), L = cross(d, up);
          auto petal = [&](float u) {
            V z = d * (.484f + .461f * cosf(u)) + L * (.274f * sinf(u));
            return bloom(z.x, z.z);
          };
          for (int v = 0; v < 12; v++) {
            V mid = bloom(d.x * .48f, d.z * .48f);
            tri(mid, petal(v * TAU / 12), petal((v + 1) * TAU / 12),
                mix(col(0xffb699), col(0xffebc4), .51f + .44f * cosf(v * TAU / 12)));
          }
          rod(center, bloom(.43f * d.x, .43f * d.z), .0031f, col(0xfaaf4c));
        }
        ell(center, X * .010, Y * .010, a * .010, col(0xffb646), 6);
      }
    }
  }
  ell(p + a * .043f, X * .073f, Y * .073f, a * .058f, col(0xcf8c3a), 22, .6f);
  for (float R : {.065f, .047f, .013f})
    for (int i = 0; i < 64; i++) {
      auto rim = [&](float t) { return p + vec(t) * R + a * (.043f + .06f * sqrtf(1 - sq(R / .073f))); };
      rod(rim(i * TAU / 64), rim((i + 1) * TAU / 64), .0048f, col(0xffcf78));
    }
  grainStone(185, .21f, 12);
  soften(.43f);
  glow(W * .29, H * .19, .39 * H, {227, 138, 56}, .38);
}
#include "porcelain.h"
// Petal roof ribbons around the bowl, sampled with the same camera at the wave cut.
void stadium(float v, bool spectral) {
  float angle = -.56 + v * 1.19;
  camera(spin(angle - PI * .5) * (1 + v * 36) + up * (45 - 32 * v), {0, 2, 0}, .896);
  if (!spectral) {
    Sky s = night;
    s.r = 0;
    sky(s, false);
    mist = .002;
    fog = col(0x314475);
    cityline(59, 18);
    for (int i = -8; i < 9; i++)
      for (int j = -10; j <= 10; j++)
        block({i * 9.f, -.26, j * 9.f}, 9.02, .25, 9.02, col(0x19233d));
    for (int i = 0; i < 167; i++) {
      float a = randf(-42, 42), z = randf(-38, 54);
      if (hypotf(a, z) < 19)
        continue;
      V p{a, 0, z};
      float h = z < 6 ? .55f : randf(1, 9);
      block(p, randf(1.6, 3), h, randf(2, 4.43), col(0x192e48));
      rod(p + up * h, p + up * h + V{1.27, .03, 0}, .11, i % 2 ? ice : gold);
    }
    for (int k = 0; k < 7; k++)
      for (int i = 0; i < 188; i++) {
        auto a = [&](int x) {
          return spin(x * TAU / 188) * V{15.7f + k * .73f, 0, 13.62f + k * .68f} + up * .094;
        };
        rod(a(i), a(i + 1), .064, (k % 3 == 2 ? ice : gold) * .48);
        if (i % 8 == 1)
          pointLight(a(i), 16, k % 3 ? ice : gold);
      }
    for (int k = 0; k < 34; k++) {
      float v = k / 34.f, b = (k + 1) / 34.f;
      for (int j = 0; j < 100; j++) {
        auto p = [&](int i, float v) {
          return spin(TAU * i / 100) * V{7 + 5.4f * v, 0, 5 + 4.9f * v} + up * (v * 3.5f + .33f);
        };
        quad(p(j, v), p(j + 1, v), p(j + 1, b), p(j, b),
             k % 6 == 0 ? C{183, 203, 222} : col(0x194f87) * randf(.54, 1.28));
      }
    }
    block({0, .18, 0}, 13.5, .13, 8.31, col(0x4f9b71));
    for (int k : {-1, 1}) {
      V a{6.f * k, .32, -3.6}, b{0, .32, -3.6};
      rod(a, b, .061, col(0xc8dec2));
      rod(a + V{0, 0, 7.2}, b + V{0, 0, 7.2}, .061, col(0xc8dec2));
      rod(a, a + V{0, 0, 7.2}, .059, col(0xc8dec2));
    }
    rod({0, .32, -3.6}, {0, .32, 3.6}, .059, col(0xc8dec2));
  }
  auto flower = [&](int k, float m, float a) {
    float angle = TAU * k / 28 + .055f * sinf(m * PI) + a * .116f * sqrtf(max(.0f, 1 - sq(2 * m - 1)));
    float h =
        6.76 * sinf(m * 2.18) + .78 * (1 - a * a) * sinf(PI * m) + .38 * cosf(2 * angle) + .15f * (k % 2);
    float r = 11.27 + 2.76 * sinf(m * TAU * .772) - 1.15 * m;
    return spin(angle) * V{r * 1.12f, 0, r * .939f} + up * h;
  };
  for (int k = 0; k < 28; k++)
    for (int i = 0; i < 29; i++) {
      float p = i / 29.f, q = (i + 1) / 29.f;
      for (int j = 0; j < 8; j++) {
        float d = j * .25f - 1;
        V a = flower(k, p, d), b = flower(k, p, d + .25), c = flower(k, q, d + .25), e = flower(k, q, d);
        float l = .53 + .32 * p + .21 * cosf(k * .225 + p * 4 - d * 1.82);
        C base = mix(col(0x5691bd), col(0xfff6ef), sat(l + .29 * d));
        C tone = mix(base * .47, base, ramp(-.18, .12, v * 1.4 - k / 28.f));
        quad(a, b, c, e, spectral ? C{255, 250, 229} * l : tone);
        if (!j || j == 7)
          rod(a, e, .051, spectral ? ice : gold);
      }
      if (i == 20 && !spectral)
        pointLight(flower(k, p, 0.f), 38, {96, 173, 255});
    }
  if (!spectral)
    bloom();
}
void surfCut() {
  bore();
  float z = ramp(.39, 1, u);
  if (z > 0) {
    copyBuf = canvas;
    stadium(0, true);
    for (int i = 0; i < W * H; i++) {
      C a = canvas[i], b = copyBuf[i];
      float m = f((i % W) * 615.f / W, (i / W) * 496.f / H - .8 * T * 51);
      canvas[i] = mix(b, a, ramp(.04, .9, z + m * .33)) + (z * z) * (.74 + m * .77) * 117;
    }
  }
}
void sunMoon() {
  float e = sm(u);
  camera({-4 + u * 9, 5.46f - u * 3, -20 + u * 10}, {1, 5.5f + u * 2, 23}, .86);
  auto color = [&](int x, int y) {
    C a = mix(col(x), col(y), e);
    return unsigned(int(a.x) << 16 | int(a.y) << 8 | int(a.z));
  };
  Sky s = {color(dusk.top, night.top),
           color(dusk.middle, night.middle),
           color(dusk.low, night.low),
           color(dusk.far, night.far),
           night.hill,
           night.sea,
           .64,
           .56,
           0};
  sky(s, true, .02 * u);
  mist = .004;
  fog = col(s.far);
  cityline(52, 26);
  block({0, 0, 28}, 85, 1.1, 27, col(0x233552));
  rod({-42, 1.06, 14.47}, {42, 1.06, 14.47}, .121, gold);
  V center{-7.2, 5.24, 24};
  for (int j = -15; j < 23; j++) {
    float a = j * .061, b = (j + 1) * .061;
    float r = 6;
    C g = col(0xffad46) * (.71 + .27 * sin(a) + .17 * n(j, 2));
    lathe(center + up * (r * sinf(a)), r * cosf(a), r * cosf(b), r * (sinf(b) - sinf(a)), g, 104, 0, .68);
    lathe(center + up * (r * sinf(a)), r * cosf(a) + .029, r * cosf(a) + .029, .045, g * 1.6, 104);
  }
  lathe(center - up * 4.1, 6.6, 6.44, 1.22, col(0x533632), 72);
  for (int j = 0; j < 125; j++) {
    V p = center + spin(j * TAU / 125) * 6.61;
    rod(p - up * 4, p - up * 3, .069, gold);
  }
  V b{8.9, 1, 23};
  for (int i = -34; i < 34; i++) {
    auto edge = [&](int j, float v) {
      float g = j / 34.f;
      return b + V{g * 8.26f, 3.58f + 6.08f * g * g + v * (1.41f - 1.37f * g * g), -3.48f + v * 6.93f};
    };
    V a = edge(i, 0), x = edge(i + 1, 0), y = edge(i + 1, 1), z = edge(i, 1);
    quad(a, x, y, z, col(0xb3cfda));
    rod(a, z, .058, ice);
    rod(a, x, .15, {266, 245, 181});
    V low = a;
    low.y = 1;
    V v = x;
    v.y = 1;
    quad(low, v, x, a, col(0x346183) * randf(.7, 1.31));
    rod(low, a, .068, ice);
  }
  for (int i = 0; i < 28; i++) {
    float x = i - 13;
    V p{x, 1.1, 14.6};
    rod(p, p + up * .32, .087, gold);
    pointLight(p, 26, gold);
  }
  pond(.86, .31);
  bloom();
  glow(W * (.25 - u * .11), H * .37, .42 * H, {211, 105, 32}, .56);
}
void network() {
  bool chip = ID == 27;
  float v = chip ? sm(u) : 1 + sm(u), lift = chip ? sm(u) : 1;
  float pitch = .207 + lift * .660 + (v - 1) * lift * .38;
  float r = chip ? 12 + lift * 40 : 52 + sm(u) * 57;
  camera(spin(-PI * .5f + (v - 1) * .726f) * r * cosf(pitch) + up * r * sinf(pitch), {0, 0, 3}, .79);
  Sky s = night;
  s.r = 0;
  sky(s, false);
  for (int y = max(0, int(hor)); y < H; y++)
    for (int x = 0; x < W; x++)
      canvas[y * W + x] = col(0x06142c);
  fog = col(0x1b4976);
  mist = .003;
  for (int i = -20; i <= 20; i++)
    for (int j = -20; j <= 20; j++)
      block({i * 6.f, -.33, j * 6.f}, 6.02, .3, 6.02, col(0x051127));
  state = 331;
  for (int d = -22; d <= 22; d++) {
    for (int sign : {-1, 1}) {
      V a{d * 4.8f, .06f, sign * 120.f};
      rod(a, {a.x, .06f, 0}, .066, d % 3 ? ice * .68 : gold);
      rod({a.z, .06f, a.x}, {0, .06f, a.x}, .052, d % 2 ? ice : gold);
      for (int k = 0; k < 4; k++) {
        float g = fmod(T * randf(3, 11) + randf(0, 100), 102);
        V p{a.x, .15f, sign * (g - 1)};
        rod(p, p + V{0, 0, 1.79}, .11, gold);
        pointLight(p, 17, gold);
      }
    }
  }
  float form = chip ? ramp(.14, .96, u) : 1;
  for (int j = -18; j <= 18; j++)
    for (int k = -18; k <= 18; k++) {
      float x = j * 4.8f + 2.4f, z = k * 4.8f + 2.4f;
      if (abs(z - 2) < 6 && abs(x) < 6)
        continue;
      if (abs(x - 16 * sin(z * .087)) < 4.5 && abs(z) > 8)
        continue;
      state = hash1((j + 19) * 43 + k + 90);
      V o{x, .1f, z};
      float h = randf(.66, 8.76) * form + .22;
      C c = mix(col(0x123056), col(0x174879), rnd());
      block(o, 3.48, h, 3.39, c);
      block(o + up * h, 3.14, .11, 3, c * .49);
      C l = rnd() > .54 ? ice : gold;
      int count = 1 + int(h / .48);
      for (int i = 0; i < count; i++) {
        float a = randf(.2, .9);
        V p = o + V{-1.74f, h * (i + 1) / count, -1.699f};
        rod(p, p + V{3.48, 0, 0}, .094, l * a);
        if (i == count - 1) {
          rod(p, p + V{0, 0, 3.425}, .096, l);
          pointLight(p, 11, l);
        }
      }
    }
  state = 283;
  block({0, 0, 2}, 8, 1.48, 8, col(0x182e42));
  block({0, 1.48, 2}, 7.52, .12, 7.52, col(0x298199));
  for (int j = -13; j <= 13; j++)
    for (int k : {-1, 1}) {
      V p{j * .28f, .87f, 2 + 4.f * k};
      V q = p + V{0, -.74f, 2.42f * k};
      C l = mix(gold, ice, float((j + k) % 2 == 0));
      rod(p, q, .092, l);
      rod(q, q + V{j * .137f, 0, k * 2.25f}, .071, l);
      pointLight(mix(p, q, .5 + .5 * sin(T * 4 + j * .25)), 21, l);
    }
  for (int j = 0; j < 7; j++)
    for (int k = 0; k < 7; k++) {
      V o{(j - 3) * .92f, 1.6f, (k - 3) * .92f + 2};
      block(o, .83, .125 + form * randf(1.42, 9.51), .83, col(0x143655));
    }
  if (!chip) {
    for (int j = 0; j < 36; j++) {
      float r = randf(16, 72);
      auto strand = [&](float a) {
        return V{a * r, 1.6f + (9 + 16 * sm(u)) * sinf(PI * .5f * (1 + a)),
                 15 + 12 * sinf(3 * a + j * .072f + u * 2) - j * 1.17f};
      };
      for (int i = 0; i < 95; i++) {
        float p = i / 47.5f - 1;
        C c = j % 5 ? ice * .73 : gold;
        if (i < 108 * u + j * .95) {
          rod(strand(p), strand(p + .022), .157, c);
          if (i % 26 == 0)
            pointLight(strand(p), 24, c);
        }
      }
    }
  }
  bloom();
  if (chip)
    glow(.5 * W, .4 * H, H * .49, {29, 117, 196}, .45);
}
