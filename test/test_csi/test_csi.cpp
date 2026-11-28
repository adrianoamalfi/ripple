#include <unity.h>

#include "ripple_core.h"
#include "ripple_csi.h"

using namespace ripple;

void setUp() {}
void tearDown() {}

static void fillBuf(int8_t* buf, int8_t re, int8_t im) {
  for (int i = 0; i < 64; i++) {
    buf[2 * i] = im;
    buf[2 * i + 1] = re;
  }
}

void test_amplitudes_skip_guard_bands() {
  int8_t buf[csi::kLltfBytes];
  fillBuf(buf, 3, 4);  // |3+4j| = 5 everywhere
  float amp[csi::kMaxSubcarriers];
  const size_t n = csi::lltfAmplitudes(buf, sizeof(buf), amp);
  TEST_ASSERT_EQUAL_UINT32(64 - 2 - 11, n);  // minus first word and 27..37
  for (size_t i = 0; i < n; i++) TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.0f, amp[i]);
}

void test_amplitudes_reject_short_buffer() {
  int8_t buf[64] = {0};
  float amp[csi::kMaxSubcarriers];
  TEST_ASSERT_EQUAL_UINT32(0, csi::lltfAmplitudes(buf, sizeof(buf), amp));
  TEST_ASSERT_EQUAL_UINT32(0, csi::lltfAmplitudes(nullptr, 128, amp));
}

void test_identical_frames_have_no_change() {
  float a[8] = {1, 5, 3, 8, 2, 7, 4, 6};
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, csi::decorrelation(a, a, 8));
}

void test_gain_change_is_ignored() {
  // AGC rescales the whole frame: not motion.
  float a[8] = {1, 5, 3, 8, 2, 7, 4, 6};
  float b[8];
  for (int i = 0; i < 8; i++) b[i] = a[i] * 2.5f + 3.0f;
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, csi::decorrelation(a, b, 8));
}

void test_reshaped_response_is_a_change() {
  float a[8] = {1, 5, 3, 8, 2, 7, 4, 6};
  float b[8] = {6, 2, 7, 1, 8, 3, 5, 4};  // different multipath pattern
  TEST_ASSERT_TRUE(csi::decorrelation(a, b, 8) > 0.5f);
}

void test_degenerate_input_is_reported() {
  float flat[8] = {4, 4, 4, 4, 4, 4, 4, 4};
  float a[8] = {1, 5, 3, 8, 2, 7, 4, 6};
  TEST_ASSERT_TRUE(csi::decorrelation(flat, a, 8) < 0);
  TEST_ASSERT_TRUE(csi::decorrelation(a, a, 2) < 0);
}

void test_detector_takes_float_samples() {
  Config cfg;
  cfg.windowSize = 10;
  cfg.calibrationSamples = 50;
  Detector d(cfg);
  d.startCalibration();
  uint32_t t = 0;
  // Quiet CSI signal around 4 (milli-decorrelation) with tiny jitter.
  for (int i = 0; i < 200; i++) d.updateSample(4.0f + (i % 3) * 0.3f, true, t += 100);
  TEST_ASSERT_EQUAL(Phase::Running, d.output().phase);
  TEST_ASSERT_FALSE(d.output().motion);
  // A body moves: the change measure jumps around.
  for (int i = 0; i < 20; i++) d.updateSample((i % 2) ? 60.0f : 15.0f, true, t += 100);
  TEST_ASSERT_TRUE(d.output().motion);
}

void test_invalid_and_nan_samples_are_ignored() {
  Detector d;
  d.startCalibration();
  d.updateSample(5.0f, false, 100);
  d.updateSample(0.0f / 0.0f, true, 200);
  TEST_ASSERT_FALSE(d.ready());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_amplitudes_skip_guard_bands);
  RUN_TEST(test_amplitudes_reject_short_buffer);
  RUN_TEST(test_identical_frames_have_no_change);
  RUN_TEST(test_gain_change_is_ignored);
  RUN_TEST(test_reshaped_response_is_a_change);
  RUN_TEST(test_degenerate_input_is_reported);
  RUN_TEST(test_detector_takes_float_samples);
  RUN_TEST(test_invalid_and_nan_samples_are_ignored);
  return UNITY_END();
}
