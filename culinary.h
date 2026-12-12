// Contact geometry for the food close-ups. Units are shared by the utensils,
// hand, leaf bed and shadows. The top of the rolled lip is higher than the pan.
float panHeight(float r2) { return .102f * min(r2, 3.25f * 3.25f); }
float ironClearance(V p) {
  float rs = sq(p.x) + sq(p.z);
  return p.y - panHeight(rs) - .063f * ramp(3.13f * 3.13f, 3.22f * 3.22f, rs);
}
struct Sweep {
  V origin, X, Z;
  float lift, drag, phase;
  V at(float x, float y, float z) const { return origin + X * x + up * y + Z * z; }
  float shade(V p) const {
    float x = dot(p - origin, X), z = dot(p - origin, Z);
    return 1 - (.53f - .31f * lift) * fall(5 * sq(z + .095f) + 3 * sq(x - clamp(x, -.66f, 1.28f)));
  }
};
Sweep roasting(float v) {
  float a = TAU * (v * 2 - .042f), push = ramp(.91, -.91, cosf(a)), drag = sin(a);
  V X = spin(.32f - .19f * drag + .09f * push);
  return {V{.66f - 1.43f * push, 0, .33f * drag - .16f}, X, cross(X, up), ramp(.03, -.87, drag), drag, a};
}
void teaMaster(const Sweep &m) {
  V X = m.X, Z = m.Z;
  float lift = m.lift;
  float minSkin = 20, minCloth = 20;
  // A continuous loft from the metacarpals to the wrist and up the forearm.
  // Offsets curve the fingertips down toward the leaves independently.
  C skin = col(0xdc9063), nail = col(0xf6be99);
  float curl = ramp(.17f, .97f, -cosf(m.phase)) * ramp(-.99f, -.14f, m.drag);
  float roll = .101f - .132f * m.drag - .386f * lift;
  float height = .431f + .102f * sq(m.origin.x) + .461f * lift + .049f * curl;
  auto arc = [&](float x) {
    return height + .11f * x + .228f * sq(max(0.f, x)) - .228f * sq(max(0.f, x - 1.42f));
  };
  auto protect = [&](V p, bool sleeve = false) {
    float x = dot(p - m.origin, X), z = dot(p - m.origin, Z);
    float angle = roll * ramp(1.17f, .29f, x);
    float y = p.y - height;
    p = p + up * (y * (cosf(angle) - 1) + z * sinf(angle)) +
        Z * (z * (cosf(angle) - 1) - y * sinf(angle));
    float minHeight = sleeve ? .088f : .0798f;
    p.y += max(0.f, minHeight - ironClearance(p));
    float &d = sleeve ? minCloth : minSkin;
    d = min(d, ironClearance(p));
    return p;
  };
  auto hue = [&](V p, V n, C c) {
    float a = roll * ramp(1.17f, .29f, dot(p - m.origin, X)), b = dot(n, Z);
    n = n + up * (n.y * (cosf(a) - 1) + b * sinf(a)) + Z * (b * (cosf(a) - 1) - n.y * sinf(a));
    C l = lit(p, n, c, .119, .28);
    return l + C{24, 8, 1} * sq(1 - sat(dot(n, norm(eye - p))));
  };
  auto bump = [](float a, float r) { return fall(sq(a / r)); };
  auto palm = [&](float x, float a) {
    float z = cosf(a), y = sinf(a);
    float f = ramp(.22f, .91f, x), g = ramp(.83, 1.85, x);
    float w = .419f - .128f * f + .101f * g + .028f * sinf(4 * x);
    float h = .15f + .059f * ramp(.01, .42, x) - .029f * f + .123f * g;
    float taper = sqrtf(sat(1 - sq(min(0.f, x - .024f) / .209f)));
    float cord = 0;
    for (int i = 0; i < 4; i++)
      cord += bump(z - (i - 1.5f) * (.478f - .077f * f), .115f);
    float bulge = 1 + .16f * bump(x - .048f, .132f) * cord + .069f * bump(x - .41f, .43f) * cord;
    float dy = copysignf(powf(abs(y), .69f), y) * h * taper * bulge;
    V p = m.at(x, arc(x) + dy, w * z * taper - .032f * sin(4 * x));
    float tendon = 0;
    for (int i = 0; i < 4; i++) {
      float a = z - (i - 1.5f) * (.478f - .077f * f);
      tendon += a * 1.41f * bump(a, .105f) * bump(x - .234f, .417f);
    }
    V n = norm(Z * (z * .67f + tendon) + up * y - X * (.11f + .39f * ramp(0, 1, x) + .72f * (1 - taper)));
    return Pt{protect(p), hue(p, n, skin * (.98f + .039f * cord * bump(x - .07f, .23f)))};
  };
  surface(72, 124, [&](float a, float t) { return palm(-.185f + t * 2.155f, TAU * a); });
  for (int j = 0; j < 5; j++) {
    bool thumb = j == 4;
    float w = thumb ? .132f : (j == 3 ? .083f : .099f);
    float len[] = {.89f, .978f, .899f, .704f, .673f};
    auto axis = [&](float s) {
      float flex = (1 + .14f * (j - 1)) * curl;
      float spread = (j - 1.5f) * (.196f + .041f * s + .054f * s * lift);
      float x = .015f - len[j] * s + .173f * flex * ramp(.41, 1, s);
      if (thumb) {
        spread = -.229f - .378f * s - .098f * sinf(PI * s) + .123f * curl * s;
        x = .611f - .845f * s - .048f * curl;
      }
      V p = m.at(x, 0, spread);
      float low = panHeight(sq(p.x) + sq(p.z)) + .174f + .057f * thumb + .414f * lift - .086f * flex -
                  .013f * sinf(j * 1.5 + s);
      p.y = mix(height - .012f - (thumb ? .032f : 0), low, s) +
            (.068f + .043f * lift + .078f * flex) * sinf(PI * s) + .012f * sinf(s * 2 * PI);
      return p;
    };
    auto finger = [&](float s, float a, bool polish) {
      V o = axis(s), d = norm(axis(s + .003) - axis(s - .003));
      V z = norm(cross(up, d)), y = norm(cross(d, z));
      float cap = sqrtf(sat(1 - sq(max(0.f, s - .888f) / .112f)));
      float j1 = thumb ? .53f : .42f, j2 = .736f;
      float radius = w *
                     (1.061f - .227f * s + .069f * bump(s - j1, .082f) + .048f * bump(s - j2, .057f) +
                      .06f * bump(s - .85f, .12f)) *
                     cap;
      float cut = 0;
      for (float k : {j1, j2})
        for (int i = -1; i <= 1; i++)
          cut += bump(s - k - .015f * i + .021f * sq(sinf(a)), .004f);
      float r = radius * (1 - .033f * cut);
      float bend = a + (thumb ? -.63f : .029f * (j - 1.4f));
      V n = y * cosf(bend) + z * sinf(bend);
      V p = protect(o + n * (r + (polish ? .0029f : 0)));
      n = norm(n + d * (max(0.f, s - .885f) * 12));
      float root = ramp(thumb ? .41f : .31f, .015f, s);
      n = norm(mix(n, norm(up - X * .17f + Z * (thumb ? -.54f : .15f * (j - 1.5f))), .69f * root));
      C c = skin * (1 - .265f * cut * sat(cosf(a)) - .052f * bump(s - .64f, .24f));
      if (polish)
        c = nail * (1 + .078f * ramp(.923, .951, s) - .108f * ramp(.85, .80, s));
      return Pt{p, hue(p, n, c) + float(polish) * 9.f};
    };
    surface(32, 102, [&](float a, float s) { return finger(s, a * TAU, false); });
    surface(16, 24, [&](float u, float s) {
      float w = .881f * powf(max(0.f, 1 - sq(s * 2 - 1)), .35f);
      return finger(.79f + s * .179f, (u * 2 - 1) * w, true);
    });
  }
  // Rolled linen cuff. Consecutive profiles use the same tangent as the wrist.
  auto sleeve = [&](float x, float r, float a, C tint) {
    V D = norm(X + up * .746f), Y = cross(Z, D);
    float wave = 1 + .034f * sinf(4 * a + 5 * x) + .017f * cosf(a * 7 - 6 * x);
    V n = Y * cosf(a) + Z * sinf(a);
    V p = m.at(x, arc(x), 0) + n * (wave * r);
    float twill = .042f * sinf(103 * a + 97 * x) + .04f * sinf(161 * x - 68 * a);
    return Pt{protect(p, true), lit(p, n, tint * (1 + twill + .098f * cosf(12 * x + 3 * a)), .064)};
  };
  struct Fold {
    float x, r;
    C c;
  };
  C linen = col(0xefd6ab), blue = col(0x195261);
  vector<Fold> folds = {{1.28, .276, linen * .56}, {1.25, .396, linen * .77},  {1.28, .433, linen},
                        {1.31, .442, linen},       {1.328, .431, linen * .64}, {1.342, .432, linen},
                        {1.49, .441, linen},       {1.5, .475, blue * .62},    {1.49, .532, blue},
                        {1.524, .56, blue * 1.16}, {1.55, .56, blue},          {1.7, .577, blue},
                        {1.72, .549, blue * .72},  {1.744, .577, blue},        {1.972, .58, blue},
                        {2.04, .559, blue * .63},  {2.18, .604, blue * 1.16},  {2.45, .59, blue},
                        {2.58, .645, blue * 1.13}, {2.67, .607, blue},         {3.26, .72, blue},
                        {5.8, .87, blue}};
  for (int i = 1; i < folds.size(); i++) {
    Fold a = folds[i - 1], b = folds[i];
    surface(96, max(2, int(56 * abs(b.x - a.x))), [&](float u, float s) {
      return sleeve(mix(a.x, b.x, s), mix(a.r, b.r, s), u * TAU, mix(a.c, b.c, s));
    });
  }
  for (int k = 0; k < 112; k++)
    rod(sleeve(1.565, .566, k * TAU / 112, blue).p, sleeve(1.565, .566, (k + .64f) * TAU / 112, blue).p,
        .006, col(0xb7c7af));
  if (getenv("METRICS"))
    cerr << "wok " << frame << " skin " << minSkin << " sleeve " << minCloth << "\n";
  assert(minSkin > .079f && minCloth > .087f);
}
void wok() {
  camera({-.93f + u * 1.32f, 4.3f - .46f * u, -5.24f}, {-.04f, .42f, -.12f}, .994f + .058f * u);
  studio(col(0x1b100e), col(0xa55d2f));
  autoFog = false;
  keyLight = norm(V{-.72, .84, .43});
  Sweep hand = roasting(u);
  surface(272, 138, [&](float u, float v) {
    V d = spin(TAU * u);
    float r = 3.25f * v;
    V p = d * r + up * panHeight(r * r), n = norm(up - d * (.204f * r));
    C c = lit(p, n, mix(col(0x292724), col(0x514743), sq(v)), .24, .29);
    return Pt{p, c * (hand.shade(p) * (.96f + .052f * sinf(50 * r)))};
  });
  surface(272, 18, [&](float u, float v) {
    V d = spin(TAU * u), n = up * sinf(TAU * v) + d * cosf(TAU * v);
    V p = d * 3.257f + up * 1.094f + n * .044f;
    return Pt{p, lit(p, n, col(0xb58653), .83, .134)};
  });
  lathe({}, 2.95, 3.285, 1.09, col(0x493324), 272);
  grainStone(128, .361, 20);
  state = 146;
  for (int i = 0; i < 3270; i++) {
    float a = randf(0, TAU), r = 2.584f * sqrtf(rnd()), layer = rnd();
    float reach = ramp(2.51f, .58f, r) * (.23f + .73f * layer);
    float angle = a + reach * (.139f * hand.phase + .18f * sinf(hand.phase + a * 2));
    V center = spin(angle) * r;
    float x = dot(center - hand.origin, hand.X), z = dot(center - hand.origin, hand.Z);
    float press = ramp(.79, .42, abs(z)) * ramp(.2, .77, hand.drag);
    float swept = press * ramp(-1.55, -.86, x) * ramp(.73, -.05, x);
    float scattered = 0;
    if (i % 17 == 1) {
      // A small group released at the end of the push. No per-frame random offsets.
      float flight = sat((.5f - .5f * cosf(hand.phase * 2 - 2.1f)) * .03f +
                         (fmodf(hand.phase + TAU, TAU) - 2.01f - .39f * layer) * 1.37f);
      float w =
          ramp(1.36, 2.05, fmodf(hand.phase + TAU, TAU)) * ramp(4.18, 3.15, fmodf(hand.phase + TAU, TAU));
      V start = V{-1.68f, 0, -.24f} + spin(a) * (.22 * r);
      center = mix(center, start + V{-.56f * flight, 0, .25f * flight * sinf(a)}, w);
      scattered = w * flight * (1 - flight) * (.42f + 2.84f * sq(layer));
    } else
      center = center - hand.X * ((x + 1.11f) * swept);
    float radius = length3(center);
    if (radius > 2.81f)
      center = center * (2.81f / radius);
    float h = panHeight(dot(center, center));
    float pile = .166f + .115f * ramp(2.5, 1.94, r) + .24f * swept;
    float below = ramp(.71, .34, abs(dot(center - hand.origin, hand.Z))) *
                  ramp(-1.09, -.71, dot(center - hand.origin, hand.X)) * (1 - hand.lift);
    center.y = h + .014f + layer * pile * (1 - .865f * below) + scattered;
    V dir = spin(randf(0, TAU) + hand.phase * .26f * reach + scattered * 6);
    float len = randf(.069, .202), wide = len * randf(.117, .241),
          t = randf(-.33, .33) + sin(a) * scattered;
    V D = dir + up * (t + .204f * dot(dir, center)), L = cross(dir, up);
    V U = norm(up - dir * D.y);
    L = L + U * (randf(-.84, .84) + scattered);
    float bend = randf(-.66, .74), fold = randf(.163, .65);
    C leaf = mix(col(0x245328), col(0xb0c74b), randf(.04, 1)) * (.47f + .51f * layer + .1f * rnd()) *
             hand.shade(center);
    auto point = [&](float v, float w) {
      V p = center + D * (v * len) + L * (w * wide * (1 - v * v)) +
            up * ((w * w * fold + bend * v * v) * wide);
      p.y = max(p.y, panHeight(sq(p.x) + sq(p.z)) + .008f);
      return p;
    };
    for (int k = 0; k < 5; k++) {
      float v = k * .4f - 1, b = v + .4f;
      V p = point(v, 0), q = point(b, 0);
      for (int j : {-1, 1}) {
        V a = point(v, j), z = point(b, j);
        V normal = norm(cross(a - z, (abs(v) < abs(b) ? a - p : z - q)) * j);
        C c = lit((p + q) * .5, normal, leaf, .185, .23);
        quad(p, q, z, a, c * (1 + .093f * v));
      }
      if (layer > .58f)
        rod(p + up * .0014f, q + up * .0014f, .0027, leaf * 1.42);
    }
  }
  teaMaster(hand);
  // Diffuse skin light across the bases of the digits, preserving the nail
  // plate, contours, and occlusions from foreground tea shoots.
  copyBuf = canvas;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int k = y * W + x;
      C c = copyBuf[k];
      if (c.x < 1.39f * c.y || c.x < 104 || dep[k] == 0)
        continue;
      V p = reconstruct(x, y, dep[k]) - hand.origin;
      float s = dot(p, hand.X);
      float w = ramp(-.4f, -.16f, s) * ramp(.984f, .63f, s);
      if (w < .002 || abs(dot(p, hand.Z)) > .85f)
        continue;
      C avg = c;
      float weight = 1;
      for (int j = 0; j < 53; j++) {
        float r = (1.f + .43f * j) * S;
        int a = x + int(r * cosf(2.4f * j)), b = y + int(r * sinf(2.4f * j));
        if (a < 0 || a >= W || b < 0 || b >= H)
          continue;
        int i = b * W + a;
        C l = copyBuf[i];
        if (l.x < 1.35f * l.y || l.x < 94)
          continue;
        float z = fall(sq((dep[i] - dep[k]) * 243));
        avg = avg + l * z;
        weight += z;
      }
      canvas[k] = mix(c, avg * (1 / weight), w * .96f);
    }
  grainStone(258, .071, 18);
  soften(.51);
  glow(.128 * W, .06 * H, .53 * H, {243, 145, 61}, .53);
  veils(.41, .525, .119);
  veils(1.16 - ramp(.86, 1, u) * .89, 1, 1.18 * ramp(.853, 1, u));
}
