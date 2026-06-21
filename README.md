# RTOS Task Scheduler Simulation

A kernel-level task scheduler simulated in C, implementing round-robin and priority-based preemptive scheduling — without hardware abstraction layers or dynamic memory allocation.

Built as a ground-up study of RTOS internals: task state machines, preemption logic, tick-driven scheduling, and embedded systems design constraints.

---

## What it does

- Models four task states: **Ready**, **Running**, **Blocked**, **Terminated** — with all legal transitions enforced
- **Round-robin scheduling** with a configurable time quantum (`TIME_QUANTUM` in `scheduler.h`)
- **Priority-based preemptive scheduling** — a higher-priority task that becomes Ready immediately preempts whatever is Running
- **Blocked state** with countdown timer — tasks block for a set number of ticks, then automatically return to Ready
- **IDLE task** (priority 0) that runs whenever no real task is Ready — mirrors production RTOS design (FreeRTOS, Zephyr)
- Gantt-style terminal output showing task name, priority, state, and remaining burst time per tick
- Mode switch via a single `#define` — no code changes needed to swap algorithms

---

## Repository structure

```
rtos-scheduler-sim/
├── scheduler.h       — TCB struct, TaskState enum, #defines, function declarations
├── scheduler.c       — round_robin(), priority_schedule(), get_highest_priority(), helpers
├── main.c            — task initialisation, tick loop, mode selector
├── sample_output.txt — annotated terminal output for both scheduling modes
└── README.md
```

---

## How to build and run

Requires GCC. No external libraries.

```bash
git clone https://github.com/YOUR_USERNAME/rtos-scheduler-sim.git
cd rtos-scheduler-sim
gcc -Wall -Wextra -o rtos_sim main.c scheduler.c
./rtos_sim
```

**To switch scheduling mode:** open `main.c` and comment or uncomment line 10:

```c
#define USE_PRIORITY   // comment out for round-robin
```

Then recompile and run.

---

## Sample output

**Priority preemptive mode** — tasks execute strictly in priority order (3 → 2 → 1 → IDLE):

```
=== RTOS Task Scheduler Simulation ===
Mode: Priority Preemptive

Tick   1 | Task_A     | Pri: 3 | RUNNING     | Remaining: 5
Tick   2 | Task_A     | Pri: 3 | RUNNING     | Remaining: 4
Tick   3 | Task_A     | Pri: 3 | RUNNING     | Remaining: 3
Tick   4 | Task_A     | Pri: 3 | RUNNING     | Remaining: 2
Tick   5 | Task_A     | Pri: 3 | RUNNING     | Remaining: 1
Tick   6 | Task_A     | Pri: 3 | RUNNING     | Remaining: 0
Tick   7 | Task_C     | Pri: 2 | RUNNING     | Remaining: 2
Tick   8 | Task_C     | Pri: 2 | RUNNING     | Remaining: 1
Tick   9 | Task_C     | Pri: 2 | RUNNING     | Remaining: 0
Tick  10 | Task_B     | Pri: 1 | RUNNING     | Remaining: 3
Tick  11 | Task_B     | Pri: 1 | RUNNING     | Remaining: 2
Tick  12 | Task_B     | Pri: 1 | RUNNING     | Remaining: 1
Tick  13 | Task_B     | Pri: 1 | RUNNING     | Remaining: 0
Tick  14 | IDLE       | Pri: 0 | RUNNING     | Remaining: 49
```

Task_C starts BLOCKED for 3 ticks. It unblocks at tick 3 but does not preempt Task_A because Task_A has higher priority. Preemption fires when a higher-priority task unblocks while a lower-priority task is running — see `sample_output.txt` for a full annotated trace.

**Round-robin mode** — all tasks share CPU equally in cyclic order regardless of priority:

```
Tick   1 | Task_A     | Pri: 3 | RUNNING     | Remaining: 5
Tick   2 | Task_A     | Pri: 3 | RUNNING     | Remaining: 4
Tick   3 | Task_B     | Pri: 1 | RUNNING     | Remaining: 3
Tick   4 | Task_B     | Pri: 1 | RUNNING     | Remaining: 2
Tick   5 | Task_C     | Pri: 2 | RUNNING     | Remaining: 2
Tick   6 | Task_C     | Pri: 2 | RUNNING     | Remaining: 1
```

---

## Design decisions

**No dynamic memory (no malloc/free) — intentional.**
Embedded systems avoid heap allocation because `malloc` has non-deterministic execution time and causes heap fragmentation over thousands of calls. This project uses a fixed static task pool (`TCB tasks[MAX_TASKS]`) allocated at compile time — the same approach used by FreeRTOS with `heap_1`. If allocation can fail, real-time guarantees collapse.

**TIME_QUANTUM is a `#define` constant, not a magic number.**
Change `TIME_QUANTUM` in `scheduler.h` and recompile — the scheduler behaviour shifts immediately. This is how production RTOS tick rates are tuned.

**IDLE task at priority 0.**
The scheduler must always have something to run. Without an IDLE task, the scheduler enters an undefined state when all real tasks are Blocked or Terminated. Every production RTOS has an IDLE task; FreeRTOS uses its IDLE hook for low-power sleep (`__WFI` on ARM). This project includes it explicitly.

**Three-file structure, not one `main.c`.**
`scheduler.h` is the interface contract: types, constants, and function declarations. `scheduler.c` is the implementation. `main.c` is the driver. Separating interface from implementation means the scheduling algorithm can be swapped without touching `main.c`. This is modular design at its most basic — and it shows up in every real embedded codebase.

**Preemption check runs every tick.**
On every tick, after updating blocked tasks, the priority scheduler checks whether any READY task outranks the currently running one. If yes, the running task is pushed back to READY immediately. This models the behaviour of a real RTOS SysTick interrupt handler.

---

## How this maps to real hardware (STM32)

This simulation is architecturally honest: it correctly models which task runs when, all state transitions, and preemption logic. What it omits is hardware-level register saving.

| This simulation | Real ARM Cortex-M (STM32) |
|---|---|
| `for (tick = 1; tick <= MAX_TICKS; tick++)` | SysTick timer fires every 1ms |
| `task.state = READY` | CPU pushes R0–R3, R12, LR, PC, xPSR to task stack |
| No stack per task | Each task has a dedicated RAM stack region |
| `printf()` Gantt output | SWO trace / UART / logic analyser |
| `remaining_time--` | Task function runs real code until it returns or blocks |

To port to STM32: replace the tick loop with a `SysTick_Handler` ISR, give each task a real stack array in RAM, implement `__get_PSP()`/`__set_PSP()` for stack pointer save/restore, and replace `printf` with UART or SWO output.

---

## What I learned

Implementing the scheduler from scratch made the relationship between data structures and algorithm behaviour concrete in a way that reading about it does not. Every field in the TCB exists for a specific reason that shows up in the algorithm — `block_duration` is not metadata, it is the mechanism. The decision to use static allocation forced me to think about why embedded systems avoid the heap, not just that they do. Debugging the round-robin cycle (specifically the index-advance logic when a task yields) clarified exactly why production schedulers maintain separate ready lists per priority level rather than scanning a flat array.

---

## What I would add next

- **Mutex and semaphore simulation** to model shared resource access and demonstrate priority inversion in practice
- **Priority inheritance** — temporarily raise a low-priority task's effective priority when it holds a resource a high-priority task is waiting for
- **Port to STM32F4** using SysTick as the real-time tick source and GPIO toggling as observable task output
- **EDF scheduling** (Earliest Deadline First) — tasks carry a deadline field and the scheduler always picks the task closest to its deadline

---

## References

- FreeRTOS Mastering the FreeRTOS Real Time Kernel — Chapter 1 (freertos.org)
- ARM Cortex-M Programming Guide — SysTick and exception handling
- Jacob Sorber — Pointers in C, Memory Layout of C Programs (YouTube)

---

*Rayaan Ulla Shariff · ECE, NIT Karnataka Surathkal · Summer 2025*
