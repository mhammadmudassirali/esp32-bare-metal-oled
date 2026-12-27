#include <stdint.h>

// 1. Watchdogs
#define WATCHDOG_1          (*(volatile uint32_t *)0x3FF5F048)
#define WATCHDOG_2_UNLOCK   (*(volatile uint32_t *)0x3FF480A4)
#define WATCHDOG_2          (*(volatile uint32_t *)0x3FF4808C)

// 2. GPIO Registers (Pins 0-31)
#define GPIO_OUT_STATE      (*(volatile uint32_t *)0x3FF44004)
#define GPIO_OUT_W1TS       (*(volatile uint32_t *)0x3FF44008)
#define GPIO_OUT_W1TC       (*(volatile uint32_t *)0x3FF4400C)
#define GPIO_ENABLE_W1TS    (*(volatile uint32_t *)0x3FF44024)
#define GPIO_IN_REG         (*(volatile uint32_t *)0x3FF4403C)
#define GPIO_PIN21_REG      (*(volatile uint32_t *)0x3FF440DC) // GPIO 21 (SDA)
#define GPIO_PIN22_REG      (*(volatile uint32_t *)0x3FF440E0) // GPIO 22 (SCL)
#define GPIO_FUNC21_OUT     (*(volatile uint32_t *)0x3FF44584)
#define GPIO_FUNC22_OUT     (*(volatile uint32_t *)0x3FF44588)
#define IO_MUX_GPIO21       (*(volatile uint32_t *)0x3FF4907C)
#define IO_MUX_GPIO22       (*(volatile uint32_t *)0x3FF49080)

// 3. UART0 Registers & Interrupt Matrix (0x3FF40000)
#define UART0_FIFO          (*(volatile uint32_t *)0x3FF40000)
#define UART0_INT_RAW       (*(volatile uint32_t *)0x3FF40004)
#define UART0_INT_ST        (*(volatile uint32_t *)0x3FF40008)
#define UART0_INT_ENA       (*(volatile uint32_t *)0x3FF4000C)
#define UART0_INT_CLR       (*(volatile uint32_t *)0x3FF40010)
#define UART0_STATUS        (*(volatile uint32_t *)0x3FF4001C)
#define UART0_CONF1         (*(volatile uint32_t *)0x3FF40024)
#define UART0_INTR_MAP      (*(volatile uint32_t *)0x3FF0018C)

// 4. Stopwatch + Alarm Registers (Timer 0)
#define STOPWATCH_CTRL      (*(volatile uint32_t *)0x3FF5F000)
#define STOPWATCH_ALARM_LO  (*(volatile uint32_t *)0x3FF5F010)
#define STOPWATCH_ALARM_HI  (*(volatile uint32_t *)0x3FF5F014)
#define STOPWATCH_LOAD_LO   (*(volatile uint32_t *)0x3FF5F018)
#define STOPWATCH_LOAD_HI   (*(volatile uint32_t *)0x3FF5F01C)
#define STOPWATCH_LOAD_NOW  (*(volatile uint32_t *)0x3FF5F020)
#define TIMER_INT_ENABLE    (*(volatile uint32_t *)0x3FF5F098)
#define TIMER_INT_CLEAR     (*(volatile uint32_t *)0x3FF5F0A4)
#define TIMER0_DOORBELL_MAP (*(volatile uint32_t *)0x3FF0013C)

// 5. Powered RTC FAST RAM State (0x3FF81F80 - 0x3FF81FDF)
#define RTC_SCROLL_X        (*(volatile int32_t *)0x3FF81F80)
#define RTC_TICK_COUNT      (*(volatile uint32_t *)0x3FF81F84)
#define RTC_MSG_LEN         (*(volatile uint32_t *)0x3FF81F88)
#define RTC_EDIT_LEN        (*(volatile uint32_t *)0x3FF81F8C)
#define RTC_INVERTED        (*(volatile uint32_t *)0x3FF81F90)
#define RTC_MSG_BUF         ((volatile char *)0x3FF81FA0)
#define RTC_EDIT_BUF        ((volatile char *)0x3FF81FC0)

extern uint32_t _vector_table;

#define SDA_BIT (1 << 21)
#define SCL_BIT (1 << 22)

void uart_send_char(char c) {
    while (((UART0_STATUS >> 16) & 0xFF) >= 120);
    UART0_FIFO = c;
}

void uart_send_str(const char *s) {
    while (*s) uart_send_char(*s++);
}

void uart_print_prompt(void) {
    // Bold Cyan prompt + Bold White input color
    uart_send_str("\033[1;36mesp32@bare-metal\033[0m:\033[1;34m~\033[0m$ \033[1;37m");
}

void uart_print_banner(void) {
    // Clear screen + move cursor home (\033[2J\033[H)
    uart_send_str("\033[2J\033[H");
    uart_send_str("\033[1;36m+------------------------------------------------------+\r\n");
    uart_send_str("|  \033[1;37mXTENSA LX6 BARE-METAL FIRMWARE CONSOLE  \033[1;32m[ONLINE]\033[1;36m    |\r\n");
    uart_send_str("+------------------------------------------------------+\r\n");
    uart_send_str("|  \033[0;37mBuild : \033[1;33m-nostdlib -ffreestanding (Zero SDK/RTOS)\033[1;36m    |\r\n");
    uart_send_str("|  \033[0;37mStack : \033[1;35mRTC FAST RAM (0x3FF81F00)\033[1;36m                   |\r\n");
    uart_send_str("|  \033[0;37mIRQs  : \033[1;32mTimer0 (#19 @ 20Hz) + UART0 RX (#20)\033[1;36m        |\r\n");
    uart_send_str("+------------------------------------------------------+\r\n");
    uart_send_str("  \033[0;90mCommands: Type text + [ENTER] to stream to OLED\r\n");
    uart_send_str("            Press [!] to toggle OLED pixel inversion\033[0m\r\n\r\n");
    uart_print_prompt();
}

static inline void i2c_delay(void) {
    for (volatile int i = 0; i < 25; i++);
}

void i2c_init(void) {
    IO_MUX_GPIO21 = (2 << 12) | (2 << 10) | (1 << 9) | (1 << 8);
    IO_MUX_GPIO22 = (2 << 12) | (2 << 10) | (1 << 9) | (1 << 8);

    GPIO_FUNC21_OUT = 0x100;
    GPIO_FUNC22_OUT = 0x100;
    GPIO_PIN21_REG  = (1 << 2);
    GPIO_PIN22_REG  = (1 << 2);

    GPIO_OUT_W1TS    = SDA_BIT | SCL_BIT;
    GPIO_ENABLE_W1TS = SDA_BIT | SCL_BIT;
}

void i2c_start(void) {
    GPIO_OUT_W1TS = SDA_BIT | SCL_BIT;
    i2c_delay();
    GPIO_OUT_W1TC = SDA_BIT;
    i2c_delay();
    GPIO_OUT_W1TC = SCL_BIT;
    i2c_delay();
}

void i2c_stop(void) {
    GPIO_OUT_W1TC = SDA_BIT;
    i2c_delay();
    GPIO_OUT_W1TS = SCL_BIT;
    i2c_delay();
    GPIO_OUT_W1TS = SDA_BIT;
    i2c_delay();
}

int i2c_write_byte(uint8_t byte) {
    for (int i = 7; i >= 0; i--) {
        if (byte & (1 << i)) GPIO_OUT_W1TS = SDA_BIT;
        else                 GPIO_OUT_W1TC = SDA_BIT;
        i2c_delay();
        GPIO_OUT_W1TS = SCL_BIT;
        i2c_delay();
        GPIO_OUT_W1TC = SCL_BIT;
        i2c_delay();
    }
    GPIO_OUT_W1TS = SDA_BIT;
    i2c_delay();
    GPIO_OUT_W1TS = SCL_BIT;
    i2c_delay();
    int ack = ((GPIO_IN_REG & SDA_BIT) == 0);
    GPIO_OUT_W1TC = SCL_BIT;
    i2c_delay();
    return ack;
}

void oled_send_cmd(uint8_t cmd) {
    i2c_start();
    i2c_write_byte((0x3C << 1) | 0);
    i2c_write_byte(0x00);
    i2c_write_byte(cmd);
    i2c_stop();
}

void oled_set_cursor(uint8_t page, uint8_t col) {
    oled_send_cmd(0xB0 | page);
    oled_send_cmd(0x00 | (col & 0x0F));
    oled_send_cmd(0x10 | ((col >> 4) & 0x0F));
}

void oled_clear(void) {
    for (uint8_t page = 0; page < 8; page++) {
        oled_set_cursor(page, 0);
        i2c_start();
        i2c_write_byte((0x3C << 1) | 0);
        i2c_write_byte(0x40);
        for (int col = 0; col < 132; col++) i2c_write_byte(0x00);
        i2c_stop();
    }
}

static inline uint8_t stretch_nibble(uint8_t nibble) {
    uint8_t out = 0;
    if (nibble & 1) out |= 0x03;
    if (nibble & 2) out |= 0x0C;
    if (nibble & 4) out |= 0x30;
    if (nibble & 8) out |= 0xC0;
    return out;
}

uint8_t get_char_col(char ch, int c) {
    if (c < 0 || c > 4) return 0x00;
    switch (ch) {
        case 'A': return (c==0||c==4)?0x7E:0x09;
        case 'B': return (c==0)?0x7F:(c==4)?0x36:0x49;
        case 'C': return (c==0)?0x3E:0x41;
        case 'D': return (c==0)?0x7F:(c==4)?0x3E:0x41;
        case 'E': return (c==0)?0x7F:(c==4)?0x41:0x49;
        case 'F': return (c==0)?0x7F:(c==4)?0x01:0x09;
        case 'G': return (c==0)?0x3E:(c==1)?0x41:(c==2)?0x49:(c==3)?0x49:0x3A;
        case 'H': return (c==0||c==4)?0x7F:0x08;
        case 'I': return (c==2)?0x7F:0x41;
        case 'J': return (c==0)?0x20:(c==1)?0x40:(c==2)?0x41:(c==3)?0x3F:0x01;
        case 'K': return (c==0)?0x7F:(c==1)?0x08:(c==2)?0x14:(c==3)?0x22:0x41;
        case 'L': return (c==0)?0x7F:0x40;
        case 'M': return (c==0||c==4)?0x7F:(c==1||c==3)?0x02:0x0C;
        case 'N': return (c==0||c==4)?0x7F:(c==1)?0x04:(c==2)?0x08:0x10;
        case 'O': return (c==0||c==4)?0x3E:0x41;
        case 'P': return (c==0)?0x7F:(c==4)?0x06:0x09;
        case 'Q': return (c==0)?0x3E:(c==1||c==2)?0x41:(c==3)?0x21:0x5E;
        case 'R': return (c==0)?0x7F:(c==1||c==2)?0x09:(c==3)?0x19:0x66;
        case 'S': return (c==0)?0x26:(c==4)?0x32:0x49;
        case 'T': return (c==2)?0x7F:0x01;
        case 'U': return (c==0||c==4)?0x3F:0x40;
        case 'V': return (c==0||c==4)?0x1F:(c==1||c==3)?0x20:0x40;
        case 'W': return (c==0||c==4)?0x3F:(c==1||c==3)?0x40:0x38;
        case 'X': return (c==0||c==4)?0x63:(c==1||c==3)?0x14:0x08;
        case 'Y': return (c==0||c==4)?0x07:(c==1||c==3)?0x08:0x70;
        case 'Z': return (c==0)?0x61:(c==1)?0x51:(c==2)?0x49:(c==3)?0x45:0x43;
        case '0': return (c==0||c==4)?0x3E:(c==1)?0x51:(c==2)?0x49:0x45;
        case '1': return (c==1)?0x42:(c==2)?0x7F:0x40;
        case '2': return (c==0)?0x42:(c==1)?0x61:(c==2)?0x51:(c==3)?0x49:0x46;
        case '3': return (c==0)?0x21:(c==1||c==3)?0x49:(c==2)?0x49:0x36;
        case '4': return (c==0)?0x18:(c==1)?0x14:(c==2)?0x12:(c==3)?0x7F:0x10;
        case '5': return (c==0)?0x27:(c==4)?0x31:0x45;
        case '6': return (c==0)?0x3C:(c==4)?0x30:0x49;
        case '7': return (c==0)?0x01:(c==2)?0x71:(c==3)?0x09:0x07;
        case '8': return (c==0||c==4)?0x36:0x49;
        case '9': return (c==0)?0x06:(c==4)?0x3E:0x49;
        case '-': return 0x08;
        case '.': return (c==2)?0x60:0x00;
        case ':': return (c==2)?0x36:0x00;
        case '!': return (c==2)?0x5F:0x00;
        default:  return 0x00;
    }
}

void oled_render_frame(int32_t start_x) {
    int32_t total_px = (int32_t)RTC_MSG_LEN * 12;

    oled_set_cursor(3, 0);
    i2c_start();
    i2c_write_byte((0x3C << 1) | 0);
    i2c_write_byte(0x40);
    for (int screen_x = 0; screen_x < 132; screen_x++) {
        int32_t rel = screen_x - start_x;
        uint8_t pixel_col = 0x00;
        if (rel >= 0 && rel < total_px) {
            int char_idx = rel / 12;
            int col_in_char = (rel % 12) / 2;
            uint8_t raw = get_char_col(RTC_MSG_BUF[char_idx], col_in_char);
            pixel_col = stretch_nibble(raw & 0x0F);
        }
        i2c_write_byte(pixel_col);
    }
    i2c_stop();

    oled_set_cursor(4, 0);
    i2c_start();
    i2c_write_byte((0x3C << 1) | 0);
    i2c_write_byte(0x40);
    for (int screen_x = 0; screen_x < 132; screen_x++) {
        int32_t rel = screen_x - start_x;
        uint8_t pixel_col = 0x00;
        if (rel >= 0 && rel < total_px) {
            int char_idx = rel / 12;
            int col_in_char = (rel % 12) / 2;
            uint8_t raw = get_char_col(RTC_MSG_BUF[char_idx], col_in_char);
            pixel_col = stretch_nibble(raw >> 4);
        }
        i2c_write_byte(pixel_col);
    }
    i2c_stop();
}

void oled_init(void) {
    oled_send_cmd(0xAE);
    oled_send_cmd(0xD5); oled_send_cmd(0x80);
    oled_send_cmd(0xA8); oled_send_cmd(0x3F);
    oled_send_cmd(0xD3); oled_send_cmd(0x00);
    oled_send_cmd(0x40);
    oled_send_cmd(0x8D); oled_send_cmd(0x14);
    oled_send_cmd(0xAD); oled_send_cmd(0x8B);
    oled_send_cmd(0xA1);
    oled_send_cmd(0xC8);
    oled_send_cmd(0xDA); oled_send_cmd(0x12);
    oled_send_cmd(0x81); oled_send_cmd(0xFF);
    oled_send_cmd(0xA4);
    oled_send_cmd(0xA6);

    oled_clear();
    for (volatile int i = 0; i < 100000; i++);
    oled_send_cmd(0xAF);
}

void handle_uart_rx(void) {
    while ((UART0_STATUS & 0xFF) > 0) {
        char ch = (char)(UART0_FIFO & 0xFF);

        // '!' toggles OLED inversion with styled status badge
        if (ch == '!') {
            RTC_INVERTED ^= 1;
            oled_send_cmd(RTC_INVERTED ? 0xA7 : 0xA6);
            if (RTC_INVERTED) {
                uart_send_str("\r\n  \033[1;35m[DISPLAY]\033[0m OLED Inverted: \033[1;33mON\033[0m\r\n");
            } else {
                uart_send_str("\r\n  \033[1;35m[DISPLAY]\033[0m OLED Inverted: \033[0;37mOFF\033[0m\r\n");
            }
            RTC_EDIT_LEN = 0;
            uart_print_prompt();
            continue;
        }

        // Enter commits typed text to the OLED marquee
        if (ch == '\r' || ch == '\n') {
            if (RTC_EDIT_LEN > 0) {
                for (uint32_t i = 0; i < RTC_EDIT_LEN; i++) {
                    RTC_MSG_BUF[i] = RTC_EDIT_BUF[i];
                }
                RTC_MSG_LEN = RTC_EDIT_LEN;
                RTC_EDIT_LEN = 0;
                RTC_SCROLL_X = 132;
                uart_send_str("\r\n  \033[1;32m[I2C TX OK]\033[0m Marquee updated!\r\n");
            } else {
                uart_send_str("\r\n");
            }
            uart_print_prompt();
            continue;
        }

        // Backspace
        if ((ch == 0x08 || ch == 0x7F) && RTC_EDIT_LEN > 0) {
            RTC_EDIT_LEN--;
            uart_send_str("\b \b");
            continue;
        }

        if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch >= ' ' && ch <= 'Z' && RTC_EDIT_LEN < 24) {
            RTC_EDIT_BUF[RTC_EDIT_LEN++] = ch;
            uart_send_char(ch);
        }
    }
    UART0_INT_CLR = 0xFFFFFFFF;
}

void my_doorbell_handler(void) {
    if (UART0_INT_ST != 0) {
        handle_uart_rx();
    }

    if (TIMER_INT_CLEAR = (1 << 0), 1) {
        int32_t total_px = (int32_t)RTC_MSG_LEN * 12;
        int32_t x = RTC_SCROLL_X - 2;
        if (x < -total_px) x = 132;
        RTC_SCROLL_X = x;
        oled_render_frame(x);

        uint32_t ticks = RTC_TICK_COUNT + 1;
        if (ticks >= 20) {
            ticks = 0;
            if (GPIO_OUT_STATE & (1 << 18)) GPIO_OUT_W1TC = (1 << 18);
            else                            GPIO_OUT_W1TS = (1 << 18);
        }
        RTC_TICK_COUNT = ticks;

        STOPWATCH_CTRL |= (1 << 10);
    }
}

void call_start_cpu0(void) {
    WATCHDOG_1 = 0;
    WATCHDOG_2_UNLOCK = 0x50D83AA1;
    WATCHDOG_2 = 0;

    GPIO_ENABLE_W1TS = (1 << 18);

    RTC_MSG_BUF[0]='B'; RTC_MSG_BUF[1]='A'; RTC_MSG_BUF[2]='R'; RTC_MSG_BUF[3]='E';
    RTC_MSG_BUF[4]=' '; RTC_MSG_BUF[5]='M'; RTC_MSG_BUF[6]='E'; RTC_MSG_BUF[7]='T';
    RTC_MSG_BUF[8]='A'; RTC_MSG_BUF[9]='L';
    RTC_MSG_LEN  = 10;
    RTC_EDIT_LEN = 0;
    RTC_SCROLL_X = 132;
    RTC_TICK_COUNT = 0;
    RTC_INVERTED = 0;

    i2c_init();
    oled_init();

    UART0_CONF1   = (UART0_CONF1 & ~0x7F) | 1;
    UART0_INT_CLR = 0xFFFFFFFF;
    UART0_INT_ENA = (1 << 0);
    UART0_INTR_MAP = 20;

    STOPWATCH_LOAD_LO = 0;
    STOPWATCH_LOAD_HI = 0;
    STOPWATCH_LOAD_NOW = 1;
    STOPWATCH_ALARM_LO = 50000;
    STOPWATCH_ALARM_HI = 0;
    TIMER_INT_ENABLE = (1 << 0);
    TIMER0_DOORBELL_MAP = 19;

    uint32_t vec_addr = (uint32_t)&_vector_table;
    uint32_t int_mask = (1 << 19) | (1 << 20);
    __asm__ volatile (
        "movi a1, 0x3FF81F00\n\t"
        "wsr %0, vecbase\n\t"
        "wsr %1, intenable\n\t"
        "rsync\n\t"
        "rsil a2, 0\n\t"
        : : "r"(vec_addr), "r"(int_mask) : "a2"
    );

    uart_print_banner();

    STOPWATCH_CTRL = (1 << 31) | (1 << 30) | (1 << 29) | (80 << 13) | (1 << 11) | (1 << 10);

    while (1) {
        __asm__ volatile ("waiti 0");
    }
}
