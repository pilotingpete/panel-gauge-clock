#include "feat_nvm.h"

#include <stdio.h>
#include <string.h>
#include <xmc_flash.h>

#include "feat_logger.h"

/* Flash NVM sizes. */
#define NVM_PAGE_SIZE XMC_FLASH_BYTES_PER_PAGE
/* Flash location of NVM pages. */
#define NVM_PAGE_ADDR__PRIMARY ( 0x10010000u )
#define NVM_PAGE_ADDR__SECONDARY ( 0x10010100u )

/* NVM data structure - All NVM data to be stored. */
struct nvm_data
{
    uint16_t hh_max_counts; /**< Hours display upper limit */
    uint16_t hh_min_counts; /**< Hours display lower limit */
    uint16_t mm_max_counts; /**< Minutes display upper limit */
    uint16_t mm_min_counts; /**< Minutes display lower limit */

    /* Pad out the struct to page size. Reserve an extra 2 bytes for crc-16. */
    /* E.g, Qty 3 uint32_t NVM var + uint16_t crc = 14 bytes. Padding would be 256 - 14 = 232.  */
    uint8_t _reserved[ 241 ];

} __attribute__( ( packed, aligned( sizeof( uint32_t ) ) ) )

nvm_init = {
    /* Designated initializer for NVM data structure
     * in case of corruption or first time install.
     */

    .hh_max_counts = 3000u,
    .hh_min_counts = 200u,
    .mm_max_counts = 3000u,
    .mm_min_counts = 200u,

    /* Zero out the reserved data space. */
    ._reserved = { 0 } };

/* NVM Page structure - an NVM data structure and space for a calculated CRC. */
struct __attribute__( ( packed ) ) __attribute__( ( aligned( 4 ) ) ) nvm_page
{
    struct nvm_data data;
    uint16_t crc;
} nvm;

/* Pointer to the NVM data structure. */
struct nvm_data *NVM_data = &nvm.data;

/* Check that we do not exceed NVM page size. */
_Static_assert( sizeof( nvm ) == NVM_PAGE_SIZE, "NVM size does not match NVM_PAGE_SIZE." );

/* Check NVM data is word aligned. */
_Static_assert( ( ( (uint32_t)&nvm ) & 3 ) == 0u, "NVM is misaligned." );

/* Local Prototypes */
bool _test_crc( void );
uint16_t update_crc( void );
bool verify_crc( void *const address );
void write_page( uint32_t const address, const uint32_t *const data, bool force_write );
static uint16_t crc_calc( const uint8_t *data_addr, const uint16_t data_bytes, const uint16_t seed );

void FeatNvm_Init( void )
{
    /* Verify page checksums. */
    const bool primary_ok = verify_crc( (void *const)NVM_PAGE_ADDR__PRIMARY );
    const bool secondary_ok = verify_crc( (void *const)NVM_PAGE_ADDR__SECONDARY );
    const bool pages_match = memcmp( (void *)NVM_PAGE_ADDR__PRIMARY, (void *)NVM_PAGE_ADDR__SECONDARY, sizeof( NVM_data ) ) == 0;

    if( primary_ok && secondary_ok && pages_match )
    { /* Both pages are OK and identical */
        LOG( FEAT_LOGGER_LEVEL__INFO, "NVM primary and secondary pages OK - using primary page." );
        memcpy( &nvm, (void *)NVM_PAGE_ADDR__PRIMARY, sizeof( nvm ) );
    }
    else if( primary_ok )
    { /* Only primary page is OK, or the pages dont match. */
        LOG( FEAT_LOGGER_LEVEL__WARNING, "NVM secondary page issue - using primary page, writing secondary." );
        memcpy( &nvm, (void *)NVM_PAGE_ADDR__PRIMARY, sizeof( nvm ) );
        write_page( NVM_PAGE_ADDR__SECONDARY, (uint32_t *)(void *)&nvm, true );
    }
    else if( secondary_ok )
    { /* Only secondary page is OK, or the pages dont match. */
        LOG( FEAT_LOGGER_LEVEL__WARNING, "NVM primary page issue - using secondary page, writing primary" );
        memcpy( &nvm, (void *)NVM_PAGE_ADDR__SECONDARY, sizeof( nvm ) );
        write_page( NVM_PAGE_ADDR__PRIMARY, (uint32_t *)(void *)&nvm, true );
    }
    else
    { /* Both pages are bad. */
        LOG( FEAT_LOGGER_LEVEL__ERROR, "NVM primary and secondary page errors - setting default values." );
        memcpy( NVM_data, &nvm_init, sizeof( *NVM_data ) );
        FeatNvm_Commit();
    }
}

/**
 * CRC-16 CCITT XModem
 */
static uint16_t crc_calc( const uint8_t *data_addr, const uint16_t num_bytes, const uint16_t seed )
{
    /* clang-format off */
    static const uint16_t crc_lookup[ 256u ] =
    {   /* Table for generator polynomial = 0x1021 */
        0x0000U, 0x1021U, 0x2042U, 0x3063U, 0x4084U, 0x50A5U, 0x60C6U, 0x70E7U, 0x8108U, 0x9129U, 0xA14AU, 0xB16BU, 0xC18CU, 0xD1ADU, 0xE1CEU, 0xF1EFU,
        0x1231U, 0x0210U, 0x3273U, 0x2252U, 0x52B5U, 0x4294U, 0x72F7U, 0x62D6U, 0x9339U, 0x8318U, 0xB37BU, 0xA35AU, 0xD3BDU, 0xC39CU, 0xF3FFU, 0xE3DEU,
        0x2462U, 0x3443U, 0x0420U, 0x1401U, 0x64E6U, 0x74C7U, 0x44A4U, 0x5485U, 0xA56AU, 0xB54BU, 0x8528U, 0x9509U, 0xE5EEU, 0xF5CFU, 0xC5ACU, 0xD58DU,
        0x3653U, 0x2672U, 0x1611U, 0x0630U, 0x76D7U, 0x66F6U, 0x5695U, 0x46B4U, 0xB75BU, 0xA77AU, 0x9719U, 0x8738U, 0xF7DFU, 0xE7FEU, 0xD79DU, 0xC7BCU,
        0x48C4U, 0x58E5U, 0x6886U, 0x78A7U, 0x0840U, 0x1861U, 0x2802U, 0x3823U, 0xC9CCU, 0xD9EDU, 0xE98EU, 0xF9AFU, 0x8948U, 0x9969U, 0xA90AU, 0xB92BU,
        0x5AF5U, 0x4AD4U, 0x7AB7U, 0x6A96U, 0x1A71U, 0x0A50U, 0x3A33U, 0x2A12U, 0xDBFDU, 0xCBDCU, 0xFBBFU, 0xEB9EU, 0x9B79U, 0x8B58U, 0xBB3BU, 0xAB1AU,
        0x6CA6U, 0x7C87U, 0x4CE4U, 0x5CC5U, 0x2C22U, 0x3C03U, 0x0C60U, 0x1C41U, 0xEDAEU, 0xFD8FU, 0xCDECU, 0xDDCDU, 0xAD2AU, 0xBD0BU, 0x8D68U, 0x9D49U,
        0x7E97U, 0x6EB6U, 0x5ED5U, 0x4EF4U, 0x3E13U, 0x2E32U, 0x1E51U, 0x0E70U, 0xFF9FU, 0xEFBEU, 0xDFDDU, 0xCFFCU, 0xBF1BU, 0xAF3AU, 0x9F59U, 0x8F78U,
        0x9188U, 0x81A9U, 0xB1CAU, 0xA1EBU, 0xD10CU, 0xC12DU, 0xF14EU, 0xE16FU, 0x1080U, 0x00A1U, 0x30C2U, 0x20E3U, 0x5004U, 0x4025U, 0x7046U, 0x6067U,
        0x83B9U, 0x9398U, 0xA3FBU, 0xB3DAU, 0xC33DU, 0xD31CU, 0xE37FU, 0xF35EU, 0x02B1U, 0x1290U, 0x22F3U, 0x32D2U, 0x4235U, 0x5214U, 0x6277U, 0x7256U,
        0xB5EAU, 0xA5CBU, 0x95A8U, 0x8589U, 0xF56EU, 0xE54FU, 0xD52CU, 0xC50DU, 0x34E2U, 0x24C3U, 0x14A0U, 0x0481U, 0x7466U, 0x6447U, 0x5424U, 0x4405U,
        0xA7DBU, 0xB7FAU, 0x8799U, 0x97B8U, 0xE75FU, 0xF77EU, 0xC71DU, 0xD73CU, 0x26D3U, 0x36F2U, 0x0691U, 0x16B0U, 0x6657U, 0x7676U, 0x4615U, 0x5634U,
        0xD94CU, 0xC96DU, 0xF90EU, 0xE92FU, 0x99C8U, 0x89E9U, 0xB98AU, 0xA9ABU, 0x5844U, 0x4865U, 0x7806U, 0x6827U, 0x18C0U, 0x08E1U, 0x3882U, 0x28A3U,
        0xCB7DU, 0xDB5CU, 0xEB3FU, 0xFB1EU, 0x8BF9U, 0x9BD8U, 0xABBBU, 0xBB9AU, 0x4A75U, 0x5A54U, 0x6A37U, 0x7A16U, 0x0AF1U, 0x1AD0U, 0x2AB3U, 0x3A92U,
        0xFD2EU, 0xED0FU, 0xDD6CU, 0xCD4DU, 0xBDAAU, 0xAD8BU, 0x9DE8U, 0x8DC9U, 0x7C26U, 0x6C07U, 0x5C64U, 0x4C45U, 0x3CA2U, 0x2C83U, 0x1CE0U, 0x0CC1U,
        0xEF1FU, 0xFF3EU, 0xCF5DU, 0xDF7CU, 0xAF9BU, 0xBFBAU, 0x8FD9U, 0x9FF8U, 0x6E17U, 0x7E36U, 0x4E55U, 0x5E74U, 0x2E93U, 0x3EB2U, 0x0ED1U, 0x1EF0U,
    };
    /* clang-format on */

    uint16_t crc_val = seed;

    for( uint16_t i = 0; i < num_bytes; i++ )
    {
        const uint8_t data = *data_addr++;
        crc_val = ( crc_val << 8u ) ^ crc_lookup[ ( ( crc_val >> 8u ) ^ data ) ];
    }

    return ( crc_val );
}

bool _test_crc( void )
{
    /* test_val[] from from http://www.sunshine2k.de/coding/javascript/crc/crc_js.html */
    /* expected crc_val: 0x31C3 */
    uint8_t test_val[] = { 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39 };
    uint16_t crc_val = crc_calc( test_val, sizeof( test_val ), 0 );
    uint16_t expected_crc = 0x31C3;

    return crc_val == expected_crc;
}

bool verify_crc( void *const address )
{
    struct nvm_page *page = (struct nvm_page *)address;
    const uint16_t crc = crc_calc( (uint8_t *)&page->data, sizeof( page->data ), 0 );

    return ( page->crc == crc && crc != 0 );
}

uint16_t update_crc( void )
{
    const uint16_t crc_val = crc_calc( (uint8_t *)&nvm.data, sizeof( nvm.data ), 0 );
    nvm.crc = crc_val;

    return crc_val;
}

void FeatNvm_Commit( void )
{
    /* Calculate the RAM data CRC and set the CRC in the RAM NVM page. */
    (void)update_crc();

    /* Write pages to flash. */
    write_page( NVM_PAGE_ADDR__PRIMARY, (uint32_t *)(void *)&nvm, false );
    write_page( NVM_PAGE_ADDR__SECONDARY, (uint32_t *)(void *)&nvm, false );
}

void write_page( uint32_t const address, const uint32_t *const data, bool force_write )
{
    const bool nvm_out_of_date = ( memcmp( (void *const)address, &nvm, sizeof( nvm ) ) != 0 );

    if( force_write || nvm_out_of_date )
    {
        LOG( FEAT_LOGGER_LEVEL__DEBUG, "Clearing flash status." );
        XMC_FLASH_ClearStatus();

        LOG( FEAT_LOGGER_LEVEL__DEBUG, "Programming flash at %p.", (void *const)address );
        XMC_FLASH_ProgramPage( (uint32_t *)address, (uint32_t *)data );

        while( XMC_FLASH_IsBusy() == true )
        {
        }

        if( XMC_FLASH_GetStatus() != XMC_FLASH_STATUS_OK )
        {
            LOG( FEAT_LOGGER_LEVEL__ERROR, "Error writing NVM data to flash." );
        }
        else
        {
            LOG( FEAT_LOGGER_LEVEL__DEBUG, "NVM flash complete." );
        }
    }
    else
    {
        LOG( FEAT_LOGGER_LEVEL__INFO, "Flash NVM data at %p already up to date - skipping page write.", (void *const)address );
    }
}

uint16_t FeatNvm_GetMaxCountHours() { return NVM_data->hh_max_counts; }
void FeatNvm_SetMaxCountHours( uint16_t counts ) { NVM_data->hh_max_counts = counts; }
uint16_t FeatNvm_GetMinCountHours() { return NVM_data->hh_min_counts; }
void FeatNvm_SetMinCountHours( uint16_t counts ) { NVM_data->hh_min_counts = counts; }
uint16_t FeatNvm_GetMaxCountMinutes() { return NVM_data->mm_max_counts; }
void FeatNvm_SetMaxCountMinutes( uint16_t counts ) { NVM_data->mm_max_counts = counts; }
uint16_t FeatNvm_GetMinCountMinutes() { return NVM_data->mm_min_counts; }
void FeatNvm_SetMinCountMinutes( uint16_t counts ) { NVM_data->mm_min_counts = counts; }