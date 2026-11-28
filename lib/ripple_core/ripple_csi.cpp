#include "ripple_csi.h"

#include <math.h>

namespace ripple {
namespace csi {

size_t lltfAmplitudes(const int8_t* buf, size_t len, float* out) {
  if (!buf || !out || len < kLltfBytes) return 0;
  size_t n = 0;
  for (size_t i = 0; i < 64; i++) {
    if (i < 2 || (i >= 27 && i <= 37)) continue;
    const float im = buf[2 * i];
    const float re = buf[2 * i + 1];
    out[n++] = sqrtf(re * re + im * im);
  }
  return n;
}

float decorrelation(const float* a, const float* b, size_t n) {
  if (!a || !b || n < 3) return -1.0f;
  double ma = 0, mb = 0;
  for (size_t i = 0; i < n; i++) {
    ma += a[i];
    mb += b[i];
  }
  ma /= n;
  mb /= n;
  double saa = 0, sbb = 0, sab = 0;
  for (size_t i = 0; i < n; i++) {
    const double da = a[i] - ma;
    const double db = b[i] - mb;
    saa += da * da;
    sbb += db * db;
    sab += da * db;
  }
  if (saa < 1e-9 || sbb < 1e-9) return -1.0f;
  double r = sab / sqrt(saa * sbb);
  if (r > 1) r = 1;
  if (r < -1) r = -1;
  return static_cast<float>(1.0 - r);
}

}  // namespace csi
}  // namespace ripple
