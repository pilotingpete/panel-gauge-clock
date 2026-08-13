#include "feat_wdt.h"

#include <xmc_wdt.h>

/* clang-format off */
const XMC_WDT_CONFIG_t WDT_cfg =
{
    .window_lower_bound = 0u,       /**< Disable window mode. */
    .window_upper_bound = 100000u,  /**< Units? Empirically this works out to ~3s. */
    .prewarn_mode = false,
    .run_in_debug_mode = XMC_WDT_DEBUG_MODE_STOP, /**< Stop WDT when connecting via debugger. */
};
/* clang-format on */

void FeatWDT_Init( void )
{
    XMC_WDT_Init( &WDT_cfg );
    XMC_WDT_Start();
}

void FeatWDT_Service( uint16_t dt_ms )
{
    XMC_WDT_Service();
}