# hal
Portable hardware abstraction layer: peripheral interfaces (concepts, configs, senders, errors). Chip drivers live in devices. Platform implementations live in their own projects (stm32hal, picohal).

## Interfaces (`include/hal/`)
Implemented on stm32hal: `gpio`, `time`, `log`, `serial`, `i2c`, `spi`, `adc`, `dac`, `can` (classic).

API only, no platform implementation yet:
- `watchdog.hpp`: `watchdog` (`start`, `kick`), `watchdog_config{timeout, window}`, `ResetCause`.
- `touch.hpp`: `touch_sensor` (TSC key: `acquire` returns the charge-transfer count).
- `memory.hpp`: `memory_bank` (FSMC/FMC SRAM, NOR, PSRAM, SDRAM, mapped flash at `base()`), `nand_flash`.
- `qspi.hpp`: `qspi_bus` (QUADSPI/OCTOSPI command phases, memory-mapped mode).
- `timer.hpp`: `pwm_output`, `pulse_capture`, `periodic_timer`.
- `exti.hpp`: `pin_interrupt` (an edge on a pin).
- `rtc.hpp`: `real_time_clock` (calendar, alarm, backup registers).
- `crc.hpp`: `crc_unit`; `rng.hpp`: `random_source`.
- `block.hpp`: `block_device` (SD card on SDIO or SPI, 512-byte blocks).
- `usb.hpp`: `usb_serial` (CDC ACM device).
- `analog.hpp`: `analog_comparator`, `analog_opamp`.
- `can.hpp`: `canfd_bus` with `canfd_frame` (FDCAN).

`tests/interfaces_test.cpp` checks that each concept can be met.

## API reference
The headers carry Doxygen comments: `meson setup build -Ddocs=true && ninja -C build docs`, then open `build/docs/html/index.html` (the AsciiDoc manual goes to `build/docs/manual/`).
