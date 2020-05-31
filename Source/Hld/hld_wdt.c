#include "hld_wdt.h"

/* clang-format off */
const XMC_WDT_CONFIG_t WDT_config =
{
    .window_lower_bound = 0u,       /**< Disable window mode. */
    .window_upper_bound = 100000u,  /**< Units? */
    .prewarn_mode = false,
    .run_in_debug_mode = XMC_WDT_DEBUG_MODE_STOP, /**< Stop WDT when connecting via debugger. */
};
/* clang-format on */

void Hld_WDT_Init( void )
{
    XMC_WDT_Init( &WDT_config );
    XMC_WDT_Start();
}

void Hld_WDT_Service( void )
{
}