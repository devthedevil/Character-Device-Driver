# Linux Character Device Driver

A minimal Linux kernel module that implements a character device (`/dev/chardev`).
It stores data written to it in a `PAGE_SIZE` (4 KB) kernel buffer and allows
that data to be read back — a clean demonstration of `copy_from_user` /
`copy_to_user`, dynamic major-number allocation, and the `file_operations` interface.

---

## Table of Contents
- [How It Works](#how-it-works)
- [Project Structure](#project-structure)
- [Prerequisites](#prerequisites)
- [Build](#build)
- [Load & Verify](#load--verify)
- [Quick Test](#quick-test)
- [Compile & Run the Test Program](#compile--run-the-test-program)
- [Unload](#unload)
- [Driver Internals](#driver-internals)
- [Kernel Log Messages](#kernel-log-messages)
- [Troubleshooting](#troubleshooting)
- [License](#license)

---

## How It Works

    Userspace app
         |
         | write("Hello")          read() → "Hello"
         ▼                                ▲
     /dev/chardev  ──────────────────────┘
         |
         ▼  (kernel boundary)
     device_write()          device_read()
     copy_from_user()        copy_to_user()
         |                        ▲
         ▼                        |
     static char buffer[PAGE_SIZE]   (4 096 bytes, in kernel memory)

1. **Write path** – `device_write` copies data from userspace into `buffer[]`
   at `*ppos`. Writes beyond `PAGE_SIZE` return `ENOSPC`.
2. **Read path** – `device_read` copies `buffer[]` back to userspace.
   Returns `0` (EOF) when `*ppos` reaches `PAGE_SIZE`.
3. `lseek` resets the file position for repeated use.

---

## Project Structure

    Character-Device-Driver/
    ├── chardev.c        # Kernel module source
    ├── test_chardev.c   # Userspace test program
    ├── Makefile         # Kernel build rules
    ├── .gitignore       # Build artifact exclusions
    └── README.md        # This file

---

## Prerequisites

| Requirement         | Notes                            |
|---------------------|----------------------------------|
| Linux kernel headers| Must match your running kernel   |
| GCC & GNU Make      | Standard build tools             |
| Root / sudo access  | Required to load/unload modules  |

### Install kernel headers

**Debian / Ubuntu**
    sudo apt update
    sudo apt install linux-headers-$(uname -r) build-essential

**Fedora / RHEL / CentOS**
    sudo dnf install kernel-devel kernel-headers gcc make

**Arch Linux**
    sudo pacman -S linux-headers base-devel

---

## Build

    git clone https://github.com/devthedevil/Character-Device-Driver.git
    cd Character-Device-Driver
    make

Produces `chardev.ko`.

---

## Load & Verify

    sudo insmod chardev.ko
    lsmod | grep chardev
    dmesg | tail -5
    ls -l /dev/chardev

---

## Quick Test

    echo -n "Hello, kernel!" | sudo tee /dev/chardev
    sudo cat /dev/chardev      # Output: Hello, kernel!
    dmesg | tail -10

---

## Compile & Run the Test Program

    gcc -o test_chardev test_chardev.c
    sudo ./test_chardev

Expected output:
    Device /dev/chardev opened successfully.
    Wrote 21 bytes: "Hello from userspace!"
    Read  21 bytes: "Hello from userspace!"
    PASS: write/read round-trip verified.

---

## Unload

    sudo rmmod chardev
    lsmod | grep chardev   # no output
    dmesg | tail -3        # chardev: module unloaded

---

## Driver Internals

### Key data structures

| Symbol              | Description                                          |
|---------------------|------------------------------------------------------|
| `buffer[PAGE_SIZE]` | Static 4 KB kernel buffer                            |
| `fops`              | `file_operations` linking VFS calls to driver funcs  |
| `major_number`      | Dynamically allocated by `register_chrdev(0, ...)`   |
| `char_class`        | Allows `udev` to auto-create `/dev/chardev`          |

### File operations

| VFS call  | Driver function | What it does                              |
|-----------|-----------------|-------------------------------------------|
| `open(2)` | `device_open`   | Logs open; returns 0                      |
| `write(2)`| `device_write`  | `copy_from_user` → `buffer[*ppos]`        |
| `read(2)` | `device_read`   | `copy_to_user` ← `buffer[*ppos]`          |

### Boundary conditions

| Condition                        | Behaviour                              |
|----------------------------------|----------------------------------------|
| Write past `PAGE_SIZE`           | Returns `-ENOSPC`                      |
| Read at/past `PAGE_SIZE`         | Returns `0` (EOF)                      |
| Partial write (buffer nearly full)| Truncates `lbuf` to remaining space   |
| `copy_from/to_user` partial      | Only transferred bytes counted         |

---

## Kernel Log Messages

| Event          | Log message                                    |
|----------------|------------------------------------------------|
| Module loaded  | `chardev: registered with major number <N>`    |
| Device created | `chardev: device created at /dev/chardev`      |
| Device opened  | `chardev: device opened`                       |
| Write done     | `chardev: received <N> bytes from userspace`   |
| Read done      | `chardev: sent <N> bytes to userspace`         |
| Module unloaded| `chardev: module unloaded`                     |

Monitor live: `sudo dmesg -w`

---

## Troubleshooting

**Invalid module format** — kernel headers don't match running kernel.
Run `uname -r` and reinstall matching headers.

**Permission denied** — prefix with `sudo` or:
    sudo chmod a+rw /dev/chardev   # temporary, testing only

**No such file or directory** — module not loaded. Run `sudo insmod chardev.ko`.

**Garbage data on read** — buffer not zeroed between loads.
Reload: `sudo rmmod chardev && sudo insmod chardev.ko`.

---

## License

GNU General Public License v2.0 — same as the Linux kernel.
