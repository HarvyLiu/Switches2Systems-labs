/* wdt.c: switch off the watchdogs the ROM leaves running.
 *
 * Each watchdog's registers are locked: write the key to its WPROTECT
 * register, change the settings, then lock it again with any other value
 * (TRM v1.4 chapter 12; docs/m10-research/esp32c3.md section 2).
 *   - MWDT0 and MWDT1 (timer groups 0 and 1): WDTCONFIG0 = 0 turns off the
 *     enable bit, every stage and flash-boot mode; then CONF_UPDATE_EN
 *     copies the new settings into the watchdog.
 *   - RWDT (the RTC watchdog): WDTCONFIG0 = 0, the same way.
 *   - SWD (the super watchdog) has no off switch we use: AUTO_FEED_EN makes
 *     it feed itself, as ESP-IDF's bootloader does.
 */
#include "c3.h"
#include "wdt.h"

void watchdogs_off(void) {
  TIMG0_WDTWPROTECT = WDT_WKEY;
  TIMG0_WDTCONFIG0 = 0;
  TIMG0_WDTCONFIG0 = TIMG_WDT_CONF_UPDATE_EN;
  TIMG0_WDTWPROTECT = 0;

  TIMG1_WDTWPROTECT = WDT_WKEY;
  TIMG1_WDTCONFIG0 = 0;
  TIMG1_WDTCONFIG0 = TIMG_WDT_CONF_UPDATE_EN;
  TIMG1_WDTWPROTECT = 0;

  RTC_WDTWPROTECT = WDT_WKEY;
  RTC_WDTCONFIG0 = 0;
  RTC_WDTWPROTECT = 0;

  RTC_SWD_WPROTECT = SWD_WKEY;
  RTC_SWD_CONF |= RTC_SWD_AUTO_FEED_EN;
  RTC_SWD_WPROTECT = 0;
}
