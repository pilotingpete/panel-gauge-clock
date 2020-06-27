# Panel Gauge Clock

## Hardware

### Status LED

Pin P0.0

### Backlight LED

### UART

USIC 0 CH 1

p0.6 -> ALT7 -> U0C1.DOUT0 -> TX
p0.7 -> U0C1.DX0D -> RX

USB Serial cable

* Red cable: +5V
* Black cable: GND
* Green cable: TXD
* White cable: RXD

### BCCU

p0.8 -> ALT1 -> BCCU0.OUT4 -> Hours
p0.9 -> ALT1 -> BCCU0.OUT5 -> Minutes
