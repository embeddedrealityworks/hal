#pragma once

/// @file
/// Chip identity and leaving the application: reset, or the ROM bootloader
/// (USB DFU, UART) for firmware updates without a debugger.
///
/// @code
/// struct chip {                                        // stm32hal
///   static auto uid() -> std::array<std::uint8_t, 12>; // factory unique id
///   static auto flash_kb() -> std::uint32_t;           // from the flash size register
///   [[noreturn]] static void reset();
///   [[noreturn]] static void enter_bootloader();       // system memory, as BOOT0 would
/// };
/// @endcode
///
/// Useful for a USB serial number string (uid) and a "firmware update"
/// menu entry (enter_bootloader).
///
/// @code
/// struct icache {                                      // stm32hal: ICACHE, DCACHE, flash ART
///   static void enable();
///   static void disable();
///   static void flush();                               // dirty lines written back, all dropped
/// };
/// @endcode
#include <array>
#include <concepts>
#include <cstdint>

namespace erworks::hal {

/// The chip: `uid()`, `flash_kb()`, `reset()` and `enter_bootloader()`
/// (both never return).
/// @tparam T the chip type.
template <typename T>
concept chip_info = requires(T const &c) {
  { c.uid() } -> std::same_as<std::array<std::uint8_t, 12>>;
  { c.flash_kb() } -> std::same_as<std::uint32_t>;
  { c.reset() } -> std::same_as<void>;
  { c.enter_bootloader() } -> std::same_as<void>;
};

/// A cache or flash accelerator: `enable()`, `disable()`, `flush()` (written
/// back where it holds writes, then emptied: after the memory behind it
/// changed, or before another bus master reads it).
/// @tparam T the cache type.
template <typename T>
concept cache = requires(T const &c) {
  { c.enable() } -> std::same_as<void>;
  { c.disable() } -> std::same_as<void>;
  { c.flush() } -> std::same_as<void>;
};

} // namespace erworks::hal
