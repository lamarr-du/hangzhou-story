// Qiandao Lake. Carve a single continuous navigable channel out of a shared heightfield.
float fairway(float z) { return 1.7f + 5.35f * sinf((z - 32) * .078f); }
V keel(float z) { return {fairway(z), 0, z}; }
struct Shore {
  V p;
  C c;
};
struct Copse {
  V p;
  float r;
  C c;
};
struct Lakebed {
  static constexpr int NX = 851, NZ = 817;
  static constexpr float step = .217f;
  vector<Shore> a;
  vector<Copse> trees;
  Shore &get(int i, int j) { return a[i + j * NX]; }
  float clearance = 10000;
  void build() {
    a.resize(NX * NZ);
    state = 6562;
    for (int j = 0; j < NZ; j++)
      for (int i = 0; i < NX; i++)
        get(i, j).p = {(i - 425) * step, -2, 5 + j * step};
    for (int k = 0; k < 365; k++) {
      float z = randf(5, 185), x = randf(-.74, .74) * (z + 7), r = randf(1.55, 9.28),
            length = r * randf(.39, .86);
      if (abs(x - fairway(z)) < r * .56 + 6 || abs(x) > 90)
        continue;
      V dir = spin(randf(0, PI)), ort = cross(dir, up);
      float h = randf(.36, .67) * r, asym = randf(-.39, .39);
      int R = ceil(1.7 * r / step), X = x / step + 425, Z = (z - 5) / step;
      for (int j = max(0, Z - R); j <= min(NZ - 1, Z + R); j++)
        for (int i = max(0, X - R); i <= min(NX - 1, X + R); i++) {
          V &o = get(i, j).p;
          if (abs(o.x - fairway(o.z)) < 6.8f)
            continue;
          V v = o - V{x, 0, z};
          float l = dot(v, dir) / r, w = dot(v, ort) / length + asym * sinf(l * 3.6);
          float m = l * l + w * w;
          if (m > 2.4)
            continue;
          float a = .84f - m + .77f * f(o.x * 12.f, o.z * 12.f) + .28f * f(o.x * 40 + 719, o.z * 40);
          float hill = (a > 0 ? powf(a, .82f) : a) * h * .84;
          hill = min(hill, (abs(o.x - fairway(o.z)) - 6.8f) * .59f);
          o.y = max(o.y, hill);
        }
    }
    for (int j = 1; j < NZ - 1; j++)
      for (int i = 1; i < NX - 1; i++) {
        auto &g = get(i, j);
        V p = g.p;
        if (p.y < -.45)
          continue;
        if (p.y > 0)
          clearance = min(clearance, abs(p.x - fairway(p.z)));
        V normal = norm(cross(get(i, j + 1).p - get(i, j - 1).p, get(i + 1, j).p - get(i - 1, j).p));
        float shade =
            sat(.41f + dot(normal, norm(V{.73f, .55f, -.32f})) * .62f + .23f * f(p.x * 28, p.z * 28));
        C c = mix(col(0x0a3838), col(0x82a647), powf(shade, 1.36f)) * (.94f + .22f * n(i, j));
        g.c = p.y < .12 ? col(0xa68b5c) : c;
        if (p.y > .18f && prnd(i * NX + j) > .32f) {
          float r = randf(.105, .307) * (.67 + .33 * ramp(.18, .5, p.y));
          trees.push_back({p + V{randf(-.12, .12), r * .45f, randf(-.12, .12)}, r, c * randf(.87, 1.19)});
        }
      }
    assert(clearance >= 6.8f);
    // A common channel envelope also covers the longest V-shaped wake.
    float boatMargin = 999, wakeMargin = 999;
    for (int it = 0; it <= 150; it++) {
      float z = 36 + 20 * it / 150.f;
      for (int j = 0; j <= 240; j++) {
        float d = j / 16.f, b = z - 1.29f - d;
        V D = norm(keel(b + .1) - keel(b - .1)), X = cross(up, D);
        for (int m : {-1, 1}) {
          V p = keel(b) + X * m * (.32f + .158f * d + .45f * (.44f + d * .11f)) - D * .266f;
          wakeMargin = min(wakeMargin, 6.8f - abs(p.x - fairway(p.z)) - .5f);
        }
      }
      V D = norm(keel(z + .02) - keel(z - .02)), X = cross(up, D);
      for (float m : {-.49f, .49f})
        for (int j = -16; j < 18; j++) {
          V p = keel(z) + X * m + D * (j * .1f);
          boatMargin = min(boatMargin, 6.8f - abs(p.x - fairway(p.z)) - .5f);
        }
    }
    assert(boatMargin > 4 && wakeMargin > 1);
    if (getenv("METRICS"))
      cerr << "Route checks 151  hull reserve " << boatMargin << "  foam reserve " << wakeMargin
           << " scene units, including terrain grid tolerance\n";
  }
};
Lakebed lakebed;
// Individual shaded tree crowns with depth, mirrored highlights optional.
void crown(V o, float r, C color, float lift = 1, bool mirror = false) {
  P p = mirror ? imageOf(o) : proj(o);
  if (p.z < 0 || p.z > 1)
    return;
  float d = focal * r * p.z, h = d * lift;
  if (p.x + d < 0 || p.x - d >= W || p.y + h < 0 || p.y - h >= H)
    return;
  C tint = air(color, 1 / p.z);
  float ir = 1 / (d * d), ih = 1 / (h * h), zstart = p.z, ampl = r * p.z * p.z * .75;
  for (int y = max(0, int(p.y - h)); y <= min(H - 1, int(p.y + h)); y++) {
    float v = (y - p.y) / h, b = 1 - v * v;
    if (b < 0)
      continue;
    float w = d * sqrtf(b);
    for (int x = max(0, int(p.x - w) + 1); x <= min(W - 1, int(p.x + w)); x++) {
      float u = (x - p.x) / d, t = 1 - v * v - u * u;
      int i = y * W + x;
      float z = zstart + ampl * t;
      if (dep[i] > z)
        continue;
      float l = mirror ? .74f : (.78f + .26f * t + .24f * u - .32f * v);
      dep[i] = z;
      canvas[i] = tint * l;
      wet[i] = mirror;
    }
  }
}
void cruiser(float z) {
  V o = keel(z), Z = norm(keel(z + .02) - keel(z - .02)), X = cross(up, Z);
  auto pos = [&](float x, float y, float z) { return o + X * x + up * y + Z * z; };
  C navy = col(0x162f44), snow = col(0xfffae9);
  auto hull = [&](int i, int k, float y) {
    float a = i * .05;
    return pos(k * .41f * (1 - powf(a, 5)) * (.82f + y), y + .045f * sq(a), -1.49f + 3.16f * a);
  };
  for (int i = 0; i < 20; i++) {
    for (int k : {-1, 1})
      for (float a : {.0f, .08f}) {
        float h = a == 0 ? .08f : .234f;
        quad(hull(i, k, a), hull(i + 1, k, a), hull(i + 1, k, h), hull(i, k, h), a == 0 ? navy : snow);
      }
    quad(hull(i, -1, .234), hull(i + 1, -1, .234), hull(i + 1, 1, .234), hull(i, 1, .234), snow);
  }
  box(pos(0, .216, -.2), X * .64, up * .276, Z * 1.85, navy);
  box(pos(0, .49, -.19), X * .737, up * .048, Z * 1.91, snow);
  for (int i = 0; i < 5; i++)
    for (int k : {-1, 1})
      rod(pos(k * .329, .2, .7f - i * .427f), pos(k * .329, .51, .7f - i * .427f), .033, snow);
  box(pos(0, .54, -.24), X * .36, up * .034, Z * .95, col(0x478ba5));
  rod(pos(0, .5, -.79), pos(0, .904, -.79), .034, snow);
  tri(pos(0, .90, -.8), pos(.15, .84, -1.22), pos(0, .71, -.8), col(0xec4226));
  state = 437;
  for (int k : {-1, 1}) {
    for (int j = 0; j < 240; j++) {
      float d = j / 16.f, m = 1 - j / 240.f, b = z - d - 1.29f;
      V D = norm(keel(b + .1) - keel(b - .1)), A = cross(up, D);
      float s = .32f + d * .158f;
      V v = keel(b) + A * (k * s) + up * .023;
      rod(v, v - D * .096, (.144f + .079f * m) * min(1.f, m * 3), mix(col(0x448e8d), snow, m * .87));
      for (int h = 0; h < 8; h++) {
        float w = k * s + randf(-.45, .45) * (.44f + d * .11f);
        if (h == 0)
          w *= randf(-.8, .8);
        V p = keel(b) + A * w + up * .014;
        rod(p, p - D * randf(.04, .265), randf(.024, .106) * (.34 + .66 * m),
            mix(col(0x2b8791), snow, m * randf(.58, 1.0)));
      }
    }
  }
}
void isles() {
  if (lakebed.a.empty())
    lakebed.build();
  float z = 36 + u * 20;
  camera({-10 + u * 16, 28 + u * 13, -9 + u * 19}, {1 + u * 3, 0, 42 + u * 17}, .78f, -.034f + .101f * u);
  mist = .0045;
  fog = col(0xbddcce);
  autoFog = true;
  reflectOn = false;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int k = y * W + x;
      float a = x * 1.f / W, b = y * 1.f / H;
      C g = mix(col(0x94bec2), col(0x086773), ramp(-.19, .84, b));
      float v = f(a * 770 + T * 7, b * 3492 - T * 35) + .36 * n(a * 400, b * 1181);
      float r = fall(sq((a - .745 + .06 * u) * 13) + sq(b * 2));
      canvas[k] = g + C{225, 197, 120} * r * (.61 + sat((v - .166) * 5)) + v * 15;
    }
  auto &L = lakebed;
  for (int j = 1; j < L.NZ - 2; j++)
    for (int i = 1; i < L.NX - 2; i++) {
      auto &a = L.get(i, j), &b = L.get(i + 1, j), &c = L.get(i + 1, j + 1), &d = L.get(i, j + 1);
      if (max({a.p.y, b.p.y, c.p.y, d.p.y}) <= -.04)
        continue;
      if (min({a.p.y, b.p.y, c.p.y, d.p.y}) < -.04) {
        const Shore *v[] = {&a, &b, &c, &d, &a};
        V clipped[9];
        int count = 0;
        for (int t = 0; t < 4; t++) {
          V p = v[t]->p, q = v[t + 1]->p;
          if (p.y >= -.04)
            clipped[count++] = p;
          if ((p.y < -.04) != (q.y < -.04))
            clipped[count++] = mix(p, q, (-.04f - p.y) / (q.y - p.y));
        }
        for (int n = 2; n < count; n++)
          tri(clipped[0], clipped[n - 1], clipped[n], col(0x739070));
        continue;
      }
      auto pt = [&](const Shore &h) {
        V p = h.p;
        return Pt{{p.x, max(0.f, p.y), p.z}, p.y < -.09 ? col(0x38908b) : h.c};
      };
      Gquad(pt(a), pt(b), pt(c), pt(d));
    }
  for (auto &p : L.trees)
    crown(p.p, p.r, p.c, 1.12f);
  grainStone(124, .38, 151);
  cruiser(z);
  for (int i = 0; i < int(H * .46); i++) {
    float h = ramp(.46f, 0, float(i) / H) * .34f;
    for (int j = 0; j < W; j++)
      canvas[i * W + j] = mix(canvas[i * W + j], col(0xb7d6d4), h);
  }
  soften(.35);
}
