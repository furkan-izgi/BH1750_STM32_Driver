# BH1750 STM32 HAL Driver

[![CI](https://github.com/furkan-izgi/BH1750_STM32_Driver/actions/workflows/ci.yml/badge.svg)](https://github.com/furkan-izgi/BH1750_STM32_Driver/actions/workflows/ci.yml)
[![Live Wokwi Simulation](https://img.shields.io/badge/Wokwi-Live%20Simulation-4CAF50?logo=wokwi)](https://wokwi.com/projects/482414954723342337)

Modular C11 STM32 HAL I2C driver for the ROHM **BH1750FVI** digital ambient light sensor (lux meter).

> **Interactive Browser Demo:** Try this driver live on an STM32 Nucleo-C031C6 with a custom C/WASM BH1750 I2C sensor chip in Wokwi — [Run Live Simulation](https://wokwi.com/projects/482414954723342337) (click **Play** and drag the **Ambient Light (lx)** slider to watch real-time UART2 output).

## Features

- **Spec-Compliant Opcode Framing:** Uses `HAL_I2C_Master_Transmit` for single-byte opcodes (`POWER_ON`, `RESET`, `MTreg` high/low, measurement mode) and `HAL_I2C_Master_Receive` for 16-bit big-endian readings.
- **Accurate Lux Conversion:** Handles both standard modes (`1.2` divisor) and High-Resolution Mode 2 (`2.4` divisor, `0.5 lx`) with automatic `MTreg` sensitivity scaling (`31–254`, default `69`).
- **Conversion Timing Helper:** `bh1750_get_measurement_time_ms()` computes the exact worst-case wait window for the active mode and `MTreg`.
- **Interrupt-Driven Acquisition:** Non-blocking `bh1750_read_raw_it()` + `bh1750_parse_raw_lux()` flow for `HAL_I2C_MasterRxCpltCallback`.
- **Verified with Host Unit Tests & ARM Cross-Compilation:** Validates opcode ordering, lux math across modes/`MTreg`, and compiles warning-free with `arm-none-eabi-gcc`.

## Repository Layout

```text
BH1750_STM32_Driver/
├── Inc/BH1750.h            # Public API, opcodes, modes & status types
├── Src/BH1750.c            # Driver implementation
├── examples/main.c         # STM32Cube HAL interrupt-driven usage example
├── tests/                  # Host HAL mock and unit tests
└── .github/workflows/ci.yml
```

## Measurement Modes

| Enum Value | Mode | Resolution | Typical Time (`MTreg=69`) |
|---|---|---|---|
| `BH1750_CONT_H_RES_MODE` | Continuous High-Res | 1 lx | 120 ms |
| `BH1750_CONT_H_RES_MODE_2` | Continuous High-Res 2 | 0.5 lx | 120 ms |
| `BH1750_CONT_L_RES_MODE` | Continuous Low-Res | 4 lx | 16 ms |
| `BH1750_ONE_TIME_H_RES_MODE` | One-Time High-Res | 1 lx | 120 ms |
| `BH1750_ONE_TIME_H_RES_MODE_2` | One-Time High-Res 2 | 0.5 lx | 120 ms |
| `BH1750_ONE_TIME_L_RES_MODE` | One-Time Low-Res | 4 lx | 16 ms |

## Quick Start

```c
#include "BH1750.h"

bh1750_handle_t light;
float lux = 0.0f;

if (bh1750_init(&light, &hi2c1, BH1750_ADDR_LOW, BH1750_CONT_H_RES_MODE) != BH1750_OK) {
    Error_Handler();
}

HAL_Delay(bh1750_get_measurement_time_ms(&light));

if (bh1750_read_lux(&light, &lux) == BH1750_OK) {
    /* Use lux value */
}
```

See `examples/main.c` for the non-blocking `HAL_I2C_Master_Receive_IT` pattern.

## Running Host Unit Tests

```bash
gcc -std=c11 -Wall -Wextra -Werror -Wshadow -Wconversion -Wstrict-prototypes \
  -DBH1750_HOST_TEST -IInc -Itests \
  Src/BH1750.c tests/hal_mock.c tests/test_bh1750.c -lm -o test_bh1750
./test_bh1750
```

## Reference

- ROHM BH1750FVI Digital 16-bit Serial Output Type Ambient Light Sensor IC Datasheet

## License

MIT License — see [LICENSE](LICENSE).
