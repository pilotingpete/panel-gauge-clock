#include "feat_uart.h"

#include <xmc_gpio.h>
#include <xmc_uart.h>

#define TX_PIN P0_6
#define RX_PIN P0_7

/* clang-format off */

/* UART Configuration. */
const XMC_UART_CH_CONFIG_t uart_cfg = 
{
    .data_bits = 8U,
    .stop_bits = 1U,
    .baudrate = 115200 
};

/* Pin Configuration. */
const XMC_GPIO_CONFIG_t TX_pin_cfg = 
{
    .mode = XMC_GPIO_MODE_OUTPUT_PUSH_PULL_ALT7
};

/* Pin Configuration. */
const XMC_GPIO_CONFIG_t RX_pin_cfg = 
{
    .mode = XMC_GPIO_MODE_INPUT_TRISTATE
};

/* clang-format on */

void FeatUART_Init( void )
{
    /* Configure pins. */
    XMC_GPIO_Init( TX_PIN, &TX_pin_cfg );
    XMC_GPIO_Init( RX_PIN, &RX_pin_cfg );

    /* Configure UART channel */
    XMC_UART_CH_Init( XMC_UART0_CH1, &uart_cfg );
    XMC_UART_CH_SetInputSource( XMC_UART0_CH1, XMC_UART_CH_INPUT_RXD, USIC0_C1_DX0_P0_7 );

    /* Start up the UART. */
    XMC_UART_CH_Start( XMC_UART0_CH1 );
}

void FeatUART_HelloWorld( void )
{
    const uint8_t message[] = "Hello world!!\n";

    FeatUART_PrintLine( (char *)message );
}

void FeatUART_PrintMessage( char *msg )
{
    FeatUART_PrintLine( msg );
}

void FeatUART_PrintTime( uint8_t hh, uint8_t mm, uint8_t ss )
{
    char message[ 50 ];
    snprintf( message, sizeof( message ), "XMC RTC time is %02d:%02d:%02d\n", hh, mm, ss );

    FeatUART_PrintLine( (char *)message );
}

void FeatUART_PrintLine( char *msg )
{
    uint8_t idx = 0;
    char out_char;

    do
    {
        out_char = msg[ idx ];

        XMC_UART_CH_Transmit( XMC_UART0_CH1, out_char );

    } while( out_char != 0xA && idx++ < 255u );
}
