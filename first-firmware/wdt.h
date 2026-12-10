/* wdt.h: switch off the ESP32-C3's watchdogs (wdt.c). */
#ifndef WDT_H
#define WDT_H

/* Turns off MWDT0, MWDT1 and the RTC watchdog, and lets the super watchdog
 * feed itself. Call it first thing in main: on a real chip the ROM leaves
 * MWDT0 and the RTC watchdog armed, and they reset the chip soon after
 * reset: MWDT0 after about 1.3 s (if the ROM keeps its clock), the RTC
 * watchdog after about 0.3 s or 2.9 s (two chapters of Espressif's manual
 * disagree), so switch them off at once.
 * Wokwi does not fire them; a real chip does. */
void watchdogs_off(void);

#endif
