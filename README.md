# STM32 Drivers

<p align="center">
  <b>Bare-Metal Peripheral &amp; Device Drivers for STM32F407 (ARM Cortex-M4)</b>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/License-MIT-green" alt="License" />
  <img src="https://img.shields.io/badge/Language-GNU_C11-blue" alt="Language" />
  <img src="https://img.shields.io/badge/MCU-STM32F407VG-orange" alt="MCU" />
  <img src="https://img.shields.io/badge/Core-ARM_Cortex--M4-red" alt="Core" />
  <img src="https://img.shields.io/badge/Build-Makefile_%2B_OpenOCD-informational" alt="Build" />
</p>

<p align="center">
  <a href="#architecture">Architecture</a> •
  <a href="#implemented-modules">Modules</a> •
  <a href="#project-structure">Structure</a> •
  <a href="#hardware-pinout">Pinout</a> •
  <a href="#toolchain-setup">Toolchain</a> •
  <a href="#quick-start">Quick Start</a> •
  <a href="#hardware-examples">Examples</a> •
  <a href="#external-integration">Integration</a> •
  <a href="#troubleshooting">Troubleshooting</a>
</p>

A modular bare-metal firmware project for **STM32F407VG-DISC1** written from scratch at the register level—**no STM32 HAL/LL** and **no CMSIS headers**. Includes custom startup code and vector table, linker script, board-configurable `Makefile`, `printf()` trace over SWO (`ITM`), peripheral drivers (polling & interrupt state machines), and external I2C BSP device drivers.

> [!NOTE]
> Built for learning and hardware experimentation (**not** intended for commercial production).  
> Feedback & bug reports: **[dvtung0611@gmail.com](mailto:dvtung0611@gmail.com)** — **Author:** Van Tung Dinh

---

<a id="architecture"></a>
## 🏗️ Architecture

```mermaid
flowchart TD
    APP["Application & Hardware Tests (app/src/main.c, tests/*)"]
    BSP["External Device BSP (DS1307 I2C RTC, HD44780 16x2 LCD via PCF8574)"]
    DRV["Bare-Metal Drivers (CPU: NVIC | MCU: RCC, GPIO, EXTI, SPI, I2C, USART)"]
    PLT["Runtime & Debug (platform/debug/itm, core/src/syscalls.c, libc/tiny-string)"]
    CORE["Core Boot & Register Map (startup-stm32f407vg.c, stm32f407vg.ld, stm32f407xx.h)"]
    HW["STM32F407VG Hardware (ARM Cortex-M4 + AHB/APB Peripherals)"]

    APP --> BSP
    APP --> DRV
    APP --> PLT
    BSP --> DRV
    DRV --> CORE
    PLT --> CORE
    CORE --> HW
```

---

<a id="implemented-modules"></a>
## ✨ Implemented Modules

Full API signatures, parameter constraints, and **RM0090 / Cortex-M4 / Datasheet** section references are documented via Doxygen comments inside each `.h` header.

| Layer | Module | Header / Path | Highlights |
| :--- | :--- | :--- | :--- |
| **Core** | Startup & Linker | [`core/stm32f407/`](core/stm32f407/) | `1 MB` Flash / `128 KB` SRAM linker script, weak-aliased vector table, `Reset_Handler` (`.data` copy & `.bss` zero) |
| **CPU** | NVIC | [`nvic-driver.h`](drivers/stm32f407/cpu/inc/nvic-driver.h) | IRQ enable/disable (`ISER`/`ICER` with `DSB`/`ISB` memory barriers), 4-bit priority config (`0..15`) |
| **MCU** | Register Map | [`stm32f407xx.h`](drivers/stm32f407/mcu/inc/stm32f407xx.h) | Memory map, volatile peripheral register structs, IRQ numbers (`0..81`), bitwise helper macros |
| **MCU** | RCC | [`rcc-driver.h`](drivers/stm32f407/mcu/inc/rcc-driver.h) | `AHB1..3` / `APB1..2` clock gating (with errata read-back), peripheral reset, dynamic `SYSCLK`/`HCLK`/`PCLK` queries |
| **MCU** | GPIO | [`gpio-driver.h`](drivers/stm32f407/mcu/inc/gpio-driver.h) | Input/Output/AF/Analog modes, speed, pull-up/down, `AF0..AF15`, atomic `BSRR` pin I/O, `LCKR` hardware pin lock |
| **MCU** | EXTI | [`exti-driver.h`](drivers/stm32f407/mcu/inc/exti-driver.h) | Lines `0..22`, Interrupt (`IMR`) & Event (`EMR`) modes, rising/falling/both edges, `SYSCFG->EXTICR` port routing |
| **MCU** | SPI | [`spi-driver.h`](drivers/stm32f407/mcu/inc/spi-driver.h) | `SPI1..3`, Master/Slave, 8/16-bit frames, full/half-duplex & simplex, `SSM`/`SSI`/`SSOE`, polling & interrupt (`IT`) |
| **MCU** | I2C | [`i2c-driver.h`](drivers/stm32f407/mcu/inc/i2c-driver.h) | `I2C1..3`, Master/Slave, `100 kHz` & `200/400 kHz` (`CCR`/`TRISE`), 1/2/N-byte RX (`POS`), repeated START, polling & `EV`/`ER` `IT` |
| **MCU** | USART / UART | [`usart-driver.h`](drivers/stm32f407/mcu/inc/usart-driver.h) | `USART1..3,6` & `UART4..5`, 32-bit fractional `BRR` (`8x`/`16x`), 8/9-bit, parity, `CTS`/`RTS`, polling & coalesced `IT` |
| **BSP** | DS1307 RTC | [`ds1307.h`](bsp/inc/ds1307.h) | I2C Real-Time Clock (`0x68`), `12h AM/PM` & `24h` modes, packed BCD conversion, Clock Halt (`CH`) verification |
| **BSP** | HD44780 LCD | [`lcd.h`](bsp/inc/lcd.h) | `16x2` character LCD over `PCF8574` I2C expander (`0x27`), 4-bit nibble handshake, DDRAM cursor, string & 2-digit print |
| **Debug** | ITM & Libc | [`itm.h`](platform/debug/inc/itm.h), [`tiny-string.h`](libc/inc/tiny-string.h) | Non-blocking-safe `printf()` retargeted via `_write()` to `ITM Port 0` (SWO), freestanding `memset` & `memcpy` |

---

<a id="project-structure"></a>
## 📁 Project Structure

```text
STM32-Drivers/
├── app/src/main.c                  # Active firmware entry point compiled by Makefile (DS1307 + 16x2 LCD clock)
├── boards/stm32f407vg-disc1/       # Board config: board.mk, board.json, openocd.cfg
├── bsp/                            # External I2C device drivers: DS1307 RTC (ds1307.*) & HD44780 LCD (lcd.*)
├── core/
│   ├── src/syscalls.c              # Retargets newlib _write() -> ITM_SendChar() for SWO printf()
│   └── stm32f407/                  # Custom linker script (stm32f407vg.ld) & vector table / startup code
├── drivers/stm32f407/
│   ├── cpu/                        # ARM Cortex-M4 core drivers (NVIC)
│   └── mcu/                        # STM32F407 register map + RCC, GPIO, EXTI, SPI, I2C, USART drivers
├── libc/                           # Freestanding memory helpers (tiny-string.h/.c: memset, memcpy)
├── platform/debug/                 # ARM CoreSight ITM Stimulus Port 0 SWO trace output
├── tests/                          # 18 standalone hardware verification examples across 6 test suites
├── tools/generate_launch.py        # Auto-generates .vscode/launch.json & tasks.json from boards/*/board.json
├── docs/ & svd/                    # Reference manuals, schematics, datasheets & STM32F407 SVD register file
├── Makefile                        # Cross-platform GNU Arm build, flash & inspection rules
└── LICENSE                         # MIT License
```

---

<a id="hardware-pinout"></a>
## 🔌 Hardware Pinout & Wiring

Default pin assignments used by `app/src/main.c`, `bsp/`, and `tests/` on **STM32F407VG-DISC1**:

| Function / Suite | Peripheral | STM32F407 Pins | Mode / Notes |
| :--- | :--- | :--- | :--- |
| **Onboard I/O** | `GPIOA` / `GPIOD` | `PA0` (`B1` Button), `PD15` (`LD6` Blue LED) | `PA0`: Input (`NOPULL`, active-HIGH on DISC1) • `PD15`: Push-Pull Output |
| **BSP (`main.c`, `rtc-lcd`)** | `I2C1` | `PB8` (`SCL`), `PB7` (`SDA`) | `AF4` Open-Drain, `NOPULL`, `100 kHz` — **DS1307** (`0x68`) & **PCF8574 LCD** (`0x27`) with external pull-ups *(avoids `PB6` onboard `CS43L22` conflict)* |
| **External GPIO Test** | `GPIOA` / `GPIOB` | `PB12` (Button), `PA8` (LED) | `PB12`: Input (external pull-down, active-HIGH) • `PA8`: Push-Pull Output |
| **EXTI + NVIC Test** | `GPIOD` / `EXTI6` | `PD6` (Button), `PD7` (LED) | `PD6` routed via `SYSCFG` to `EXTI_LINE_6` (rising-edge IRQ `EXTI9_5`) |
| **SPI2 Master Tests** | `SPI2` | `PB12` (`NSS`), `PB13` (`SCK`), `PB14` (`MISO`), `PB15` (`MOSI`) | `AF5` Push-Pull (`SSM` or hardware `SSOE`); `PD6` used as Slave data-ready `EXTI6` in RX message test |
| **I2C1 Driver Tests** | `I2C1` | `PB6` (`SCL`), `PB7` (`SDA`) | `AF4` Open-Drain, `NOPULL` (requires external `4.7 kΩ` pull-ups to `3.3V`/`5V`), `100 kHz`, Slave addr `0x68` |
| **USART2 Tests** | `USART2` | `PA2` (`TX`), `PA3` (`RX`) | `AF7` Push-Pull with `PULLUP`, `115200 8N1` (connect USB-TTL adapter `RX`/`TX` + `GND`) |
| **SWO `printf()` Trace** | `ITM Port 0` | `PB3` (`JTDO/TRACESWO`) | Routed internally to onboard ST-LINK/V2 (`16 MHz` HSI CPU / `2 MHz` SWO) |

---

<a id="toolchain-setup"></a>
## 🛠️ Prerequisites & Toolchain Setup

* **Hardware:** `STM32F407VG-DISC1` Discovery board (onboard ST-LINK/V2, Mini-USB cable) + external modules/jumpers as needed per test.

### 1. Install CLI Toolchain

#### Windows
1. **GNU Arm Embedded Toolchain (`arm-none-eabi`)**: Download from [Arm GNU Toolchain Downloads](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) → select **`AArch32 bare-metal target (arm-none-eabi)`** Windows `.exe` (tick *"Add path to environment variable"*).
2. **GNU Make + POSIX Utilities (`mkdir`, `rm`)**:
   * Install Make via `winget install GnuWin32.Make` (or from [GnuWin32 Make](https://gnuwin32.sourceforge.net/packages/make.htm)) and add `C:\Program Files (x86)\GnuWin32\bin` to `PATH`.
   * Install **[Git for Windows](https://git-scm.com/download/win)** and run `make` inside **Git Bash** (or add `C:\Program Files\Git\usr\bin` to `PATH`) so POSIX `mkdir -p` and `rm -rf` used in `Makefile` work reliably.
3. **OpenOCD**: Download the Windows `.zip` from [xPack OpenOCD Releases](https://github.com/xpack-dev-tools/openocd-xpack/releases), extract it, and add its `bin\` folder to `PATH`.
4. **ST-LINK USB Driver**: Install [STSW-LINK009](https://www.st.com/en/development-tools/stsw-link009.html) so OpenOCD detects the onboard ST-LINK.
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
python --version   # or python3 --version on Linux/macOS
```

### 2. VSCode Extensions *(Optional, for `F5` GUI Debugging)*
Install **[VSCode](https://code.visualstudio.com/download)** with:
* **Cortex-Debug** (`marus25.cortex-debug`)
* **C/C++** (`ms-vscode.cpptools`)

---

<a id="quick-start"></a>
## 🚀 Quick Start

### 1. Clone the Repository
```bash
git clone https://github.com/dvtung0611/STM32-Drivers.git
cd STM32-Drivers
```

### 2. Configure Your Board (`boards/<board-name>/`)

Each board directory under `boards/` (default: [`boards/stm32f407vg-disc1/`](boards/stm32f407vg-disc1/)) contains **3 config files**:

* **`board.mk`** *(included by `Makefile`)* — target MCU, startup, linker & OpenOCD script:
  ```makefile
  MCU_FAMILY    = stm32f407                                  # Maps to drivers/<MCU_FAMILY>/ & core/<MCU_FAMILY>/
  MCU_DEVICE    = STM32F407VG
  MCU           = stm32f407vg
  CPU           = cortex-m4
  OPENOCD_FILE  = boards/$(BOARD)/openocd.cfg
  LINKER_SCRIPT = core/$(MCU_FAMILY)/linker/$(MCU).ld
  STARTUP_FILE  = core/$(MCU_FAMILY)/startup/startup-$(MCU).c
  CPU_FLAGS     = -mcpu=$(CPU)
  ```
* **`board.json`** *(read by `tools/generate_launch.py` to generate `.vscode/`)* — probe serial, SVD & SWO frequencies:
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
  > [!IMPORTANT]
  > Update `"serial"` in [`board.json`](boards/stm32f407vg-disc1/board.json) to match your ST-LINK probe before running `generate_launch.py`:
  > * **Windows (PowerShell):** `Get-PnpDevice -PresentOnly | Where-Object { $_.InstanceId -match '^USB\\VID_0483' } | Select-Object FriendlyName, InstanceId` *(copy the hex string after the final `\`)* — or check **STM32CubeProgrammer**.
  > * **Linux / macOS:** `lsusb -v -d 0483: | grep iSerial`
  > * **Adding another board/MCU:** Create `boards/<your-board>/{board.mk, board.json, openocd.cfg}` with matching `core/<mcu_family>/`, `drivers/<mcu_family>/`, and `svd/<mcu>.svd`, then build with `BOARD=<your-board>`.

* **`openocd.cfg`** *(read by OpenOCD)* — debug adapter & target config:
  ```tcl
  source [find interface/stlink.cfg]
  source [find target/stm32f4x.cfg]
  ```

### 3A. Build, Flash & Debug via CLI (`Makefile`)

```bash
make                                      # Build default board (stm32f407vg-disc1) with -O0
make BOARD=stm32f407vg-disc1 OPT=-O2      # Build with optimization (-O2 / -Os)
make flash-code BOARD=stm32f407vg-disc1   # Flash firmware.elf, verify & reset via OpenOCD
make elf-sections                         # Inspect ELF section sizes via objdump
make clean                                # Remove build/<BOARD>/* artifacts
```

| Target / Variable | Description |
| :--- | :--- |
| `make` / `make all` | Compile all sources and link `build/$(BOARD)/firmware.elf` + `firmware.map` (prints Flash/SRAM usage) |
| `make flash-code` | Program, verify, and reset the MCU via OpenOCD |
| `make openocd` | Start an OpenOCD GDB server (`:3333`) for manual CLI debugging |
| `make gdb` | Launch `arm-none-eabi-gdb` with `firmware.elf` *(run `target extended-remote :3333` inside GDB)* |
| `make elf-sections` | Display ELF memory section headers (`arm-none-eabi-objdump -h`) |
| `make print-obj` | Print resolved object file paths (`$(OBJ)`) |
| `make clean` | Delete generated artifacts under `build/$(BOARD)/` |
| `BOARD=<name>` | Select board folder under `boards/` *(default: `stm32f407vg-disc1`)* |
| `OPT=<flag>` | Compiler optimization level *(default: `-O0`; test timing/volatile safety with `-O2` or `-Os`)* |

### 3B. Build, Flash & SWO Debug in VSCode (`F5`)

```bash
python tools/generate_launch.py           # Generate .vscode/launch.json & .vscode/tasks.json
```
Press **`F5`** in VSCode to automatically clean, rebuild, flash via OpenOCD, halt at `main()`, inspect peripheral registers (`stm32f407.svd`), and stream `printf()` logs in the **ITM Console**.

---

<a id="hardware-examples"></a>
## 🧪 Hardware Verification Examples

By default, `Makefile` compiles [`app/src/main.c`](app/src/main.c) (real-time calendar & clock using **DS1307 RTC** + **16×2 I2C LCD** updated via a `1 Hz` Cortex-M4 SysTick interrupt; uncomment `DS1307_SetDate()` / `DS1307_SetTime()` once to program initial time into battery-backed RTC RAM).

To run any of the **18 standalone hardware tests** in [`tests/`](tests/), copy its contents into `app/src/main.c` and rebuild:

| Suite | File | Verification Scenario |
| :--- | :--- | :--- |
| **GPIO** | [`led-toggle.c`](tests/gpio/led-toggle.c) | Periodic polling toggle of onboard blue LED `LD6` (`PD15`) |
| **GPIO** | [`led-button.c`](tests/gpio/led-button.c) | Poll onboard user button `B1` (`PA0`) to toggle `LD6` (`PD15`) |
| **GPIO** | [`led-button-external.c`](tests/gpio/led-button-external.c) | Poll external button (`PB12`) to toggle external LED (`PA8`) |
| **EXTI & NVIC** | [`button-interrupt.c`](tests/exti-and-nvic/button-interrupt.c) | Rising-edge `EXTI6` interrupt on `PD6` with NVIC priority config toggling LED on `PD7` |
| **SPI** | [`spi2-master-transmit-ssm.c`](tests/spi/spi2-master-transmit-ssm.c) | Blocking `SPI2` Master TX (`8 MHz`) using Software Slave Management (`SSM`/`SSI`) |
| **SPI** | [`spi2-master-transmit-message.c`](tests/spi/spi2-master-transmit-message.c) | Button-triggered `SPI2` Master interrupt (`IT`) length-prefixed string TX with hardware `SSOE` |
| **SPI** | [`spi2-master-receive-message.c`](tests/spi/spi2-master-receive-message.c) | `SPI2` Master interrupt (`IT`) message RX triggered by Slave data-ready `EXTI6` (`PD6`) |
| **SPI** | [`spi2-master-full-duplex.c`](tests/spi/spi2-master-full-duplex.c) | Simultaneous full-duplex `SPI2` Master TX/RX via `SPI_TransmitReceiveIT()` |
| **SPI** | [`spi2-master-transmit-receive-cmd.c`](tests/spi/spi2-master-transmit-receive-cmd.c) | 5-command request/ACK protocol (`LED`, `ADC`, `ID`, `PRINT`) between `SPI2` Master and Arduino Slave |
| **I2C** | [`i2c1-master-transmit-testing.c`](tests/i2c/i2c1-master-transmit-testing.c) | Blocking `I2C1` Master multi-buffer TX chained with repeated START (`Sr`) |
| **I2C** | [`i2c1-master-receive-testing.c`](tests/i2c/i2c1-master-receive-testing.c) | Blocking `I2C1` Master command (`0x51` length / `0x52` payload) RX with repeated START |
| **I2C** | [`i2c1-master-transmitIT-testing.c`](tests/i2c/i2c1-master-transmitIT-testing.c) | Non-blocking (`EV`/`ER` IRQ) `I2C1` Master multi-buffer TX with repeated START |
| **I2C** | [`i2c1-master-receiveIT-testing.c`](tests/i2c/i2c1-master-receiveIT-testing.c) | Non-blocking (`EV`/`ER` IRQ) `I2C1` Master variable-length RX with callbacks |
| **I2C** | [`i2c1-slave-mode-testing.c`](tests/i2c/i2c1-slave-mode-testing.c) | Interrupt-driven `I2C1` 7-bit Slave (`0x68`) serving 1-byte length (`0x51`) & payload (`0x52`) |
| **I2C** | [`i2c1-slave-mode-testing2.c`](tests/i2c/i2c1-slave-mode-testing2.c) | Interrupt-driven `I2C1` Slave (`0x68`) streaming large (`>255`-byte) multi-chunk payloads |
| **USART** | [`usart2_tx_testing.c`](tests/usart/usart2_tx_testing.c) | Button-triggered blocking `USART2` TX (`115200 8N1` on `PA2`/`PA3`) |
| **USART** | [`usart2_tx_rx_testing.c`](tests/usart/usart2_tx_rx_testing.c) | Button-triggered interrupt (`IT`) `USART2` TX/RX echo verification with SWO logging |
| **RTC & LCD** | [`test-rtc.c`](tests/rtc-lcd/test-rtc.c) / [`test-rtc-lcd.c`](tests/rtc-lcd/test-rtc-lcd.c) | `1 Hz` SysTick `DS1307` date/time readout over SWO `printf()` and live `16x2` I2C LCD display |

---

<a id="external-integration"></a>
## 📦 Reusing Drivers in External Projects

1. **Copy required modules** into your bare-metal project:
   * `drivers/stm32f407/` *(note: all MCU peripheral drivers depend on `stm32f407xx.h` and `rcc-driver.c`/`.h`)*
   * `bsp/` *(optional — DS1307 RTC & HD44780 I2C LCD; requires `gpio-driver` and `i2c-driver`)*
   * `libc/` & `platform/debug/` + `core/src/syscalls.c` *(optional — freestanding `memset`/`memcpy` and SWO `printf()`)*
2. **Add include directories** to your compiler flags:
   * `drivers/stm32f407/cpu/inc`
   * `drivers/stm32f407/mcu/inc`
   * `bsp/inc`, `libc/inc`, `platform/debug/inc` *(if copied)*
3. **Avoid CMSIS header collisions:** Because [`stm32f407xx.h`](drivers/stm32f407/mcu/inc/stm32f407xx.h) defines all peripheral register structs and base macros from scratch, use these drivers in **Empty / Bare-Metal** projects (without vendor CMSIS `stm32f407xx.h` or STM32 HAL headers included in the same translation unit).

---

<a id="troubleshooting"></a>
## 🔧 Troubleshooting & Common Issues

* **OpenOCD fails to open ST-LINK (`hla_serial` / `LIBUSB_ERROR`)**:
  * Verify `"serial"` in [`boards/stm32f407vg-disc1/board.json`](boards/stm32f407vg-disc1/board.json) matches your board and re-run `python tools/generate_launch.py` (or remove `"openOCDLaunchCommands"` in `.vscode/launch.json` if only one ST-LINK is plugged in).
  * On Windows, ensure [STSW-LINK009](https://www.st.com/en/development-tools/stsw-link009.html) is installed; on Linux, install OpenOCD `udev` rules (`/etc/udev/rules.d/60-openocd.rules`) and reload `udevadm`.
* **`mkdir -p` or `rm -rf` fails on Windows (`make` error)**:
  * Windows `cmd.exe` built-in `mkdir` does not accept `-p`. Run `make` inside **Git Bash**, or place `C:\Program Files\Git\usr\bin` ahead of `System32` in `PATH`.
* **No `printf()` output in VSCode ITM Console**:
  * Ensure `"cpu_frequency"` in `board.json` matches your active `SYSCLK` (`16000000` Hz default HSI) and `PB3` (`JTDO/TRACESWO`) is not reconfigured by your code. (`ITM_SendChar()` safely drops bytes when SWO is disabled, so standalone runs without a debugger never hang.)
* **I2C bus hangs on `BUSY` or returns `AF` (NACK)**:
  * Verify `SCL`/`SDA` use `GPIO_PIN_OTYPE_OPENDRAIN` with external pull-up resistors (`4.7 kΩ`), check the slave 7-bit address (`0x68` for DS1307; `0x27` for `PCF8574` or `0x3F` for `PCF8574A`), and prefer `PB8`/`PB7` on `STM32F407VG-DISC1` to avoid `PB6` (`CS43L22` Audio DAC).
* **Linker notes (`warning: _close / _lseek / _read is not implemented`)**:
  * Normal informational notices from `arm-none-eabi-gcc` 12+ when linking `newlib-nano` with `-specs=nosys.specs`; `_write()` is implemented in [`core/src/syscalls.c`](core/src/syscalls.c) for `printf()`.

---

## 📄 License

Licensed under the **MIT License** — see [LICENSE](LICENSE) for details.
