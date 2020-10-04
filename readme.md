# Panel Gauge Clock

## Hardware

### Current

Assume 50 mA max current. Probably closer to 25 mA

#### MCU

12 mA max current
2-6 mA in sleep mode

#### Gauges

500 mV full scale
100 ohm resistance?
= 5 mA each, 10 mA total

#### Batt Backup

Assume 50 mA load
Assume max Vin over voltage = 7 v

Zener Power = .05 * 3.15 V = 158 mW

Curr lim resistor
Resistance: 7v - 3.15v / 50mA = 77 ohm, select 75R then max vin becomes 3.75 + 3.15 =  6.9 V
Power: 3.75v * 50 mA = 188 mW

### Pushbutton Debounce



### Status LED

Pin P0.0

### Backlight LED

one LED in each gauge
Pin P0.5 -> BCCU0.OUT1

### Power supply Monitor

p2.6 -> ORC4.AIN
interrupt if OOR, but does it interrupt if comes back in range?

### Pushbuttons

p2.0 Time++
p2.1 Time--
p2.2 PB_A - generic pushbutton

### Temperature sensor

XMC1302 internal
accuracy +/- 6-10 deg C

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

### SWD0

p0.14 -> SWDCLK
p0.15 -> SWDIO

## HW NOTES

caps
EMK107B7104KAHT
EMK107B7105KAHT
EMK107SD103KA-T
JMK107BB7475KA-T
EMF107B7224KAHT
TMCJ0J106MTRF

sw
PTS810SJM250SMTRLFS

