/*
 * temp_alarm - Error-path unit tests (homework skeleton)
 *
 * Task 2: fill in the stubs according to TEST_SPEC.md. Each stub calls
 * ztest_test_skip(), so the binary builds and runs cleanly until the test is
 * implemented.
 *
 * Run:
 *   west twister -T tests/temp_alarm -p native_sim
 *
 * @note Test bodies filled in by Ted Havelka, 2026 Zephyr Intermediate Cohort
 * @date 2026-11-30, amended 2026-12-09
 */

#include <errno.h>
#include <zephyr/fff.h>
#include <zephyr/ztest.h>

#include "sensor_fake.h"
#include "temp_alarm.h"

#define DEFAULT_THRESHOLD 30

#define SIM_TEMP_OF_20_C 20
#define SIM_TEMP_OF_30_C 30
#define SIM_TEMP_OF_31_C 31

static int32_t return_vals_fetch_fs[2] = { -EIO, 0 };

/* Same before() hook as in test_basic.c: a clean fake and an initialised module. */
static void before(void *fixture)
{
	ARG_UNUSED(fixture);

	sensor_fake_reset();
	sensor_fake_init();

	zassume_ok(temp_alarm_init(&fake_sensor_dev, DEFAULT_THRESHOLD),
		   "precondition: temp_alarm_init must succeed");
}

/*
 * ============================================================================
 * Test Suite: temp_alarm_sensor_errors
 *
 * Failures from the sensor driver, injected through the fakes.
 * ============================================================================
 */
ZTEST_SUITE(temp_alarm_sensor_errors, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_sensor_errors, test_fetch_error_propagates)
{
	/* TODO(l8-task2): a failed fetch is reported,
	 * and the module does not go on to read the channel.
	 * See TEST_SPEC.md "Suite temp_alarm_sensor_errors" #1.
	 */

	SET_RETURN_SEQ(fake_sensor_sample_fetch, return_vals_fetch_fs, 2);

	struct temp_alarm_status status;
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");

        zassert_equal(status.last_error, 0, "last_error must be 0 after init, got %d",
		status.last_error);

	// Verify #1
	// Note, a call to temp_alarm_check() causes
	// sensor_sample_fetch_chan() and sensor_channel_get()
	// to be called.

	int32_t rc = temp_alarm_check();
        zassert_equal(rc, -EIO, "Expect custom fake function to return "
			"-EIO, got %d", rc);

	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	zassert_equal(status.last_error, -EIO, "From temp alarm check API "
			"expect last error = -EIO, got %d", status.last_error);

	zassert_equal(fake_sensor_channel_get_fake.call_count, 0, "Expect "
			"call count to fake channel get to be zero, got %d",
			fake_sensor_channel_get_fake.call_count);
}

ZTEST(temp_alarm_sensor_errors, test_channel_get_error_propagates)
{
	/* TODO(l8-task2): a failed channel read is reported.
	 * See TEST_SPEC.md "Suite temp_alarm_sensor_errors" #2.
	 */

	struct temp_alarm_status status;
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");

	// Per 12-09 feedback, setting two fake function attrs:
	fake_sensor_channel_get_fake.custom_fake = NULL;
	fake_sensor_channel_get_fake.return_val = -EIO;
	int32_t rc = temp_alarm_check();
        zassert_equal(rc, -EIO, "Expect custom fake function to return "
			"-EIO, got %d", rc);

	// Verify #2
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
        zassert_equal(status.last_error, -EIO, "From temp alarm check API "
			"expect last error = -EIO, got %d", status.last_error);

        zassert_equal(fake_sensor_sample_fetch_fake.call_count, 1, "Expect one "
		"call to faked sample fetch fn, got %d",
		fake_sensor_sample_fetch_fake.call_count);
}

ZTEST(temp_alarm_sensor_errors, test_fail_then_recover)
{
	/* TODO(l8-task2): the first fetch fails and the second one succeeds.
	 * The module must recover on the second check.
	 * See TEST_SPEC.md "Suite temp_alarm_sensor_errors" #3.
	 */

	SET_RETURN_SEQ(fake_sensor_sample_fetch, return_vals_fetch_fs, 2);

	struct temp_alarm_status status;
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	sensor_fake_set_temperature(SIM_TEMP_OF_20_C);

	// Verify #3
	int32_t rc = temp_alarm_check();
	zassert_equal(rc, -EIO, "Expecting first alarm check to return status "
			"of -EIO, got %d", rc);

	rc = temp_alarm_check();
	zassert_equal(rc, 0, "Expecting second alarm check to return status "
			"of zero, got %d", rc);

	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");

	zassert_equal(status.last_temp, SIM_TEMP_OF_20_C, "Expecting last "
		"temperature reading of %d, read %d",
		SIM_TEMP_OF_20_C, status.last_temp);
	zassert_equal(status.is_alarming, false, "Expecting sensor not to be "
		"alarming, got back %d", status.is_alarming);
        zassert_equal(status.last_error, -EIO, "Expecting error -EIO, got %d ",
		status.last_error);
}

/*
 * ============================================================================
 * Test Suite: temp_alarm_invalid_input
 *
 * Arguments the public API must reject.
 * ============================================================================
 */
ZTEST_SUITE(temp_alarm_invalid_input, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_invalid_input, test_get_status_null)
{
	/* TODO(l8-task2): a NULL status pointer is rejected.
	 * See TEST_SPEC.md "Suite temp_alarm_invalid_input" #1.
	 */

        // zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	int32_t rc = temp_alarm_get_status(NULL);
	zassert_equal(rc, -EINVAL, "From status API with NULL arg "
		"expecting -EINVAL, but gdt %d", rc);
}

ZTEST(temp_alarm_invalid_input, test_init_without_device)
{
	/* TODO(l8-task2): init without a sensor device is rejected.
	 * See TEST_SPEC.md "Suite temp_alarm_invalid_input" #2.
	 */

	int32_t rc = temp_alarm_init(NULL, DEFAULT_THRESHOLD);
	zassert_equal(rc, -ENODEV, "From temp alarm init API with NULL "
		"sensor pointer, expecting -ENODEV, but gdt %d", rc);
}

ZTEST(temp_alarm_invalid_input, test_init_threshold_out_of_range)
{
	/* TODO(l8-task2): init rejects thresholds outside the allowed range.
	 * See TEST_SPEC.md "Suite temp_alarm_invalid_input" #3.
	 */

	int32_t rc = temp_alarm_init(&fake_sensor_dev, -1);
	zassert_equal(rc, -EINVAL, "Initializing temp alarm with -1 "
		"value, expecting -EINVAL, but gdt %d", rc);

	rc = temp_alarm_init(&fake_sensor_dev, 101);
	zassert_equal(rc, -EINVAL, "Initializing temp alarm with 101 "
		"value, expecting -EINVAL, but gdt %d", rc);
}

ZTEST(temp_alarm_invalid_input, test_set_threshold_out_of_range)
{
	/* TODO(l8-task2): set_threshold rejects values outside the allowed range,
	 * and keeps the old threshold.
	 * See TEST_SPEC.md "Suite temp_alarm_invalid_input" #4.
	 */

	struct temp_alarm_status status;

	int32_t rc = temp_alarm_set_threshold(-1);
	zassert_equal(rc, -EINVAL, "Setting alarm threshold to -1 "
		"value, expecting -EINVAL, but gdt %d", rc);

	rc = temp_alarm_set_threshold(101);
	zassert_equal(rc, -EINVAL, "Setting alarm threshold to 101 "
		"value, expecting -EINVAL, but gdt %d", rc);

	// Simulate an above-threshold temperature:
	sensor_fake_set_temperature(SIM_TEMP_OF_31_C);
	rc = temp_alarm_check();
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	zassert_equal(status.is_alarming, true, "Expecting sensor not to be "
			"alarming, got back %d", status.is_alarming);

	// Simulate a below-threshold temperature:
	sensor_fake_set_temperature(SIM_TEMP_OF_30_C);
	rc = temp_alarm_check();
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	zassert_equal(status.is_alarming, false, "Expecting sensor not to be "
			"alarming, got back %d", status.is_alarming);
}
