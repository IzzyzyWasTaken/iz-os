#ifndef IZOS_LIB_KPRINTF_H
#define IZOS_LIB_KPRINTF_H

// format(printf, 1, 2): argument 1 is a printf-style format string and the
// values to format start at argument 2. The compiler then checks every call
// and warns if a placeholder doesn't match the value passed for it.
__attribute__((format(printf, 1, 2)))
void kprintf(const char *fmt, ...);

#endif
