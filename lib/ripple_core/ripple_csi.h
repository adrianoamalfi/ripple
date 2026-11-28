// Channel State Information (CSI) helpers, for chips that expose it (ESP32).
//
// RSSI is one number per frame. CSI is the amplitude and phase of each OFDM
// subcarrier, so a body moving through the room reshapes the multipath
// pattern across the spectrum long before the sum (RSSI) changes much.
//
// Pure functions, no Arduino or ESP-IDF headers, unit tested on the computer.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace ripple {
namespace csi {

constexpr size_t kLltfBytes = 128;      // 64 subcarriers x (imag, real) int8
constexpr size_t kMaxSubcarriers = 64;

// Amplitudes of the usable L-LTF subcarriers. The ESP32 buffer holds 64
// (imag, real) int8 pairs in the order 0..31, -32..-1; the guard bands and DC
// are empty, and the first word is unreliable on the ESP32, so subcarriers
// 0, 1 and 27..37 are skipped. Returns how many amplitudes were written to
// `out` (kMaxSubcarriers is always enough), or 0 if `len` is not a full L-LTF.
size_t lltfAmplitudes(const int8_t* buf, size_t len, float* out);

// 1 - Pearson correlation between two amplitude vectors of length n: 0 when the
// two frames show the same shape (nothing moved), growing towards 1 as the
// multipath changes. Insensitive to the overall gain (AGC), which a plain
// amplitude difference is not. Returns a negative value when it cannot be
// computed (n < 3 or a flat vector).
float decorrelation(const float* a, const float* b, size_t n);

}  // namespace csi
}  // namespace ripple
