# What is this?

This project runs my [RISC-V emulator library](https://github.com/atoomnetmarc/RISC-V-emulator) on my [AT90S8535 8-bit AVR demo board](https://github.com/atoomnetmarc/AVR-demo-board?tab=readme-ov-file#at90s8535).

I developed and debugged the code on a [pin-compatible](https://github.com/atoomnetmarc/AVR-demo-board/blob/main/AVR%20overview.md) ATmega1284P using Microchip Studio and the ATMEL-ICE programmer-debugger. The demo board has a JTAG header (J2/EXP) for debugging.

# How fast is the emulated RV32I CPU?

It is really slow: expect at most 10 kHz. The speed depends mostly on how the firmware accesses the SPI flash, RAM, TFT and SD card. But hey, it works! And with 8 MiB of RAM, 8 MiB of ROM and a huge SD card, a CPU this slow could process unique code and data forever.

# Shopping list

You need my [AT90S8535 demo board](https://github.com/atoomnetmarc/AVR-demo-board/tree/main/at90s8535/Kicad) with a vintage AT90S8535 or a [more recent pin-compatible microcontroller](https://github.com/atoomnetmarc/AVR-demo-board/blob/main/AVR%20overview.md).

Connect these parts to the board:

| Connector | Part |
| :-- | :-- |
| PMOD J5 | APS6404L 8 MiB SPI RAM, on my [PMOD-SPI-Memory](https://github.com/atoomnetmarc/PMOD-SPI-Memory) or a compatible board |
| PMOD J9 | W25Q64 8 MiB SPI flash |
| PMOD J4 | 5 V USB UART, such as my [PMOD-USB-UART](https://github.com/atoomnetmarc/PMOD-USB-UART) |
| Extended SPI PMOD J10 | My [PMOD-extended-SPI-TFT](https://github.com/atoomnetmarc/PMOD-extended-SPI-TFT) with an ST7735S 128x160 TFT display and an SD card |

# How do I make RV32I programs?

Compile an RV32I program with GCC and these settings:

| Setting | Value  |
| ------- | ------ |
| mabi    | ilp32  |
| march   | rv32i  |
| mcmodel | medlow |

Memory layout:

| Name   | Address    | Length | Note                             |
| ------ | ---------- | ------ | -------------------------------- |
| AVR IO | 0x02000000 | 0xFF   | Direct access to host registers. |
| UART   | 0x10000000 |        |
| ROM    | 0x20000000 | 8MiB   |
| RAM    | 0x80000000 | 8MiB   |

# How do I make it work?

1. Compile this code with PlatformIO in Visual Studio Code. Choose the environment in `platformio.ini` that matches the type and speed of your microcontroller.
2. Program the firmware onto the microcontroller with an AVR programmer that supports ISP. See [AVRDUDE](https://github.com/avrdudes/avrdude) for supported programmers.
3. Reset the fuses to the factory default (see the datasheet). Then set these fuses if your microcontroller has them. Calculate the fuse bytes with https://www.engbedded.com/fusecalc/.
   - Disable `CKDIV8`.
   - Set `BODLEVEL` to 4.3V.
   - Set `CKSEL` to `Full Swing Crystal Oscillator`.
4. Format an SD card as FAT32.
5. Copy your compiled RV32I program to the root of the SD card and name it `firmware.bin`.
6. Insert the SD card and power on the demo board.

The board copies `firmware.bin` to the SPI flash. The emulator then runs it from the start of the flash, which is address 0x20000000 (ROM) for the RISC-V program.

I program the AT90S8535 with [AVRDUDESS](https://github.com/ZakKemble/AVRDUDESS) and my [Arduino-as-ISP-shield](https://github.com/atoomnetmarc/Arduino-as-ISP-shield). For the ATmega1284P I use Microchip Studio and an ATMEL-ICE.

# UART

The UART runs at 38400 baud, 8N1. The firmware and the emulated program share it for output.

# ACT mode

In this mode the emulator runs the RISC-V Architectural Certification Tests (ACT) in the simavr simulator. There are two environments in [platformio.ini](platformio.ini):

| Environment | Use |
| :-- | :-- |
| `ATmega1284P_ACT` | Run the tests as fast as possible |
| `ATmega1284P_ACT_DISASM` | Debug a failing test. Prints every instruction and extra messages on the UART, and is much slower. |

Both set `RVE_AVR_ACT=1` and enable the full set of RISC-V extensions (M, A, C, B, Zicsr and more).

simavr loads the test into RAM in host memory. The firmware reaches that RAM through the VPI peripheral, with `act_load()` and `act_store()` ([include/act.h](include/act.h)). The test reports its result by writing to the halt region (`RVMODEL_HALT_PASS` or `RVMODEL_HALT_FAIL`).

See [RISC-V-emulator-ACT](https://github.com/atoomnetmarc/RISC-V-emulator-ACT) for how to run the tests.

# Linux boot

The firmware can boot Linux in the simavr simulator. There are two environments in [platformio.ini](platformio.ini):

| Environment | Extensions |
| :-- | :-- |
| `ATmega1284P_linux-mmu` | M, A, Zicsr, Zifencei, Zicntr and Sv32 |
| `ATmega1284P_linux-mmu-max` | The same, plus C, Zba, Zbb, Zbkb, Zbkc, Zbkx, Zbs, Zcb, Zcmop, Zicond, Zihintntl, Zihintpause and Zimop |

Both allow misaligned loads and stores. They have the same extensions as `RV32I-linux-mmu` and `RV32I-linux-mmu-max` in the Native project. The other AVR environments stay small, because they do not contain Sv32 and the Linux devices.

## Start and stop

The firmware starts at `0x80000000`, with the hart ID in `a0` and the DTB address `0x82200000` in `a1`. A poweroff or reboot in the guest also stops simavr. There is no time limit unless you set one with `-T <seconds>`.

## Devices

`RVE_AVR_LINUX=1` selects 64 MiB of RAM in host memory and the devices from [RISC-V-emulator-Devices](../RISC-V-emulator-Devices): CLINT, 16550 UART, PLIC, SYSCON and virtio. The host provides disk I/O, console output, entropy and time. See [the VPI host calls](../RISC-V-emulator-SimAVR/docs/vpi-host-calls.md) for the interface.

## Timing

- `RVE_AVR_TIME_SCALE=1000` slows down the CLINT time, so that the guest kernel can keep up. Environments without this setting use the real host time.
- The devices are updated once per 64 instructions (`LINUX_TICK_INTERVAL`), after each device access and after a wake-up from WFI.
- When the guest waits in WFI, the AVR goes into idle sleep. A 10 ms Timer0 interrupt or received UART data wakes it.

## Snapshots

`simavr-host -S <prefix>` writes a snapshot when it receives `SIGUSR1`. `simavr-host -R <prefix>` continues from a snapshot written by Native or SimAVR. The firmware exchanges its CPU and device state with the host through the top 4 KiB of guest RAM, which is reserved for this.

# License

My code has the Apache License, Version 2.0.

Individual files can have a different license. For example: [Petit-FatFs library](lib/Petit-FatFs/).

[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](https://opensource.org/licenses/Apache-2.0)
