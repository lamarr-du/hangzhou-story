struct Glyph {
  int w = 0, h = 0;
  vector<unsigned char> pixels;
  void load(int i) {
    ifstream r("work/text" + to_string(i), ios::binary);
    if (!(r >> w >> h))
      return;
    r.get();
    pixels.resize(w * h * 4);
    r.read((char *)pixels.data(), w * h * 4);
  }
};
Glyph labels[38];
void writeLabel(int i, float x, float y, float a) {
  if (a <= 0)
    return;
  Glyph &g = labels[i];
  if (!g.w)
    g.load(i);
  if (i < 31 && g.w != roundf(800 * S))
    return;
  if (i > 30 && i < 37 && g.w != roundf(1350 * S))
    return;
  int X = roundf(x * W), Y = roundf(y * H);
  for (int j = 0; j < g.h; j++)
    for (int k = 0; k < g.w; k++) {
      int u = j + Y, v = k + X;
      if (u < 0 || v < 0 || v >= W || u >= H)
        continue;
      auto c = &g.pixels[(j * g.w + k) * 4];
      if (!c[3])
        continue;
      int h = u * W + v;
      canvas[h] = mix(canvas[h], C{float(c[0]), float(c[1]), float(c[2])}, a * c[3] / 255);
    }
}
void lettering() {
  float a = ramp(.12, .64, t) * ramp(.08, .58, duration - t);
  int poem = ID == 10   ? 31
             : ID == 12 ? 32
             : ID == 17 ? 33
             : ID == 21 ? 34
             : ID == 28 ? 35
             : ID == 2  ? 36
                        : 0;
  if (ID == 30) {
    float e = ramp(.45, 1.9, t);
    fade *= ramp(5, 4.39, t);
    for (C &c : canvas)
      c = mix(c, C{4, 20, 30}, e * .7);
    writeLabel(37, 410 / 1920.f, .194 - .018 * e, e);
  } else if (poem) {
    if (ID != 2 && ID != 21 && ID != 28)
      writeLabel(ID, .043, .776, a * ramp(1.98, 1.58, t));
    float st = ID == 2 ? .39 : ID == 21 ? .53 : ID == 28 ? .23 : 1.92;
    float v = a * ramp(st, st + .64, t);
    if (poem != 36)
      for (C &c : canvas)
        c = c * (1 - v * (ID == 17 ? .062f : .235f));
    writeLabel(poem, 285 / 1920.f,
               (ID == 2    ? .178
                : ID == 21 ? .24
                : ID == 17 ? .754
                           : .41) +
                   .015 * (1 - v),
               v);
  } else if (ID != 1 && ID != 22 && ID != 24 && ID != 29) {
    for (int y = H * .56; y < H; y++) {
      float g = sm((y - .56 * H) / (.44 * H)) * .58 * a;
      for (int x = 0; x < W * .52; x++) {
        int k = y * W + x;
        canvas[k] = mix(canvas[k], C{6, 25, 35}, g * ramp(.52, .1, float(x) / W));
      }
    }
    writeLabel(ID, .042, .773 + .016 * (1 - a), a);
  }
}
