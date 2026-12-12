// Smooth shading, swept geometry and atmospheric detail for the second cut.
const V east{1, 0, 0}, north{0, 0, 1};
float length3(V a) { return sqrtf(dot(a, a)); }
float prnd(unsigned x) { return float(hash1(x) >> 8) / 16777216.f; }
V reconstruct(int x, int y, float iz) {
  return eye + (axisZ + (side * (x - W * .5f) + vert * (H * .5f - y)) * (1 / focal)) * (1 / iz);
}
struct Pt {
  V p;
  C l;
};
struct SV {
  P p;
  C l;
};
SV castPt(Pt a) {
  P p = proj(a.p);
  return {p, air(a.l, 1.f / p.z)};
}
// Local tessellation keeps gradients smooth over curved forms.
void fillGrad(SV a, SV b, SV c) {
  if (min({a.p.z, b.p.z, c.p.z}) <= 0)
    return;
  if (a.p.y > b.p.y)
    swap(a, b);
  if (a.p.y > c.p.y)
    swap(a, c);
  if (b.p.y > c.p.y)
    swap(b, c);
  if (c.p.y < 0 || a.p.y >= H || c.p.y - a.p.y < .0001f || max({a.p.x, b.p.x, c.p.x}) < 0 ||
      min({a.p.x, b.p.x, c.p.x}) >= W)
    return;
  float iy = 1 / (c.p.y - a.p.y), m = (b.p.y - a.p.y) * iy;
  float dx = (c.p.x - a.p.x) * iy, dz = (c.p.z - a.p.z) * iy;
  float span = b.p.x - mix(a.p.x, c.p.x, m);
  if (abs(span) < .0001f)
    return;
  C d = (b.l - mix(a.l, c.l, m)) * (1 / span), dy = (c.l - a.l) * iy;
  float dzx = (b.p.z - mix(a.p.z, c.p.z, m)) / span;
  for (int n = 0; n < 2; n++) {
    P p = n ? b.p : a.p, q = n ? c.p : b.p;
    int s = max(0, int(ceilf(p.y))), e = min(H, int(ceilf(q.y)));
    if (s >= e)
      continue;
    float g = (q.x - p.x) / (q.y - p.y);
    for (int y = s; y < e; y++) {
      float u = y - a.p.y, x1 = a.p.x + u * dx, x2 = p.x + (y - p.y) * g;
      int lo = max(0, int(ceilf(min(x1, x2)))), hi = min(W, int(ceilf(max(x1, x2))));
      if (lo >= hi)
        continue;
      float z = a.p.z + u * dz;
      C l = a.l + dy * u;
      for (int x = lo; x < hi; x++) {
        int k = y * W + x;
        float zz = z + (x - x1) * dzx;
        if (zz >= dep[k]) {
          dep[k] = zz;
          canvas[k] = l + d * (x - x1);
          wet[k] = 0;
        }
      }
    }
  }
}
void Gquad(Pt a, Pt b, Pt c, Pt d) {
  SV w = castPt(a), x = castPt(b), y = castPt(c), z = castPt(d);
  fillGrad(w, x, y);
  fillGrad(w, y, z);
  if (reflectOn) {
    C l = air((a.l + b.l + c.l + d.l) * .25, dot(a.p - eye, axisZ));
    P p = imageOf(a.p), q = imageOf(b.p), r = imageOf(c.p), s = imageOf(d.p);
    raster(p, q, r, l, 1);
    raster(p, r, s, l, 1);
  }
}
template <class F> void surface(int cols, int rows, F get) {
  vector<Pt> a(cols + 1), b(cols + 1);
  for (int i = 0; i <= rows; i++) {
    for (int j = 0; j <= cols; j++) {
      b[j] = get(j * 1.f / cols, i * 1.f / rows);
      if (i && j)
        Gquad(a[j - 1], b[j - 1], b[j], a[j]);
    }
    a.swap(b);
  }
}
V keyLight = norm(V{-.56, .8, .18});
C lit(V p, V nrm, C base, float spec = 0, float rough = .19) {
  V view = norm(eye - p), h = norm(keyLight + view);
  float l = dot(nrm, keyLight), a = .49 + .55 * sat(.2 + l * .86) + .095 * nrm.y;
  float gloss = spec * fall(max(0.f, 1 - dot(nrm, h)) * 1.7f / sq(rough));
  return base * a + C{255, 236, 186} * gloss;
}
void ell(V o, V x, V y, V z, C base, int m = 12, float spec = .07) {
  V a = x * (1 / dot(x, x)), b = y * (1 / dot(y, y)), c = z * (1 / dot(z, z));
  surface(2 * m, m, [&](float u, float v) {
    V f = spin(TAU * u) * sinf(v * PI) + up * cosf(PI * v);
    V p = o + x * f.x + y * f.y + z * f.z;
    return Pt{p, lit(p, norm(a * f.x + b * f.y + c * f.z), base, spec)};
  });
}
void tube(V p, V q, float r, float R, C c, int k = 10, float spec = .14f) {
  V v = norm(q - p), a = norm(cross(v, abs(v.y) > .9 ? east : up)), b = cross(v, a);
  surface(k, 1, [&](float u, float t) {
    V N = a * cosf(TAU * u) + b * sinf(TAU * u);
    V x = mix(p, q, t) + N * mix(r, R, t);
    return Pt{x, lit(x, N, c, spec)};
  });
}
void pathTube(const vector<V> &path, float r, C base, int k = 8, float spec = .14f, float end = 1) {
  V last{};
  vector<Pt> a(k + 1), b(k + 1);
  for (int i = 0; i < int(path.size()); i++) {
    V v = norm(path[min(i + 1, int(path.size() - 1))] - path[max(0, i - 1)]);
    V e = i ? norm(last - v * dot(last, v)) : norm(cross(v, abs(v.y) > .89 ? east : up)), d = cross(v, e);
    last = e;
    for (int j = 0; j <= k; j++) {
      V n = e * cosf(j * TAU / k) + d * sinf(j * TAU / k);
      V p = path[i] + n * (r * mix(1.f, end, i * 1.f / (path.size() - 1)));
      b[j] = {p, lit(p, n, base, spec)};
      if (i && j)
        Gquad(a[j - 1], a[j], b[j], b[j - 1]);
    }
    a.swap(b);
  }
}
// Directional screen-space filtering of subpixel edges.
void soften(float strength = .54) {
  copyBuf = canvas;
  for (int y = 1; y < H - 1; y++)
    for (int x = 1; x < W - 1; x++) {
      int i = y * W + x;
      C h = copyBuf[i - 1] + copyBuf[i + 1], v = copyBuf[i - W] + copyBuf[i + W], c = copyBuf[i];
      float k = strength * sat((abs(h.y + v.y - 4 * c.y) - 19) * .014f);
      canvas[i] = mix(c, (h + v) * .25f, k);
    }
}
void grainStone(float scale, float amt, float far) {
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int k = y * W + x;
      if (dep[k] < 1 / far || wet[k])
        continue;
      V p = reconstruct(x, y, dep[k]) * scale;
      float g = f(p.x + p.z * .38, p.y + p.z * .66), h = n(p.x * .44 - p.z, p.z * .78 + p.y);
      canvas[k] = canvas[k] * (1 + amt * (g + .41 * h));
    }
}
