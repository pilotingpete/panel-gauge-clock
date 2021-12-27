#ifndef FEAT_LOGGER_H
#define FEAT_LOGGER_H

//#include <stdio.h>
//#include "types.h"
#include "feat_uart.h"

typedef enum
{
    FEAT_LOGGER_LEVEL__ERROR,   /**< Serious issues that prevent normal operation - Always logged. */
    FEAT_LOGGER_LEVEL__WARNING, /**< Issues that do not prevent normal operation. */
    FEAT_LOGGER_LEVEL__INFO,    /**< Informational messages. */
    FEAT_LOGGER_LEVEL__DEBUG,   /**< Messages used during debugging of HW/SW. */
    FEAT_LOGGER_LEVEL__SIZE     /**< Not a member - sizeof only. */
} FeatLogger_level;

/* Human readable strings corresponding to logger levels.  */
extern const char* const Logger_Level_Names[ FEAT_LOGGER_LEVEL__SIZE ];

/* Messages with equal or greater message level will be logged.
 * Lower enum values are greater message level.
 */
extern FeatLogger_level Logger_Threshold;

/** Log a message.
 * @param _level_ FeatLogger_level level of the message.
 * @param _msg_ custom message string with optional format specifiers.
 * @param args optional format specifiers for _msg_.
 */
#define LOG( _level_, _msg_, args... )                                                                                                       \
    do                                                                                                                                       \
    {                                                                                                                                        \
        if( ( _level_ ) <= Logger_Threshold )                                                                                                \
        {                                                                                                                                    \
            char message[ 128 ];                                                                                                              \
            snprintf( message, sizeof( message ), "%s\t%s:%d\t" _msg_ "\n", Logger_Level_Names[ _level_ ], __FUNCTION__, __LINE__, ##args ); \
            FeatUART_PrintLine( (char*)message );                                                                                            \
        }                                                                                                                                    \
    } while( 0 )

#endif