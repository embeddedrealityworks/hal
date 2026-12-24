#pragma once

/// @defgroup system System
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
/// struct sram2_ecc {                                   // stm32hal: RAMCFG, RAMECC
///   static void init();                                // checking (and latching) on
///   static auto status() -> hal::ecc_status;
///   static void clear();
/// };
/// @endcode
#include <array>
#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup system
/// @{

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

/// What an ECC or parity check of a memory has seen since the last clear().
struct ecc_status {
  bool          corrected   = false; ///< A single-bit error, fixed on read.
  bool          uncorrected = false; ///< A double-bit (or parity) error: the data is bad.
  std::uint32_t address     = 0;     ///< Where the last one was, when the part latches it.

  /// Field by field.
  friend constexpr auto operator==(ecc_status const &, ecc_status const &) -> bool = default;
};

/// A memory's error checking: `init()`, `status()`, `clear()`.
/// @tparam T the monitor type.
template <typename T>
concept ecc_monitor = requires(T const &m) {
  { m.init() } -> std::same_as<void>;
  { m.status() } -> std::same_as<ecc_status>;
  { m.clear() } -> std::same_as<void>;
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

/// @}
} // namespace erworks::hal
