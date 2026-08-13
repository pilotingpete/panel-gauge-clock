#ifndef APP_SCHEDULER_H
#define APP_SCHEDULER_H

/** @file
 * This is a simple tick time scheduler.
 */

#include <xmc_common.h>

typedef struct
{
    uint16_t dt;                 //*< Timer interval to run task */
    uint32_t prev_tick;          //*< Last run tick time. */
    void ( *func )( uint16_t );  //*< Function pointer for the task to run. */
} task_t;

/* clang-format off */
#define TASK_LIST__BEGIN task_t tasks[] = {

#define TASK_LIST__TASK(_dt, _prev_tick, _func) { (_dt), (_prev_tick), (_func) },

#define TASK_LIST__END { 0u, 0u, NULL } };
/* clang-format on */

void AppScheduler_Init( void );

/** Run the scheduler task array.
 * The task array should have a NULL pointer reference for the function
 * in the last entry. This is how the scheduler knows it has reached
 * the end of the task list.
 *
 * \param[in] const task_t *tasks is a pointer to an array of tasks to run.
 */
void AppScheduler_RunTasks( task_t *tasks );

/** Bump the sys tick timer. Basically, just put this function in a periodic
 * ISR function.
 */
void AppScheduler_BumpSysTick( void );

/** Get the current value of the sys_tick counter.
 *
 * \return the 32-bit sys_tick counter value.
 */
uint32_t AppScheduler_GetSysTick( void );

#endif