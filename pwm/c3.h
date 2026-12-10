/* c3.h: the ESP32-C3 registers the Part 30 labs use, as C names.
 *
 * Every address and bit here comes from Espressif's ESP-IDF v5.5.6 register
 * headers (the soc/esp32c3/register/soc/ ..._reg.h files, soc/gpio_sig_map.h
 * and hal/ ..._ll.h), and the course's tests check each one against them. A field
 * in a comment is written "hi:lo NAME" or "bit NAME", with ESP-IDF's name
 * for it (without the register's prefix).
 *
 * REG(addr) is the 32-bit device register at that address: volatile, so
 * every read and write really happens, in program order.
 */
#ifndef C3_H
#define C3_H
#include <stdint.h>

#define REG(addr) (*(volatile uint32_t *)(uintptr_t)(addr))

/* ---- UART0 (uart_reg.h) ---- */
#define UART0_FIFO          REG(0x60000000)   /* 7:0 RXFIFO_RD_BYTE */
#define UART0_STATUS        REG(0x6000001C)   /* 9:0 RXFIFO_CNT, 25:16 TXFIFO_CNT */
#define UART_TXFIFO_CNT_S   16                /* TXFIFO_CNT = (UART0_STATUS >> 16) & 0x3FF */
#define UART_FIFO_CNT_V     0x3FFu            /* both counts are 10 bits */

/* ---- SYSTEM clock gates and resets (system_reg.h) ---- */
#define SYSTEM_PERIP_CLK_EN0 REG(0x600C0010)
#define SYSTEM_PERIP_RST_EN0 REG(0x600C0018)  /* the same bit positions as CLK_EN0 */
#define SYS_SYSTIMER   (1u << 29)
#define SYS_APB_SARADC (1u << 28)
#define SYS_LEDC       (1u << 11)
#define SYS_I2C_EXT0   (1u << 7)
#define SYS_SPI2       (1u << 6)

/* ---- GPIO matrix (gpio_reg.h) ---- */
#define GPIO_OUT            REG(0x60004004)   /* 25:0 OUT_DATA */
#define GPIO_OUT_W1TS       REG(0x60004008)
#define GPIO_OUT_W1TC       REG(0x6000400C)
#define GPIO_ENABLE_W1TS    REG(0x60004024)
#define GPIO_ENABLE_W1TC    REG(0x60004028)
#define GPIO_IN             REG(0x6000403C)
#define GPIO_STATUS         REG(0x60004044)
#define GPIO_STATUS_W1TC    REG(0x6000404C)
#define GPIO_PIN(n)         REG(0x60004074 + 4u * (n))     /* 17:13 INT_ENA, 9:7 INT_TYPE, 2 PAD_DRIVER */
#define GPIO_FUNC_IN_SEL(sig)  REG(0x60004154 + 4u * (sig)) /* 6 SIG_IN_SEL, 4:0 IN_SEL (the pin) */
#define GPIO_FUNC_OUT_SEL(n)   REG(0x60004554 + 4u * (n))   /* 7:0 OUT_SEL (the signal), 9 OEN_SEL */
#define SIG_IN_SEL          (1u << 6)
#define OUT_SIMPLE          128u                            /* gpio_sig_map.h SIG_GPIO_OUT_IDX */

/* signal indexes (gpio_sig_map.h); the I2C and SPI ones are the same for input and output */
#define SIG_LEDC_LS0        45
#define SIG_I2C0_SCL        53
#define SIG_I2C0_SDA        54
#define SIG_FSPICLK         63
#define SIG_FSPIQ           64
#define SIG_FSPID           65
#define SIG_FSPICS0         68

/* ---- IO MUX (io_mux_reg.h): GPIOn at 0x60009004 + 4n ---- */
#define IO_MUX(n)           REG(0x60009004 + 4u * (n))
#define IOMUX_FUN_PD        (1u << 7)
#define IOMUX_FUN_PU        (1u << 8)
#define IOMUX_FUN_IE        (1u << 9)
#define IOMUX_DRV2          (2u << 10)                      /* FUN_DRV = 2 */
#define IOMUX_GPIO_FUNC     (1u << 12)                      /* MCU_SEL = 1: the GPIO function */

/* ---- interrupt matrix and CPU interrupts (interrupt_core0_reg.h) ---- */
#define INTMAP_GPIO         REG(0x600C2040)
#define INTMAP_SYSTIMER_T0  REG(0x600C2094)
#define CPU_INT_ENABLE      REG(0x600C2104)
#define CPU_INT_TYPE        REG(0x600C2108)                 /* 1 = edge */
#define CPU_INT_CLEAR       REG(0x600C210C)
#define CPU_INT_PRI(n)      REG(0x600C2114 + 4u * (n))      /* PRI_1 at 0x118 */
#define CPU_INT_THRESH      REG(0x600C2194)

/* ---- SYSTIMER (systimer_reg.h), a 52-bit counter at 16 MHz ---- */
#define SYSTIMER_CONF       REG(0x60023000)
#define SYSTIMER_UNIT0_OP   REG(0x60023004)                 /* 30 UPDATE, 29 VALUE_VALID */
#define SYSTIMER_TARGET0_HI REG(0x6002301C)
#define SYSTIMER_TARGET0_LO REG(0x60023020)
#define SYSTIMER_TARGET0_CONF REG(0x60023034)               /* 25:0 PERIOD, 30 PERIOD_MODE, 31 TIMER_UNIT_SEL */
#define SYSTIMER_UNIT0_HI   REG(0x60023040)                 /* 19:0 VALUE_HI */
#define SYSTIMER_UNIT0_LO   REG(0x60023044)
#define SYSTIMER_COMP0_LOAD REG(0x60023050)
#define SYSTIMER_INT_ENA    REG(0x60023064)
#define SYSTIMER_INT_RAW    REG(0x60023068)
#define SYSTIMER_INT_CLR    REG(0x6002306C)
#define SYSTIMER_TARGET0_WORK_EN (1u << 24)
#define SYSTIMER_UNIT0_UPDATE      (1u << 30)       /* in SYSTIMER_UNIT0_OP */
#define SYSTIMER_UNIT0_VALUE_VALID (1u << 29)

/* ---- I2C0 (i2c_reg.h), base 0x60013000 ---- */
#define I2C_BASE            0x60013000u
#define I2C_SCL_LOW_PERIOD  REG(I2C_BASE + 0x00)   /* 8:0 SCL_LOW_PERIOD */
#define I2C_CTR             REG(I2C_BASE + 0x04)   /* 11 CONF_UPGATE, 10 FSM_RST, 8 CLK_EN, 5 TRANS_START, 4 MS_MODE, 3 RX_FULL_ACK_LEVEL, 1 SCL_FORCE_OUT, 0 SDA_FORCE_OUT */
#define I2C_SR              REG(I2C_BASE + 0x08)
#define I2C_TO              REG(I2C_BASE + 0x0C)   /* 5 TIME_OUT_EN, 4:0 TIME_OUT_REG */
#define I2C_FIFO_CONF       REG(I2C_BASE + 0x18)   /* 13 TX_FIFO_RST, 12 RX_FIFO_RST, 10 NONFIFO_EN */
#define I2C_DATA            REG(I2C_BASE + 0x1C)
#define I2C_INT_RAW         REG(I2C_BASE + 0x20)   /* 10 NACK_INT_RAW, 8 TIME_OUT_INT_RAW, 7 TRANS_COMPLETE_INT_RAW, 5 ARBITRATION_LOST_INT_RAW, 3 END_DETECT_INT_RAW */
#define I2C_INT_CLR         REG(I2C_BASE + 0x24)
#define I2C_SDA_HOLD        REG(I2C_BASE + 0x30)   /* 8:0 SDA_HOLD_TIME */
#define I2C_SDA_SAMPLE      REG(I2C_BASE + 0x34)   /* 8:0 SDA_SAMPLE_TIME */
#define I2C_SCL_HIGH_PERIOD REG(I2C_BASE + 0x38)   /* 8:0 SCL_HIGH_PERIOD, 15:9 SCL_WAIT_HIGH_PERIOD */
#define I2C_SCL_START_HOLD  REG(I2C_BASE + 0x40)
#define I2C_SCL_RSTART_SETUP REG(I2C_BASE + 0x44)
#define I2C_SCL_STOP_HOLD   REG(I2C_BASE + 0x48)
#define I2C_SCL_STOP_SETUP  REG(I2C_BASE + 0x4C)
#define I2C_CLK_CONF        REG(I2C_BASE + 0x54)   /* 21 SCLK_ACTIVE, 20 SCLK_SEL (0 = XTAL), 7:0 SCLK_DIV_NUM */
#define I2C_COMD(n)         REG(I2C_BASE + 0x58 + 4u * (n))
/* a command word (i2c_ll.h, i2c_ll_hw_cmd_t): 13:11 op_code, 10 ack_val, 9 ack_exp, 8 ack_en, 7:0 byte_num */
#define I2C_OP_WRITE   1u
#define I2C_OP_STOP    2u
#define I2C_OP_READ    3u
#define I2C_OP_END     4u
#define I2C_OP_RSTART  6u
#define I2C_CMD(op, ackval, ackexp, acken, n) \
  (((op) << 11) | ((ackval) << 10) | ((ackexp) << 9) | ((acken) << 8) | (n))

/* ---- GP-SPI2 (spi_reg.h), base 0x60024000 ---- */
#define SPI_BASE            0x60024000u
#define SPI_CMD             REG(SPI_BASE + 0x00)   /* 24 USR, 23 UPDATE */
#define SPI_CTRL            REG(SPI_BASE + 0x08)
#define SPI_CLOCK           REG(SPI_BASE + 0x0C)   /* 31 CLK_EQU_SYSCLK, 21:18 CLKDIV_PRE, 17:12 CLKCNT_N, 11:6 CLKCNT_H, 5:0 CLKCNT_L */
#define SPI_USER            REG(SPI_BASE + 0x10)   /* 28 USR_MISO, 27 USR_MOSI, 7 CS_SETUP, 6 CS_HOLD, 0 DOUTDIN */
#define SPI_USER1           REG(SPI_BASE + 0x14)
#define SPI_USER2           REG(SPI_BASE + 0x18)
#define SPI_MS_DLEN         REG(SPI_BASE + 0x1C)
#define SPI_MISC            REG(SPI_BASE + 0x20)   /* 0 CS0_DIS */
#define SPI_DMA_CONF        REG(SPI_BASE + 0x30)
#define SPI_W(n)            REG(SPI_BASE + 0x98 + 4u * (n))
#define SPI_SLAVE           REG(SPI_BASE + 0xE0)   /* 26 SLAVE_MODE */
#define SPI_CLK_GATE        REG(SPI_BASE + 0xE8)   /* 2 MST_CLK_SEL (0 = XTAL), 1 MST_CLK_ACTIVE, 0 CLK_EN */

/* ---- LEDC (ledc_reg.h), base 0x60019000: low-speed channel 0 and timer 0 ---- */
#define LEDC_CH0_CONF0      REG(0x60019000)        /* 4 PARA_UP_LSCH0, 3 IDLE_LV_LSCH0, 2 SIG_OUT_EN_LSCH0, 1:0 TIMER_SEL_LSCH0 */
#define LEDC_CH0_HPOINT     REG(0x60019004)
#define LEDC_CH0_DUTY       REG(0x60019008)        /* 18:0 DUTY_LSCH0: the duty << 4 (4 fraction bits) */
#define LEDC_CH0_CONF1      REG(0x6001900C)        /* 31 DUTY_START_LSCH0 */
#define LEDC_CH0_DUTY_R     REG(0x60019010)
#define LEDC_TIMER0_CONF    REG(0x600190A0)        /* 25 LSTIMER0_PARA_UP, 23 LSTIMER0_RST, 22 LSTIMER0_PAUSE, 21:4 CLK_DIV_LSTIMER0 (10.8 fixed point), 3:0 LSTIMER0_DUTY_RES */
#define LEDC_CONF           REG(0x600190D0)        /* 31 CLK_EN, 1:0 APB_CLK_SEL (3 = XTAL) */
#define LEDC_CLK_EN         (1u << 31)             /* in LEDC_CONF */
#define LEDC_TIMER_PARA_UP  (1u << 25)             /* in LEDC_TIMER0_CONF: take the new divider and resolution */
#define LEDC_TIMER_RST      (1u << 23)             /* in LEDC_TIMER0_CONF: reset the counter (set at reset) */
#define LEDC_CH_PARA_UP     (1u << 4)              /* in LEDC_CH0_CONF0: take the new duty and HPOINT */
#define LEDC_CH_SIG_OUT_EN  (1u << 2)              /* in LEDC_CH0_CONF0: drive the output signal */
#define LEDC_CH_DUTY_START  (1u << 31)             /* in LEDC_CH0_CONF1: the duty settings start at the next overflow */

/* ---- APB_SARADC (apb_saradc_reg.h), base 0x60040000 ---- */
#define SARADC_CTRL         REG(0x60040000)        /* 28:27 SARADC_XPD_SAR_FORCE, 14:7 SARADC_SAR_CLK_DIV, 6 SARADC_SAR_CLK_GATED */
#define SARADC_ONETIME      REG(0x60040020)        /* 31 SARADC1_ONETIME_SAMPLE, 29 SARADC_ONETIME_START, 28:25 SARADC_ONETIME_CHANNEL, 24:23 SARADC_ONETIME_ATTEN */
#define SARADC_ARB_CTRL     REG(0x60040024)
#define SARADC_1_DATA       REG(0x6004002C)        /* 16:0 SARADC_ADC1_DATA */
#define SARADC_INT_RAW      REG(0x60040044)        /* 31 SARADC_ADC1_DONE_INT_RAW */
#define SARADC_INT_CLR      REG(0x6004004C)
#define SARADC_CLKM_CONF    REG(0x60040054)        /* 22:21 SARADC_CLK_SEL, 20 SARADC_CLK_EN, 7:0 SARADC_CLKM_DIV_NUM */

/* ---- watchdogs (timer_group_reg.h, rtc_cntl_reg.h; docs/m10-research/esp32c3.md section 2) ---- */
#define TIMG0_WDTCONFIG0    REG(0x6001F048)        /* 31 WDT_EN, 22 WDT_CONF_UPDATE_EN, 14 WDT_FLASHBOOT_MOD_EN */
#define TIMG0_WDTFEED       REG(0x6001F060)
#define TIMG0_WDTWPROTECT   REG(0x6001F064)
#define TIMG1_WDTCONFIG0    REG(0x60020048)
#define TIMG1_WDTWPROTECT   REG(0x60020064)
#define TIMG_WDT_CONF_UPDATE_EN (1u << 22)
#define RTC_RESET_STATE     REG(0x60008038)        /* 5:0 RESET_CAUSE_PROCPU */
#define RTC_WDTCONFIG0      REG(0x60008090)        /* 31 WDT_EN, 12 WDT_FLASHBOOT_MOD_EN */
#define RTC_WDTFEED         REG(0x600080A4)        /* 31 WDT_FEED */
#define RTC_WDTWPROTECT     REG(0x600080A8)
#define RTC_SWD_CONF        REG(0x600080AC)        /* 31 SWD_AUTO_FEED_EN, 30 SWD_DISABLE, 29 SWD_FEED */
#define RTC_SWD_WPROTECT    REG(0x600080B0)
#define RTC_SWD_AUTO_FEED_EN (1u << 31)
#define WDT_WKEY            0x50D83AA1u            /* unlocks a WDTWPROTECT register (MWDT and RWDT) */
#define SWD_WKEY            0x8F1D312Au            /* unlocks RTC_SWD_WPROTECT */

#endif
