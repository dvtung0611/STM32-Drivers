# STM32 Drivers

<p align="center">
  <b>Modular Bare-Metal Firmware Framework for STM32 Microcontrollers</b>
</p>

![License](https://img.shields.io/badge/License-MIT-green)
![Language](https://img.shields.io/badge/Language-C11-blue)
![Platform](https://img.shields.io/badge/Platform-STM32F407-orange)
![Architecture](https://img.shields.io/badge/Architecture-ARM_Cortex--M4-red)

---

**STM32 Drivers** is a modular bare-metal firmware framework for STM32 microcontrollers built from scratch using direct register-level programming—with no vendor HAL/LL libraries and no CMSIS device headers.

The project focuses on mastering ARM Cortex-M architecture, STM32 peripheral internals, interrupt-driven driver state machines, bare-metal startup/linking, and reproducible Makefile-based toolchains.

> [!WARNING]
> This repository is built for **learning, experimentation, and deep understanding** of STM32 peripherals and ARM Cortex-M internals.
> It is **not intended for commercial production use**.
>
> If you find bugs or have feedback, please reach out at **[dvtung0611@gmail.com](mailto:dvtung0611@gmail.com)**.

**Author:** Van Tung Dinh

---

## 📑 Table of Contents

* [Supported Hardware](#supported-hardware)
* [Project Architecture](#project-architecture)
* [Repository Structure](#repository-structure)
* [What This Project Implements & Key Knowledge](#knowledge-and-features)
* [Tools & Prerequisites](#tools-and-prerequisites)
* [Getting Started (How to Use)](#getting-started)
* [Running the Test Examples](#running-tests)
* [Adding a New Board](#adding-a-board)
* [Why VSCode + Makefile Instead of STM32CubeIDE?](#why-vscode)
* [Drivers API Reference](#drivers)
* [Roadmap / Reserved Modules](#roadmap)
* [License](#license)

---

<a id="supported-hardware"></a>
## 🎯 Supported Hardware

| Board             | MCU         | CPU Core       | Flash | SRAM   | Debugger / Trace        |
| ----------------- | ----------- | -------------- | ----- | ------ | ----------------------- |
| STM32F407VG-DISC1 | STM32F407VG | ARM Cortex-M4  | 1 MB  | 128 KB | ST-LINK + SWD + SWO/ITM |

---

<a id="project-architecture"></a>
## 🏗️ Project Architecture

The framework is organized into decoupled layers so hardware register definitions, peripheral drivers, runtime support, board configurations, and application tests stay cleanly separated:

```mermaid
flowchart TD
    APP["Application & Test Suite<br/>(app/src/main.c, tests/gpio, exti-and-nvic, spi, i2c, usart, rtc-lcd)"]
    BSP["External Device BSP Drivers<br/>(bsp: DS1307 I2C RTC, HD44780 16x2 I2C LCD via PCF8574)"]
    BOARD["Board Support & Tooling<br/>(boards/stm32f407vg-disc1: board.mk, board.json, openocd.cfg | tools/generate_launch.py)"]
    PLATFORM["Platform & Freestanding Libc<br/>(platform/debug/itm, libc/tiny-string, core/syscalls _write -> ITM)"]
    DRIVERS["Bare-Metal Peripheral & CPU Drivers<br/>MCU: RCC, GPIO, EXTI, SPI, I2C, USART | CPU: NVIC"]
    CORE["Core Startup, Linker & Register Map<br/>(startup-stm32f407vg.c, stm32f407vg.ld, stm32f407xx.h)"]
    HW["STM32F407VG Hardware<br/>(ARM Cortex-M4 NVIC/ITM + AHB1/APB1/APB2 Peripherals)"]

    APP --> BSP
    APP --> DRIVERS
    APP --> PLATFORM
    APP --> BOARD
    BSP --> DRIVERS
    PLATFORM --> CORE
    DRIVERS --> CORE
    BOARD --> CORE
    CORE --> HW
```

### Layer Breakdown

1. **Core & Register Layer (`core/`, `drivers/stm32f407/mcu/inc/stm32f407xx.h`)**:
   Defines the Flash/SRAM memory layout via a custom linker script, implements the complete vector table and `Reset_Handler` (`.data` copy + `.bss` zero-initialization), and maps hardware registers directly using volatile C structs (`GPIO_RegDef_t`, `RCC_RegDef_t`, `EXTI_RegDef_t`, `SYSCFG_RegDef_t`, `SPI_RegDef_t`, `I2C_RegDef_t`, `USART_RegDef_t`, `NVIC_RegDef_t`).
2. **CPU & MCU Driver Layer (`drivers/stm32f407/`)**:
   Provides reusable, Doxygen-documented drivers for Cortex-M4 `NVIC` and STM32F407 `RCC`, `GPIO`, `EXTI`, `SPI`, `I2C`, and `USART` peripherals, supporting blocking (polling) and non-blocking (interrupt + callback) workflows with strict upfront parameter validation.
3. **External Device BSP Layer (`bsp/`)**:
   Implements external hardware module drivers built directly on top of the bare-metal `GPIO` and `I2C` drivers—including the **DS1307** Real-Time Clock (`ds1307.h`/`.c`) and the **HD44780U** 16×2 character LCD driven via a **PCF8574** I2C 8-bit I/O expander (`lcd.h`/`.c`).
4. **Platform & C Runtime Layer (`libc/`, `platform/`, `core/src/syscalls.c`)**:
   Supplies freestanding memory utilities (`memset`, `memcpy`) and routes standard `printf()` output over ARM CoreSight **ITM Stimulus Port 0 (SWO)** via `_write()`—enabling real-time debug logs without extra UART wiring.
5. **Board & Build Automation Layer (`boards/`, `tools/`, `Makefile`)**:
   Separates board metadata (`board.mk`, `board.json`, `openocd.cfg`) from the build rules (`Makefile`) and auto-generates `.vscode/launch.json` and `.vscode/tasks.json` via `tools/generate_launch.py`.
6. **Application & Verification Layer (`app/`, `tests/`)**:
   Separates the active firmware application entry point (`app/src/main.c`, `app/inc/`) from hardware-tested examples covering GPIO, EXTI + NVIC interrupts, SPI Master communication, I2C Master/Slave polling & interrupt communication, USART polling & interrupt communication, and DS1307 RTC + 16×2 I2C LCD display.

---

<a id="repository-structure"></a>
## 📁 Repository Structure

```text
STM32-Drivers/
│
├── app/
│   ├── inc/                        # Application-level header files
│   └── src/
│       └── main.c                  # Active firmware entry point compiled by Makefile
│
├── boards/
│   └── stm32f407vg-disc1/
│       ├── board.json              # Board metadata (MCU, SVD, ST-LINK serial, CPU/SWO freq)
│       ├── board.mk                # Board-specific Makefile variables (CPU, linker, startup)
│       ├── openocd.cfg             # OpenOCD interface & target script
│       └── inc/ & src/             # Reserved for board-level init/pin-map/clock configs
│
├── bsp/
│   ├── inc/
│   │   ├── ds1307.h                # DS1307 I2C RTC register map, calendar/time structs & APIs
│   │   └── lcd.h                   # HD44780 16x2 I2C LCD (PCF8574) commands, DDRAM map & APIs
│   └── src/
│       ├── ds1307.c                # DS1307 BCD time/date driver implementation
│       └── lcd.c                   # HD44780 4-bit I2C LCD driver implementation
│
├── config/                         # Reserved for framework/MCU configuration headers
│
├── core/
│   ├── inc/                        # Reserved for core system/assert/compiler/platform headers
│   ├── src/
│   │   └── syscalls.c              # Retargets _write() -> ITM_SendChar() for printf via SWO
│   └── stm32f407/
│       ├── linker/stm32f407vg.ld   # Linker script (1 MB Flash @ 0x08000000, 128 KB SRAM @ 0x20000000)
│       └── startup/startup-stm32f407vg.c # Vector table (weak IRQ aliases) & Reset_Handler
│
├── docs/                           # Reference manuals, MCU/device datasheets (DS1307, HD44780, PCF8574), schematics
│
├── drivers/
│   └── stm32f407/
│       ├── cpu/
│       │   ├── inc/nvic-driver.h   # Cortex-M4 NVIC driver API
│       │   └── src/nvic-driver.c
│       └── mcu/
│           ├── inc/
│           │   ├── stm32f407xx.h   # Memory map, register structs, IRQ numbers, bit macros
│           │   ├── rcc-driver.h    # RCC clock control, reset & bus frequency APIs
│           │   ├── gpio-driver.h   # GPIO pin/port control, AF & lock APIs
│           │   ├── exti-driver.h   # EXTI trigger, SYSCFG mapping & pending flag APIs
│           │   ├── spi-driver.h    # SPI polling & interrupt-driven driver APIs
│           │   ├── i2c-driver.h    # I2C Master/Slave polling & interrupt driver APIs
│           │   └── usart-driver.h  # USART/UART polling & interrupt-driven driver APIs
│           └── src/                # Driver implementations (.c)
│
├── libc/
│   ├── inc/tiny-string.h           # Freestanding memset() and memcpy()
│   └── src/tiny-string.c
│
├── platform/
│   ├── debug/
│   │   ├── inc/itm.h               # ARM Cortex-M4 ITM stimulus port 0 SWO output
│   │   └── src/itm.c
│   ├── ringbuffer/                 # Reserved for ring buffer module
│   └── utils/                      # Reserved for shared utility helpers
│
├── svd/
│   └── stm32f407.svd               # SVD file for peripheral register inspection in Cortex-Debug
│
├── tests/
│   ├── gpio/                       # LED toggle, onboard button, external LED/button tests
│   ├── exti-and-nvic/              # External interrupt + NVIC priority test
│   ├── spi/                        # SPI2 Master full-duplex, TX/RX, CMD & SSM tests
│   ├── i2c/                        # I2C1 Master/Slave polling & IT communication tests
│   ├── usart/                      # USART2 polling & interrupt TX/RX communication tests
│   └── rtc-lcd/                    # DS1307 RTC & HD44780 16x2 I2C LCD periodic SysTick tests
│
├── tools/
│   └── generate_launch.py          # Generates .vscode/launch.json & tasks.json from board.json
│
├── .vscode/                        # Generated VSCode debug & build configurations
├── Makefile                        # Freestanding arm-none-eabi-gcc build & debug targets
├── LICENSE                         # MIT License
└── README.md
```

---

<a id="knowledge-and-features"></a>
## 🧠 What This Project Implements & Key Knowledge

Working through or extending this repository covers the following embedded systems concepts:

### 1. ARM Cortex-M4 Bare-Metal Boot & Memory Model
* Writing a linker script (`stm32f407vg.ld`) defining `FLASH` (`1M` at `0x08000000`) and `SRAM` (`128K` at `0x20000000`), section placement (`.isr_vector`, `.text`, `.rodata`, `.data`, `.bss`), and stack top (`_estack`).
* Building a C startup file (`startup-stm32f407vg.c`) with the full STM32F407 vector table, weak-aliased interrupt handlers (`Default_Handler`), and `Reset_Handler` copying `.data` from Flash to SRAM and zeroing `.bss` before calling `main()`.
* Compiling freestanding C with `-ffreestanding`, `-ffunction-sections`, `-fdata-sections`, `--gc-sections`, `-MMD -MP` automatic header dependency tracking, configurable optimization (`OPT ?= -O0`), and `-Wl,--print-memory-usage`.

### 2. Memory-Mapped I/O & Bitwise Register Engineering
* Designing peripheral register overlays (`__IO` / `volatile` structs matching exact RM0090 offsets), bit-position macros (`*_Pos`), and atomic temporary-register staging (`tempreg_*`) so hardware registers are modified only after all parameters pass validation.
* Handling hardware-specific register semantics such as **atomic pin set/reset** (`GPIOx_BSRR`), **write-1-to-set/clear** (`NVIC->ISER`/`ICER` with `DSB`/`ISB` barriers, `EXTI->PR`), **RCC clock-enable pipeline read-back** (STM32F4 Errata ES0182), **read-sequence flag clearing** (`I2C_SR1` + `I2C_SR2` to clear `ADDR`, `SPI_DR` + `SPI_SR` to clear `OVR`), **mandatory reserved bits** (`I2C_OAR1` bit 14 kept at 1), and **register lock sequences** (`GPIOx_LCKR` `1 -> 0 -> 1` + two dummy reads).

### 3. Clock Tree & Bus Architecture (`RCC`)
* Encoding bus + bit-position into a single `RCC_Peripheral_t` enum across `AHB1`, `AHB2`, `AHB3`, `APB1`, and `APB2`.
* Computing `SYSCLK` (HSI 16 MHz, HSE `8 MHz`, or PLL `(Source * PLLN / PLLM) / PLLP`), `HCLK` (AHB prescaler), `PCLK1` (APB1 prescaler), and `PCLK2` (APB2 prescaler) dynamically from `RCC_CFGR` and `RCC_PLLCFGR`.

### 4. Interrupt Controller & External Interrupts (`NVIC` & `EXTI`)
* Configuring ARM Cortex-M4 `ISER`/`ICER` registers (32 IRQs per register) using direct write-1 semantics + `DSB`/`ISB` synchronization barriers, and 4-bit upper-nibble interrupt priorities in `IPR`.
* Routing GPIO pins (`0–15`) through `SYSCFG->EXTICR[0..3]` to EXTI lines, configuring rising/falling/both edge triggers, and clearing pending interrupts safely.

### 5. Serial Protocol Drivers (`SPI`, `I2C` & `USART`)
* **SPI**: Full-duplex, half-duplex, and simplex-RX modes; 8-bit/16-bit data frames (alignment-safe byte assembly); `CPOL`/`CPHA`; hardware vs. software slave management (`SSM`/`SSI`/`SSOE`); dummy frame generation during RX; polling transfers and an interrupt-driven state machine (`SPI_TransmitIT`, `SPI_ReceiveIT`, `SPI_TransmitReceiveIT`, `SPI_FinalProcess`) with `OVR` error handling.
* **I2C**: Standard mode (100 kHz) and Fast mode (200/400 kHz with `2` and `16/9` duty cycles); automatic `CR2.FREQ`, `CCR`, and `TRISE` calculation and hardware range verification from `PCLK1`; 7-bit/dual addressing; repeated START (`Sr`); Master polling sequences for **1-byte**, **2-byte (`POS` bit)**, and **N-byte (`BTF`)** reception per RM0090; plus interrupt-driven **Master** and **Slave** state machines (`EV` and `ER` IRQ handlers + `__weak` application callbacks).
* **USART / UART**: Supports `USART1`, `USART2`, `USART3`, `UART4`, `UART5`, and `USART6` (enforcing hardware constraints on `UART4`/`UART5` for fractional stop bits and `CTS`/`RTS` flow control); pure 32-bit fractional baud-rate calculation (`USART_BRR`) for both `16x` and `8x` (`OVER8`) oversampling derived dynamically from `PCLK1`/`PCLK2` without 64-bit software division; configurable word length (`8-bit`/`9-bit`), parity (`None`/`Even`/`Odd`), stop bits (`0.5`, `1`, `1.5`, `2`), hardware flow control (`CTS`/`RTS`), blocking `USART_SendData` / `USART_ReceiveData` transfers, and interrupt-driven `USART_SendDataIT` / `USART_ReceiveDataIT` transfers with coalesced `SR -> DR` error handling inside `USART_IRQHandling`.

### 6. External I2C Device Drivers (`BSP`: `DS1307` & `HD44780` + `PCF8574`)
* **DS1307 Real-Time Clock**: Communicating over `I2C1` (`100 kHz` Standard mode, 7-bit slave address `0x68`, 5V-tolerant `Open-Drain` pins with external pull-ups) using atomic repeated-START register pointer reads; enabling and verifying the `32.768 kHz` oscillator via the Clock Halt (`CH`, bit 7) flag; packed BCD-to-binary conversion; and 12-hour (`AM`/`PM`) vs. 24-hour timekeeping.
* **HD44780U 16×2 LCD via PCF8574 I/O Expander**: Driving an 11-pin parallel character LCD over two I2C lines (`0x27`) in 4-bit mode by packing upper/lower data nibbles (`P7..P4` → `DB7..DB4`) alongside `RS`, `R/W`, `EN`, and Backlight (`BL`) control bits (`P0..P3`); performing the `0x30 × 3 → 0x20` 4-bit initialization handshake; latching nibbles on `EN` falling edges (`1 → 0`); and mapping `(row, col)` coordinates onto non-contiguous 2-line DDRAM addresses (`0x00` and `0x40`).

### 7. SWO / ITM Real-Time Debugging
* Implementing `ITM_SendChar()` writing to `ITM_STIM0` (`0xE0000000`) when global `ITM_TCR.ITMENA` and `ITM_TER` (`0xE0000E00`) bit 0 are enabled.
* Retargeting newlib's `_write()` in `core/src/syscalls.c` so standard `printf()` prints directly to the **ITM Console** inside VSCode Cortex-Debug over SWD/SWO.

---

<a id="tools-and-prerequisites"></a>
## 🛠️ Tools & Prerequisites

### Software
* **VSCode**: [Download](https://code.visualstudio.com/download)
  * Recommended extensions: **Cortex-Debug** (`marus25.cortex-debug`) and **C/C++** (`ms-vscode.cpptools`)
* **GNU Arm Embedded Toolchain** (`arm-none-eabi-gcc`, `arm-none-eabi-gdb`, `arm-none-eabi-objdump`): [Download](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads)
* **GNU Make**: [Download](https://www.gnu.org/software/make/#download)
* **OpenOCD**: [Download](https://github.com/openocd-org/openocd/releases)
* **Python 3**: [Download](https://www.python.org/downloads/)

### Hardware
* **STM32F407VG-DISC1** Discovery board (with integrated ST-LINK/V2) or compatible STM32F407VG target + ST-LINK programmer.

---

<a id="getting-started"></a>
## 🚀 Getting Started (How to Use)

### Option A: Using VSCode (Recommended)

1. **Clone the repository**:
   ```bash
   git clone https://github.com/dvtung0611/STM32-Drivers.git
   cd STM32-Drivers
   ```
2. **Open the folder in VSCode**.
3. **Update your ST-LINK serial number** (important if you use a different board):
   Open [`boards/stm32f407vg-disc1/board.json`](boards/stm32f407vg-disc1/board.json) and replace `"serial"` with your ST-LINK's serial number (or remove `"openOCDLaunchCommands"` in the generated `launch.json` if you only have one ST-LINK connected).
4. **Generate VSCode build & debug configurations**:
   ```bash
   python tools/generate_launch.py
   ```
   This generates `.vscode/tasks.json` (`Clean build/`, `Build stm32f407vg-disc1`, `Rebuild stm32f407vg-disc1`) and `.vscode/launch.json` (with SVD register view and ITM SWO console enabled).
5. **Build, flash, and debug**:
   Press **F5** in VSCode. It will automatically run `Rebuild stm32f407vg-disc1`, flash `build/stm32f407vg-disc1/firmware.elf` via OpenOCD, halt at `main()`, and open the **ITM Console** for `printf()` output.

### Option B: Building & Debugging via CLI

* **Build firmware** (supports overriding optimization level via `OPT`, e.g. `OPT=-O2`):
  ```bash
  make BOARD=stm32f407vg-disc1
  make BOARD=stm32f407vg-disc1 OPT=-O2
  ```
  Output binary & map file: `build/stm32f407vg-disc1/firmware.elf`
* **Clean build artifacts**:
  ```bash
  make clean
  ```
* **Inspect ELF memory sections**:
  ```bash
  make elf-sections
  ```
* **Flash with OpenOCD**:
  ```bash
  make flash-code BOARD=stm32f407vg-disc1
  ```
* **Manual GDB session**:
  * Terminal 1: `make openocd`
  * Terminal 2: `make gdb` → then `target extended-remote :3333`

### Reusing Only the Drivers in Another Project (e.g., STM32CubeIDE)

If you only want the bare-metal drivers in an existing project:
1. Copy `drivers/stm32f407/` into your project.
2. Add the include paths:
   * `drivers/stm32f407/cpu/inc`
   * `drivers/stm32f407/mcu/inc`
3. Read the Doxygen comments inside each `*.h` file for parameter constraints, RM0090 references, and callback usage.

---

<a id="running-tests"></a>
## 🧪 Running the Test Examples

By default, `Makefile` compiles [`app/src/main.c`](app/src/main.c) alongside `app/inc/`. Standalone peripheral verification examples are organized by peripheral under `tests/`:

* **GPIO** (`tests/gpio/`):
  * `led-toggle.c` — Onboard LED toggling
  * `led-button.c` — Onboard user button polling to control LED
  * `led-button-external.c` — External button & LED test
* **EXTI & NVIC** (`tests/exti-and-nvic/`):
  * `button-interrupt.c` — External interrupt trigger & NVIC priority handling
* **SPI** (`tests/spi/`):
  * `spi2-master-transmit-ssm.c` — SPI2 Master transmit with software slave management
  * `spi2-master-transmit-message.c` — SPI2 Master blocking message transmit
  * `spi2-master-receive-message.c` — SPI2 Master blocking message receive
  * `spi2-master-full-duplex.c` — SPI2 Master simultaneous TX/RX
  * `spi2-master-transmit-receive-cmd.c` — SPI2 Master command/response protocol
* **I2C** (`tests/i2c/`):
  * `i2c1-master-transmit-testing.c` — I2C1 Master polling transmit
  * `i2c1-master-receive-testing.c` — I2C1 Master polling receive
  * `i2c1-master-transmitIT-testing.c` — I2C1 Master interrupt-driven transmit
  * `i2c1-master-receiveIT-testing.c` — I2C1 Master interrupt-driven receive
  * `i2c1-slave-mode-testing.c` / `i2c1-slave-mode-testing2.c` — I2C1 Slave interrupt-driven responder
* **USART** (`tests/usart/`):
  * `usart2_tx_testing.c` — USART2 button-triggered polling transmit
  * `usart2_tx_rx_testing.c` — USART2 button-triggered interrupt-driven TX/RX
* **RTC & LCD (BSP)** (`tests/rtc-lcd/`):
  * `test-rtc.c` — DS1307 RTC periodic 1 Hz SysTick readout over SWO (`printf`)
  * `test-rtc-lcd.c` — DS1307 RTC real-time calendar & clock display on 16×2 I2C LCD via 1 Hz SysTick

To run any test file, copy its contents into `app/src/main.c` (or point `SRC` in `Makefile` to that file) and rebuild.

---

<a id="adding-a-board"></a>
## 🧩 Adding a New Board

The build system and VSCode generator support multiple boards out of the box:

1. Create a folder `boards/<board-name>/`.
2. Add:
   * `board.mk` (`MCU_FAMILY`, `MCU_DEVICE`, `MCU`, `CPU`, `OPENOCD_FILE`, `LINKER_SCRIPT`, `STARTUP_FILE`, `CPU_FLAGS`)
   * `board.json` (`name`, `board`, `mcu_device`, `svd`, `serial`, `openocd_cfg`, `cpu_frequency`, `swo_frequency`)
   * `openocd.cfg`
3. Ensure matching startup/linker/drivers exist under `core/<MCU_FAMILY>/` and `drivers/<MCU_FAMILY>/`.
4. Regenerate VSCode configs and build:
   ```bash
   python tools/generate_launch.py
   make BOARD=<board-name>
   ```

---

<a id="why-vscode"></a>
## ❓ Why VSCode + Makefile Instead of STM32CubeIDE?

This framework intentionally uses **VSCode + GNU Arm Toolchain + OpenOCD + Makefile** so every stage of firmware creation remains transparent:

* **Full visibility into the build pipeline**: Direct control over compiler flags (`-ffreestanding`, `-Wall -Wextra -Wshadow`), linker script memory mapping, startup code, and ELF memory usage.
* **Vendor-independent & reproducible**: Standard tools (`gcc`, `make`, `openocd`, `gdb`) driven by source-controlled `Makefile` and `tools/generate_launch.py` instead of opaque IDE project files.
* **Lightweight workflow**: Fast `Edit → Build → Flash → Debug` loop with peripheral register inspection via SVD and `printf()` trace via SWO/ITM.

*(STM32CubeIDE remains a great option for rapid prototyping and STM32CubeMX/HAL-based projects.)*

---

<a id="drivers"></a>
## 📚 Drivers API Reference

Full parameter details, preconditions, and STM32 RM0090 / ARM Cortex-M4 section references are documented directly in each driver's `*.h` file.

> [!NOTE]
> These drivers target **STM32F407VG (ARM Cortex-M4)**. Register layouts and peripheral counts may differ on other STM32 families.

### MCU Drivers (`drivers/stm32f407/mcu/inc/`)

#### RCC (`rcc-driver.h`)
* Clock & reset control:
```c
RCC_FunctionStatus_t RCC_PeripheralClockControl(RCC_Peripheral_t peripheral, uint8_t EN_or_DI);
RCC_FunctionStatus_t RCC_ResetPeripheral(RCC_Peripheral_t peripheral);
```
* Clock source & oscillator status:
```c
RCC_SystemClockSource_t RCC_GetSystemClockSource(void);
RCC_PLLClockSource_t RCC_GetPLLClockSource(void);
uint8_t RCC_IsHSIReady(void);
uint8_t RCC_IsHSEReady(void);
uint8_t RCC_IsPLLReady(void);
RCC_FunctionStatus_t RCC_SetSystemClock(RCC_SystemClockSource_t source);
RCC_FunctionStatus_t RCC_ClockSourceControl(RCC_SystemClockSource_t source, uint8_t EN_or_DI);
```
* Bus frequency queries:
```c
uint32_t RCC_GetSystemClockFreq(void);
uint32_t RCC_GetHCLKFreq(void);
uint32_t RCC_GetPCLK1Freq(void);
uint32_t RCC_GetPCLK2Freq(void);
uint32_t RCC_GetI2CClockFreq(void);
```

#### GPIO (`gpio-driver.h`)
* Clock, init & de-init:
```c
GPIO_FunctionStatus_t GPIO_PeripheralClockControl(GPIO_RegDef_t *pGPIOx, uint8_t EN_or_DI);
GPIO_FunctionStatus_t GPIO_Init(GPIO_Handle_t *pGPIO_Handle);
GPIO_FunctionStatus_t GPIO_DeInit(GPIO_RegDef_t *pGPIOx);
```
* Pin & port I/O:
```c
uint8_t GPIO_ReadFrom_InputPin(GPIO_RegDef_t const *pGPIOx, GPIO_Pin_t PinNumber);
uint16_t GPIO_ReadFrom_InputPort(GPIO_RegDef_t const *pGPIOx);
GPIO_FunctionStatus_t GPIO_WriteTo_OutputPin(GPIO_RegDef_t *pGPIOx, GPIO_Pin_t PinNumber, uint8_t Value);
GPIO_FunctionStatus_t GPIO_WriteTo_OutputPort(GPIO_RegDef_t *pGPIOx, uint16_t Value);
GPIO_FunctionStatus_t GPIO_Toggle_OutputPin(GPIO_RegDef_t *pGPIOx, GPIO_Pin_t PinNumber);
```
* Pin lock & port code mapping:
```c
GPIO_FunctionStatus_t GPIO_LockPinConfig(GPIO_RegDef_t *pGPIOx, GPIO_Pin_t PinNumber);
GPIO_PortCode_t GPIO_GetPortCode(const GPIO_RegDef_t *pGPIOx);
```

#### EXTI (`exti-driver.h`)
```c
EXTI_FunctionStatus_t EXTI_Init(EXTI_Handle_t *pEXTI_Handle);
EXTI_FunctionStatus_t EXTI_DeInit(EXTI_LineNumber_t LineNumber);
EXTI_FunctionStatus_t EXTI_ClearPending(EXTI_LineNumber_t LineNumber);
uint8_t EXTI_GetPending(EXTI_LineNumber_t LineNumber);
```

#### SPI (`spi-driver.h`)
* Clock, init, status & control:
```c
SPI_FunctionStatus_t SPI_PeripheralClockControl(SPI_RegDef_t *pSPIx, uint8_t EN_or_DI);
SPI_FunctionStatus_t SPI_Init(SPI_Handle_t *pSPI_Handle);
SPI_FunctionStatus_t SPI_DeInit(SPI_RegDef_t *pSPIx);
uint8_t SPI_GetFlagStatus(SPI_RegDef_t *pSPIx, uint8_t FlagName);
SPI_FunctionStatus_t SPI_PeripheralControl(SPI_RegDef_t *pSPIx, uint8_t EN_or_DI);
SPI_FunctionStatus_t SPI_SSIConfig(SPI_RegDef_t *pSPIx, uint8_t SE_or_CL);
SPI_FunctionStatus_t SPI_SSOEConfig(SPI_RegDef_t *pSPIx, uint8_t SE_or_CL);
```
* Blocking (polling) APIs:
```c
SPI_FunctionStatus_t SPI_Transmit(SPI_RegDef_t *pSPIx, uint8_t *pTxBuffer, uint32_t TxLength);
SPI_FunctionStatus_t SPI_Receive(SPI_RegDef_t *pSPIx, uint8_t *pRxBuffer, uint32_t RxLength);
SPI_FunctionStatus_t SPI_TransmitReceive(SPI_RegDef_t *pSPIx, uint8_t *pTxBuffer, uint32_t TxLength, uint8_t *pRxBuffer, uint32_t RxLength);
```
* Non-blocking (interrupt) APIs & callbacks:
```c
SPI_FunctionStatus_t SPI_TransmitIT(SPI_Handle_t *pSPI_Handle, uint8_t *pTxBuffer, uint32_t TxLength);
SPI_FunctionStatus_t SPI_ReceiveIT(SPI_Handle_t *pSPI_Handle, uint8_t *pRxBuffer, uint32_t RxLength);
SPI_FunctionStatus_t SPI_TransmitReceiveIT(SPI_Handle_t *pSPI_Handle, uint8_t *pTxBuffer, uint32_t TxLength, uint8_t *pRxBuffer, uint32_t RxLength);
SPI_FunctionStatus_t SPI_FinalProcess(SPI_Handle_t *pSPI_Handle);
SPI_FunctionStatus_t SPI_IRQHandling(SPI_Handle_t *pSPI_Handle);
void SPI_ApplicationEventCallBack(SPI_Handle_t *pSPI_Handle, SPI_AppEvent_t SPI_AppEventFlag);
```

#### I2C (`i2c-driver.h`)
* Clock, init, status & bus control:
```c
I2C_FunctionStatus_t I2C_PeripheralClockControl(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI);
I2C_FunctionStatus_t I2C_Init(I2C_Handle_t *pI2C_Handle);
I2C_FunctionStatus_t I2C_DeInit(I2C_RegDef_t *pI2Cx);
I2C_FunctionStatus_t I2C_PeripheralControl(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI);
uint8_t I2C_GetFlagStatus(I2C_RegDef_t *pI2Cx, uint32_t FlagName);
I2C_FunctionStatus_t I2C_ACKConfig(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI);
I2C_FunctionStatus_t I2C_POSConfig(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI);
uint8_t I2C_IsBusy(I2C_RegDef_t *pI2Cx);
I2C_FunctionStatus_t I2C_GeneratStartCondition(I2C_RegDef_t *pI2Cx);
I2C_FunctionStatus_t I2C_GenerateStopCondition(I2C_RegDef_t *pI2Cx);
```
* Master polling APIs:
```c
I2C_FunctionStatus_t I2C_MasterSendData(I2C_Handle_t *pI2C_Handle, uint8_t *pTxBuffer, uint32_t DataLength, uint16_t SlaveAddress, I2C_SR_t Sr);
I2C_FunctionStatus_t I2C_MasterReceiveData(I2C_Handle_t *pI2C_Handle, uint8_t *pRxBuffer, uint32_t DataLength, uint16_t SlaveAddress, I2C_SR_t Sr);
```
* Master & Slave interrupt APIs, IRQ handlers & callbacks:
```c
I2C_FunctionStatus_t I2C_MasterSendDataIT(I2C_Handle_t *pI2C_Handle, uint8_t *pTxBuffer, uint32_t DataLength, uint16_t SlaveAddress, I2C_SR_t Sr);
I2C_FunctionStatus_t I2C_MasterReceiveDataIT(I2C_Handle_t *pI2C_Handle, uint8_t *pRxBuffer, uint32_t DataLength, uint16_t SlaveAddress, I2C_SR_t Sr);
I2C_FunctionStatus_t I2C_EV_IRQHandling(I2C_Handle_t *pI2C_Handle);
I2C_FunctionStatus_t I2C_ER_IRQHandling(I2C_Handle_t *pI2C_Handle);
void I2C_AppEventCallBack(I2C_Handle_t *pI2C_Handle, I2C_AppState_t AppState);
void I2C_AppErrorCallBack(I2C_Handle_t *pI2C_Handle, I2C_AppState_t AppState);
I2C_FunctionStatus_t I2C_CloseTx(I2C_Handle_t *pI2C_Handle);
I2C_FunctionStatus_t I2C_CloseRx(I2C_Handle_t *pI2C_Handle);
I2C_FunctionStatus_t I2C_SlaveSendData(I2C_Handle_t *pI2C_Handle, uint8_t *pTxBuffer);
I2C_FunctionStatus_t I2C_SlaveReceiveData(I2C_Handle_t *pI2C_Handle, uint8_t *pRxBuffer);
I2C_FunctionStatus_t I2C_ActiveSlaveModeInterrupt(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI);
```

#### USART (`usart-driver.h`)
* Clock, init, de-init, status & peripheral control:
```c
USART_FunctionStatus_t USART_PeripheralClockControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI);
USART_FunctionStatus_t USART_PeripheralControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI);
USART_FunctionStatus_t USART_Init(USART_Handle_t *pUSART_Handle);
USART_FunctionStatus_t USART_DeInit(USART_RegDef_t *pUSARTx);
uint8_t USART_GetFlagStatus(USART_RegDef_t *pUSARTx, uint8_t FlagName);
USART_FunctionStatus_t USART_ClearFlag(USART_RegDef_t *pUSARTx, uint8_t FlagName);
```
* Blocking (polling) APIs:
```c
USART_FunctionStatus_t USART_SendData(USART_Handle_t *pUSART_Handle, uint8_t *pTxBuffer, uint32_t DataLength);
USART_FunctionStatus_t USART_ReceiveData(USART_Handle_t *pUSART_Handle, uint8_t *pRxBuffer, uint32_t DataLength);
```
* Non-blocking (interrupt) APIs, IRQ handler & callback:
```c
USART_FunctionStatus_t USART_SendDataIT(USART_Handle_t *pUSART_Handle, uint8_t *pTxBuffer, uint32_t DataLength);
USART_FunctionStatus_t USART_ReceiveDataIT(USART_Handle_t *pUSART_Handle, uint8_t *pRxBuffer, uint32_t DataLength);
USART_FunctionStatus_t USART_CloseTx(USART_Handle_t *pUSART_Handle);
USART_FunctionStatus_t USART_CloseRx(USART_Handle_t *pUSART_Handle);
USART_FunctionStatus_t USART_IRQHandling(USART_Handle_t *pUSART_Handle);
void USART_AppEventCallBack(USART_Handle_t *pUSART_Handle, USART_AppState_t AppState);
```

### CPU Drivers (`drivers/stm32f407/cpu/inc/`)

#### NVIC (`nvic-driver.h`)
```c
NVIC_FunctionStatus_t NVIC_IRQ_InterruptConfig(IRQNumber_t IRQNumber, uint8_t EN_or_DI);
NVIC_FunctionStatus_t NVIC_IRQ_PriorityConfig(IRQNumber_t IRQNumber, NVIC_PriorityLevel IRQPriority);
```

### BSP Device Drivers (`bsp/inc/`)

#### DS1307 RTC (`ds1307.h`)
```c
uint8_t DS1307_Init(void);
void DS1307_SetTime(RTC_Time_t *pRTC_Time);
void DS1307_GetTime(RTC_Time_t *pRTC_Time);
void DS1307_SetDate(RTC_Date_t *pRTC_Date);
void DS1307_GetDate(RTC_Date_t *pRTC_Date);
```

#### HD44780 16×2 I2C LCD (`lcd.h`)
```c
void LCD_Init(void);
void LCD_SendCommand(uint8_t cmd);
void LCD_SendData(uint8_t data);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_PrintString(const char *str);
void LCD_Print2Digits(uint8_t value);
```

---

<a id="roadmap"></a>
## 🗺️ Roadmap / Reserved Modules

The repository includes scaffolding for upcoming modules that are not implemented yet:
* `boards/stm32f407vg-disc1/{inc,src}` & `config/stm32f407-config.h` — Board clock/pin-map abstractions
* `core/inc/*` & `core/src/{assert.c,system.c}` — Runtime assertions and system initialization
* `platform/debug/{fault,log}` — HardFault decoder and structured logging
* `platform/ringbuffer/` & `platform/utils/` — Lock-free ring buffer and shared utilities
* 10-bit addressing support in `i2c-driver.c`

---

<a id="license"></a>
## 📄 License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.
