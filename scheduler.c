/* ─────────────────────────────────────────────────────────────────────────────
 * scheduler.c
 * RTOS Task Scheduler Simulation — algorithm implementations
 * ───────────────────────────────────────────────────────────────────────────── */

#include <stdio.h>
#include "scheduler.h"

/* ── Helper: convert TaskState to printable string ──────────────────────────── */
const char *state_to_string(TaskState s)
{
    switch (s) {
        case READY:      return "READY";
        case RUNNING:    return "RUNNING";
        case BLOCKED:    return "BLOCKED";
        case TERMINATED: return "TERMINATED";
        default:         return "UNKNOWN";
    }
}

/* ── Helper: print one Gantt row for a task at a given tick ─────────────────── */
void print_task_status(const TCB *t, int tick)
{
    printf("Tick %3d | %-10s | Pri: %d | %-11s | Remaining: %d\n",
           tick, t->name, t->priority,
           state_to_string(t->state), t->remaining_time);
}

/* ── Helper: decrement block_duration for all BLOCKED tasks ─────────────────── */
static void update_blocked(TCB tasks[], int count)
{
    for (int i = 0; i < count; i++) {
        if (tasks[i].state == BLOCKED) {
            tasks[i].block_duration--;
            if (tasks[i].block_duration <= 0) {
                tasks[i].state = READY;
            }
        }
    }
}

/* ── Round-Robin Scheduler ───────────────────────────────────────────────────── */
/*                                                                                */
/* Algorithm:                                                                     */
/*   1. Decrement block_duration for all BLOCKED tasks; flip to READY at 0.      */
/*   2. Evaluate the current running task:                                        */
/*        - remaining == 0 → TERMINATED, advance index                           */
/*        - ticks_run >= quantum → READY, advance index                          */
/*   3. Advance the index (already done in step 2 if needed), then scan forward  */
/*      (wrapping) until we find a READY task.                                   */
/*   4. Set it RUNNING, decrement remaining_time, increment ticks_run, print.    */
/*                                                                                */
/* Key insight: when a task yields or terminates, we MUST advance 'current'      */
/* before searching, otherwise the just-yielded READY task re-picks itself.      */

void round_robin(TCB tasks[], int count, int tick)
{
    static int current   = 0;   /* index of the task currently holding the CPU */
    static int ticks_run = 0;   /* ticks this task has run in the current quantum */
    static int need_switch = 1; /* 1 on first call so we pick the first task    */

    /* Step 1: age all BLOCKED tasks */
    update_blocked(tasks, count);

    /* Step 2: evaluate the running task */
    if (!need_switch && tasks[current].state == RUNNING) {
        if (tasks[current].remaining_time == 0) {
            tasks[current].state = TERMINATED;
            need_switch = 1;
            current = (current + 1) % count;   /* advance past terminated task */
        } else if (ticks_run >= TIME_QUANTUM) {
            tasks[current].state = READY;
            need_switch = 1;
            current = (current + 1) % count;   /* advance past yielded task    */
        }
    }

    /* Step 3: find the next READY task starting from 'current'               */
    /* We already advanced 'current' above if a switch is needed, so we just  */
    /* scan forward until we land on a READY slot.                            */
    if (need_switch) {
        int searched = 0;
        while (tasks[current].state != READY) {
            current = (current + 1) % count;
            searched++;
            if (searched > count) {
                /* No READY task — impossible with IDLE present */
                return;
            }
        }
        tasks[current].state = RUNNING;
        ticks_run   = 0;
        need_switch = 0;
    }

    /* Step 4: run the current task for one tick */
    tasks[current].remaining_time--;
    ticks_run++;
    print_task_status(&tasks[current], tick);
}

/* ── get_highest_priority ────────────────────────────────────────────────────── */
/* Scans only READY tasks. The running task is already running — it is not a     */
/* "candidate" for selection. Returns NULL only if no READY task exists           */
/* (impossible while IDLE is present).                                            */

TCB *get_highest_priority(TCB tasks[], int count)
{
    TCB *best = NULL;
    for (int i = 0; i < count; i++) {
        if (tasks[i].state == READY) {
            if (best == NULL || tasks[i].priority > best->priority) {
                best = &tasks[i];
            }
        }
    }
    return best;
}

/* ── Priority Preemptive Scheduler ──────────────────────────────────────────── */
/*                                                                                */
/* Algorithm:                                                                     */
/*   1. Decrement block_duration for all BLOCKED tasks; flip to READY at 0.      */
/*   2. Find the currently RUNNING task (if any).                                 */
/*   3. If remaining == 0 → TERMINATE it.                                         */
/*   4. Otherwise check for preemption: any READY task with higher priority?     */
/*      If yes → push running to READY, log the preemption event.                */
/*   5. If nothing is running, pick highest-priority READY task.                  */
/*   6. Decrement remaining_time, print status.                                   */

void priority_schedule(TCB tasks[], int count, int tick)
{
    /* Step 1: age all BLOCKED tasks */
    update_blocked(tasks, count);

    /* Step 2: find currently running task */
    TCB *running = NULL;
    for (int i = 0; i < count; i++) {
        if (tasks[i].state == RUNNING) {
            running = &tasks[i];
            break;
        }
    }

    /* Steps 3 & 4: evaluate running task */
    if (running != NULL) {
        if (running->remaining_time == 0) {
            running->state = TERMINATED;
            running = NULL;
        } else {
            /* Preemption check: only READY tasks are candidates */
            TCB *candidate = get_highest_priority(tasks, count);
            if (candidate != NULL && candidate->priority > running->priority) {
                printf("Tick %3d | [PREEMPT] %s -> READY, %s -> RUNNING\n",
                       tick, running->name, candidate->name);
                running->state = READY;
                running = NULL;
            }
        }
    }

    /* Step 5: select next task if nothing is running */
    if (running == NULL) {
        running = get_highest_priority(tasks, count);
        if (running != NULL) {
            running->state = RUNNING;
        }
    }

    /* Step 6: run one tick and print */
    if (running != NULL) {
        running->remaining_time--;
        print_task_status(running, tick);
    }
}