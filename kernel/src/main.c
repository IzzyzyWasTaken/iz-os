#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdnoreturn.h>
#include <limine.h>
#include <arch/x86_64/serial.h>
#include <lib/kprintf.h>

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

// Ask Limine for the physical memory map: which RAM is free and which is taken.
__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

// define the start and end markers for the Limine requests. These can
// also be moved anywhere, to any .c file, as seen fit as shown below.

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

static noreturn void hcf(void) {
    for (;;) {
#if defined(__x86_64__)
        asm volatile ("hlt" ::: "memory");
#elif defined(__aarch64__) || defined(__riscv)
        asm volatile ("wfi" ::: "memory");
#elif defined(__loongarch64)
        asm volatile ("idle 0" ::: "memory");
#endif
    }
}

static uint32_t fb_channel(uint8_t value, uint8_t mask_size, uint8_t mask_shift) {
    uint64_t max = ((uint64_t)1 << mask_size) - 1;
    return (uint32_t)((value * max / 255) << mask_shift);
}

static uint32_t fb_pixel(struct limine_framebuffer *fb, uint8_t red, uint8_t green, uint8_t blue) {
    return fb_channel(red, fb->red_mask_size, fb->red_mask_shift)
         | fb_channel(green, fb->green_mask_size, fb->green_mask_shift)
         | fb_channel(blue, fb->blue_mask_size, fb->blue_mask_shift);
}

static void fb_pattern(struct limine_framebuffer *fb) {
    volatile uint32_t *fb_ptr = fb->address;
    for (size_t y = 0; y < fb->height; y++) {
        for (size_t x = 0; x < fb->width; x++) {
            uint8_t blue = x * 255 / fb->width;
            uint8_t green = y * 255 / fb->height;
            fb_ptr[y * (fb->pitch / 4) + x] = fb_pixel(fb, 0, green, blue);
        }
    }
}

// Turn a memory map entry type number into readable text for the boot log.
static const char *memmap_type_name(uint64_t type) {
    switch (type) {
    case LIMINE_MEMMAP_USABLE:                 return "usable";
    case LIMINE_MEMMAP_RESERVED:               return "reserved";
    case LIMINE_MEMMAP_ACPI_RECLAIMABLE:       return "ACPI reclaimable";
    case LIMINE_MEMMAP_ACPI_NVS:               return "ACPI NVS";
    case LIMINE_MEMMAP_BAD_MEMORY:             return "bad memory";
    case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE: return "bootloader reclaimable";
    case LIMINE_MEMMAP_EXECUTABLE_AND_MODULES: return "kernel and modules";
    case LIMINE_MEMMAP_FRAMEBUFFER:            return "framebuffer";
    case LIMINE_MEMMAP_RESERVED_MAPPED:        return "reserved (mapped)";
    default:                                   return "unknown";
    }
}

// The following will be our kernel's entry point. If renaming kmain() to
// something else, make sure to change linker script accordingly.
void kmain(void) {
    serial_init();
    serial_write("IZ-OS: hello from the kernel!\n");

    if (LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision) == false) {
        serial_write("IZ-OS: error: Limine base revision not supported, halting\n");
        hcf();
    }

    if (framebuffer_request.response == NULL
     || framebuffer_request.response->framebuffer_count < 1) {
        serial_write("IZ-OS: error: no framebuffer from Limine, halting\n");
        hcf();
    }
    for (size_t i = 0; i < framebuffer_request.response->framebuffer_count; i++) {
        struct limine_framebuffer *framebuffer = framebuffer_request.response->framebuffers[i];
        if (framebuffer->memory_model != LIMINE_FRAMEBUFFER_RGB || framebuffer->bpp != 32) {
            serial_write("IZ-OS: error: unsupported framebuffer pixel format (expected 32-bit RGB)\n");
            hcf();
        }
        kprintf("IZ-OS: framebuffer %lu: %lux%lu, %u bpp, pitch %lu, at %p\n",
                i, framebuffer->width, framebuffer->height, framebuffer->bpp,
                framebuffer->pitch, framebuffer->address);
        fb_pattern(framebuffer);
    }

    struct limine_memmap_response *mm = memmap_request.response;
    if (mm == NULL) {
        serial_write("IZ-OS: error: no memory map from Limine, halting\n");
        hcf();
    }

    kprintf("IZ-OS: memory map (%lu entries):\n", mm->entry_count);

    uint64_t usable_bytes = 0;
    for (uint64_t i = 0; i < mm->entry_count; i++) {
        struct limine_memmap_entry *e = mm->entries[i];
        kprintf("  0x%lx - 0x%lx  %s\n", e->base, e->base + e->length, memmap_type_name(e->type));
        if (e->type == LIMINE_MEMMAP_USABLE) {
            usable_bytes += e->length;
        }
    }
    kprintf("IZ-OS: %lu MiB of usable memory\n", usable_bytes / (1024 * 1024));

    hcf();
}
