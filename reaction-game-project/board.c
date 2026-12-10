/*
 * board.c: the game's pins, interrupts, clock and watchdog (board.h), set
 * up the way the course's research run of the game on Wokwi did.
 */
#include "c3.h"
#include "game.h"
#include "board.h"

void irq_off(void) { __asm__ volatile ("csrci mstatus, 8"); }
void irq_on(void)  { __asm__ volatile ("csrsi mstatus, 8"); }

/* A GPIO output for the GPIO_OUT register (the plain GPIO signal). */
static void pin_output(int n) {
  IO_MUX(n) = IOMUX_GPIO_FUNC | IOMUX_DRV2 | IOMUX_FUN_IE;
  GPIO_FUNC_OUT_SEL(n) = OUT_SIMPLE;
  GPIO_ENABLE_W1TS = 1u << n;
}

void board_init(void) {
  irq_off();

  /* LEDs off, the button an input with the pull-up */
  GPIO_OUT_W1TC = (1u << LED_WAIT_PIN) | (1u << LED_GO_PIN);
  pin_output(LED_WAIT_PIN);
  pin_output(LED_GO_PIN);
  GPIO_ENABLE_W1TC = 1u << BTN_PIN;
  GPIO_FUNC_OUT_SEL(BTN_PIN) = OUT_SIMPLE;
  IO_MUX(BTN_PIN) = IOMUX_GPIO_FUNC | IOMUX_FUN_IE | IOMUX_FUN_PU;

  /* the interrupt matrix: each source to its CPU interrupt, level, priority 1 */
  INTMAP_GPIO = ID_GPIO;
  INTMAP_SYSTIMER_T0 = ID_TICK;
  INTMAP_UART0 = ID_UART;
  CPU_INT_TYPE &= ~((1u << ID_GPIO) | (1u << ID_TICK) | (1u << ID_UART));   /* 0 = level */
  CPU_INT_PRI(ID_GPIO) = 1;
  CPU_INT_PRI(ID_TICK) = 1;
  CPU_INT_PRI(ID_UART) = 1;
  CPU_INT_THRESH = 1;
  CPU_INT_ENABLE |= (1u << ID_GPIO) | (1u << ID_TICK) | (1u << ID_UART);
  __asm__ volatile ("fence");

  /* the button: an interrupt on every edge (INT_TYPE 3: any edge), to the CPU (INT_ENA) */
  GPIO_STATUS_W1TC = 0xFFFFFFFFu;
  GPIO_PIN(BTN_PIN) = (3u << 7) | (1u << 13);

  /* UART0: an interrupt while at least 1 received byte waits */
  UART0_CONF1 = (UART0_CONF1 & ~0x1FFu) | 1u;
  UART0_INT_CLR = UART_RXFIFO_FULL;
  UART0_INT_ENA |= UART_RXFIFO_FULL;

  /* the tick: SYSTIMER alarm 0 every 10 ms (160000 counts at 16 MHz), repeating */
  SYSTEM_PERIP_CLK_EN0 |= SYS_SYSTIMER;
  SYSTIMER_CONF |= SYSTIMER_CLK_EN | SYSTIMER_UNIT0_WORK_EN;
  SYSTIMER_CONF &= ~SYSTIMER_TARGET0_WORK_EN;
  SYSTIMER_TARGET0_CONF = (1u << 30) | 160000u;     /* 30 PERIOD_MODE */
  SYSTIMER_COMP0_LOAD = 1;
  SYSTIMER_CONF |= SYSTIMER_TARGET0_WORK_EN;
  SYSTIMER_INT_CLR = 1u;
  SYSTIMER_INT_ENA |= 1u;
}

/* Milliseconds from the SYSTIMER's 52-bit count (16 counts a microsecond,
 * 16000 a millisecond). The snapshot is taken with interrupts off, because
 * the handler reads the clock too: if it took a snapshot between our
 * UNIT0_HI and UNIT0_LO reads, the two halves could come from different
 * snapshots. csrrci clears MIE and gives its old value, so a call from the
 * handler (MIE already 0) leaves it 0. */
uint32_t now_ms(void) {
  uint32_t old;
  __asm__ volatile ("csrrci %0, mstatus, 8" : "=r"(old));
  SYSTIMER_UNIT0_OP = SYSTIMER_UNIT0_UPDATE;
  for (int i = 0; i < 1000 && !(SYSTIMER_UNIT0_OP & SYSTIMER_UNIT0_VALUE_VALID); i++) { }
  uint64_t counts = ((uint64_t)(SYSTIMER_UNIT0_HI & 0xFFFFFu) << 32) | SYSTIMER_UNIT0_LO;
  if (old & 8u) irq_on();
  return (uint32_t)(counts / 16000u);
}

uint32_t button_level(void) {
  return (GPIO_IN >> BTN_PIN) & 1u;
}

void leds_set(uint32_t leds) {
  if (leds & LED_WAIT) GPIO_OUT_W1TS = 1u << LED_WAIT_PIN; else GPIO_OUT_W1TC = 1u << LED_WAIT_PIN;
  if (leds & LED_GO)   GPIO_OUT_W1TS = 1u << LED_GO_PIN;   else GPIO_OUT_W1TC = 1u << LED_GO_PIN;
}

/* MWDT0, stage 0 only, as chip-boot's watchdog.c: one tick per ms from the
 * 40 MHz crystal; after timeout_ms ticks without a feed, reset the system.
 * The registers are locked: write the key first, lock again after. */
void wdt_arm(uint32_t timeout_ms) {
  TIMG0_WDTWPROTECT = WDT_WKEY;
  TIMG0_WDTCONFIG1 = 40000u << 16;                 /* 40 MHz / 40000 = one tick per ms */
  TIMG0_WDTCONFIG2 = timeout_ms;
  TIMG0_WDTCONFIG0 = TIMG_WDT_EN | TIMG_WDT_STG0_RESET_SYSTEM
                   | TIMG_WDT_USE_XTAL | TIMG_WDT_CONF_UPDATE_EN;
  TIMG0_WDTFEED = 1;
  TIMG0_WDTWPROTECT = 0;
}

/* Any write to WDTFEED starts stage 0 again from 0. */
void wdt_feed(void) {
  TIMG0_WDTWPROTECT = WDT_WKEY;
  TIMG0_WDTFEED = 1;
  TIMG0_WDTWPROTECT = 0;
}
