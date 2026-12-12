// Porcelain, stock and garnishes. All patterns follow the surface in object space.
constexpr float brothY = 1.094f;
void chestnut() {
  studio(col(0x351411), col(0x9e4729));
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int k = y * W + x;
      V d = axisZ * focal + side * (x - W * .5f) + vert * (H * .5f - y);
      if (d.y >= 0)
        continue;
      V p = eye - d * (eye.y / d.y);
      if (p.z > 10)
        continue;
      float drift = f(11 * p.x, 53 * p.z), r = p.x * p.x + p.z * p.z;
      float grain = f(24 * p.x, 450 * p.z + 19 * drift) + .34f * n(4 * p.x, 104 * p.z + 3 * drift);
      float z = p.z * .615f - .063f;
      float fade = ramp(9, 2, p.z);
      C c = mix(col(0x4a1d12), col(0xb55c31), .61f + .35f * grain + .43f * drift);
      c = c * (.76f + .28f * ramp(.001, .008, abs(z - roundf(z))));
      float shadow = ramp(.54, 5.46, r + .5f * p.z);
      c = c * (.226f + .71f * shadow) + C{62, 25, 6} * fall(sq(.84f * p.x + 1.32f)) * shadow;
      canvas[k] = mix(canvas[k], c, fade);
    }
}
void porcelain() {
  C blue = col(0x22466b), ivory = col(0xf8eed9);
  auto ceramic = [&](V p, V normal, C dye) {
    float shade = .705f + .24f * dot(normal, norm(V{-.61, .11, -.8})) + .23f * normal.y;
    float x = p.x * .53f;
    float glaze = .092f * fall(sq((x + .41f) / .096f)) + .17f * fall(sq((x - .67f) / .037f));
    return dye * (shade * (.32f + .68f * ramp(.02, .48, p.y))) + C{255, 243, 206} * glaze;
  };
  lathe({}, .747, .79, .164, ivory, 180);
  surface(848, 123, [&](float a, float v) {
    V d = spin(TAU * a);
    float r = .74f + 1.442f * v, h = .127f + 1.117f * (v * .39f + sq(v) * .61f);
    V p = d * r + up * h, norml = norm(d * (.4356f + 1.3627f * v) - up * 1.442f);
    float z = a * TAU * 18;
    float q = h + .0037f * sinf(z * 8);
    float ink = (abs(q - 1.19f) < .018f || abs(q - 1.124f) < .011f || abs(q - .704f) < .019f ||
                 abs(q - .648f) < .012f)
                    ? 1
                    : 0;
    if (q > .745 && q < 1.076) {
      float vine = .912f + .069f * sinf(z);
      if (abs(q - vine) < .012f)
        ink = 1;
      for (int j : {-1, 1}) {
        float c = cosf(z - .59f * j);
        float b = vine + j * (.062f + .031f * sinf(z));
        if (sq((q - b) * 24) + sq(c * 1.6f) < 1)
          ink = .83f;
      }
      if (abs(sinf(z)) < .16f && abs(q - .914f) < .045f)
        ink = .91f;
    }
    return Pt{p, ceramic(p, norml, mix(ivory, blue, ink))};
  });
  surface(252, 20, [&](float a, float v) {
    V d = spin(TAU * a), n = up * sinf(PI * v) + d * cosf(PI * v);
    V p = d * 2.137f + up * 1.244f + n * .045f;
    return Pt{p, lit(p, n, ivory, .53, .18)};
  });
  surface(252, 19, [&](float a, float v) {
    V d = spin(TAU * a);
    V p = d * (2.092f - .63f * v) + up * (1.244f - .65f * v);
    return Pt{p, lit(p, norm(up - d), v > .065f && v < .142f ? blue : ivory, .22)};
  });
}
void stock() {
  state = 442;
  C honey = col(0xde8839), brown = col(0x603015);
  surface(213, 61, [&](float a, float v) {
    V p = spin(TAU * a) * (v * 1.966f) + up * brothY;
    float wave = f(p.x * 63 + 4 * t, p.z * 180), g = ramp(.72f, .98f, v) * (.65f + .43f * wave);
    C c = mix(brown, honey, g) +
          C{148, 126, 82} * (fall(sq((p.x + .93f) * 1.45f)) * ramp(.61f, 1.66f, p.z) * (.57f + wave));
    return Pt{p, c};
  });
  for (int i = 0; i < 414; i++) {
    float a = randf(0, TAU), r = randf(1.13, 1.945);
    V c = spin(a + t * .009f) * r + up * (brothY + .006f);
    float R = randf(.008, .046);
    for (int i = 0; i < 10; i++) {
      V d = spin(TAU * i * .1);
      tri(c, c + d * R, c + spin(TAU * (i + 1) * .1) * R,
          i == 3  ? col(0xfff4b1)
          : i < 5 ? col(0xf8bf5a)
                  : col(0xbf7226));
    }
  }
  // Swirls dip below the soup and reappear in small parallel groups.
  for (int k = 0; k < 25; k++) {
    float a = rnd() * TAU, r = k < 7 ? randf(.12, .58) : randf(.36, 1.56), p = randf(0, TAU);
    for (int j = 0; j < 4; j++) {
      vector<V> path;
      C c = mix(col(0xd49940), col(0xffdf99), randf(.17, 1));
      for (int i = 0; i <= 59; i++) {
        float v = i / 59.f, s = a + 3.45f * v;
        float h = 1.196f - .073f * r + .064f * sin(13 * v + p) + .016f * j -
                  .16f * (1 - ramp(0, .15, v) * ramp(1, .82, v));
        path.push_back(spin(s) * (r + .16f * sinf(p + 11 * v) + .047f * j) + up * h);
      }
      pathTube(path, .027, c, 7, .25);
    }
  }
  // Slivers of bamboo and cooked pork with a fatty edge, folded mustard greens
  // and hollow scallion rings, distributed in clusters around the pinch point.
  for (int k = 0; k < 66; k++) {
    bool pork = k % 2;
    float a = randf(0, TAU), r = randf(.69, 1.49);
    V p = spin(a) * r + up * (1.218f - .068f * r + randf(.007, .086));
    V D = spin(a + randf(-1.54, 1.54)), L = cross(D, up);
    float l = randf(.164, .411), w = randf(.048, .138), bend = randf(-.083, .082);
    C base = pork ? mix(col(0x964223), col(0xdf935b), rnd()) : col(0xffdb8b) * randf(.78, 1);
    surface(16, 19, [&](float a, float u) {
      float x = u * 2 - 1, z = cosf(TAU * a), y = sinf(TAU * a),
            m = powf(max(0.f, 1 - x * x), pork ? .44f : .17f);
      V o = p + D * (x * l) + L * (w * z * m + bend * x * x) + up * (.052f * y * m + .031f * x);
      C c = (pork && z < -.68f ? col(0xebad7d) : base) * (.966f + .059f * cosf(z * 21 + x * .81f));
      return Pt{o, lit(o, norm(L * z + up * y + D * x * .4), c, .24)};
    });
  }
  for (int j = 0; j < 29; j++) {
    float a = randf(0, TAU), r = randf(.66, 1.495);
    V p = spin(a) * r + up * (1.199f + randf(-.04, .077));
    C c = mix(col(0x203419), col(0x76802e), rnd());
    for (int k = 0; k < 6; k++) {
      V d = spin(randf(0, TAU)), l = cross(d, up);
      V o = p + d * randf(0, .23);
      float amp = randf(.031, .062);
      surface(8, 9, [&](float u, float v) {
        float t = u * 2 - 1, y = sin(v * PI), a = v * 7 + t * 2 + k;
        V n = norm(up + d * -.75f * cosf(a) + l * t);
        V q = o + d * (v - .5f) * .312f + l * (t * .115f * y) +
              up * (.07f * y + amp * sin(a) + .017f * cosf(t * 8));
        return Pt{q, lit(q, n, c * (1 + .2f * abs(t)), .21, .24)};
      });
    }
  }
  for (int k = 0; k < 109; k++) {
    float a = randf(0, TAU), r = randf(.57, 1.621);
    V p = spin(a) * r + up * (1.314f - .092f * r + randf(-.038, .031));
    V d = spin(randf(0, TAU)), l = norm(cross(d, up) + up * randf(-.51, .58)), U = cross(l, d);
    C c = mix(col(0x276322), col(0x96bf42), rnd());
    float rad = randf(.026, .057);
    surface(14, 7, [&](float a, float v) {
      V m = d * cosf(a * TAU) + l * sinf(a * TAU) * .8, n = m * cosf(v * TAU) + U * sinf(v * TAU);
      V q = p + m * rad + n * .014f + U * .012f * sinf(v * TAU);
      return Pt{q, lit(q, n, c * (1 + .32f * sinf(v * TAU)), .19)};
    });
  }
}
void noodles() {
  float close = ramp(.098, .253, u), lift = ramp(.272, .814, u);
  float settle = ramp(.821, 1, u);
  camera({-.59f + 1.22f * u, 3.61f - .36f * lift, -6.14f}, {0, 1.18f + .668f * lift, -.14f},
         1.066f + .043f * lift);
  autoFog = false;
  keyLight = norm(V{-.79, .87, .18});
  chestnut();
  porcelain();
  stock();
  // Fine occlusion in the bowl, for the contact of garnish, pasta and soup.
  for (int y = 12; y < H - 12; y++)
    for (int x = 12; x < W - 12; x++) {
      int k = y * W + x;
      if (dep[k] < .047f)
        continue;
      V p = reconstruct(x, y, dep[k]);
      if (p.y < 1.08f || sq(p.x) + sq(p.z) > 3.80f)
        continue;
      float shadow = 0;
      for (int j = 0; j < 16; j++) {
        int z = roundf((3 + j * .58f) * S * cosf(2.4f * j));
        int w = roundf((3 + j * .58f) * S * sinf(2.4f * j));
        if (x + z < 0 || x + z >= W || y + w < 0 || y + w >= H)
          continue;
        float d = (dep[k + w * W + z] - dep[k]) * 42;
        shadow += ramp(.004, .06, d) * ramp(.375, .113, d);
      }
      canvas[k] = canvas[k] * (1 - .031f * shadow);
    }
  V P = {-.322f + .45f * lift + .067f * settle,
         1.307f + .427f * ramp(.14, 0, u) + 1.536f * lift - .064f * settle, -.151f + .083f * lift};
  V D = norm(V{1, .327f - .158f * lift, .089f});
  V N = norm(V{0, .64, .85} - D * dot(D, V{0, .64, .85})), B = cross(D, N);
  auto R = [](float x) { return .0445f + .0152f * x; };
  constexpr float strand = .026f;
  auto halfGap = [&](float x) { return R(x) + strand + (1 - close) * (.202f - .032f * x); };
  for (int k : {-1, 1}) {
    auto center = [&](float x) { return P + D * x + N * (k * halfGap(x)); };
    C bamboo = col(0x843514);
    surface(28, 240, [&](float u, float v) {
      float s = -.294f + v * 5.941f;
      V n = N * cosf(TAU * u) + B * sinf(TAU * u);
      V p = center(s) + n * R(s);
      C c =
          mix(bamboo, col(0x4a1208), ramp(-.22, 1.76, s)) * (.97f + .12f * sinf(72 * u + n.x + s * .71f));
      if (abs(s - 2.006f) < .023 || abs(s - 2.131f) < .04 || abs(s - 2.229f) < .019)
        c = col(0xe7af4a);
      if (s > 2.246f)
        c = col(0x31130d);
      return Pt{p, lit(p, n, c, .47, .149) + C{73, 31, 11} * fall(sq((n.y - .63f) / .11f))};
    });
    ell(center(-.294), D * .018, N * R(-.294), B * R(-.294), bamboo, 15, .3);
  }
  float error = 0;
  for (int j = -2; j <= 2; j++) {
    float x = .066f * j + .0062f * sinf(4 * j + .6f);
    float h = R(x) + strand;
    V contact = P + D * x;
    float gap = halfGap(x) - R(x);
    if (lift > 0) {
      assert(close > .9999f);
      error = max(error, abs(gap - strand));
    }
    // In the plane perpendicular to the utensil axes the noodle is tangent
    // to BOTH shafts, turns around the near one, and drops vertically.

    V base = V{-.322f, 1.296f, -.151f} + D * x;
    V pin = mix(base, contact, ramp(.097, .253, u));
    auto arc = [&](float a) { return pin + N * ((cosf(a) - 1) * h) - B * (sinf(a) * h); };
    vector<V> path;
    auto tail = [&](int side, float v) {
      V top = arc(side == 1 ? PI - .03f : 0);
      float drag = sinf(13 * u - 3 * v) * .065f * lift;
      float dy = top.y - brothY + .058f;
      if (j == -2 && side == -1)
        dy = min(.91f, dy);
      float delta = .042f * sinf(v * 7 + j + u * 4) + .026f * sinf(v * 14 + j * 1.55f);
      V swing = V{.081f * j + drag - .272f * lift + delta + .042f * side, 0,
                  -.22f * side + .059f * sinf(j + u * 6 + v * 4)};
      if (j == -2 && side == -1) {
        float free = ramp(.82, 1.03, top.y - brothY);
        float lag = .169f * sinf(13 * u + .7f) * expf(-2.4f * max(0.f, u - .59f));
        swing = mix(swing, V{lag - .032f + .021f * cosf(5 * v - 8 * u), 0, .086f}, free);
      }
      V d = top - up * (v * dy) + swing * powf(v, 1.35f);
      // Ease into the vertical free path from the circular bend at the tips.
      return d + (B + up) * (.06f * (1 - expf(-v * dy / .06f)) * (1 - v));
    };
    for (int i = 42; i > 0; i--)
      path.push_back(tail(-1, i / 42.f));
    for (int i = 0; i <= 26; i++)
      path.push_back(arc(i / 26.f * (PI - .03f)));
    for (int i = 1; i <= 42; i++)
      path.push_back(tail(1, i / 42.f));
    pathTube(path, strand, mix(col(0xffde95), col(0xf7bb60), (j + 2) * .15f), 12, .31);
    V e = path.front();
    if (j == -2 && e.y > brothY) {
      ell(e, east * strand, up * strand, north * strand, col(0xf7be63), 8);
      float tau = t - 2.832f;
      if (tau > -.38f && tau < .52f) {
        float r = .024f * ramp(-.38f, -.01f, tau);
        float y = e.y - .038f - 4.905f * sq(max(0.f, tau));
        if (y > brothY && r > .0005f) {
          V q = {e.x, y, e.z};
          ell(q, east * r, up * (r * 1.5f), north * r, col(0xe4a043), 12, .71);
        }
      }
    }
  }
  if (getenv("METRICS"))
    cerr << "noodle " << frame << " clamp " << close << " lift " << lift << " gap_error " << error
         << "\n";
  assert(error < 1.e-5f);
  grainStone(164, .074, 14);
  soften(.47);
  for (int i = 0; i < 42; i++) {
    float l = fmodf(prnd(i * 1267) + T * .39f, 1.f);
    dot2((.46f + .24f * sinf(i + T * .45f + l * 4)) * W, (.669f - .628f * l) * H, .11f * H, .29f * H,
         {255, 224, 179}, .062f * (1 - l), 2);
  }
  glow(W * .218, H * .196, H * .42, {251, 162, 77}, .31);
}
