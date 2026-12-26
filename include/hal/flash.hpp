#pragma once

/// @defgroup flash Flash
/// Flash-like memory: erase in blocks, program in units, read anywhere. The
/// MCU's own flash and external chips (SPI NOR, DataFlash, FRAM, EEPROM)
/// share one concept, so a settings store or a bootloader runs on either.
///
/// @code
/// struct flash { // stm32hal: FLASH
///   // bytes, from address 0
///   static constexpr std::uint32_t size         = 128 * 1024;
///   static constexpr std::uint32_t program_size = 2; // F1 half-words
///   // its erase block
///   static auto block_at(std::uint32_t addr) -> hal::flash_block;
///   static auto erase(std::uint32_t addr) -> async::sender auto;
///   static auto program(std::uint32_t addr, std::span<std::byte const>)
///     -> async::sender auto;
///   static auto read(std::uint32_t addr, std::span<std::byte>)
///     -> async::sender auto;
/// };
/// @endcode
///
/// erase, program and read return senders that complete when the memory is
/// ready again, or fail with an Error. Buffers must live until then.
///
/// Addresses count from the start of the memory (the internal flash's 0 is
/// its first byte, not 0x08000000). Erase blocks may differ in size (F4
/// sectors: 16, 64 and 128 KB), so block_at() says where a block starts and
/// how big it is. EEPROM and FRAM need no erase, but stores expect erased
/// bytes to read 0xFF: their erase() writes 0xFF over a block (a 24Cxx page).
/// Exception: STM32L0/L1 internal flash erases to 0x00.
/// Unlocking and locking happen inside each call.
/// Programming code that runs from the same flash bank stalls until done;
/// the platform documents which banks can run while another is written.
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup flash
/// @{

/// One erase block.
struct flash_block {
  std::uint32_t start = 0; ///< First address.
  std::uint32_t size  = 0; ///< Bytes.

  /// Field by field.
  friend constexpr auto operator==(flash_block const &, flash_block const &)
    -> bool = default;
};

/// Flash memory: static `size` and `program_size`, `block_at(addr)`,
/// `erase(addr)` (the block holding addr), `program(addr, bytes)` (aligned to
/// program_size, into erased memory), `read(addr, bytes)`. Protected memory
/// gives Error::denied.
/// @tparam T the memory type.
template <typename T>
concept flash_memory = requires(T const                   &f,
                                std::uint32_t              addr,
                                std::span<std::byte const> in,
                                std::span<std::byte>       out) {
  { T::size } -> std::convertible_to<std::uint32_t>;
  { T::program_size } -> std::convertible_to<std::uint32_t>;
  { f.block_at(addr) } -> std::same_as<flash_block>;
  { f.erase(addr) } -> async::sender_of<async::set_value_t()>;
  { f.program(addr, in) } -> async::sender_of<async::set_value_t()>;
  { f.read(addr, out) } -> async::sender_of<async::set_value_t()>;
};

/// Read-out protection. Level 2 (permanent: no debugger ever again) is left
/// out on purpose.
enum class readout_protection : std::uint8_t {
  none,   ///< Level 0: debugger and bootloader read flash.
  level1, ///< Level 1: no reads from outside; going back to none erases the
          ///< flash.
};

/// Option bytes: `protection()`, `protect(level, timeout)` (applied at the
/// next reset), and whether they make the chip boot from its flash whatever its
/// boot pin says: `boot_from_flash()` and `set_boot_from_flash(bool, timeout)`,
/// which gives Error::absent for true on a chip where the pin always decides.
/// @tparam T the option byte type.
template <typename T>
concept option_bytes =
  requires(T const &o, readout_protection p, bool b, milliseconds t) {
    { o.protection() } -> std::same_as<readout_protection>;
    { o.protect(p, t) } -> std::same_as<result<>>;
    { o.boot_from_flash() } -> std::same_as<bool>;
    { o.set_boot_from_flash(b, t) } -> std::same_as<result<>>;
  };

/// @}
} // namespace erworks::hal
