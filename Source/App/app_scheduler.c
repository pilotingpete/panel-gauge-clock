#include "app_scheduler.h"

#define TICKS_PER_SECOND 1000

/* The task scheduler tick counter for running tasks. */
static volatile uint32_t sys_tick = 0;

void AppScheduler_Init( void )
{
    /* Initialize SysTick and interrupt. */
    SysTick_Config( SystemCoreClock / TICKS_PER_SECOND );
}

void AppScheduler_RunTasks( task_t *tasks )
{
    uint8_t i = 0;
    while( tasks[ i ].func != NULL )
    {
        /* If enough time has passed since the last call, run the function again. */
        const uint16_t dt_ms = AppScheduler_GetSysTick() - tasks[ i ].prev_tick;
        if( dt_ms >= (uint32_t)tasks[ i ].dt )
        {
            tasks[ i ].func( dt_ms );
            tasks[ i ].prev_tick = AppScheduler_GetSysTick();
        }

        i++;
    }
}

void AppScheduler_BumpSysTick( void )
{
    ++sys_tick;
}

uint32_t AppScheduler_GetSysTick( void )
{
    uint32_t check_tick;

    do
    {
        check_tick = sys_tick;
    } while( check_tick != sys_tick );

    return check_tick;
}

/* ISR called at regular intervals and advances the scheduler tick counter. */
void SysTick_Handler( void )
{
    AppScheduler_BumpSysTick();
}