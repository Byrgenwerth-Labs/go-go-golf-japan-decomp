/* kprintf.c (file name is ours), EE kernel SIO and DECI2 character output. */
#include "kernel.h"

#define LINE_SIZE 128

static int count = 0;
static char linebuf[LINE_SIZE];

/* Output one character to the EE SIO transmit FIFO after waiting for space. */
static int kputchar(int ch)
{
    while (readEEReg(SIO_ISR_PORT) & SIO_TX_FULL) {
    }
    SIO_TXFIFO = ch;
    return ch;
}

/* Buffer characters into linebuf and flush to DECI2 via kputs when full or on newline. */
static void deci2Putchar(int ch)
{
    if (count >= LINE_SIZE - 2) {
        count = 0;
        linebuf[LINE_SIZE - 1] = 0;
        kputs(linebuf);
    }
    if (ch == '\n') {
        linebuf[count++] = ch;
        linebuf[count] = 0;
        count = 0;
        kputs(linebuf);
    } else {
        linebuf[count] = ch;
        count++;
    }
}

#define EXP_BIAS 1023
#define FRACTION_BITS 52
#define DECIMAL_SCALE 1000000.0 /* guess */

typedef void (*OutputChar)(int);

#define PRINT_ARGS(last) \
    ({ __builtin_va_list _ap; __builtin_stdarg_start(_ap, last); (PrintArgs)_ap; })

extern int ftoi(long value);

static OutputChar _putchar = (OutputChar)kputchar;

/* Convert a 64-bit signed integer to double via manual IEEE-754 bit assembly. */
double itof(long value)
{
    long exponent = 0;
    u_long sign = 0;
    long magnitude;

    if (!value) {
        return 0;
    }
    magnitude = value;
    if (value < 0) {
        magnitude = -value;
        sign = 1UL << 63;
    }
    while (magnitude != 1) {
        magnitude >>= 1;
        exponent++;
    }
    magnitude = exponent + EXP_BIAS;
    if (exponent < 53) {
        value <<= 64 - exponent;
        value >>= 12;
    }
    return sign | (magnitude << FRACTION_BITS) | value;
}

/* Format a nonzero double in scientific notation using kprintf. */
static void printfloat(double value)
{
    int exp = 0;

    if (value < 0.0) {
        value = 0.0 - value;
        _putchar('-');
    }
    if (value < 0.1) {
        while (value < 0.1) {
            value *= 10.0;
            --exp;
        }
    } else if (value >= 1.0) {
        while (value >= 1.0) {
            value /= 10.0;
            ++exp;
        }
    }
    {
        int digits = ftoi(value * DECIMAL_SCALE);
        kprintf("0.%d", digits);
    }
    if (exp >= 0) {
        kprintf("e+%d", exp);
    } else {
        kprintf("e%d", exp);
    }
}

/* Format a printf-style string and arguments through the active _putchar callback. */
static void _printf(const char *fmt, PrintArgs args)
{
    char buf[32];
    char *p;
    char *pad;
    int mod;
    long val;
    u_long uval;

    while (*fmt) {
        pad = NULL;
        mod = 0;
        if (*fmt == '%') {
            for (;;) {
                fmt++;
                switch (*fmt) {
                case '0':
                    {
                        int d1 = fmt[1] - '0';
                        if (d1 >= 0 && d1 <= 9) {
                            int c2 = fmt[2];
                            int width;
                            char *q;

                            if (c2 >= '0' && c2 <= '9') {
                                width = d1 * 10 + (c2 - '0');
                                if (width > 31) {
                                    width = 31;
                                }
                                fmt += 2;
                            } else {
                                width = d1;
                                fmt++;
                            }
                            pad = &buf[31] - width;
                            q = pad;
                            while (width > 0) {
                                *q++ = '0';
                                width--;
                            }
                        }
                    }
                    continue;
                case 'l':
                    mod = 'l';
                    continue;
                case 'h':
                    mod = 'h';
                    continue;
                case 'o':
                    if (mod == 'l') {
                        uval = (++args)[-1].ul;
                    } else if (mod == 'h') {
                        uval = (++args)[-1].us;
                    } else {
                        uval = (++args)[-1].ui;
                    }
                    p = &buf[31];
                    *p = '\0';
                    if (uval == 0) {
                        *--p = '0';
                    } else {
                        while (uval != 0) {
                            *--p = (uval & 7) + '0';
                            uval >>= 3;
                        }
                    }
                    if (pad && pad < p) {
                        p = pad;
                    }
                    while (*p) {
                        _putchar(*p++);
                    }
                    break;
                case 'x':
                    if (mod == 'l') {
                        uval = (++args)[-1].ul;
                    } else if (mod == 'h') {
                        uval = (++args)[-1].us;
                    } else {
                        uval = (++args)[-1].ui;
                    }
                    p = &buf[31];
                    *p = '\0';
                    if (uval == 0) {
                        *--p = '0';
                    } else {
                        while (uval != 0) {
                            u_long digit = uval & 0xf;
                            u_long ch = digit + '0';
                            if (digit >= 10) {
                                ch = digit + 'a' - 10;
                            }
                            *--p = ch;
                            uval >>= 4;
                        }
                    }
                    if (pad && pad < p) {
                        p = pad;
                    }
                    while (*p) {
                        _putchar(*p++);
                    }
                    break;
                case 'd':
                    if (mod == 'l') {
                        val = (++args)[-1].l;
                    } else if (mod == 'h') {
                        val = (++args)[-1].s;
                    } else {
                        val = (++args)[-1].i;
                    }
                    p = &buf[31];
                    *p = '\0';
                    if (val == 0) {
                        *--p = '0';
                    } else {
                        if (val < 0) {
                            val = -val;
                            _putchar('-');
                        }
                        while (val != 0) {
                            *--p = (val % 10) + '0';
                            val /= 10;
                        }
                    }
                    if (pad && pad < p) {
                        p = pad;
                    }
                    while (*p) {
                        _putchar(*p++);
                    }
                    break;
                case 'u':
                    if (mod == 'l') {
                        uval = (++args)[-1].ul;
                    } else if (mod == 'h') {
                        uval = (++args)[-1].us;
                    } else {
                        uval = (++args)[-1].ui;
                    }
                    p = &buf[31];
                    *p = '\0';
                    if (uval == 0) {
                        *--p = '0';
                    } else {
                        while (uval != 0) {
                            *--p = (uval % 10) + '0';
                            uval /= 10;
                        }
                    }
                    if (pad && pad < p) {
                        p = pad;
                    }
                    while (*p) {
                        _putchar(*p++);
                    }
                    break;
                case 'f':
                    {
                        float f = (++args)[-1].f;
                        if (f == 0.0f) {
                            _putchar('0');
                        } else {
                            printfloat(f);
                        }
                    }
                    break;
                case 's':
                    p = (++args)[-1].p;
                    if (*p == '\0') {
                        _putchar('(');
                        _putchar('n');
                        _putchar('u');
                        _putchar('l');
                        _putchar('l');
                        _putchar(')');
                    } else {
                        while (*p) {
                            _putchar(*p++);
                        }
                    }
                    break;
                case 'c':
                    val = (++args)[-1].c;
                    _putchar(val);
                    break;
                }
                fmt++;
                break;
            }
        } else {
            _putchar(*fmt);
            fmt++;
        }
    }
}

/* Print formatted text using the current kernel character output handler. */
void kprintf(const char *format, ...)
{
    PrintArgs args = PRINT_ARGS(format);
    _printf(format, args);
}

/* Print formatted text over DECI2, temporarily overriding _putchar. */
void scePrintf(const char *format, ...)
{
    OutputChar saved = _putchar;
    PrintArgs args = PRINT_ARGS(format);
    _putchar = deci2Putchar;
    _printf(format, args);
    _putchar = saved;
}
