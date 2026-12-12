// Jiangnan boats. Local coordinates use length along X, port/starboard along Z.
void boat(V p, float s, bool lamp = false, bool canopy = true, V heading = east) {
  unsigned old = state;
  state = 1787;
  if (ID == 18)
    heading = east * -1;
  p.y = .002f;
  V X = heading * s, Y = up * s, Z = cross(heading, up) * s;
  auto at = [&](float x, float y, float z) { return p + X * x + Y * y + Z * z; };
  C oak = col(0x70371c), dark = col(0x251b1a), rim = col(0xdca35e), skin = col(0xd98f63),
    fabric = col(0x305674);
  float pitch = .025 * sinf(3 * T);
  auto hull = [&](float x, float h, float m) {
    return at(x, h + (.043f + .174f * h) * powf(x, 6) + pitch * x * abs(h),
              m * (.19f + h * .29f) * (1 - .91f * powf(abs(x), 3.7f)));
  };
  for (int j = 0; j < 44; j++) {
    float x = -1 + j / 22.f, y = x + 1 / 22.f;
    for (int k : {-1, 1}) {
      for (int i = 0; i < 6; i++) {
        float h = i * .028f, l = h + .028f;
        quad(hull(x, h, k), hull(y, h, k), hull(y, l, k), hull(x, l, k),
             i == 5 ? rim : (i == 0 ? dark : oak * (.61 + i * .12)));
      }
      rod(hull(x, .168, k), hull(y, .168, k), s * .015, dark);
    }
    quad(hull(x, .146, -1), hull(x, .146, 1), hull(y, .146, 1), hull(y, .146, -1),
         oak * randf(.95, 1.47));
  }
  V offset = Y * .145f;
  for (int i = 0; i < 6; i++) {
    float x = i * .267f - .73f;
    rod(hull(x, .156, -1), hull(x, .156, 1), s * .023, rim * .72);
  }
  if (canopy) {
    auto roof = [&](float v, float u) {
      float a = v * PI;
      return at(-.245 + .856 * u, .154 + .33 * sinf(a), .229 * cosf(a));
    };
    for (int i = 0; i < 32; i++)
      for (int j = 0; j < 12; j++) {
        float x = i / 32.f, y = j / 12.f;
        V a = roof(x, y), b = roof(x + .03125, y), c = roof(x + .03125, y + 1 / 12.f),
          d = roof(x, y + 1 / 12.f);
        quad(a, b, c, d,
             mix(col(0x1c2124), col(0x916748), sat(.18 + .73 * sin(x * PI) + randf(-.09, .07))));
        rod(a, d, .003 * s, dark);
        if (j % 3 == 0)
          rod(a, b, .012 * s, rim);
        if (j == 11)
          rod(d, c, .014 * s, rim);
      }
    for (int k : {-1, 1})
      rod(at(-.24f, .15, k * .209), at(-.24f, .334f, k * .178), .016 * s, oak);
  }
  // Side-mounted sweep oar: the hands, shaft and blade use the same pivot.
  V pivot = at(-.69f, .225, -.214);
  float phase = T * 2.22, theta = sinf(phase);
  V dir = norm(heading * (-.36f + .4f * theta) + up * (-.39f + .081f * cosf(phase)) - Z * (.84 / s));
  V end = pivot + dir * .88 * s;
  if (end.y < 0)
    end = pivot + dir * (-pivot.y / dir.y);
  rod(pivot - dir * .52 * s, end, .014 * s, col(0xe8ac66));
  rod(mix(end, pivot, .18f), end, .022 * s, oak, .052 * s);
  rod(pivot, pivot - up * .076 * s, .026 * s, oak);
  V hip = at(-.531, .373, -.013), neck = at(-.53f - .06f * theta, .556, -.04);
  for (int k : {-1, 1}) {
    V ankle = at(-.565f + k * .065f, .158, k * .064f);
    V shoulder = neck + Z * (.057f * k) - Y * .042, hand = pivot - dir * s * (.327f + .068f * k);
    V elbow = mix(shoulder, hand, .5f) - up * .062 * s + heading * (.055 * s * k);
    rod(ankle, hip + Z * .023 * k, s * .054, dark, s * .074);
    rod(shoulder, elbow, .072 * s, fabric, .059 * s);
    rod(elbow, hand, .059 * s, fabric, .04 * s);
    ball(hand, .023 * s, skin, 5);
  }
  rod(hip - up * .029 * s, neck, .173 * s, fabric, .128 * s);
  rod(hip, hip + Y * .028, .171 * s, dark);
  ball(neck + Y * .045, .049 * s, skin, 7, 1.16);
  lathe(neck + Y * .063, s * .136f, 0, s * .081, col(0xd69c52), 28);
  lathe(neck + Y * .056, s * .136f, s * .136f, .008 * s, oak, 28);
  if (lamp) {
    V top = at(.72, .53, .014);
    rod(top, at(.72, .146, .014), s * .014, oak);
    ball(top - Y * .087, .067 * s, {311, 78, 12}, 10, 1.24);
    rod(top - Y * .14, top - Y * .18, .066 * s, rim);
  }
  // Bow displacement & ripples.
  for (int k : {-1, 1})
    for (int i = 0; i < 100; i++) {
      float a = randf(-1.32, .79);
      V q = at(a, .007f, k * (.238 - .067 * a + randf(-.022, .022)));
      rod(q, q - X * .045, s * .005f, lamp ? col(0xcca257) : col(0xe7f4ee));
    }
  state = old;
}
void leafCluster(V o, float r, C l, bool spring = false, int count = 65) {
  bool mirror = reflectOn;
  crown(o, r * .74, l * .69, .82);
  if (mirror)
    crown(o, r * .73, l * .61, .86, true);
  for (int i = 0; i < count; i++) {
    float y = randf(-.84, 1), z = randf(0, TAU), x = sqrtf(1 - y * y);
    V dir = spin(z) * x + up * y;
    V k = o + dir * r * randf(.58, 1.05);
    C a = l * (.86 + .23 * y + .18 * dir.x + randf(-.15, .15));
    float R = r * randf(.114, .284);
    crown(k, R, a, .86);
    if (mirror && i % 3 == 0)
      crown(k, R * 1.24, a, .84, true);
    if (spring) {
      for (int j = 0; j < 8; j++) {
        V p = k + spin(TAU * rnd()) * R * randf(.47, 1.43) + up * randf(-.71, 1.1) * R;
        crown(p, .32 * R, a * randf(.84, 1.31), randf(.42, 1.12));
      }
    }
  }
}
void tree(V o, float h, C l, bool willow = false) {
  unsigned save = state;
  state = hash1((int)((o.x + 256) * 13 + o.z * 71) + state);
  bool scene = ID == 3;
  bool peach = l.x > 160;
  V top = o + V{h * randf(-.096, .096), h * .63f, h * randf(-.09, .09)};
  C trunk = col(0x4d382c);
  V crotch = mix(o, top, .57f) + east * .031 * h;
  tube(o, crotch, .037 * h, .023 * h, trunk, 8);
  tube(crotch, top, .025 * h, .011 * h, trunk, 8);
  int count = scene ? 15 : 10;
  for (int i = 0; i < count; i++) {
    float v = i * 1.f / count, z = 2.4 * i + .1;
    V d = spin(z), a = mix(crotch, top, v);
    V b{};
    V c = a + (d * (.341 - .234 * v) + up * randf(.226, .385)) * h;
    b = mix(a, c, .55f) - up * h * randf(.021, .106);
    tube(a, b, .018 * h, .011 * h, trunk, 7);
    tube(b, c, .012 * h, .004 * h, trunk, 6);
    V branch = b + cross(up, d) * h * .15 + up * .129 * h;
    rod(b, branch, h * .011, trunk, .0031 * h);
    leafCluster(c, h * randf(.102, .184), l * randf(.77, 1.19), scene, scene ? 73 : 36);
    leafCluster(branch, h * .116, l * .84, false, scene ? 41 : 20);
    if (willow) {
      for (int j = 0; j < (scene ? 28 : 11); j++) {
        float a = rnd() * TAU, q = randf(.24, .564), phi = rnd() * TAU;
        V origin = c + spin(a) * randf(.069, .167) * h;
        auto twig = [&](float t1) {
          return origin + (d * (.04 * sin(t1 * 2.7)) + east * (.046f * t1 * sinf(T * 1.2f + phi + t1)) -
                           up * q * t1) *
                              h;
        };
        C color = mix(l, col(0xc6d667), randf(.13, .46));
        for (int m = 0; m < 9; m++) {
          V p = twig(m / 9.f), q = twig((m + 1) / 9.f);
          rod(p, q, h * .0028, color * .73, .0015 * h);
          if (scene || m % 2 == 0) {
            V l = p + east * ((m % 2 ? 1 : -1) * randf(.008, .026) * h) - up * .052 * h;
            rod(p, l, h * .0064f, color, .0004 * h);
          }
        }
      }
    }
  }
  state = save;
}
// A planted foot is fixed in world space until toe-off. Depth follows the local deck.
template <class F>
void stroll(V origin, V D, float speed, float scale, float phase, C color, F floorY,
            bool umbrella = false) {
  V L = cross(up, D);
  float stride = .64 * scale, q = phase + t * speed / (2 * stride);
  V o = origin + D * (2 * stride * q);
  float bob = .023f * cosf(2 * TAU * q);
  auto a = [&](float x, float h, float z) { return o + (D * x + up * h + L * z) * scale; };
  o.y = floorY(o);
  C dark = col(0x242431), skin = col(0xe4a37a);
  V hip = a(0, .86 + bob, 0), neck = a(.024, 1.415 + bob, 0);
  for (int k : {-1, 1}) {
    float v = q + (k == 1 ? .5f : 0), f = v - floor(v), s = ramp(.5, 1, f);
    V toe =
        origin + D * ((floor(v) + (k == 1 ? -.5f : 0) + .25f + s) * 2 * stride) + L * (k * .092f * scale);
    toe.y = floorY(toe) + scale * (.041f + .106f * sin(PI * s));
    V knee = mix(hip, toe, .5) + D * (.066f + .13f * sin(PI * s)) * scale;
    tube(hip + L * k * .074 * scale, knee, .096 * scale, .078 * scale, dark, 8);
    tube(knee, toe, .077 * scale, .051 * scale, dark, 8);
    ell(toe + D * .05 * scale, D * .131 * scale, up * .048 * scale, L * .071 * scale, col(0x342625), 6);
    V p = neck + L * .165 * scale * k - up * .071 * scale;
    V w = a((.044f + .24f * sinf(TAU * q) * k), .804f + bob, .215 * k);
    if (k == 1 && umbrella)
      w = a(.25, 1.09 + bob, .136);
    V e = mix(p, w, .51) + D * (-.082 * scale);
    tube(p, e, .088 * scale, .072 * scale, color, 8);
    tube(e, w, .079 * scale, .052 * scale, color, 8);
    ball(w, .06 * scale, skin, 5);
  }
  tube(hip - up * .133 * scale, neck, .212 * scale, .168 * scale, color, 13);
  tube(neck - up * .031 * scale, neck + up * .099 * scale, .064 * scale, .068 * scale, skin);
  ell(neck + up * .173 * scale, D * .119 * scale, up * .152 * scale, L * .112 * scale, skin, 10);
  ell(neck + (up * .216 - D * .029) * scale, D * .134 * scale, up * .144 * scale, L * .121 * scale,
      col(0x251d20), 10);
  if (umbrella) {
    V top = a(.25, 2.06 + bob, .136);
    tube(a(.25, .92 + bob, .136), top, .013 * scale, .013 * scale, col(0x6b4225), 8);
    for (int i = 0; i < 32; i++) {
      V d = spin(i * TAU / 32), b = spin((i + 1) * TAU / 32);
      auto U = [&](V x, float v) {
        return top + (x * (v * .82) - up * (.26 * v * v + .068 * v)) * scale;
      };
      for (int j = 0; j < 4; j++) {
        V a = U(d, j * .25), c = U(d, (j + 1) * .25);
        quad(a, U(b, j * .25), U(b, (j + 1) * .25), c, color * (.94 - .23 * d.x + .18 * (i % 2)));
        rod(a, c, .006 * scale, col(0xf0a351));
      }
    }
  }
}
float suHeight(V p) {
  float a = sat(abs(p.x) / 12.f);
  return 1.04f + 3.34f * (.5f + .5f * cosf(a * PI));
}
void road() {
  camera({-7.8f + 10 * u, 5.25f + 7 * u, -22.8f + 2.89f * u}, {0, 2.03f, 1.64f}, .777f,
         .014 * cosf(PI * u));
  Sky s = dawn;
  s.x = .615;
  s.y = .52;
  s.r = .042;
  s.sea = 0x24686b;
  sky(s, true, -.071 * u);
  if (hor > 0)
    hills(s, 5, .155, .086 * u);
  mist = .0048;
  fog = col(0xbcd5cb);
  state = 111;
  // A single ring of tapering voussoirs between the two stone abutments.
  const float R = 4.43f, H1 = 2.89f, Z = 2.15f;
  V depth = north * (Z * 2);
  C stone = col(0xa79a82), coal = col(0x4c5049);
  auto deck = [&](float x, float z, float h = 0.f) {
    V p{x, 0, z};
    p.y = suHeight(p) + h;
    return p;
  };
  auto spring = [&](float x) { return H1 * sqrtf(max(0.f, 1 - sq(x / R))); };
  for (int i = 0; i < 64; i++) {
    float a = PI * i / 64, b = PI * (i + 1) / 64;
    V p{R * cosf(a), H1 * sinf(a), -Z}, q{R * cosf(b), H1 * sinf(b), -Z};
    quad(p, q, q + depth, p + depth, coal * randf(.45, .86));
    quad(p, q, deck(q.x, -Z), deck(p.x, -Z), coal);
  }
  for (int k : {-1, 1}) {
    quad({k * R, 0, -Z}, {k * 12.f, 0, -Z}, deck(k * 12, -Z), deck(k * R, -Z), coal);
    block({k * 16.95f, 0, 0}, 10, 1, 5.97, col(0x526235));
    block({k * 26.f, 0, 0}, 19, 1, 5.97, col(0x566439));
  }
  for (int i = 0; i < 18; i++) {
    float h = i * .24;
    for (float x = -12 + (i % 2) * .34; x < 12;) {
      float x2 = min(12.f, x + randf(.46, 1.17));
      auto edge = [&](float a) {
        float z = suHeight({a, 0, 0});
        return min(z, h + .225f);
      };
      float l = x + .009f, r = x2 - .009f;
      float a = max(h, spring(l)), b = max(h, spring(r));
      if (a < edge(l) && b < edge(r)) {
        C c = mix(col(0x4a6353), stone, ramp(0, 1.24, h)) * randf(.71, 1.13);
        V p{l, a, -Z - .02}, q{r, b, -Z - .02}, P{l, edge(l), -Z - .02}, Q{r, edge(r), -Z - .02};
        quad(p, q, Q, P, c);
        rod(P, Q, .018, c * 1.29);
      }
      x = x2;
    }
  }
  auto arch = [&](float a, float b) { return V{(R + b) * cosf(a), (H1 + b) * sinf(a), -Z - .054f}; };
  for (int j = 0; j < 39; j++) {
    float a = PI * j / 39, b = PI * (j + 1) / 39 - .003;
    C c = stone * randf(.96, 1.26);
    quad(arch(a, 0), arch(a, .405), arch(b, .405), arch(b, 0), c);
    rod(arch(a, .4), arch(b, .4), .038, c * 1.12);
    rod(arch(a, 0), arch(b, 0), .044, c * .58);
  }
  for (int j = 0; j < 96; j++) {
    float x = -12 + j * .25, b = x + .25;
    quad(deck(x, -Z), deck(b, -Z), deck(b, Z), deck(x, Z), coal);
    for (int i = 0; i < 6; i++) {
      float z = -Z + 2 * Z * i / 6;
      C c = stone * randf(1, 1.23);
      quad(deck(x, z, .005), deck(b - .01, z, .005), deck(b - .01, z + .706, .005),
           deck(x, z + .706, .005), c);
    }
    for (int k : {-1, 1}) {
      float z = k * Z;
      V p = deck(x, z), q = deck(b, z);
      quad(p - up * .134, q - up * .134, q + up * .108, p + up * .108, stone * 1.27);
      rod(p - up * .109, q - up * .109, .04, coal);
    }
  }
  for (int k : {-1, 1})
    for (int j = 0; j <= 20; j++) {
      float x = -12 + j * 1.2;
      V a = deck(x, Z * k), b = deck(x + 1.2, Z * k);
      block(a, .227, .96, .241, stone * 1.23);
      block(a + up * .071, .31, .127, .31, stone * 1.16);
      block(a + up * .902, .26, .085, .26, stone * 1.38);
      lathe(a + up * .984, .141, .086, .108, stone * 1.53, 8);
      ball(a + up * 1.11, .087, stone * 1.35, 6, .88);
      if (j == 20)
        continue;
      for (float v : {.236f, .76f}) {
        V p = a + up * v, q = b + up * v;
        box((p + q) * .5, q - p, up * .114, north * .154, stone * 1.22);
      }
      for (int n : {-1, 1}) {
        V m = mix(a, b, .5);
        rod(m + up * .35, m + up * .761 + east * (.281f * n), .067, stone * 1.12);
      }
    }
  for (int side : {-1, 1}) {
    for (int j = 0; j < 130; j++) {
      V p{side * randf(10.53, 32), 0, randf(-2.94f, 3.61f)};
      float r = randf(.26, .81);
      lathe(p, r, r * .78f, randf(.47, 1.13), col(0x677548), 9);
      leafCluster(p + up * .87f, r * .86f, mix(col(0x245738), col(0x9aaf3c), rnd()), false, 20);
    }
    for (int j = 0; j < 13; j++) {
      V a{side * (10.72f + j * .825f), 1.02, (j % 2 ? -2.01f : 2.16f)};
      bool willow = (j % 3 == 0);
      if (j == 0)
        a.z = 2.23;
      tree(a, willow ? randf(5.4, 7.84) : randf(3.48, 6.8),
           willow ? col(0x749239) : (j % 2 ? col(0xf09089) : col(0x3b7940)), willow);
    }
  }
  stroll({-3.97, 0, .73}, east, 1.28, .887, 0, col(0xa82716), suHeight);
  stroll({2.51, 0, -.82}, east * -1, .99, .91, 0, col(0x2e5e67), suHeight);
  boat({-.75, 0, -5.45f - 3.13f * u}, 1.94, false, true, north * -1);
  grainStone(69, .274, 49);
  // Silks of shadow cast by the balustrades and willow boughs onto the paving.
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int i = y * W + x;
      if (wet[i] || dep[i] < .018)
        continue;
      V p = reconstruct(x, y, dep[i]);
      if (abs(p.x) < 12 && abs(p.z) < Z - .03 && abs(p.y - suHeight(p)) < .033) {
        float d = Z - p.z;
        float a = fabsf(remainderf(p.x + .49 * d, 1.2f));
        bool rail = (a < .117 && d < 1.38) || (d > .96 && d < 1.1) || (d > .32 && d < .44);
        float leaf = ramp(6, 11, abs(p.x)) * sat(.53f + f(p.x * 48, p.z * 48));
        canvas[i] = canvas[i] * (1 - (rail ? .36f : 0) - leaf * .54);
      }
    }
  hor = max(-.04f * H, hor);
  pond(.65, .41);
  if (u > .34f)
    flock(-.21 + u * .72f, .164, .019, 4, col(0xfffae8));
  soften(.38f);
}
