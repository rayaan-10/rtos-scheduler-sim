/* ─────────────────────────────────────────────────────────────────────────────
 * main.c
 * RTOS Task Scheduler Simulation — entry point and task initialisation
 *
 * To switch modes:
 *   Priority scheduling  →  leave  #define USE_PRIORITY  uncommented
 *   Round-robin          →  comment out  #define USE_PRIORITY
 * ───────────────────────────────────────────────────────────────────────────── */

#include <stdio.h>
#include "scheduler.h"

/* ── Scheduling mode selector ───────────────────────────────────────────────── */
#define USE_PRIORITY   /* comment this out to run round-robin instead */

/* ── Task pool ───────────────────────────────────────────────────────────────── */
/* Static allocation only — no malloc. Fixed pool size = MAX_TASKS.              */
/* Fields: id, name, priority, burst_time, remaining_time, block_duration, state */

TCB tasks[MAX_TASKS] = {
    {1, "Task_A", 3, 6, 6, 0, READY},               /* highest priority         */
    {2, "Task_B", 1, 4, 4, 0, READY},               /* lowest priority          */
    {3, "Task_C", 2, 3, 3, 3, BLOCKED},             /* starts blocked for 3 ticks */
    {0, "IDLE",   0, MAX_TICKS, MAX_TICKS, 0, READY}, /* always READY, never terminates */
};
int task_count = 4;

/* ── Entry point ─────────────────────────────────────────────────────────────── */
int main(void)
{
    printf("=== RTOS Task Scheduler Simulation ===\n");

#ifdef USE_PRIORITY
    printf("Mode: Priority Preemptive\n\n");
#else
    printf("Mode: Round-Robin (TIME_QUANTUM = %d)\n\n", TIME_QUANTUM);
#endif

    for (int tick = 1; tick <= MAX_TICKS; tick++) {
#ifdef USE_PRIORITY
        priority_schedule(tasks, task_count, tick);
#else
        round_robin(tasks, task_count, tick);
#endif
    }

    printf("\n=== Simulation Complete ===\n");
    return 0;
}