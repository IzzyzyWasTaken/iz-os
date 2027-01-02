#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <arch/x86_64/serial.h>
#include <lib/kprintf.h>

static void print_str(const char *s) {
    if (s == NULL) {
        s = "(null)";
    }
    serial_write(s);
}

// Print an unsigned number in the given base (10 or 16).
static void print_unsigned(uint64_t n, unsigned base) {
    const char *digits = "0123456789abcdef";
    char buf[20];   // the largest uint64_t has 20 decimal digits
    size_t i = 0;

    // Extract digits from right to left (least significant first)
    do {
        buf[i] = digits[n % base];
        i++;
        n = n / base;
    } while (n != 0);

    // Print the buffer in reverse so the number reads left to right
    while (i > 0) {
        i--;
        serial_putc(buf[i]);
    }
}

static void print_signed(int64_t n) {
    // Handle negative numbers safely without signed integer overflow
    if (n < 0) {
        serial_putc('-');
        print_unsigned((uint64_t)0 - (uint64_t)n, 10);
    } else {
        print_unsigned((uint64_t)n, 10);
    }
}

void kprintf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    for (; *fmt != '\0'; fmt++) {
        if (*fmt != '%') {
            // Ordinary character: send '\r' before '\n'
            if (*fmt == '\n') {
                serial_putc('\r');
            }
            serial_putc(*fmt);
            continue;
        }

        fmt++; 

        bool is_long = false;
        while (*fmt == 'l') {
            is_long = true;
            fmt++;
        }

        switch (*fmt) {
        case 'c':
            serial_putc((char)va_arg(args, int));  
            break;
        case 's':
            print_str(va_arg(args, const char *));
            break;
        case 'd':
            // Read signed 64-bit (long) or 32-bit (int)
            if (is_long) {
                print_signed(va_arg(args, long));
            } else {
                print_signed(va_arg(args, int));
            }
            break;
        case 'u':
            // Read unsigned 64-bit or 32-bit in base 10
            if (is_long) {
                print_unsigned(va_arg(args, unsigned long), 10);
            } else {
                print_unsigned(va_arg(args, unsigned int), 10);
            }
            break;
        case 'x':
            // Read unsigned 64-bit or 32-bit in base 16
            if (is_long) {
                print_unsigned(va_arg(args, unsigned long), 16);
            } else {
                print_unsigned(va_arg(args, unsigned int), 16);
            }
            break;
        case 'p':
            // Print "0x" prefix followed by the pointer address in hex
            serial_write("0x");
            print_unsigned((uint64_t)(uintptr_t)va_arg(args, void *), 16);
            break;
        case '%':
            serial_putc('%');
            break;
        case '\0':
            va_end(args);
            return;
        default:
            serial_putc('%');
            serial_putc(*fmt);
            break;
        }
    }

    va_end(args);
}
