/**
 * @file test_detector_screen.c
 * @brief Unity unit test suite for Layer 2 detector screen accumulator service.
 */

#include "unity.h"
#include "services/detector_screen.h"
#include <math.h>
#include <stdint.h>

void setUp(void) {}
void tearDown(void) {}

static void test_create_destroy_and_validation(void) {
    DetectorScreen s = detector_screen_create(16, -2.0f, 2.0f, 8);
    TEST_ASSERT_TRUE(detector_screen_is_valid(&s));
    TEST_ASSERT_EQUAL_UINT64(16, (uint64_t)s.bin_count);
    TEST_ASSERT_EQUAL_UINT64(8, (uint64_t)s.max_hits);

    detector_screen_destroy(&s);
    TEST_ASSERT_FALSE(detector_screen_is_valid(&s));
    detector_screen_destroy(&s);
    detector_screen_destroy(NULL);

    /* Invalid create inputs */
    DetectorScreen b1 = detector_screen_create(0, -1.0f, 1.0f, 8);
    DetectorScreen b2 = detector_screen_create(8, -1.0f, 1.0f, 0);
    DetectorScreen b3 = detector_screen_create(8, NAN, 1.0f, 8);
    DetectorScreen b4 = detector_screen_create(8, -1.0f, INFINITY, 8);
    DetectorScreen b5 = detector_screen_create(8, 1.0f, 1.0f, 8);
    DetectorScreen b6 = detector_screen_create((SIZE_MAX / sizeof(size_t)) + 1, -1.0f, 1.0f, 8);
    DetectorScreen b7 = detector_screen_create(8, -1.0f, 1.0f, (SIZE_MAX / sizeof(DetectorHit)) + 1);
    DetectorScreen b8 = detector_screen_create((SIZE_MAX / sizeof(size_t)) - 1, -1.0f, 1.0f, 100);
    DetectorScreen b9 = detector_screen_create(8, -1.0f, 1.0f, (size_t)1 << 50);

    TEST_ASSERT_FALSE(detector_screen_is_valid(&b1));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&b2));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&b3));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&b4));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&b5));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&b6));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&b7));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&b8));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&b9));

    /* Exercise all branches of detector_screen_is_valid */
    size_t dummy_bin = 0;
    DetectorHit dummy_hit = {0};
    TEST_ASSERT_FALSE(detector_screen_is_valid(NULL));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&(DetectorScreen){0, -1, 1, &dummy_bin, 0, 0, 1, 0, 0, &dummy_hit}));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&(DetectorScreen){1, -1, 1, &dummy_bin, 0, 0, 0, 0, 0, &dummy_hit}));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&(DetectorScreen){1, -1, 1, NULL, 0, 0, 1, 0, 0, &dummy_hit}));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&(DetectorScreen){1, -1, 1, &dummy_bin, 0, 0, 1, 0, 0, NULL}));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&(DetectorScreen){1, NAN, 1, &dummy_bin, 0, 0, 1, 0, 0, &dummy_hit}));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&(DetectorScreen){1, -1, NAN, &dummy_bin, 0, 0, 1, 0, 0, &dummy_hit}));
    TEST_ASSERT_FALSE(detector_screen_is_valid(&(DetectorScreen){1, 2, 1, &dummy_bin, 0, 0, 1, 0, 0, &dummy_hit}));
}

static void test_record_hits_ring_buffer_and_reset(void) {
    DetectorScreen s = detector_screen_create(4, -2.0f, 2.0f, 3);
    TEST_ASSERT_TRUE(detector_screen_is_valid(&s));

    /* Empty histogram normalizes to zeros */
    float norm[4] = {1, 1, 1, 1};
    TEST_ASSERT_TRUE(detector_screen_normalized_histogram(&s, norm, 4));
    for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, norm[i]);
    }

    /* Record 5 hits into capacity-3 ring buffer, hitting exact edges and middle */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, -2.0f, 0.1f)); /* bin 0 */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, -0.5f, 0.2f)); /* bin 1 */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, -0.2f, 0.3f)); /* bin 1 */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, 2.0f, 0.4f));  /* bin 3 (upper boundary clamp) */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, 0.5f, 0.5f));  /* bin 2 */

    TEST_ASSERT_EQUAL_UINT64(5, (uint64_t)s.total_hits);
    TEST_ASSERT_EQUAL_UINT64(2, (uint64_t)s.max_bin_count);
    TEST_ASSERT_EQUAL_UINT64(3, (uint64_t)s.hit_count);

    TEST_ASSERT_TRUE(detector_screen_normalized_histogram(&s, norm, 4));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.5f, norm[0]);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, norm[1]);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.5f, norm[2]);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.5f, norm[3]);

    /* Tick phosphor ages and read chronological recent hits */
    detector_screen_tick_hits(&s, 0.25f);
    detector_screen_tick_hits(&s, -0.1f);
    detector_screen_tick_hits(&s, NAN);
    detector_screen_tick_hits(NULL, 0.1f);

    DetectorHit recent[3] = {0};
    TEST_ASSERT_EQUAL_UINT64(3, (uint64_t)detector_screen_recent_hits(&s, recent, 3));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -0.2f, recent[0].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, recent[1].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.5f, recent[2].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.25f, recent[2].age_sec);

    /* Partial copy (newest 2 when max_out < hit_count) */
    DetectorHit newest2[2] = {0};
    TEST_ASSERT_EQUAL_UINT64(2, (uint64_t)detector_screen_recent_hits(&s, newest2, 2));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, newest2[0].y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.5f, newest2[1].y);

    /* Validation failures */
    TEST_ASSERT_FALSE(detector_screen_record_hit(NULL, 0.0f, 0.0f));
    TEST_ASSERT_FALSE(detector_screen_record_hit(&s, NAN, 0.0f));
    TEST_ASSERT_FALSE(detector_screen_record_hit(&s, 0.0f, INFINITY));
    TEST_ASSERT_FALSE(detector_screen_record_hit(&s, -2.1f, 0.0f));
    TEST_ASSERT_FALSE(detector_screen_record_hit(&s, 2.1f, 0.0f));

    TEST_ASSERT_FALSE(detector_screen_normalized_histogram(NULL, norm, 4));
    TEST_ASSERT_FALSE(detector_screen_normalized_histogram(&s, NULL, 4));
    TEST_ASSERT_FALSE(detector_screen_normalized_histogram(&s, norm, 3));

    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)detector_screen_recent_hits(NULL, recent, 3));
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)detector_screen_recent_hits(&s, NULL, 3));
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)detector_screen_recent_hits(&s, recent, 0));

    detector_screen_reset(&s);
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)s.total_hits);
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)s.hit_count);
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)detector_screen_recent_hits(&s, recent, 3));

    /* Copy when hit_count < max_hits */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, 0.0f, 0.0f));
    TEST_ASSERT_EQUAL_UINT64(1, (uint64_t)detector_screen_recent_hits(&s, recent, 3));

    detector_screen_reset(NULL);
    detector_screen_destroy(&s);
}

static void test_fringe_contrast_calculation(void) {
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, detector_screen_fringe_contrast(NULL));

    DetectorScreen s = detector_screen_create(9, -3.0f, 3.0f, 32);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, detector_screen_fringe_contrast(&s));

    /* Hit outside central third [3, 6) leaves central window empty => contrast 0 */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, -2.5f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, detector_screen_fringe_contrast(&s));

    /* Central third bins are 3, 4, 5: populate bin 3 (1 hit), bin 4 (3 hits), bin 5 (0 hits) => V = 1 */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, -0.5f, 0.0f)); /* bin 3 */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, 0.0f, 0.0f));  /* bin 4 */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, 0.0f, 0.0f));  /* bin 4 */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, 0.0f, 0.0f));  /* bin 4 */
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, detector_screen_fringe_contrast(&s));

    /* Fill bin 5 with 1 hit => min = 1, max = 3 => V = (3 - 1)/(3 + 1) = 0.5 */
    TEST_ASSERT_TRUE(detector_screen_record_hit(&s, 0.5f, 0.0f)); /* bin 5 */
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.5f, detector_screen_fringe_contrast(&s));

    /* Small bin_count (< 3) path */
    DetectorScreen small = detector_screen_create(2, -1.0f, 1.0f, 4);
    TEST_ASSERT_TRUE(detector_screen_record_hit(&small, -0.5f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, detector_screen_fringe_contrast(&small));

    /* Equal counts in central window yield zero Michelson contrast */
    DetectorScreen uniform = detector_screen_create(6, -3.0f, 3.0f, 16);
    TEST_ASSERT_TRUE(detector_screen_record_hit(&uniform, -0.5f, 0.0f));
    TEST_ASSERT_TRUE(detector_screen_record_hit(&uniform, 0.5f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, detector_screen_fringe_contrast(&uniform));

    /* Phosphor age saturates cleanly under large positive dt without going negative */
    detector_screen_tick_hits(&uniform, 100.0f);
    DetectorHit aged[2] = {0};
    TEST_ASSERT_EQUAL_UINT64(2U, (uint64_t)detector_screen_recent_hits(&uniform, aged, 2));
    TEST_ASSERT_TRUE(aged[0].age_sec >= 100.0f);

    detector_screen_destroy(&uniform);
    detector_screen_destroy(&small);
    detector_screen_destroy(&s);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_create_destroy_and_validation);
    RUN_TEST(test_record_hits_ring_buffer_and_reset);
    RUN_TEST(test_fringe_contrast_calculation);
    return UNITY_END();
}
