# Scheduling Delay Investigation

This work goes with Iomico Zephyr Intermediate lecture series, lecture 6. The
application primarily demonstrates and explores some common scheduling delay
scenarios, and ways to log and to trace them.

This work is tagged l6-task1 in the forked code repository.

Some things to note in this task:

| Run-time actor | Implemented by                                           |
| :------------- | :------------------------------------------------------- |
| producer       | A kernel timer and callback, to push messages to a queue |
| consumer       | A thread named "control"; reads a message queue          |
| other CPU load | A thread named "maintenance"; calls k_busy_wait()        |

The maintenance thread simulates heavy CPU work. The call to k_busy_wait() uses
CPU time, and when this thread's priority is higher than that of the control
thread, the control thread remains pending until that simulated work of the
maintenance thread completes.

Note, the timer runs in an interrupt context, so it preempts whatever thread may
be running.

## Configuration for Logging and Tracing

This scheduling app enables a single UART on the "real hardware" dev board. The
UART can transport logging messages, and trace data, but only sensibly if one is
enabled at a time. The symbol L6_APP_ZEPHYR_TRACING is provided to select one or
the other diagnostic feature.

When L6_APP_ZEPHYR_TRACING is set to 'n' in prj.conf, standard Zephyr logging is
enabled. When this symbol is set to 'y', then Zephyr application tracing is
enabled.

## How To Build

To build this app for the STMicro nucleo_l432kc, call 'west' with options:

```
west build -b nucleo_l432kc -p always
```

It's possible to build this app for most all of Zephyr's supported dev boards,
by changing the board name to the given board on hand.

Note: boards may need a device tree overlay addition, to support CTF or other
format trace information to use a UART as the backend transport.

Part of Zephyr's tracing libraries depends on a special device node property in
the Zephyr "chosen" device tree node. That property is expressed in the line
which contains "tracing-uart" in this device tree code snippet:

```
/ {
        chosen {
                zephyr,console = &usart1;
                zephyr,shell-uart = &usart1;
                zephyr,tracing-uart = &usart1;
        };
};
```

Without it, the build may fail with an ultimate macro expansion error line of
the form:

```
   24 |         DEVICE_DT_GET(DT_CHOSEN(zephyr_tracing_uart));
```

So, make sure that a file named \<board_name>.overlay adds this to the project's
"Zephyr chosen" device tree node.

Note that the native_sim board does not expect a UART device tree node. A DTS
overlay named app.overlay will erroneously add a Zephyr "chosen" node
property+value pair. An overlay file named differently will not.

## How To Flash

For the STMicro nucleo_l432kc, openocd is a sufficient runner for flashing
Zephyr apps: Invoke this way:

```
west flash -r openocd
```

## Output On Real Hardware

First output is captured with application symbols in the app (not factored as
Kconfig symbols) set to:

```
#define STACK_SIZE            2048
#define CONTROL_PRIORITY         7
#define MAINTENANCE_PRIORITY     4
#define EVENT_PERIOD_MS        250
#define MAINTENANCE_LOAD_US  45000
```

## Sample App Output

Output After 12-09 Application Amendments

```
[00:00:00.000,000] <inf> l6_task: === L6 Homework: Runtime Investigation ===
[00:00:00.001,000] <inf> l6_task: Control work must start within 10 ms
[00:00:00.001,000] <inf> l6_task: Inspect, measure, trace, explain, and correct the delay
[00:00:00.546,000] <inf> l6_task: [CONTROL] processed seq=1, pub time 501 ms, response time 45 ms
[00:00:00.796,000] <inf> l6_task: [CONTROL] processed seq=2, pub time 751 ms, response time 45 ms
[00:00:01.046,000] <inf> l6_task: [CONTROL] processed seq=3, pub time 1001 ms, response time 45 ms
[00:00:01.296,000] <inf> l6_task: [CONTROL] processed seq=4, pub time 1251 ms, response time 45 ms
[00:00:01.546,000] <inf> l6_task: [CONTROL] processed seq=5, pub time 1501 ms, response time 45 ms
[00:00:01.796,000] <inf> l6_task: [CONTROL] processed seq=6, pub time 1751 ms, response time 45 ms
[00:00:02.046,000] <inf> l6_task: [CONTROL] processed seq=7, pub time 2001 ms, response time 45 ms
[00:00:02.046,000] <inf> l6_task: [CONTROL] Missed message count 0
[00:00:02.046,000] <inf> l6_task: [CONTROL] Late work item count 7
[00:00:02.046,000] <inf> l6_task: [CONTROL] (work expected to take 10 ms or less)
[00:00:02.296,000] <inf> l6_task: [CONTROL] processed seq=8, pub time 2251 ms, response time 45 ms
[00:00:02.546,000] <inf> l6_task: [CONTROL] processed seq=9, pub time 2501 ms, response time 45 ms
[00:00:02.796,000] <inf> l6_task: [CONTROL] processed seq=10, pub time 2751 ms, response time 45 ms
[00:00:03.046,000] <inf> l6_task: [CONTROL] processed seq=11, pub time 3001 ms, response time 45 ms
[00:00:03.296,000] <inf> l6_task: [CONTROL] processed seq=12, pub time 3251 ms, response time 45 ms
[00:00:03.546,000] <inf> l6_task: [CONTROL] processed seq=13, pub time 3501 ms, response time 45 ms
[00:00:03.796,000] <inf> l6_task: [CONTROL] processed seq=14, pub time 3751 ms, response time 45 ms
[00:00:04.046,000] <inf> l6_task: [CONTROL] processed seq=15, pub time 4001 ms, response time 45 ms
[00:00:04.046,000] <inf> l6_task: [CONTROL] Missed message count 0
[00:00:04.046,000] <inf> l6_task: [CONTROL] Late work item count 15
[00:00:04.046,000] <inf> l6_task: [CONTROL] (work expected to take 10 ms or less)
[00:00:04.296,000] <inf> l6_task: [CONTROL] processed seq=16, pub time 4251 ms, response time 45 ms
[00:00:04.546,000] <inf> l6_task: [CONTROL] processed seq=17, pub time 4501 ms, response time 45 ms
[00:00:04.796,000] <inf> l6_task: [CONTROL] processed seq=18, pub time 4751 ms, response time 45 ms
[00:00:05.046,000] <inf> l6_task: [CONTROL] processed seq=19, pub time 5001 ms, response time 45 ms
[00:00:05.296,000] <inf> l6_task: [CONTROL] processed seq=20, pub time 5251 ms, response time 45 ms
[00:00:05.546,000] <inf> l6_task: [CONTROL] processed seq=21, pub time 5501 ms, response time 45 ms
[00:00:05.796,000] <inf> l6_task: [CONTROL] processed seq=22, pub time 5751 ms, response time 45 ms
[00:00:06.046,000] <inf> l6_task: [CONTROL] processed seq=23, pub time 6001 ms, response time 45 ms
[00:00:06.046,000] <inf> l6_task: [CONTROL] Missed message count 0
[00:00:06.046,000] <inf> l6_task: [CONTROL] Late work item count 23
uart:~$

```


By switching control thread and maintenance thread priorities, the slow handling
of work items goes away.  This is evident with the changes:

```
  #define CONTROL_PRIORITY         4
  #define MAINTENANCE_PRIORITY     7
```

and the consequent output:

```
[00:00:00.000,000] <inf> l6_task: === L6 Homework: Runtime Investigation ===
[00:00:00.001,000] <inf> l6_task: Control work must start within 10 ms
[00:00:00.001,000] <inf> l6_task: Inspect, measure, trace, explain, and correct the delay
[00:00:00.501,000] <inf> l6_task: [CONTROL] processed seq=1, pub time 501 ms, response time 0 ms
[00:00:00.751,000] <inf> l6_task: [CONTROL] processed seq=2, pub time 751 ms, response time 0 ms
[00:00:01.001,000] <inf> l6_task: [CONTROL] processed seq=3, pub time 1001 ms, response time 0 ms
[00:00:01.251,000] <inf> l6_task: [CONTROL] processed seq=4, pub time 1251 ms, response time 0 ms
[00:00:01.501,000] <inf> l6_task: [CONTROL] processed seq=5, pub time 1501 ms, response time 0 ms
[00:00:01.751,000] <inf> l6_task: [CONTROL] processed seq=6, pub time 1751 ms, response time 0 ms
[00:00:02.001,000] <inf> l6_task: [CONTROL] processed seq=7, pub time 2001 ms, response time 0 ms
[00:00:02.251,000] <inf> l6_task: [CONTROL] processed seq=8, pub time 2251 ms, response time 0 ms
[00:00:02.501,000] <inf> l6_task: [CONTROL] processed seq=9, pub time 2501 ms, response time 0 ms
[00:00:02.751,000] <inf> l6_task: [CONTROL] processed seq=10, pub time 2751 ms, response time 0 ms
[00:00:03.001,000] <inf> l6_task: [CONTROL] processed seq=11, pub time 3001 ms, response time 0 ms
[00:00:03.251,000] <inf> l6_task: [CONTROL] processed seq=12, pub time 3251 ms, response time 0 ms
[00:00:03.501,000] <inf> l6_task: [CONTROL] processed seq=13, pub time 3501 ms, response time 0 ms

```

It is still the case, however, per Iomocio Lecture 6 slide 17 that a high
or higher priorty for a given thread cannot make it runnable when it is
pending.  That is to say, if the maintenance thread is scheduled such that it
prohibits the control thread from getting a message from the message queue
within the guaranteed response time, then the guaratee will not be met.

## Thread Inspection on Real Hardware

With the following thread priorities and delay parameter settings:

```
LOG_MODULE_REGISTER(l6_task, LOG_LEVEL_INF);

#define STACK_SIZE            2048
#define CONTROL_PRIORITY         7
#define MAINTENANCE_PRIORITY     4
#define EVENT_PERIOD_MS        250
#define MAINTENANCE_LOAD_US 300000
```

. . . a shell based inspection of thread states gives:

_Exerpt 1: thread state from lecture 6 homework app_

```
uart:~$ kernel thread list

Scheduler: 3 since last call
Threads:
 0x200001c8 maintenance
        options: 0x0, priority: 4 timeout: 0
        state: pending, entry: 0x80005ed
        stack size 2048, unused 1880, usage 168 / 2048 (8 %)

 0x20000280 control
        options: 0x0, priority: 7 timeout: 0
        state: pending, entry: 0x800060d
        stack size 2048, unused 1848, usage 200 / 2048 (9 %)

*0x20000840 shell_uart
        options: 0x0, priority: 14 timeout: -9223372036854775808
        state: queued, entry: 0x800391d
        stack size 2048, unused 1040, usage 1008 / 2048 (49 %)

 0x20000348 logging
        options: 0x0, priority: 14 timeout: 321
        state: pending, entry: 0x8001841
        stack size 768, unused 456, usage 312 / 768 (40 %)

 0x20000bc8 idle
        options: 0x1, priority: 15 timeout: 0
        state: , entry: 0x800aead
        stack size 320, unused 256, usage 64 / 320 (20 %)
```

## How To Build For native_sim

To compile for native_sim, invoke meta-tool west as follows:

```
west build -b native_sim -p always
```

## Running The App On native_sim

native_sim, something of an emulated or virtualized hardware which runs on the
dev host, the applicatio may be run with:

```
./build/zephyr/zephyr.exe -trace-file=/path/to/trace_file/channel0_0
```

The trace file may be viewed at a Linux command line, with babeltrace2
installed. The way to invoke this command is:

```
babeltrace2 /path/to/trace_file
```

An excerpt from the native_sim trace data, configured in CTF and rendered by
Babeltrace2 (includes sched_lock and sched_unlock events):

```
 286 [00:00:00.490000000] (+0.000000000) timer_expiry_enter: { id = 134613892 }
 287 [00:00:00.490000000] (+0.000000000) timer_expiry_exit: { id = 134613892 }
 288 [00:00:00.490000000] (+0.000000000) isr_exit: 
 289 [00:00:00.490000000] (+0.000000000) idle: 
 290 [00:00:00.500000000] (+0.010000000) isr_enter: 
 291 [00:00:00.500000000] (+0.000000000) timer_expiry_enter: { id = 134612140 }
 292 [00:00:00.500000000] (+0.000000000) thread_sched_lock:  
 293 [00:00:00.500000000] (+0.000000000) msgq_put_enter: { id = 134612216, timeout = 0 }
 294 [00:00:00.500000000] (+0.000000000) thread_sched_ready: { thread_id = 134612544, name = "control" }
 295 [00:00:00.500000000] (+0.000000000) msgq_put_exit: { id = 134612216, timeout = 0, ret = 0 }
 296 [00:00:00.500000000] (+0.000000000) semaphore_give_enter: { id = 134612260 }
 297 [00:00:00.500000000] (+0.000000000) thread_sched_ready: { thread_id = 134612384, name = "maintenance" }
 298 [00:00:00.500000000] (+0.000000000) semaphore_give_exit: { id = 134612260 }
 299 [00:00:00.500000000] (+0.000000000) named_event: { name = "msg_ready", arg0 = 1, arg1 = 0 }
 300 [00:00:00.500000000] (+0.000000000) thread_sched_unlock: 
 301 [00:00:00.500000000] (+0.000000000) timer_expiry_exit: { id = 134612140 }
 302 [00:00:00.500000000] (+0.000000000) timer_expiry_enter: { id = 134613892 }
 303 [00:00:00.500000000] (+0.000000000) timer_expiry_exit: { id = 134613892 }
 304 [00:00:00.500000000] (+0.000000000) isr_exit: 
 305 [00:00:00.500000000] (+0.000000000) thread_switched_out: { thread_id = 134614848, name = "idle" }
 306 [00:00:00.500000000] (+0.000000000) thread_switched_in: { thread_id = 134612384, name = "maintenance" }
 307 [00:00:00.500000000] (+0.000000000) semaphore_take_exit: { id = 134612260, timeout = 4294957296, ret = 0 }
 308 [00:00:00.500000000] (+0.000000000) thread_busy_wait_enter: { usec_to_wait = 300000 }
```

Since the app is written to run indefinitely, trace data was started and then
stopped after some short, human period of time, such as ten or twenty seconds.
Trace data could be taken for arbitrary long time periods.

Zephyr trace facility never did fully function on real hardware.  Trace data
was captured, and looked qualitatively similar in internal form to the trace
data generated by the native_sim application.  Trace data files looked
similar internally, between the two files generated.

The author spent a couple of hours working to obtain good CTF data rendering
from the app running on the Nucleo board, but couldn't find a solution in that
time.
