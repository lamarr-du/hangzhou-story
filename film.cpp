// 一城江湖 | CPU painterly 3D renderer. Coordinates: east, up, axisZ.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <utility>
#include <cstdint>
#include <cassert>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
using namespace std;
constexpr float PI = 3.141592654f, TAU = 2 * PI;
template <class A> A mix(A a, A b, float t) { return a + (b - a) * t; }
float sat(float x) { return min(1.f, max(0.f, x)); }
float sm(float x) {
  x = sat(x);
  return x * x * (3 - 2 * x);
}
float ramp(float a, float b, float x) { return sm((x - a) / (b - a)); }
float sq(float x) { return x * x; }
float fall(float x) { return 1 / (1 + x * (1 + .45f * x)); }
struct V {
  float x = 0, y = 0, z = 0;
  V operator+(V v) const { return {x + v.x, y + v.y, z + v.z}; }
  V operator-(V v) const { return {x - v.x, y - v.y, z - v.z}; }
  V operator*(float a) const { return {x * a, y * a, z * a}; }
  V operator*(V a) const { return {x * a.x, y * a.y, z * a.z}; }
  V operator+(float a) const { return {x + a, y + a, z + a}; }
};
float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V norm(V a) { return a * (1 / sqrtf(dot(a, a) + 1e-15f)); }
V spin(float a) { return {cosf(a), 0, sinf(a)}; }
V up{0, 1, 0};
using C = V;
C col(unsigned c) { return {float(c >> 16), float(c >> 8 & 255), float(c & 255)}; }
uint32_t hash1(uint32_t v) {
  v ^= v >> 16;
  v *= 0x7feb352du;
  v ^= v >> 15;
  v *= 0x846ca68bu;
  return v ^ (v >> 16);
}
unsigned state = 17;
float rnd() {
  state = 1664525u * state + 1013904223u;
  return (state >> 8) * (1.f / 16777216);
}
float randf(float x, float y) { return mix(x, y, rnd()); }
float lut[1024][1024], fb[1024][1024];
inline float ns(float a[][1024], float x, float y) {
  int i = int(floorf(x)), j = int(floorf(y));
  float u = x - i, v = y - j;
  int k = (i + 1) & 1023, l = (j + 1) & 1023;
  i &= 1023;
  j &= 1023;
  return mix(mix(a[j][i], a[j][k], u), mix(a[l][i], a[l][k], u), v);
}
float n(float x, float y) { return ns(lut, x, y); }
float f(float x, float y) { return ns(fb, x, y); }
void initNoise() {
  for (auto &row : lut)
    for (float &v : row)
      v = rnd() - .5;
  for (int i = 0; i < 1024; i++)
    for (int j = 0; j < 1024; j++) {
      float v = 0;
      for (int k = 1; k <= 128; k *= 2)
        v = v * .68 + n(j * 1.f / k, i * 1.f / k);
      fb[i][j] = v;
    }
  for (int j = 0; j < 1024; j++)
    for (int i = 0; i < 132; i++) {
      float a = 1 - sm(i / 132.f);
      fb[j][i] = mix(fb[j][i], fb[j][1023 - i], a);
    }
  for (int j = 0; j < 1024; j++)
    for (int i = 0; i < 132; i++) {
      float a = 1 - sm(i / 132.f);
      fb[i][j] = mix(fb[i][j], fb[1023 - i][j], a);
    }
}
int W, H, ID, frame;
float S, t, u, T, duration;
vector<C> canvas, copyBuf;
vector<float> dep;
vector<unsigned char> wet;
V eye, look, axisZ, side, vert;
float focal, hor, fade = 1;
C fog, water;
float mist;
bool reflectOn, autoFog;
C air(C c, float d) { return autoFog ? mix(c, fog, 1 - fall(max(0.f, d * mist))) : c; }
void camera(V e, V p, float lens = 1, float roll = 0) {
  eye = e;
  look = p;
  axisZ = norm(p - e);
  side = norm(cross(up, axisZ));
  vert = cross(axisZ, side);
  side = side * cosf(roll) + vert * sinf(roll);
  vert = cross(axisZ, side);
  focal = W * lens;
  hor = H * .5 + focal * axisZ.y / vert.y;
}
struct P {
  float x, y, z;
};
inline P proj(V v) {
  v = v - eye;
  float z = dot(v, axisZ);
  float g = focal / z;
  return {W * .5f + dot(v, side) * g, H * .5f - dot(v, vert) * g, 1 / z};
}
P imageOf(V v) {
  v.y = -v.y;
  return proj(v);
}
inline void raster(P a, P b, P c, C color, unsigned char m = 0) {
  if (min({a.z, b.z, c.z}) <= 0)
    return;
  if (a.y > b.y)
    swap(a, b);
  if (a.y > c.y)
    swap(a, c);
  if (b.y > c.y)
    swap(b, c);
  if (c.y < 0 || a.y >= H || c.y - a.y < .0001 || max({a.x, b.x, c.x}) < 0 || min({a.x, b.x, c.x}) >= W)
    return;
  float ia = 1 / (c.y - a.y), dx = (c.x - a.x) * ia, dz = (c.z - a.z) * ia;
  float xmid = a.x + dx * (b.y - a.y), zmid = a.z + dz * (b.y - a.y);
  if (fabsf(b.x - xmid) < .0001)
    return;
  float dzx = (b.z - zmid) / (b.x - xmid);
  for (int k = 0; k < 2; k++) {
    P p = k ? b : a, q = k ? c : b;
    int start = max(0, (int)ceilf(p.y)), end = min(H, (int)ceilf(q.y));
    if (start >= end)
      continue;
    float dx2 = (q.x - p.x) / (q.y - p.y);
    for (int y = start; y < end; y++) {
      float x1 = a.x + (y - a.y) * dx, x2 = p.x + (y - p.y) * dx2;
      int startx = max(0, (int)ceilf(min(x1, x2))), endx = min(W, (int)ceilf(max(x1, x2)));
      if (startx >= endx)
        continue;
      float z = a.z + dz * (y - a.y) - x1 * dzx;
      for (int x = startx; x < endx; x++) {
        int j = y * W + x;
        float zz = z + x * dzx;
        if (zz >= dep[j]) {
          dep[j] = zz;
          canvas[j] = color;
          wet[j] = m;
        }
      }
    }
  }
}
void tri(V a, V b, V c, C l) {
  C color = air(l, dot((a + b + c) * .3333 - eye, axisZ));
  raster(proj(a), proj(b), proj(c), color);
  if (reflectOn)
    raster(imageOf(a), imageOf(b), imageOf(c), color, 1);
}
void quad(V a, V b, V c, V d, C l) {
  C color = air(l, dot((a + c) * .5 - eye, axisZ));
  P p = proj(a), q = proj(b), r = proj(c), s = proj(d);
  raster(p, q, r, color);
  raster(p, r, s, color);
  if (reflectOn) {
    p = imageOf(a);
    q = imageOf(b);
    r = imageOf(c);
    s = imageOf(d);
    raster(p, q, r, color, 1);
    raster(p, r, s, color, 1);
  }
}
void rod(V a, V b, float w, C l, float endw = -1) {
  V v = norm(cross(b - a, axisZ)) * .5;
  V i = v * w, j = v * (endw < 0 ? w : endw);
  quad(a + i, a - i, b - j, b + j, l);
}
void box(V o, V i, V j, V k, C c) { // o is base centre, full spans
  V a = o - (i + k) * .5, b = a + i, d = a + k, e = d + i;
  quad(a, b, b + j, a + j, c);
  quad(b, e, e + j, b + j, c * .73);
  quad(d, e, e + j, d + j, c * .79);
  quad(a, d, d + j, a + j, c * 1.08);
  quad(a + j, b + j, e + j, d + j, c * 1.25);
}
void block(V o, float w, float h, float d, C c) { box(o, {w, 0, 0}, up * h, {0, 0, d}, c); }
void lathe(V o, float r, float R, float h, C l, int steps = 36, float phase = 0, float shine = 0) {
  V a = spin(phase);
  for (int j = 1; j <= steps; j++) {
    V b = spin(phase + TAU * j / steps);
    float v = (a.x + b.x) * .5;
    float light = .75 - .27 * v + .32 * fall(35 * sq(v + .6f)) + shine * fall(130 * sq(v + .54f));
    quad(o + a * r, o + b * r, o + b * R + up * h, o + a * R + up * h, l * light);
    a = b;
  }
}
void ball(V o, float r, C c, int m = 18, float h = 1) {
  float a = -1, x = 0;
  for (int i = 1; i <= m; i++) {
    float b = -cosf(PI * i / m), y = sinf(PI * i / m);
    lathe(o + up * (a * r * h), r * x, r * y, (b - a) * r * h, c * (.9f + .38f * b), 2 * m, 0, .27);
    a = b;
    x = y;
  }
}
void dot2(float x, float y, float rx, float ry, C c, float alpha = 1, int mode = 0) {
  if (rx < .01 || ry < .01)
    return;
  float A = 1 / (rx * rx), B = 1 / (ry * ry);
  int lo = max(0, int(y - ry)), hi = min(H - 1, int(y + ry));
  for (int j = lo; j <= hi; j++) {
    float b = 1 - sq(j - y) * B;
    if (b < 0)
      continue;
    float r = rx * sqrtf(b);
    int l = max(0, int(ceilf(x - r))), h = min(W - 1, int(x + r));
    for (int i = l; i <= h; i++) {
      int k = j * W + i;
      float a = alpha;
      if (mode)
        a *= sq(b - sq(i - x) * A);
      canvas[k] = mode == 2 ? canvas[k] + c * a : mix(canvas[k], c, a);
    }
  }
}
void glow(float x, float y, float r, C c, float a = 1) {
  dot2(x, y, r, r, c, a * .23, 2);
  dot2(x, y, r * .45, r * .45, c, a * .34, 2);
  dot2(x, y, r * .18, r * .18, c, a * .58, 2);
}
void line(float x, float y, float X, float Y, float w, C c, float alpha = 1) {
  bool flip = fabsf(X - x) < fabsf(Y - y);
  if (flip) {
    swap(x, y);
    swap(X, Y);
  }
  if (x > X) {
    swap(x, X);
    swap(y, Y);
  }
  float d = (Y - y) / (X - x + .0001f), ww = max(.48f, .5f * w * sqrtf(1 + d * d));
  for (int i = max(0, (int)roundf(x)); i <= min((flip ? H : W) - 1, int(roundf(X))); i++) {
    float v = y + (i - x) * d;
    for (int j = max(0, (int)floorf(v - ww)); j <= min((flip ? W : H) - 1, int(ceilf(v + ww))); j++) {
      int k = flip ? i * W + j : j * W + i;
      canvas[k] = mix(canvas[k], c, alpha * sat(ww + .5f - fabsf(j - v)));
    }
  }
}
void flat(float x, float y, float X, float Y, float a, float b, C c) {
  raster({x, y, 10}, {X, Y, 10}, {a, b, 10}, c);
}
struct Sky {
  unsigned top, middle, low, far, hill, sea;
  float x, y, r;
  bool night = false;
};
const Sky dawn{0x458791, 0xffd8ae, 0xffefd0, 0xc3c6b2, 0x174650, 0x337b7f, .295, .73, .053},
    blue{0x478fa9, 0x9ed7db, 0xffecc5, 0xc3dad0, 0x154653, 0x147984, .72, .85, .035},
    dusk{0x1c416c, 0xf19479, 0xffd893, 0xd9a28a, 0x2c354c, 0x22506a, .69, .75, .073},
    night{0x071332, 0x134672, 0x77b0ba, 0x3d7084, 0x0b1d34, 0x0c344c, .71, .55, .07, true};
float sunX, sunY;
C sunC;
void sky(Sky s, bool lake = true, float shift = 0, float wisps = 1) {
  fog = col(s.far);
  water = col(s.sea);
  reflectOn = lake;
  float horizon = max(H * .20f, hor), hh = H * .001;
  sunX = (s.x + shift) * W;
  sunY = s.y * horizon;
  float R = s.r * H;
  sunC = s.night ? C{79, 153, 218} : C{255, 154, 60};
  vector<C> row(W);
  for (int y = 0; y < H; y++) {
    float h = lake ? min(float(y), 2 * horizon - y) : y;
    float g = sat(h / horizon), yy = h / H, dy = (h - sunY) / H;
    C base = mix(mix(col(s.top), col(s.middle), powf(g, 1.4)), col(s.low), ramp(.64, 1, g));
    for (int x = 0; x < W; x++) {
      float xx = float(x) / W, dx = (x - sunX) / H, dist = dx * dx + dy * dy;
      float cl = f(xx * 345 + T * 2, yy * 985 + ID * 29);
      float cirrus = sm(.23f + cl * 1.65f) * .45 * wisps;
      C c = mix(base, (s.night ? C{109, 139, 169} : C{255, 246, 225}) * (.9f + cl * .23f),
                cirrus * (s.night ? .26 : 1));
      c = c + sunC * ((s.night ? .38f : .58f) * fall(dist * 26));
      if (R > 0 && dist < sq(R / H))
        c = s.night ? C{249, 240, 213} : C{310, 275, 199};
      canvas[y * W + x] = c;
      wet[y * W + x] = lake && y >= hor;
    }
  }
  if (s.night) {
    state = 389;
    for (int i = 0; i < 340; i++) {
      float x = rnd() * W + shift * W, y = rnd() * horizon * .84, r = randf(.3, 1.35) * S;
      dot2(x, y, r, r, {240, 245, 255}, .45 + .3 * sin(T * 2 + i));
    }
  }
}
void hills(Sky s, int count, float height, float shift = 0, float valley = 0, int seed = 84) {
  for (int i = 0; i < count; i++) {
    float w = (i + 1.f) / count;
    C c = mix(col(s.far), col(s.hill), w * .85f + .07f);
    for (int j = 0; j < W; j++) {
      float x = float(j) / W + shift * (.5 + w);
      float b = i * 103 + seed;
      float g = f(x * 272, b);
      float h = height * (.96f - .67f * w) *
                (.86 + g * .93 + .16 * cosf(11 * x + i * 4) + .05 * n(x * 360, b) + .033 * n(x * 845, b));
      h *= 1 - valley * fall(17 * sq(x - .54f));
      int start = int(hor - H * h);
      for (int y = max(0, start); y < min(H, int(ceilf(2 * hor - start))); y++) {
        if (!reflectOn && y >= hor) {
          if (i == count - 1)
            for (int k = y; k < H; k++)
              canvas[k * W + j] = mix(c, col(s.far), (.54f - .21f * w) * ramp(.31, 0, (k - hor) / H));
          break;
        }
        float v = (hor - fabsf(y - hor) - start) / (H * h + 1);
        C l = mix(c, col(s.far), sat(v) * (.54f - .21f * w));
        canvas[y * W + j] = l + (f(615 * x + b, (y + 2 * j) * .33f) * 11 + g * 14) * w;
      }
    }
  }
}
float ripple = 0, rx = 0, ry = 0;
void pond(float amp = 1, float gloss = 1) {
  if (!reflectOn)
    return;
  copyBuf = canvas;
  for (int j = max(0, int(hor)); j < H; j++) {
    float h = (j - hor) / H, sy = float(j) / H;
    float blend = min(.86f, h * 1.5f + .11f);
    for (int i = 0; i < W; i++) {
      int k = j * W + i;
      if (!wet[k])
        continue;
      float x = float(i) / W;
      float g = f(x * 740 + T * 16, sy * 3870 - T * 75) + .5f * f(x * 1390 - T * 12, sy * 8800 + T * 116);
      float dx = g * (1 + h * 7) * S * amp, dy = g * (.8 + h * 30) * S * amp;
      if (ripple > 0) {
        float vx = x - rx, vy = (sy - ry) * 1.75f;
        float dist = sqrtf(vx * vx + vy * vy), l = dist - ripple;
        if (l < .02 && l > -.19) {
          float z = sinf(l * 163) * fall(440 * l * l) * sat(ripple * 45) * S * sat(2.1 - ripple * 3);
          dx += vx * 65 * z;
          dy += vy * 69 * z;
          g += z * .7;
        }
      }
      int a = clamp(i + int(dx), 0, W - 1), b = clamp(j + int(dy), 0, H - 1);
      C c = copyBuf[b * W + a];
      float v = fall(82 * sq((i - sunX) / W)) * (.35f + 1.1f * h);
      c = mix(c, water, blend * (1 - .58f * v)) + (g * 17);
      float shine = sat((g + .27f * v - .395f) * 9);
      canvas[k] = c + sunC * ((shine * (.16f + v * 1.8f) + .19f * v) * gloss);
    }
  }
  reflectOn = false;
}
void bird(float x, float y, float w, float ph, C c, float flip = 1) {
  float v = sin(T * 5.6 + ph), k = cos(T * 5.6 + ph);
  for (int side : {-1, 1}) {
    float a = x + side * w * .49f, b = y - w * (.21 + .27 * v) + side * w * .11;
    float e = x + side * w * (.84 + .12 * k), g = y + w * (-.055 - .56 * v + .21 * k) + side * w * .22;
    flat(x - w * .125, y, a, b, x + w * .12, y + w * .06, c);
    flat(a, b, e, g, a - side * w * .16, b + w * .145, c);
    line(x, y, a, b, max(.8f, w * .075f), c);
    line(e, g, a, b, max(.8f, w * .055f), c);
  }
  dot2(x, y, w * .23, w * .078, c);
  line(x, y, x + w * .43 * flip, y - .07 * w, max(.8f, w * .067f), c);
}
void flock(float x, float y, float r, int m, C c, int dir = 1) {
  state = 123;
  for (int j = 0; j < m; j++) {
    float s = randf(.35, .95);
    float a = x + (u - .5) * dir * s * .4 + rnd() * .17,
          b = y + randf(-.067, .06) + .014 * sin(j + T * 1.5);
    bird(a * W, b * H, s * r * W, float(j) * 5, c, dir);
  }
}
void branch(float x, float y, float size, int sign = 1) {
  state = 687;
  C ink = col(0x103c3d);
  for (int j = 0; j < 19; j++) {
    float sx = x + sign * randf(-.04, .36) * size, sy = y + randf(-.15, .02) * size,
          len = randf(.13, .48) * size;
    float a = sx * W, b = sy * H;
    for (int k = 1; k <= 19; k++) {
      float v = k / 19.f;
      float px = (sx + sign * size *
                           (.014 * sin(5 * v + T * 1.2 + j) + .094 * sqrt(v) + .025 * v * cosf(T + j))) *
                 W,
            py = (sy + len * v) * H;
      line(a, b, px, py, S * size * 1.8, ink, .8);
      int h = k % 2 ? 1 : -1;
      float dx = size * h * randf(.006, .021) * W, dy = randf(.016, .052) * H * size;
      C l = mix(ink, col(0x719460), rnd() * .64f);
      float X = px + dx, Y = py + dy;
      flat(px, py, px + dx * .88, py + dy * .3, X, Y, l);
      flat(px, py, px + dx * .35, py + dy * .65, X, Y, l);
      a = px;
      b = py;
    }
  }
}
#include "detail.h"
#include "islands.h"
#include "jiangnan.h"
void pagoda(V o, float h, bool lit) {
  float s = h / 6;
  C roof = lit ? col(0x2a2332) : col(0x433935), w = lit ? col(0xe98a32) : col(0xa86340);
  lathe(o, 1.7 * s, 1.47 * s, .43 * s, col(0xa99a80), 8, .393);
  for (int j = 0; j < 5; j++) {
    float r = s * (1.325 - .1 * j);
    V p = o + up * s * (.43 + .88 * j);
    lathe(p, r * .68, r * .68, .83 * s, w, 8, .393);
    lathe(p, r * .91, r * .93, .09 * s, roof, 8, .393);
    lathe(p + up * s * .12, r * .91, r * .93, .026 * s, w * 1.5, 8, .393);
    for (int k = 0; k < 32; k++) {
      V d = spin(.393 + TAU * k / 32);
      rod(p + d * (.68 * r), p + d * (.68 * r) + up * .71 * s, .043 * s, roof);
      rod(p + d * (.92 * r), p + d * (.92 * r) + up * .18 * s, .019 * s, roof);
      auto e = [&](int i, int l) {
        float a = (i % 4) / 2.f - 1, b = p.z;
        float m = 1 - .077 * (1 - a * a);
        return p +
               spin(.393 + TAU * i / 32) * (r * (l == 0   ? 1.15 * m
                                                 : l == 1 ? .82f
                                                          : .53f)) +
               up * s *
                   (l == 0   ? .51 + .23 * a * a
                    : l == 1 ? .68
                             : .93);
      };
      for (int l = 0; l < 2; l++)
        quad(e(k, l), e(k + 1, l), e(k + 1, l + 1), e(k, l + 1), roof * (1 - .28 * d.x));
      rod(e(k, 0), e(k + 1, 0), .033 * s, w * 1.7);
    }
  }
  V a = o + up * s * 4.88;
  lathe(a, .49 * s, .036 * s, .45 * s, roof, 8, .393);
  rod(a, a + up * 1.18 * s, .1 * s, w, .02 * s);
  for (int j = 0; j < 6; j++)
    lathe(a + up * s * (.42 + j * .087), s * (.15 - .015 * j), .01 * s, .07 * s, w * 1.55, 14);
}
void poolTower(V p, float s, bool lamp) {
  C stone = lamp ? col(0x746956) : col(0xb29c7a);
  V y = up * s;
  float last = 0, r = .94;
  float dims[][2] = {{.13, .93},  {.23, .72},  {.33, .72},  {.38, .53},  {.5, .57},   {.57, .49},
                     {.68, .49},  {.77, .6},   {.89, .64},  {1.48, .64}, {1.6, .54},  {1.65, .7},
                     {1.78, .48}, {1.83, .47}, {1.92, .29}, {2, .24},    {2.09, .29}, {2.18, .22},
                     {2.24, .1},  {2.35, .16}, {2.48, .08}, {2.64, 0}};
  for (auto &d : dims) {
    // Turned limestone, darkened under each projecting ring.
    float R = d[1], h = d[0] - last;
    surface(118, 5, [&](float a, float v) {
      V D = spin(a * TAU);
      float radius = mix(r, R, v), H = last + h * v;
      V q = p + (D * radius + up * H) * s;
      V N = norm(D * h + up * (r - R));
      float wear = .82f + .09f * sinf(25 * H) + .025f * sinf(114 * H);
      C c = mix(col(0x566252), stone * wear, ramp(0, .192, H));
      c = lit(q, N, c, .098, .27) * (.92f + .22f * v);
      return Pt{q, c};
    });
    last = d[0];
    r = d[1];
  }
  for (int j = 0; j < 5; j++) {
    V v = spin(-1.22 + TAU * j / 5), e = cross(up, v), o = p + y * 1.18 + v * s * .652;
    auto arc = [&](int i, float r) {
      float a = TAU * i / 32;
      return o + (e * cosf(a) + up * sinf(a)) * s * r;
    };
    for (int i = 0; i < 32; i++) {
      tri(o, arc(i, .173), arc(i + 1, .173), lamp ? C{440, 255, 116} : col(0x2b3031));
      quad(arc(i, .173), arc(i, .205), arc(i + 1, .205), arc(i + 1, .173),
           stone * (.72 - .32 * sin(TAU * i / 32)));
    }
  }
  for (int j = 0; j < 20; j++) {
    V d = spin(TAU * j / 20), l = cross(d, up);
    V o = p + d * (.567f * s) + y * .766;
    ell(o, d * (.066 * s), up * (.101 * s), l * (.064 * s), stone * .93, 5, .062);
    for (int k = 0; k < 2; k++) {
      V o = p + d * (.62f * s) + y * (.92f + .519f * k);
      rod(o - d * .011 * s, o + d * .031 * s, .045 * s, stone * 1.06);
    }
  }
  for (int j = 0; j < 24; j++) {
    V a = spin(TAU * j / 24);
    rod(p + a * .705 * s + y * .235, p + a * .57 * s + y * .4, .05 * s, stone * .75);
  }
}
void lake() {
  bool moon = ID == 30;
  bool close = ID == 1;
  Sky s = moon ? night : dawn;
  if (!moon)
    s.x = .365, s.y = .435;
  else {
    s.x = .508;
    s.y = .35;
  }
  float h = close ? .68f : moon ? 2.8 - u * .95 : 1.35 + u * 1.91;
  camera({(close  ? -1.1f
           : moon ? .6f
                  : -.6f) *
              (1 - u),
          h,
          close  ? 3.5f + u * .86f
          : moon ? -u * 3
                 : u * 1.78f},
         {0, close ? .05f : h - .73f, 20}, .86);
  if (close)
    camera({-.7f + u * .3f, h, 4 + u * 1.4f}, {0, -.82f, 10}, .88);
  sky(s, true, -.009 * u);
  hills(s, 6, .211, .022 * u, .32);
  mist = .004f;
  V base{21, 4.2, 79};
  pagoda(base, 14.3, moon);
  state = 728;
  for (int j = 0; j < 430; j++) {
    float x = randf(-2, 53), r = randf(.5, 1.65);
    float y = 4 * fall(sq(x - 21) * .012) + .46 * sin(x * .42) + .42;
    V o{x, 0, randf(67, 78)};
    C l = mix(col(s.hill), fog, rnd() * .21);
    V b = o + up * y;
    rod(o, b, r * 1.8, l * .72);
    for (int k = 0; k < 5; k++) {
      float R = r * randf(.25, .74);
      V m = b + V{randf(-r, r) * .78f, randf(-r, r) * .51f, randf(-.5, .5)};
      C c = l * randf(.67, 1.17);
      crown(m, R, c, .96);
      crown(m, R, c, .91, true);
      V base = m - up * (r * .9f);
      if (base.y > .38f) {
        crown(base, r * .74f, c * .71f, 1.22f);
        crown(base, r * .73f, c * .7f, 1.15f, true);
      }
      for (int v = 0; v < 11; v++) {
        V g = m + spin(v * 2.4f) * R * .754f + up * (R * (prnd(j * 142 + k * 41 + v) * 1.25f - .42f));
        crown(g, R * .36f, c * (1 + .42f * prnd(v + j)), 1.12f);
      }
    }
  }
  if (moon)
    for (int j = 0; j < 140; j++) {
      V o{randf(-30, 38), .4f, 66};
      rod(o, o + up * randf(.02, .19), randf(.03, .3), {361, 204, 80});
    }
  vector<V> towers =
      close ? vector<V>{{.7, 0, 10.2}} : vector<V>{{-2.85, 0, 10.2}, {.95, 0, 15.3}, {5.05, 0, 20.4}};
  for (V p : towers)
    poolTower(p, close ? 1 : .735, moon);
  if (!close)
    boat({-3.5f + u * 2.5f, .01f, 25}, 1.73, moon);
  if (close) {
    rx = .424;
    ry = .67;
    ripple = (t - 2) * .37;
  }
  if (moon) {
    rx = .692;
    ry = .758;
    ripple = (t - 1.2) * .13;
  }
  grainStone(89, .32, 36);
  pond(.8, moon ? .4 : .86);
  if (moon)
    for (V p : towers)
      for (int i = 0; i < 2; i++) {
        P a = proj(p + up * .86 + spin(-1.22 - i * TAU / 5) * .49);
        glow(a.x, a.y, .028 * W, {255, 132, 29}, .87);
      }
  if (!moon) {
    glow(sunX, sunY, H * .28, {255, 173, 83}, .48);
    if (!close)
      flock(.42, .29, .014, 7, col(0x40565a));
  }
  if (!close)
    branch(1.08, -.01, .754, -1);
  if (close) {
    branch(.03, -.02, .8);
    float x = .424f * W, y = (.3065f + .3635f * sq(sat((t - 1.436f) / .564f))) * H;
    // Vein coordinates and the dew point share the same curved midrib.
    auto willow = [&](float v, float w) {
      float r = .044f * powf(max(0.f, sinf(v * PI)), .87f) * (1 - .21f * v);
      return P{W * (.229f + .195f * v - .23f * r * w),
               H * (.141f + .149f * v - .028f * sinf(v * PI) + r * w), 10};
    };
    P a = willow(0, 0);
    line(-.01 * W, -.012 * H, a.x, a.y, 9 * S, col(0x26443b));
    for (int i = 0; i < 82; i++)
      for (int k = -10; k < 10; k++) {
        auto leaf = [&](int i, int k) {
          float v = i / 82.f, w = k / 10.f;
          C c = mix(col(0x123f35), col(0x88ac53),
                    sat(.57f + .18f * v - .27f * w - .21f * abs(w) + .094f * f(84 * v, 119 * w)));
          return SV{willow(v, w), c};
        };
        SV a = leaf(i, k), b = leaf(i + 1, k), c = leaf(i + 1, k + 1), d = leaf(i, k + 1);
        fillGrad(a, b, c);
        fillGrad(c, d, a);
        if (k == 0)
          line(a.p.x, a.p.y, b.p.x, b.p.y, S * 2, col(0xc2ce7d), .6);
      }
    for (int i = 0; i < 36; i++) {
      float t = (i + 1) * .024f;
      P a = willow(t, 0), b = willow(t + .102f, i % 2 ? .91f : -.93f);
      line(a.x, a.y, b.x, b.y, 1.1 * S, col(0xabc376), .54f);
    }
    if (t < 2) {
      float r = (.0118f + .004f * ramp(0, 1.42, t)) * H;
      dot2(x, y, r, r * 1.18, col(0x327479), .86);
      dot2(x, y, r * .81, r * .93, col(0xdae8c7), .61);
      dot2(x, y + r * .52, r * .84, r * .52, col(0xffcb72), .93, 1);
      dot2(x - r * .36, y - r * .53, r * .204, r * .243, col(0xffffff));
      dot2(x + r * .41, y + r * .54, r * .117, r * .145, col(0xfffefa));
    }
    fade = ramp(0, .8, t);
  }
}
#include "scenes.h"
#include "end.h"
