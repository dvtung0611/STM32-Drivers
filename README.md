# STM32 Drivers

<p align="center">
  <b>Bare-Metal Peripheral & Device Drivers for STM32F407 (ARM Cortex-M4)</b>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/License-MIT-green" alt="License" />
  <img src="https://img.shields.io/badge/Language-C11-blue" alt="Language" />
  <img src="https://img.shields.io/badge/MCU-STM32F407VG-orange" alt="MCU" />
  <img src="https://img.shields.io/badge/Core-ARM_Cortex--M4-red" alt="Core" />
</p>

A modular bare-metal firmware project for **STM32F407VG-DISC1** written from scratch at the register level—**no STM32 HAL/LL** and **no CMSIS headers**. Includes custom startup code, linker script, Makefile build system, SWO `printf()` trace, peripheral drivers, and external I2C device drivers.

> [!NOTE]
> Built for learning and hardware experimentation (**not** intended for commercial production).  
> Feedback & bug reports: **[dvtung0611@gmail.com](mailto:dvtung0611@gmail.com)** — **Author:** Van Tung Dinh

---

## ✨ Implemented Modules

Full API docs, parameter rules, and **RM0090 / Datasheet** references are documented via Doxygen comments inside each `.h` header.

| Layer | Module | Header | Highlights |
| :--- | :--- | :--- | :--- |
| **Core** | Startup & Linker | `core/stm32f407/` | `1 MB` Flash / `128 KB` SRAM linker script, vector table, `Reset_Handler` |
| **CPU** | NVIC | `nvic-driver.h` | IRQ enable/disable (`ISER`/`ICER` + memory barriers), 4-bit priority config |
| **MCU** | Register Map | `stm32f407xx.h` | Memory map, peripheral register structs, IRQ numbers, bitwise macros |
| **MCU** | RCC | `rcc-driver.h` | AHB/APB clock control, peripheral reset, dynamic `SYSCLK`/`HCLK`/`PCLK` queries |
| **MCU** | GPIO | `gpio-driver.h` | Pin mode, speed, pull resistors, `AF0..AF15`, atomic `BSRR` I/O, `LCKR` pin lock |
| **MCU** | EXTI | `exti-driver.h` | Interrupt & Event modes, rising/falling/both edges, `SYSCFG` port routing |
| **MCU** | SPI | `spi-driver.h` | Master/Slave, 8/16-bit frames, full/half-duplex & simplex, polling & interrupt (`IT`) |
| **MCU** | I2C | `i2c-driver.h` | Master/Slave, `100 kHz` & `200/400 kHz`, repeated START, polling & interrupt (`IT`) |
| **MCU** | USART / UART | `usart-driver.h` | `USART1..6` & `UART4..5`, `8x`/`16x` oversampling, CTS/RTS, polling & interrupt (`IT`) |
| **BSP** | DS1307 RTC | `ds1307.h` | I2C Real-Time Clock (`12h AM/PM` & `24h`), BCD conversion, Clock Halt check |
| **BSP** | HD44780 LCD | `lcd.h` | `16x2` LCD over `PCF8574` I2C expander (4-bit mode, cursor, string & 2-digit print) |
| **Debug** | ITM / Libc | `itm.h`, `tiny-string.h` | `printf()` retargeted over SWO (`ITM Port 0`), freestanding `memset` & `memcpy` |

---

## 📁 Project Structure

```text
STM32-Drivers/
├── app/src/main.c                  # Active firmware entry point compiled by Makefile
├── boards/stm32f407vg-disc1/       # Board config (board.mk, board.json, openocd.cfg)
├── bsp/                            # External device drivers: DS1307 RTC & HD44780 I2C LCD
├── core/                           # Startup code, linker script & _write() SWO syscall
├── drivers/stm32f407/              # Bare-metal CPU (NVIC) & MCU (RCC, GPIO, EXTI, SPI, I2C, USART) drivers
├── libc/                           # Freestanding memory helpers (memset, memcpy)
├── platform/debug/                 # ARM Cortex-M4 ITM SWO character output
├── tests/                          # Standalone hardware examples per peripheral
├── tools/generate_launch.py        # Auto-generates .vscode/launch.json & tasks.json
├── docs/ & svd/                    # Datasheets, reference manuals & STM32F407 SVD file
└── Makefile
```

---

## 🛠️ Prerequisites & Tool Installation

* **Hardware:** `STM32F407VG-DISC1` board (integrated ST-LINK/V2, Mini-USB cable)

### 1. Install CLI Toolchain

#### Windows
1. **GNU Arm Embedded Toolchain (`arm-none-eabi`)**: Download from [Arm GNU Toolchain Downloads](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) → choose **`AArch32 bare-metal target (arm-none-eabi)`** Windows `.exe` (tick *"Add path to environment variable"* during setup).
2. **GNU Make**: Download *"Complete package, except sources"* `.exe` from [GnuWin32 Make](https://gnuwin32.sourceforge.net/packages/make.htm) (or run `winget install GnuWin32.Make`) and add `C:\Program Files (x86)\GnuWin32\bin` to `PATH`.
3. **OpenOCD**: Download the Windows `.zip` from [xPack OpenOCD Releases](https://github.com/xpack-dev-tools/openocd-xpack/releases), extract it, and add its `bin\` folder to `PATH`.
4. **ST-LINK USB Driver**: Install [STSW-LINK009](https://www.st.com/en/development-tools/stsw-link009.html) so OpenOCD recognizes the onboard ST-LINK.
5. **Python 3**: Install from [python.org](https://www.python.org/downloads/) (tick *"Add python.exe to PATH"*).

#### Linux (Ubuntu / Debian)
```bash
sudo apt update
sudo apt install -y gcc-arm-none-eabi binutils-arm-none-eabi gdb-multiarch make openocd python3
```

#### macOS (`Homebrew`)
```bash
brew install --cask gcc-arm-embedded
brew install make openocd python3
```

**Verify tools in a new terminal:**
```bash
arm-none-eabi-gcc --version
make --version
openocd --version
python --version
```

### 2. VSCode Extensions *(Optional, for `F5` GUI Debugging)*
Install **[VSCode](https://code.visualstudio.com/download)** with:
* **Cortex-Debug** (`marus25.cortex-debug`)
* **C/C++** (`ms-vscode.cpptools`)

---

## 🚀 Quick Start

### 1. Clone the Repository
```bash
git clone https://github.com/dvtung0611/STM32-Drivers.git
cd STM32-Drivers
```

### 2. Configure Your Board (`boards/<board-name>/`)

Each board folder under `boards/` (default: `boards/stm32f407vg-disc1/`) uses **3 config files**:

* **`board.mk`** *(read by `Makefile`)* — compiler & flash paths:
  ```makefile
  MCU_FAMILY    = stm32f407                                  # Maps to drivers/<MCU_FAMILY>/ & core/<MCU_FAMILY>/
  MCU_DEVICE    = STM32F407VG
  MCU           = stm32f407vg
  CPU           = cortex-m4
  OPENOCD_FILE  = boards/$(BOARD)/openocd.cfg
  LINKER_SCRIPT = core/$(MCU_FAMILY)/linker/$(MCU).ld
  STARTUP_FILE  = core/$(MCU_FAMILY)/startup/startup-$(MCU).c
  CPU_FLAGS     = -mcpu=$(CPU)                               # Passed to CFLAGS & LDFLAGS
  ```
* **`board.json`** *(read by `tools/generate_launch.py` to generate `.vscode/`)* — debugger & SWO settings:
  ```json
  {
      "name": "STM32F407VG-DISC1",
      "board": "stm32f407vg-disc1",
      "mcu_device": "STM32F407VG",
      "svd": "stm32f407.svd",
      "serial": "YOUR_STLINK_SERIAL_HERE",
      "openocd_cfg": "openocd.cfg",
      "cpu_frequency": 16000000,
      "swo_frequency": 2000000
  }
  ```
  > **Important:** Every ST-LINK probe has a unique `"serial"`. Replace `"serial"` with yours before debugging in VSCode:
  > * **Windows (PowerShell):** `Get-PnpDevice -PresentOnly | Where-Object { $_.InstanceId -match '^USB\\VID_0483' } | Select-Object FriendlyName, InstanceId` *(the string after the last `\` is your serial)* — or check in **STM32CubeProgrammer**.
  > * **Linux / macOS:** `lsusb -v -d 0483: | grep iSerial`
  > * **Different board/MCU:** Create `boards/<your-board>/{board.mk, board.json, openocd.cfg}` (plus matching `core/<mcu_family>/`, `drivers/<mcu_family>/`, and `svd/<mcu>.svd`), then pass `BOARD=<your-board>`.

* **`openocd.cfg`** *(read by OpenOCD)* — debug probe & target chip:
  ```tcl
  source [find interface/stlink.cfg]
  source [find target/stm32f4x.cfg]
  ```

### 3A. Build & Flash via Terminal (CLI)
```bash
make BOARD=stm32f407vg-disc1              # Build -> build/stm32f407vg-disc1/firmware.elf
make flash-code BOARD=stm32f407vg-disc1   # Flash & reset via OpenOCD
make BOARD=stm32f407vg-disc1 OPT=-O2      # Build with optimization
make elf-sections                         # Inspect ELF section sizes
make clean                                # Clean build output
```

### 3B. Build, Flash & Debug in VSCode (`F5`)
```bash
python tools/generate_launch.py           # Generate .vscode/launch.json & tasks.json from board.json
```
Then press **`F5`** in VSCode to build, flash, inspect registers (SVD), and view `printf()` logs in the **ITM Console**.

---

## 🧪 Running Hardware Examples

`Makefile` compiles `app/src/main.c` by default. Ready-to-run verification examples live in `tests/`:

* `tests/gpio/` — Onboard LED toggle, user button polling, external LED/button
* `tests/exti-and-nvic/` — External button interrupt with NVIC priority config
* `tests/spi/` — SPI2 Master polling (SSM) & interrupt TX/RX, full-duplex, command/ACK
* `tests/i2c/` — I2C1 Master/Slave polling & interrupt transfers
* `tests/usart/` — USART2 polling & interrupt TX/RX
* `tests/rtc-lcd/` — DS1307 RTC + `16x2` I2C LCD real-time clock via 1 Hz SysTick

To run any example, copy its contents into `app/src/main.c` and rebuild.

---

## 📦 Using the Drivers in Your Own Project (e.g., STM32CubeIDE)

1. Copy `drivers/stm32f407/` (and `bsp/` if using DS1307 / I2C LCD) into your project.
2. Add include paths:
   * `drivers/stm32f407/cpu/inc`
   * `drivers/stm32f407/mcu/inc`
   * `bsp/inc` *(optional)*
3. Include the needed header (e.g., `#include "i2c-driver.h"`) and follow its Doxygen comments.

---

## 📄 License

Licensed under the **MIT License** — see [LICENSE](LICENSE) for details.
