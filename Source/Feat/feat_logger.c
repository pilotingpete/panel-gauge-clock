#include "feat_logger.h"

const char* const Logger_Level_Names[ FEAT_LOGGER_LEVEL__SIZE ] =
{
    [FEAT_LOGGER_LEVEL__ERROR] = "ERROR",
    [FEAT_LOGGER_LEVEL__WARNING] = "WARN",
    [FEAT_LOGGER_LEVEL__INFO] = "INFO",
    [FEAT_LOGGER_LEVEL__DEBUG] = "DEBUG" 
};

FeatLogger_level Logger_Threshold = FEAT_LOGGER_LEVEL__DEBUG;
