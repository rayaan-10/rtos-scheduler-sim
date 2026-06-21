#ifndef SCHEDULER_H
#define SCHEDULER_H

/* ─────────────────────────────────────────────────────────────────────────────
 * scheduler.h
 * RTOS Task Scheduler Simulation — type definitions, constants, declarations
 * ───────────────────────────────────────────────────────────────────────────── */

#define MAX_TASKS    8    /* maximum tasks the scheduler can hold          */
#define TIME_QUANTUM 2    /* ticks before round-robin forces a switch      */
#define MAX_TICKS    50   /* total simulation length                        */

/* Task lifecycle states — every task is in exactly one of these at all times */
typedef enum {
    READY,        /* waiting for CPU                  */
    RUNNING,      /* currently has the CPU            */
    BLOCKED,      /* waiting for an event/delay       */
    TERMINATED    /* finished — one-way door          */
} TaskState;

/* Task Control Block — one per task, holds everything the scheduler needs    */
typedef struct {
    int       id;               /* unique identifier (0 = IDLE)             */
    char      name[16];         /* human-readable label for Gantt output     */
    int       priority;         /* higher number = higher urgency (0 = IDLE) */
    int       burst_time;       /* total CPU ticks needed (never changes)    */
    int       remaining_time;   /* ticks still needed (counts down to 0)     */
    int       block_duration;   /* ticks left in BLOCKED state               */
    TaskState state;            /* current state (drives all scheduler logic) */
} TCB;

/* ── Function declarations ─────────────────────────────────────────────────── */

/* Round-robin scheduler: equal time slices, cyclic order, no priority */
void  round_robin(TCB tasks[], int count, int tick);

/* Priority preemptive scheduler: highest-priority READY task always wins */
void  priority_schedule(TCB tasks[], int count, int tick);

/* Returns pointer to the highest-priority READY task, or IDLE if none */
TCB  *get_highest_priority(TCB tasks[], int count);

/* Prints one line of Gantt-style output for a task at a given tick */
void  print_task_status(const TCB *t, int tick);

/* Converts a TaskState enum value to a printable string */
const char *state_to_string(TaskState s);

#endif /* SCHEDULER_H */