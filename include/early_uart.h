#ifndef	_EARLY_UART_H_
#define	_EARLY_UART_H_

#define EARLY_UART_BASE  0x01C28000UL
#define EARLY_UART_DR    0x00
#define EARLY_UART_FR    0x18
#define EARLY_UART_FR_TXFF (1 << 5)

#include <stdint.h>
#include <stdbool.h>

/* return pointer to NUL-terminated string in buf (buf_len >= 2) */
static char *early_itoa(char *buf, int buf_len, int32_t val, int base, bool neg_sign)
{
    int i = 0;
    uint32_t u;
    if (buf_len <= 1) {
        if (buf_len == 1) buf[0] = '\0';
        return buf;
    }

    if (base < 2 || base > 16) base = 10;

    if (val < 0 && neg_sign) {
        u = (uint32_t)(-val);
    } else {
        u = (uint32_t)val;
    }

    /* handle zero */
    if (u == 0) {
        if (buf_len >= 2) {
            buf[0] = '0';
            buf[1] = '\0';
            return buf;
        } else {
            buf[0] = '\0';
            return buf;
        }
    }

    /* fill digits in reverse */
    while (u && i < buf_len - 1) {
        int d = u % base;
        buf[i++] = (d < 10) ? ('0' + d) : ('a' + (d - 10));
        u /= base;
    }

    if (val < 0 && neg_sign && i < buf_len - 1)
        buf[i++] = '-';

    /* ensure space for NUL */
    if (i >= buf_len) i = buf_len - 1;
    buf[i] = '\0';

    /* reverse the string in-place */
    for (int j = 0, k = i - 1; j < k; ++j, --k) {
        char t = buf[j];
        buf[j] = buf[k];
        buf[k] = t;
    }

    return buf;
}

static inline void mmio_write32(uintptr_t addr, uint32_t val)
{
    *(volatile uint32_t *)addr = val;
}
static inline uint32_t mmio_read32(uintptr_t addr)
{
    return *(volatile uint32_t *)addr;
}

static inline void early_uart_putc(char c)
{
    uintptr_t base = (uintptr_t)EARLY_UART_BASE;
    while (mmio_read32(base + EARLY_UART_FR) & EARLY_UART_FR_TXFF)
        /* spin */;
    mmio_write32(base + EARLY_UART_DR, (uint32_t)c);
}

inline static void early_uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n')
            early_uart_putc('\r');
        early_uart_putc(*s++);
    }
}

/* usage example */
inline static void early_print_int(int32_t v)
{
    char buf[12]; /* enough for -2147483648 + NUL */
    early_itoa(buf, sizeof(buf), v, 10, true);
    early_uart_puts(buf);
}

#endif /* _EARLY_UART_H_ */
