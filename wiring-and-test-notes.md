# Wiring and test notes

This document describes the reference firmware pinout. Check your exact breakout board pin labels and voltage tolerances before wiring.

- MPU6050 I2C: SDA=A4, SCL=A5 on UNO.
- NEO-6M UART: module TX -> Arduino D4; module RX <- Arduino D3.
- Buzzer: D8 and GND (use a driver if current exceeds GPIO limits).
- Cancel button: D7 to GND; firmware uses INPUT_PULLUP.

GPS fix should be checked outdoors with a clear sky view. Do not assume an IP-derived location is the NEO-6M position.
