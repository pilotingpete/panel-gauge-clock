#ifndef FEAT_PB_H
#define FEAT_PB_H

#include <xmc_gpio.h>

typedef enum
{
    FEAT_PB_NAME__INCR,   /**> Increment function pushbutton.  */
    FEAT_PB_NAME__DECR,   /**> Decrement function pushbutton.  */
    FEAT_PB_NAME__ENTER, /**> Enter function pushbutton */
    FEAT_PB_NAME__SIZE   /**> Not a member, sizeof only. */
} feat_pushbutton_name_t;

typedef enum
{
    FEAT_PB_STATUS__RELEASED, /**< Pushbutton is not pressed */
    FEAT_PB_STATUS__PRESSED, /**< Pushbutton is pressed and debounced */
    FEAT_PB_STATUS__HELD,    /**< Pushbutton is held for longer than hold time */
    FEAT_PB_STATUS__SIZE     /**> Not a member, sizeof only. */
} feat_pushbutton_status_t;

void FeatPushbutton_Init( void );

void FeatPushbutton_Proc( uint16_t dt_ms );

#endif