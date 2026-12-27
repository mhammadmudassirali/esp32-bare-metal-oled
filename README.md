# Bare-Metal ESP32 (Xtensa LX6) Interactive OLED Console

Zero-SDK, zero-RTOS bare-metal firmware for the **ESP32-D0WD-V3** written directly from the Xtensa LX6 ISA and ESP32 Technical Reference Manual (`-nostdlib -ffreestanding`).

## Highlights
- **Custom Memory Map (`link.ld`):** Maps code and vector entries directly into IRAM (`0x40080000`) and places the interrupt stack and shared buffers in powered RTC FAST RAM (`0x3FF81F00`).
- **Custom Vector Table (`vectors.S`):** Hand-written Level-2 hardware exception handler saving full register state (`a0`–`a15`, `sar`) and returning via `rfi 2` while the CPU sleeps in `waiti 0`.
- **Dual Hardware Interrupts:**
  - **Timer 0 (`#19`):** Fires every `50 ms` (`20 Hz`) to render smooth marquee frames and maintain a `1 Hz` heartbeat on `GPIO 18`.
  - **UART0 RX FIFO (`#20`):** Captures live terminal keystrokes without polling and updates the OLED banner on `Enter` (or toggles display inversion on `!`).
- **Register-Level I2C & OLED Driver:** Open-drain GPIO control on `GPIO 21` (SDA) and `GPIO 22` (SCL), `GDDRAM` page/column addressing, and a 2× scaled 5×7 font renderer stored in code instructions.

## Hardware Wiring
| ESP32 Pin | Peripheral | Function |
| :--- | :--- | :--- |
| `GPIO 21` | OLED SDA | Open-drain I2C Data |
| `GPIO 22` | OLED SCL | Open-drain I2C Clock |
| `GPIO 18` | Status LED | 1 Hz Timer Heartbeat |
| `3V3 / GND` | OLED Power | 3.3V Supply |

## Build & Flash
```bash
make        # Compile app.elf and generate app.bin
make flash  # Flash binary to 0x1000 via esptool
make run    # Flash and open ANSI serial console (115200 baud)
