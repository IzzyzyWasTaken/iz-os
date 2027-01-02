#include <stdbool.h>
#include <stdint.h>
#include <arch/x86_64/io.h>
#include <arch/x86_64/serial.h>

#define COM1 0x3F8

bool serial_init(void) {
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x01);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x1E);

    outb(COM1 + 0, 0xAE);
    if (inb(COM1 + 0) != 0xAE) {
        return false;
    }

    outb(COM1 + 4, 0x0F);
    
    return true;
}

void serial_putc(char c) {
    while ((inb(COM1 + 5) & 0x20) == 0) {
    }

    outb(COM1 + 0, c);
}

void serial_write(const char *s) {
    // Loop through the string until we hit the null terminator '\0'
    for (int i = 0; s[i] != '\0'; i++) {
        // Terminals require '\r\n' for a proper newline
        if (s[i] == '\n') {
            serial_putc('\r');
        }
        serial_putc(s[i]);
    }
}
