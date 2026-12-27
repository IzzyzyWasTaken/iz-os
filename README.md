# IZ-OS

IZ-OS is a hobby x86-64 operating system written from the ground up in C and
x86-64 assembly, with Rust planned for selected kernel components. It boots
through the [Limine](https://github.com/limine-bootloader/limine) bootloader
and is developed and tested in QEMU.

## Status

IZ-OS is at its very first milestone. The kernel is still the code from the
Limine C template:

- [x] Boots on BIOS and UEFI from a hybrid ISO, under QEMU
- [x] Kernel linked in the higher half at `0xffffffff80000000`, entered in
      64-bit long mode
- [x] Gets a framebuffer from Limine and draws a test pattern
- [ ] Serial (COM1) logging
- [ ] GDT, IDT, CPU exception handlers
- [ ] Physical and virtual memory management, kernel heap
- [ ] Timer and keyboard interrupts
- [ ] Processes, threads, scheduling, system calls, user mode
- [ ] Filesystem, shell, user applications
- [ ] Graphical desktop and window manager

Items are checked only once they work in QEMU.

| Limine boot menu | Kernel running |
|---|---|
| ![Limine boot menu showing the IZ-OS entry](docs/images/boot-menu.png) | ![Framebuffer test pattern drawn by the kernel](docs/images/first-boot.png) |

## Building

You need a Unix-like system (IZ-OS is developed on Ubuntu 24.04 under WSL2)
with GNU make, git, curl, a host C compiler, Clang and LLD, NASM, xorriso and
QEMU:

```sh
sudo apt install build-essential git curl clang lld nasm xorriso qemu-system-x86 gdb
```

Then:

```sh
make TOOLCHAIN=llvm            # build kernel/bin-x86_64/kernel and iz-os-x86_64.iso
make run TOOLCHAIN=llvm        # boot the ISO in QEMU with UEFI firmware (OVMF)
make run-bios TOOLCHAIN=llvm   # boot the ISO in QEMU with legacy BIOS (SeaBIOS)
make clean                     # remove build output
make distclean                 # also remove downloaded Limine, OVMF and kernel deps
```

The first build downloads the Limine binaries, the OVMF firmware and the
kernel's header and toolchain-helper dependencies (see `kernel/get-deps`),
each pinned to a release or commit.

## Repository layout

| Path | Purpose |
|---|---|
| `GNUmakefile` | Fetches Limine and OVMF, builds the ISO/HDD image, runs QEMU |
| `limine.conf` | Boot menu configuration |
| `kernel/GNUmakefile` | Compiles and links the kernel |
| `kernel/linker-scripts/` | Kernel memory layout, per architecture |
| `kernel/src/` | Kernel source |

## Origin and license

IZ-OS started from the
[Limine C Template](https://github.com/limine-bootloader/limine-c-template)
at commit `19a7eb4`, by Mintsuki and contributors, which is under the 0BSD
license (`LICENSES/0BSD-limine-c-template.txt`). The first commit in this
repository is that template, unchanged; everything after it is IZ-OS's own
work.

IZ-OS is licensed under the Apache License 2.0; see `LICENSE` and `NOTICE`.
