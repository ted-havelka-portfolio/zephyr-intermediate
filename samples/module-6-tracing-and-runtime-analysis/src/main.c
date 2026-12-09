#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/tracing/tracing.h>

LOG_MODULE_REGISTER(l6_task, LOG_LEVEL_INF);

#define STACK_SIZE            2048
// #define CONTROL_PRIORITY         7
// #define MAINTENANCE_PRIORITY     4
#define CONTROL_PRIORITY         4
#define MAINTENANCE_PRIORITY     7
#define EVENT_PERIOD_MS        250
#define MAINTENANCE_LOAD_US  45000

struct control_event {
    uint32_t seq;
    uint32_t ready_ms;
};

K_MSGQ_DEFINE(control_queue, sizeof(struct control_event), 4, 4);
K_SEM_DEFINE(maintenance_start, 0, 1);

#define L6_EXPECTED_LATENCY_MS 10
static uint32_t missed_count_fs = 0;
static uint32_t work_item_late_count_fs = 0;

/* ================================================================== */
/*  Timer expiry: creates one control event                           */
/* ================================================================== */

static void event_timer_expiry(struct k_timer *timer)
{
	ARG_UNUSED(timer);

	static uint32_t seq = 1;
	//
	// Note, k_msg_put() call is point in time we consider start of response
	// time period.  Declare an event variable and initialize its 'ready_ms'
	// member to current kernel time:
	struct control_event event = {
		.seq = seq++,
		.ready_ms = k_uptime_get_32(),
	};

	// Not sure whether it is safe to lock scheduler here, but trying:
	// k_sched_lock();

	/* Timer expiry runs in interrupt context, so never wait here. */
	int ret = k_msgq_put(&control_queue, &event, K_NO_WAIT);

	if (ret != 0) {
		LOG_ERR("Failed message add to queue, sequence no %d",
			event.seq);
		missed_count_fs++;
		k_sched_unlock();
		return;
	}

	/* Both threads become ready when the timer interrupt returns. */
	k_sem_give(&maintenance_start);

	sys_trace_named_event("msg_ready", event.seq,
				k_msgq_num_used_get(&control_queue));

	// TODO [ ] k_sched_lock not in l6-homework branch source file, and not
	//          mentioned in homework description file.
	// k_sched_unlock();

	/* TODO: Add an application trace event for this sequence. */
}

K_TIMER_DEFINE(event_timer, event_timer_expiry, NULL);

static void missed_report_helper(const char* caller)
{
	static uint32_t time_previous;
	uint32_t time_present = k_uptime_get_32();
	uint32_t time_since_prev_report = time_present - time_previous;

	if (time_since_prev_report >= CONFIG_MISSED_COUNT_INTERVAL_MS) {
		LOG_INF("[%s] Missed message count %u", caller, missed_count_fs);
		LOG_INF("[%s] Late work item count %u", caller, work_item_late_count_fs);
		LOG_INF("[%s] (work expected to take %d ms or less)", caller,
			L6_EXPECTED_LATENCY_MS);
		time_previous = time_present;
	}
}

/* ================================================================== */
/*  Control thread                                                   */
/* ================================================================== */

static void control_fn(void *p1, void *p2, void *p3) // Begins with priority 7
{
	ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);

	while (true) {
		struct control_event event;
		int ret = k_msgq_get(&control_queue, &event, K_FOREVER);

		if (ret != 0) {
			LOG_ERR("[CONTROL] receive failed: %d", ret);
			continue;
		}

		sys_trace_named_event("msg_processed; seq, queue use", event.seq,
				k_msgq_num_used_get(&control_queue));

		uint32_t latency_ms = k_uptime_get_32() - event.ready_ms;
		sys_trace_named_event("event_done", event.seq, latency_ms);
		if (latency_ms > L6_EXPECTED_LATENCY_MS) {
			work_item_late_count_fs++;
		}

		/*
		LOG_INF("[CONTROL] processed seq=%u, pub time %u", event.seq,
		event.ready_ms);

		LOG_INF("[CONTROL] processed message in %d milliseconds",
		latency_ms);
		*/

		LOG_INF("[CONTROL] processed seq=%u, pub time %u ms, response "
			"time %u ms", event.seq, event.ready_ms, latency_ms);

		// Response-time guarantee we are asked to meet for the l6 task
		// is a period of 10ms, starting at time of message queue
		// submission with k_msgq_put() and ending with message
		// retrieval in the corresponding call to k_msgq_get().
		//
		// A timestamp created in the event_timer_expiry callback,
		// just prior to submitting a message, contains a timestamp.
		// The app uses that timestamp to check whether the response-
		// time guarantee is fulfilled or missed.

		if (missed_count_fs > 0) {
			missed_report_helper("CONTROL");
		}

		if (work_item_late_count_fs > 0) {
			missed_report_helper("CONTROL");
		}

		k_msleep(5);
	}
}

/* ================================================================== */
/*  Background maintenance thread                                    */
/* ================================================================== */

static void maintenance_fn(void *p1, void *p2, void *p3) // Begins with priority 4
{
	ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);

	while (true) {
		k_sem_take(&maintenance_start, K_FOREVER);

		/* This work is important, but it has no short deadline. */
		k_busy_wait(MAINTENANCE_LOAD_US);
	}
}

K_THREAD_DEFINE(control, STACK_SIZE, control_fn,
	NULL, NULL, NULL, CONTROL_PRIORITY, 0, 0);

K_THREAD_DEFINE(maintenance, STACK_SIZE, maintenance_fn,
	NULL, NULL, NULL, MAINTENANCE_PRIORITY, 0, 0);

int main(void)
{
	LOG_INF("=== L6 Homework: Runtime Investigation ===");
	LOG_INF("Control work must start within 10 ms");
	LOG_INF("Inspect, measure, trace, explain, and correct the delay");

	k_timer_start(&event_timer, K_MSEC(500), K_MSEC(EVENT_PERIOD_MS));

	return 0;
}
