*This project has been created as part of the 42 curriculum by eyared.*

# Codexion

## Description

Codexion is a concurrency simulation written in C with POSIX threads.

`number_of_coders` coders sit around a circular table. Between every two
neighbours there is one USB dongle (so there are as many dongles as coders).
To **compile**, a coder needs **both** dongles next to them at the same time.
After compiling, the coder puts the dongles back, **debugs**, **refactors**,
and then asks for the dongles again.

A coder **burns out** if they do not *start* compiling within
`time_to_burnout` ms since the start of their last compile (or since the start
of the simulation). The simulation stops when a coder burns out, or when every
coder has compiled at least `number_of_compiles_required` times.

On top of the classic "dining philosophers" problem, Codexion adds:

* **dongle cooldown** – a released dongle cannot be taken again before
  `dongle_cooldown` ms;
* **fair arbitration** – when two coders want the same dongle, the dongle
  decides who gets it with a priority queue (a binary heap), using either
  `fifo` (first request first) or `edf` (Earliest Deadline First).

## Instructions

### Compile

```sh
make        # builds ./codexion
make clean  # removes object files
make fclean # removes object files and the binary
make re     # rebuilds everything
```

The project is compiled with `cc -Wall -Wextra -Werror -pthread`.

### Run

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

All arguments are mandatory. Times are in milliseconds. Numbers must be
non‑negative integers (`number_of_coders` must be at least 1) and `scheduler`
must be exactly `fifo` or `edf`. Anything else prints an error and exits
with status 1.

### Examples

```sh
./codexion 5 800 200 200 200 7 0 edf     # nobody burns out
./codexion 3 650 200 100 100 8 0 edf     # tight (a full round needs 600 ms), nobody burns out
./codexion 4 410 200 100 0 10 0 fifo     # tight, nobody burns out
./codexion 4 600 200 100 100 5 50 edf    # with a 50 ms dongle cooldown
./codexion 4 310 200 100 0 5 0 edf       # impossible: a coder burns out at ~310
./codexion 1 800 200 200 200 5 0 fifo    # one dongle only: burns out at 800
```

Log format (one line per state change):

```
timestamp_in_ms X has taken a dongle
timestamp_in_ms X is compiling
timestamp_in_ms X is debugging
timestamp_in_ms X is refactoring
timestamp_in_ms X burned out
```

### File overview

| File         | Role                                                        |
|--------------|-------------------------------------------------------------|
| `codexion.h` | all structures and prototypes                               |
| `main.c`     | starts the coder threads and the monitor, joins them        |
| `parse.c`    | argument validation                                         |
| `init.c`     | allocation, seating (left/right dongle), cleanup            |
| `time.c`     | time in ms, interruptible sleep                             |
| `log.c`      | stop flag + serialized logging                              |
| `heap.c`     | the priority queue (binary min-heap)                        |
| `dongle.c`   | queueing for the dongles and deciding when a coder may start|
| `coder.c`    | the coder thread: take dongles → compile → debug → refactor |
| `monitor.c`  | the monitor thread: burnout detection and end condition     |

## How it works

1. **Request** – when a coder wants to compile, it builds one request
   `{coder_id, deadline, request_time}` and pushes it into the heap of
   **both** of its dongles.
   * `deadline = last_compile_start + time_to_burnout`
   * `request_time` = the time the request was made.
2. **Heap order**
   * `edf`: earliest `deadline` first, then earliest `request_time`, then
     smallest coder id;
   * `fifo`: earliest `request_time` first, then smallest coder id.

   The last tie-breaker (coder id) makes the order fully deterministic.
3. **Starting to compile** – a coder takes **both dongles at the same time**,
   and only when, for each of its two dongles:
   * the dongle is not in use and its cooldown is over, **and**
   * the coder is at the top of that dongle's heap, **or** the coder at the
     top (the neighbour) cannot start right now *and* still has enough time to
     wait for one compile:
     `neighbour_deadline > now + time_to_compile + dongle_cooldown`.

   The second case only lets a coder go first when that can't make the
   neighbour burn out, and it avoids leaving a dongle unused for no reason
   (see "Starvation / fairness" below).
4. **Compile** – the coder logs two `has taken a dongle` lines, updates
   `last_compile`, logs `is compiling`, sleeps `time_to_compile`, increments
   its compile counter, then releases both dongles
   (`ready_at = now + dongle_cooldown`). Waiting coders re-check every 0.1 ms,
   so they notice the release almost immediately.
5. **Monitor** – a separate thread checks every coder about every 1 ms. If
   `now - last_compile > time_to_burnout`, it prints `burned out` and stops the
   simulation. If every coder reached `number_of_compiles_required`, it
   stops the simulation too.

Each dongle can only ever be wanted by its two neighbours, so a heap of
capacity 2 (`HEAP_CAPACITY`) is enough. The heap code itself is generic
(sift up / sift down, push and remove) and works with any capacity.

## Blocking cases handled

### Deadlock (Coffman's conditions)

A deadlock needs all four Coffman conditions at the same time:

1. **Mutual exclusion** – a dongle is used by one coder at a time (required by
   the subject).
2. **Hold and wait** – a coder holds one resource while waiting for another.
3. **No preemption** – a dongle can't be taken from a coder.
4. **Circular wait** – each coder waits for the next one around the table.

We remove **hold and wait**. A coder never holds one dongle while waiting for
the other: it takes **both at once** or **none**, inside one critical section
(`table_mutex`). A waiting coder therefore holds no dongle, so nobody can be
blocked by a waiting coder. Circular wait can't happen either. The only
coders holding dongles are the ones compiling, and they always release them
after `time_to_compile`.

With 1 coder there is only one dongle: the coder takes it, can never compile,
and burns out after `time_to_burnout` (as expected).

### Mutex deadlock (lock ordering)

Locks are always taken in this order and never the other way round:

* `table_mutex` → one dongle `mutex` (at most one dongle mutex at a time)
* `table_mutex` → `stop_mutex`
* `print_mutex` → `stop_mutex`
* a coder `mutex` is always taken alone.

Because the order is fixed and there is no cycle, two threads can never wait
on each other's mutex.

### Starvation / fairness

Every dongle has its own priority queue, and a coder can only take a dongle
if it is at the **top** of that dongle's queue. So a less urgent neighbour
can't jump ahead just because it asks again quickly:

* with `fifo`, the earlier request wins;
* with `edf`, the coder closest to burning out wins. A coder that has just
  compiled gets a later deadline, so its waiting neighbour wins next time.

There is one exception, and it is what keeps all coders busy. Suppose the
top coder can't start anyway, because its other dongle is busy. Then its
neighbour may use the shared dongle, but **only if the top coder can still
wait one whole compile without burning out**
(`deadline > now + time_to_compile + dongle_cooldown`). Without this rule,
coders form a waiting chain (3 waits for 2, who waits for 1…) and only one
coder compiles at a time, which makes feasible configurations burn out.
With it, the waiting coder is never pushed past its deadline by a neighbour.

### Cooldown

On release, each dongle stores `ready_at = now + dongle_cooldown`, and
`is_free()` refuses it while `now < ready_at`. Waiting coders re-check every
0.1 ms (they release `table_mutex`, `usleep(100)`, and lock it again), so they
take the dongle almost as soon as the cooldown is over.

### Precise burnout detection

* The monitor checks every coder about every 1 ms (`usleep(1000)`), well below
  the 10 ms limit (in tests the log shows `311` for a 310 ms burnout).
* `last_compile` is updated **at the start** of compiling, under the coder's
  mutex, so the monitor never reads a half-written value.
* Sleeps are cut into small steps (`sleep_ms` sleeps 0.5 ms at a time and
  checks the stop flag), so all threads stop quickly once the simulation ends.

### Log serialization

Every message is printed while holding `print_mutex`, so two lines can never
be mixed. Before printing, a coder checks the stop flag, so **nothing is
printed after `burned out`**. The monitor sets the stop flag and prints the
burnout line inside the same `print_mutex` section.

### Clean shutdown, no leaks

All threads are joined (`pthread_join`). Then every mutex is destroyed and
the two arrays (`coders`, `dongles`) are freed.
There are no global variables. If a `pthread_create` fails, the simulation is
stopped and the threads already created are joined before cleanup.

## Thread synchronization mechanisms

| Primitive                          | Protects / used for                                         |
|------------------------------------|-------------------------------------------------------------|
| `dongle.mutex` (one per dongle)    | the dongle's state: `in_use`, `ready_at` and its heap       |
| `sim.table_mutex`                  | makes "check both dongles + take both" one atomic step      |
| `coder.mutex` (one per coder)      | `last_compile` and `compiles` (shared with the monitor)     |
| `sim.stop_mutex`                   | the `stopped` flag (end of simulation)                      |
| `sim.print_mutex`                  | stdout, so log lines never interleave                       |

**Coders ↔ dongles.** In `take_dongles()`, the coder locks `table_mutex` and
pushes its request into both dongle heaps (each under that dongle's mutex). It
then calls `try_start()`. If it can't start, it unlocks `table_mutex`,
sleeps 0.1 ms (`usleep(100)`), locks it again and retries. Unlocking while
sleeping is what lets the other coders release and take dongles in the
meantime. When a coder finishes compiling, `release_dongles()` locks
`table_mutex` and marks both dongles free with their new `ready_at`; the
waiting neighbours see it on their next check.

We chose this simple "re-check every 0.1 ms" wait instead of a condition
variable (which the subject allows but does not require). A version with
`pthread_cond_timedwait` worked too, but `valgrind --tool=helgrind` reports
warnings from inside glibc's own timed-wait code. Without the condition
variable, helgrind, DRD and ThreadSanitizer all report 0 errors, and the
waiting cost is negligible (a few comparisons every 0.1 ms per waiting coder).

Example of a race this prevents: two neighbours both see the shared dongle
free and both take it. That can't happen here, because checking and taking
happen inside the same `table_mutex` critical section.

**Coders ↔ monitor.** The monitor never touches dongles. It reads
`last_compile` and `compiles` of each coder under that coder's mutex, and the
coder writes them under the same mutex. Without it, the monitor could read
`last_compile` in the middle of a write and report a wrong burnout.

**Stopping everyone.** The monitor sets `stopped = 1` under `stop_mutex`.
Every loop in the coder threads (waiting for dongles, sleeping, main loop)
calls `is_stopped()`, which reads the flag under the same mutex, so all
threads see the stop within about 1 ms and return. `main` then joins them.

**Logging.** `print_status()` locks `print_mutex`, checks `is_stopped()`,
prints, and unlocks. `print_burnout()` locks `print_mutex`, sets the stop
flag, prints, and unlocks. A coder can therefore never print a line after
the burnout message.

## Testing

The project was tested on Linux with:

* `valgrind --leak-check=full`: 0 bytes in use at exit, 0 errors;
* `valgrind --tool=helgrind` and `valgrind --tool=drd`: 0 errors;
* `-fsanitize=thread` (ThreadSanitizer): no data races reported;
* `norminette`: no errors;
* a log-checking script run over many configurations (2 to 200 coders,
  `fifo` and `edf`, with and without cooldown). It checks that each
  `is compiling` comes after two `has taken a dongle`, that neighbours never
  compile at the same time, that the cooldown is respected, that nothing is
  printed after `burned out`, and that feasible configurations never burn
  out (e.g. `3 650 200 100 100`, `5 610 200 100 100`, `4 410 200 100 0`,
  `7 650 200 100 100`, `200 800 200 200 200`, each run 5 times).

## Resources

* [POSIX threads programming – LLNL tutorial](https://hpc-tutorials.llnl.gov/posix/)
* `man pthread_mutex_lock`, `man pthread_create`, `man gettimeofday`, `man usleep`
* [Dining philosophers problem – Wikipedia](https://en.wikipedia.org/wiki/Dining_philosophers_problem)
* [Deadlock & Coffman conditions – Wikipedia](https://en.wikipedia.org/wiki/Deadlock_(computer_science))
* [Earliest Deadline First scheduling – Wikipedia](https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling)
* [Binary heap – Wikipedia](https://en.wikipedia.org/wiki/Binary_heap)
* Other students' public Codexion repositories, read to compare design
  choices (per-dongle priority queues, ticket tie-breakers, taking both
  dongles at once).

### How AI was used

An AI assistant (Claude) was used to:

* read the subject and propose a simple file layout and data structures;
* draft the C code and this README;
* write a small test script that runs many configurations and checks the
  logs;
* compare several arbitration designs experimentally (hold-and-wait with
  ordered dongles, strict priority, taking both dongles at once) and keep the
  one that passed all feasible configurations.

Every part of the code was then reviewed, tested (valgrind, ThreadSanitizer,
norminette) and is understood and can be explained by the author.
